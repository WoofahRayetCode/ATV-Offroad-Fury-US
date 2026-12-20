#pragma once

// RetroAchievements support for the native runner (host/retroachievements.cpp). The official rcheevos client library
// (third_party/rcheevos) runs the achievement conditions, the game hash, logins, unlock confirmations and leaderboard
// submissions. This class connects it to the emulated PlayStation 2 memory, the window's quick menu and the toast
// notifications. All rc_client calls stay on the emulation thread; network requests run on a worker thread and come back
// through a small inbox.

#include "ra_http.hpp"
#include "../third_party/rcheevos/include/rc_client.h"

#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace retroachievements {

// Settings from keys.ini (see host/keymap.hpp).
struct Config {
    bool enabled = true;
    std::string username;
    std::string password;
    std::string token;
    std::string hash;  // optional 32-hex override of the computed game hash
    bool hardcore = false;
    bool notifications = true;
};

struct AchievementRow {
    std::string title;
    std::string description;
    std::string progress;  // e.g. "3/10" when the achievement has a measured value
    uint32_t points = 0;
    bool unlocked = false;
    bool operator==(const AchievementRow &) const = default;
};

// A short copy of the RetroAchievements state for the quick menu and the overlay. It is safe to read on the window thread.
struct Status {
    bool enabled = true;
    bool active = false;  // the client is running
    bool logged_in = false;
    bool game_loaded = false;
    bool hardcore = false;          // mode in use now
    bool hardcore_pending = false;  // hardcore was turned on, applies at the next game start
    bool notifications = true;
    std::string state;  // one line: Off, Signing in..., Playing, ...
    std::string account;  // display name and points, or "Not signed in"
    std::string game_title;
    std::string game_hash;
    uint32_t unlocked_count = 0;
    uint32_t total_count = 0;
    uint32_t points_unlocked = 0;
    uint32_t points_available = 0;
    std::string rich_presence;
    std::vector<AchievementRow> achievements;
    std::vector<std::string> hud_lines;  // challenge, progress and leaderboard trackers
    std::string last_error;
    bool operator==(const Status &) const = default;
};

struct Notification {
    std::string header;  // "ACHIEVEMENT UNLOCKED", "GAME COMPLETED", "LEADERBOARD", ...
    std::string title;
    std::string detail;
    std::string footer;  // e.g. "25 points"
};

class Client {
public:
    // transport = nullptr uses the WinHTTP worker (rahttp::make_default_transport).
    explicit Client(std::unique_ptr<rahttp::Transport> transport = nullptr);
    ~Client();
    Client(const Client &) = delete;
    Client &operator=(const Client &) = delete;

    // Call on the emulation thread after startup and whenever keys.ini or the quick menu changes a setting. Starts,
    // restarts or stops the session as needed. `disc_path` is the ISO (or empty); `program_path` is the ELF fallback.
    void configure(const Config &config, const std::string &disc_path, const std::string &program_path);

    // Emulation thread: once per frame while the game runs, and periodically while the quick menu holds the game.
    void frame();
    void idle();

    // Emulation thread: stop and release rc_client (at exit or before a restart).
    void shutdown();

    // Emulation thread: start again with the same settings, e.g. after "Sign in again".
    void retry();

    // Window thread has only these read-only calls.
    Status snapshot() const;
    bool take_notification(Notification &out);

private:
    struct Inbox;

    void start_session();
    void stop_session(bool clear_notifications);
    void drain_inbox();
    void update_status();
    void refresh_hash();
    void handle_event(const rc_client_event_t *event);
    void push_notification(const std::string &header, const std::string &title, const std::string &detail,
                           const std::string &footer);
    void apply_hardcore_from_config();
    std::string build_identity() const;

    static uint32_t RC_CCONV read_memory_cb(uint32_t address, uint8_t *buffer, uint32_t num_bytes, rc_client_t *client);
    static void RC_CCONV server_call_cb(const rc_api_request_t *request, rc_client_server_callback_t callback,
                                        void *callback_data, rc_client_t *client);
    static void RC_CCONV event_handler_cb(const rc_client_event_t *event, rc_client_t *client);
    static void RC_CCONV login_callback_cb(int result, const char *error_message, rc_client_t *client, void *userdata);
    static void RC_CCONV load_callback_cb(int result, const char *error_message, rc_client_t *client, void *userdata);
    static rc_clock_t RC_CCONV time_cb(const rc_client_t *client);
    static void RC_CCONV log_callback_cb(const char *message, const rc_client_t *client);

    Config config_;
    std::string disc_path_;
    std::string program_path_;
    std::string active_identity_;
    bool wanted_active_ = false;
    bool hash_ready_ = false;
    std::string hash_;
    std::string hash_error_;
    std::string state_;
    std::string last_error_;
    bool logged_in_ = false;
    bool login_in_progress_ = false;
    bool load_requested_ = false;
    uint64_t generation_ = 0;
    int refresh_ticks_ = 0;
    bool dirty_ = true;
    bool achievements_dirty_ = true;
    std::vector<AchievementRow> achievement_cache_;

    // Owned by the emulation thread.
    rc_client_t *rc_client_ = nullptr;
    std::unique_ptr<rahttp::Transport> transport_;
    std::shared_ptr<Inbox> inbox_;

    // HUD trackers (emulation thread).
    std::map<uint32_t, std::string> challenge_lines_;
    std::map<uint32_t, std::string> progress_lines_;
    std::map<uint32_t, std::string> leaderboard_lines_;

    // Shared with the window thread.
    mutable std::mutex ui_mutex_;
    Status status_;
    std::deque<Notification> notifications_;
};

}  // namespace retroachievements
