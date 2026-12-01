// Archipelia: raw DEFLATE decoder written from RFC 1951 (our own code).
#include "lobby_inflate.h"

#include <stdexcept>

namespace Archipelia::Lobby {

namespace {

constexpr int kMaxBits = 15;

constexpr uint16_t kLenBase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                   31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr uint8_t kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
constexpr uint16_t kDistBase[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                    193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr uint8_t kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
constexpr uint8_t kClOrder[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

[[noreturn]] void Fail(const char* what) {
    throw std::runtime_error(what);
}

// Canonical Huffman code: how many codes of each length, and the symbols ordered by (length, value).
struct Huffman {
    uint16_t count[kMaxBits + 1] = {};
    uint16_t symbol[320] = {};

    void Build(const uint8_t* lengths, int n) {
        for (int i = 0; i < n; ++i) {
            ++count[lengths[i]];
        }
        count[0] = 0;
        int left = 1;
        for (int len = 1; len <= kMaxBits; ++len) {
            left = (left << 1) - count[len];
            if (left < 0) {
                Fail("Deflate: over-subscribed Huffman code.");
            }
        }
        uint16_t offset[kMaxBits + 2] = {};
        for (int len = 1; len <= kMaxBits; ++len) {
            offset[len + 1] = static_cast<uint16_t>(offset[len] + count[len]);
        }
        for (int i = 0; i < n; ++i) {
            if (lengths[i] != 0) {
                symbol[offset[lengths[i]]++] = static_cast<uint16_t>(i);
            }
        }
    }
};

class Decoder {
public:
    Decoder(const uint8_t* in, size_t size, size_t maxOut, std::string* out) : in_(in), size_(size), maxOut_(maxOut), out_(out) {}

    void Run() {
        bool last = false;
        while (!last) {
            last = Bits(1) != 0;
            switch (Bits(2)) {
                case 0: Stored(); break;
                case 1: Fixed(); break;
                case 2: Dynamic(); break;
                default: Fail("Deflate: invalid block type.");
            }
        }
    }

private:
    uint32_t Bits(int n) {
        uint32_t v = 0;
        for (int i = 0; i < n; ++i) {
            v |= Bit() << i;
        }
        return v;
    }

    uint32_t Bit() {
        if (pos_ >= size_) {
            Fail("Deflate: the data ends early.");
        }
        const uint32_t b = (in_[pos_] >> bit_) & 1u;
        if (++bit_ == 8) {
            bit_ = 0;
            ++pos_;
        }
        return b;
    }

    int Decode(const Huffman& h) {
        int code = 0, first = 0, index = 0;
        for (int len = 1; len <= kMaxBits; ++len) {
            code |= static_cast<int>(Bit());
            const int count = h.count[len];
            if (code - first < count) {
                return h.symbol[index + (code - first)];
            }
            index += count;
            first = (first + count) << 1;
            code <<= 1;
        }
        Fail("Deflate: invalid Huffman code.");
    }

    void Put(char c) {
        if (out_->size() >= maxOut_) {
            Fail("Deflate: the output is larger than allowed.");
        }
        out_->push_back(c);
    }

    void Stored() {
        if (bit_ != 0) {
            bit_ = 0;
            ++pos_;
        }
        if (pos_ + 4 > size_) {
            Fail("Deflate: the data ends early.");
        }
        const size_t len = static_cast<size_t>(in_[pos_]) | (static_cast<size_t>(in_[pos_ + 1]) << 8);
        const size_t inv = static_cast<size_t>(in_[pos_ + 2]) | (static_cast<size_t>(in_[pos_ + 3]) << 8);
        if ((len ^ 0xFFFFu) != inv) {
            Fail("Deflate: stored block length is damaged.");
        }
        pos_ += 4;
        if (len > size_ - pos_) {
            Fail("Deflate: the data ends early.");
        }
        if (len > maxOut_ - out_->size()) {
            Fail("Deflate: the output is larger than allowed.");
        }
        out_->append(reinterpret_cast<const char*>(in_ + pos_), len);
        pos_ += len;
    }

    void Fixed() {
        uint8_t lengths[288];
        for (int i = 0; i < 288; ++i) {
            lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        }
        uint8_t distLengths[30];
        for (uint8_t& d : distLengths) {
            d = 5;
        }
        Huffman lit, dist;
        lit.Build(lengths, 288);
        dist.Build(distLengths, 30);
        Codes(lit, dist);
    }

    void Dynamic() {
        const int nlen = static_cast<int>(Bits(5)) + 257;
        const int ndist = static_cast<int>(Bits(5)) + 1;
        const int ncode = static_cast<int>(Bits(4)) + 4;
        if (nlen > 286 || ndist > 30) {
            Fail("Deflate: too many codes.");
        }
        uint8_t cl[19] = {};
        for (int i = 0; i < ncode; ++i) {
            cl[kClOrder[i]] = static_cast<uint8_t>(Bits(3));
        }
        Huffman clh;
        clh.Build(cl, 19);
        uint8_t lengths[286 + 30] = {};
        int i = 0;
        while (i < nlen + ndist) {
            const int sym = Decode(clh);
            if (sym < 16) {
                lengths[i++] = static_cast<uint8_t>(sym);
                continue;
            }
            uint8_t value = 0;
            int repeat;
            if (sym == 16) {
                if (i == 0) {
                    Fail("Deflate: repeat with nothing before it.");
                }
                value = lengths[i - 1];
                repeat = 3 + static_cast<int>(Bits(2));
            } else if (sym == 17) {
                repeat = 3 + static_cast<int>(Bits(3));
            } else {
                repeat = 11 + static_cast<int>(Bits(7));
            }
            if (i + repeat > nlen + ndist) {
                Fail("Deflate: code lengths overrun.");
            }
            while (repeat-- > 0) {
                lengths[i++] = value;
            }
        }
        if (lengths[256] == 0) {
            Fail("Deflate: no end-of-block code.");
        }
        Huffman lit, dist;
        lit.Build(lengths, nlen);
        dist.Build(lengths + nlen, ndist);
        Codes(lit, dist);
    }

    void Codes(const Huffman& lit, const Huffman& dist) {
        for (;;) {
            const int sym = Decode(lit);
            if (sym < 256) {
                Put(static_cast<char>(sym));
                continue;
            }
            if (sym == 256) {
                return;
            }
            const int li = sym - 257;
            if (li >= 29) {
                Fail("Deflate: invalid length code.");
            }
            const size_t length = kLenBase[li] + Bits(kLenExtra[li]);
            const int di = Decode(dist);
            if (di >= 30) {
                Fail("Deflate: invalid distance code.");
            }
            const size_t distance = kDistBase[di] + Bits(kDistExtra[di]);
            if (distance > out_->size()) {
                Fail("Deflate: distance reaches before the start.");
            }
            for (size_t k = 0; k < length; ++k) {
                Put((*out_)[out_->size() - distance]);
            }
        }
    }

    const uint8_t* in_;
    size_t size_;
    size_t maxOut_;
    std::string* out_;
    size_t pos_ = 0;
    int bit_ = 0;
};

} // namespace

bool InflateRaw(const uint8_t* in, size_t size, size_t maxOut, std::string* out, std::string* error) {
    out->clear();
    try {
        Decoder(in, size, maxOut, out).Run();
        return true;
    } catch (const std::exception& e) {
        out->clear();
        *error = e.what();
        return false;
    }
}

} // namespace Archipelia::Lobby
