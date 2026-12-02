// Archipelia: the service's state machine, owned by the service thread (ap_service.cpp holds the thread, the command
// queue and the published copy). Stages: design 2c. Everything here runs on that one thread.
#pragma once
#include <deque>
#include <memory>
#include <string>
#include "ap_bridge.h"
#include "ap_build.h"
#include "ap_client.h"
#include "ap_lobby_port.h"
#include "ap_paths.h"
#include "ap_service.h"

namespace ap {

class Core : private BridgeSink, private ClientEvents {
public:
    Core(const Paths& paths, const std::string& game_folder, const std::string& mods_folder, std::unique_ptr<LobbyPort> lobby);
    ~Core();
    void init();                         // settings, presets, patches, and the reconnect after a restart
    void tick();                         // one 20 ms step: lobby, build, client, host lines
    ApView view() const { return v_; }
    std::vector<std::string> take_notices();
    ApSettings settings() const { return st_; }
    void set_settings(const ApSettings& s);

    void browse(bool on); void join(const std::string& url_or_code); void leave();
    void pick_patch(const std::string& name); void rejoin(); void connect(); void disconnect();
    void build(); void link(bool keep); void say(const std::string& text);
    void pause(bool on); void skip(const std::string& key, bool on); void deathlink(bool on);

private:
    // BridgeSink
    void to_host(const std::string& line) override;
    void console(const std::string& text) override;
    void notice(const std::string& text) override;
    void location_checks(const std::vector<int64_t>& ids) override;
    void goal() override;
    void deathlink_out() override;
    void game_state(const std::string& state) override;
    std::string item_name(int64_t item) override;
    // ClientEvents
    void on_slot_connected(const nlohmann::json& slot_data, const std::set<int64_t>& checked, const std::set<int64_t>& missing) override;
    void on_refused(const std::vector<std::string>& reasons) override;
    void on_items(const std::vector<ReceivedItem>& items, int first_index) override;
    void on_checked(const std::vector<int64_t>& ids) override;
    void on_print(const std::string& line) override;
    void on_deathlink(const std::string& source) override;
    void on_hints(const std::vector<HintRow>& rows) override;
    void on_socket_error(const std::string& text) override;
    void on_disconnected() override;

    void fail(const std::string& text);
    void set_stage(Stage s, const std::string& status);
    void pump_lobby();
    void try_join();
    void resume_lobby();
    bool can_rejoin() const;
    void rejoin_saved();
    void warn_offline();
    void send_pending(const std::set<int64_t>& server_checked);
    void pump_build();
    void start_connect(const std::string& server, const std::string& slot, const std::string& password);
    void refresh_lists();
    void update_counts();

    Paths paths_;
    std::string game_, mods_;
    std::unique_ptr<LobbyPort> lobby_;
    Bridge bridge_;
    std::unique_ptr<Client> client_;
    Build build_;
    ApSettings st_;
    ApView v_;
    std::string picked_patch_, seed_key_;
    std::string room_server_, room_slot_, room_password_;   // what the last connect used (lobby or typed)
    bool in_room_ = false;                                  // slot_data accepted for this connection
    bool lobby_active_ = false, building_ = false;
    bool join_waiting_ = false;                             // Archipelia: a join waits for the Randomizer page's settings string
    std::string join_target_;
    int closing_ = 0;                                       // ticks left before the host side is switched off (it must read X)
    int ticks_ = 0;
    std::deque<std::string> notices_;
    std::string active_seed_;                               // the seed key of the seed mod on at start ("" when none)
    bool warned_offline_ = false;                           // the "not connected" notice was given for this stretch
    std::set<int64_t> pending_;                             // checks the game made while no slot was connected: sent when one is
};
}
