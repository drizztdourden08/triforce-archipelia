// Archipelia: the lobby port's Join-step half: sources plan per poll, scan, lists, lobby.info check and the saved seat.
#include "lobby_port_impl.h"

#include <algorithm>
#include <filesystem>

#include "../ap_client.h"
#include "../ap_settings.h"
#include "../options/opt_ootrr.h"
#include "lobby_address.h"
#include "lobby_browser.h"
#include "lobby_discovery.h"
#include "lobby_files.h"
#include "lobby_mode.h"
#include "lobby_port_report.h"
#include "lobby_seat.h"
#include "lobby_sources.h"

namespace ap {
namespace LM = Archipelia::Lobby::LobbyMode;

void LobbyPortImpl::browse(bool on) {
    browsing_ = on;
    if (on) {
        L::LobbyBrowser::Instance().Touch();
        return;
    }
    L::LobbyDiscovery::Instance().Stop();
    L::LobbyBrowser::Instance().SetServers({});
    L::LobbyBrowser::Instance().Check("", L::LobbyRef());
    browse_ = BrowseView();
    scan_error_.clear();
    scanning_ = false;
}

void LobbyPortImpl::target(const LobbyTarget& t) {
    target_ = t;
    RefreshSeat();
}

void LobbyPortImpl::forget_seat() {
    if (!joined_) {
        L::Seat::SetFile(seats_);
        LM::Leave();
    }
    RefreshSeat();
}

std::string LobbyPortImpl::saved_seat() {
    L::Seat::SetFile(seats_);
    const L::Seat::SavedSeat seat = L::Seat::Current();
    if (seat.token.empty() || seat.address.empty()) {
        return std::string();
    }
    seat_name_ = seat.name, seat_server_ = seat.address;
    if (L::NormalizeLobbyCode(seat.code)) {   // a lobby joined by its code
        return seat.address + "/" + seat.code;
    }
    // a lobby joined by its token (picked from the list): the seat keeps the full join token for the rejoin
    return L::IsJoinToken(seat.joinToken) ? seat.address + "/" + seat.joinToken : std::string();
}


L::Where LobbyPortImpl::Where() const {
    switch (settings_.lobby_where) {
        case LobbyWhere::Lan: return L::Where::Lan;
        case LobbyWhere::Remote: return L::Where::Remote;
        default: return L::Where::Local;
    }
}

L::Detect LobbyPortImpl::Detect() const {
    return settings_.lobby_detect == LobbyDetect::Manual ? L::Detect::Manual : L::Detect::Auto;
}

L::LobbyRef LobbyPortImpl::TargetRef() const {
    L::LobbyRef ref;
    if (!target_.token.empty()) {
        ref.joinToken = target_.token;
    } else if (const std::optional<std::string> code = L::NormalizeLobbyCode(target_.code)) {
        ref.code = *code;
    }
    return ref;
}

void LobbyPortImpl::RefreshSeat() {
    const L::LobbyRef ref = TargetRef();
    saved_seat_ = !target_.address.empty() && !seats_.empty() && (ref.ByToken() || !ref.code.empty()) &&
                  LM::HasSavedSeat(seats_, target_.address, ref);
}

// The lists of the Join step: plan the sources from the settings, run the scan the plan asks for, browse its servers.
void LobbyPortImpl::Browse() {
    L::LobbyDiscovery& discovery = L::LobbyDiscovery::Instance();
    L::LobbyBrowser& browser = L::LobbyBrowser::Instance();
    const L::SourcePlan plan = L::PlanSources(Where(), Detect(), settings_.local_port, discovery.Servers());
    if (plan.scan && !discovery.Running()) {
        discovery.Start(true);
    } else if (!plan.scan && discovery.Running()) {
        discovery.Stop();
    }
    browser.Touch();
    browser.SetServers(plan.servers);
    const L::LobbyRef ref = TargetRef();
    browser.Check(ref.ByToken() || !ref.code.empty() ? target_.address : std::string(), ref);
    browser.Tick();
    browse_ = MapBrowse(browser.Listings(), browser.CheckState());
    scan_error_ = plan.scan ? discovery.Error() : std::string();
    scanning_ = plan.scan && discovery.Scanning();   // (the continuous listen goes on; the sweep ends after kScanMs)
}

} // namespace ap
