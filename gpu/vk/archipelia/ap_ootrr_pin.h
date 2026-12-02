// Archipelia: the pinned OOTRR release, the one place the game names it. Keep equal to launcher/Logic/Randomizer/Ootrr.cs
// (Version, Windows.Sha256, Linux.Sha256) and docs/archipelia/ootrr-pin.md; moving the pin means changing all three.
#pragma once

namespace ap {
inline constexpr const char* kOotrrVersion = "0.9.0-nightly.20261130.35";
inline constexpr const char* kOotrrSha256Windows = "425e887c2989b71a410b7f524341a3e058a35496c8be1049745a9e334c05055d";
inline constexpr const char* kOotrrSha256Linux = "012dbe68bf4f5687084f2b906588901e77f4eea704b73af3fc48eed9f67a92de";
}
