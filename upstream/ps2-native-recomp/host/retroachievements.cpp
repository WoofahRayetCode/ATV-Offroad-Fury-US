#include "retroachievements.hpp"

#include "ra_hash.hpp"
#include "ps2/memory.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace retroachievements {
namespace {

constexpr uint32_t kScratchpadAliasBase = 0x02000000u;

std::string trimmed(std::string text) {
    std::size_t first = 0;
    while (first < text.size() && std::isspace(static_cast<unsigned char>(text[first]))) ++first;
    std::size_t last = text.size();
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1]))) --last;
    return text.substr(first, last - first);
}

std::string event_text(const char *text, const char *fallback) {
    return (text && *text) ? std::string(text) : std::string(fallback ? fallback : "");
}

}  // namespace

struct Client::Inbox {
    struct Entry {
        uint64_t generation = 0;
        rahttp::Response response;
        rc_client_server_callback_t callback = nullptr;
        void *callback_data = nullptr;
    };
    std::mutex mutex;
    std::deque<Entry> entries;
};

Client::Client(std::unique_ptr<rahttp::Transport> transport) : transport_(std::move(transport)) {
    if (!transport_) transport_ = rahttp::make_default_transport();
    inbox_ = std::make_shared<Inbox>();
    state_ = "Off";
    update_status();
}

Client::~Client() { shutdown(); }

std::string Client::build_identity() const {
    // Only changes that need a fresh login/game load belong here. Secrets stay in memory and are never printed.
    std::string identity;
    identity.reserve(config_.username.size() + config_.password.size() + config_.token.size() + config_.hash.size() +
                     disc_path_.size() + program_path_.size() + 8);
    identity += config_.username;
    identity += '\x1f';
    identity += config_.password;
    identity += '\x1f';
    identity += config_.token;
    identity += '\x1f';
    identity += config_.hash;
    identity += '\x1f';
    identity += disc_path_;
    identity += '\x1f';
    identity += program_path_;
    return identity;
}

void Client::configure(const Config &config, const std::string &disc_path, const std::string &program_path) {
    const bool wanted = config.enabled && !config.username.empty() &&
                        (!config.password.empty() || !config.token.empty());
    config_ = config;
    disc_path_ = disc_path;
    program_path_ = program_path;
    wanted_active_ = wanted;

    const std::string identity = wanted ? build_identity() : std::string();
    if (identity != active_identity_) {
        stop_session(true);
        active_identity_ = identity;
        if (wanted) {
            start_session();
        } else {
            state_ = config_.enabled ? "Account not set in keys.ini" : "Off";
            last_error_.clear();
            hash_.clear();
            hash_error_.clear();
            hash_ready_ = false;
        }
        update_status();
        return;
    }

    if (!wanted) {
        state_ = config_.enabled ? "Account not set in keys.ini" : "Off";
        last_error_.clear();
        hash_.clear();
        hash_error_.clear();
        hash_ready_ = false;
        update_status();
        return;
    }
    if (!config_.notifications) {
        std::lock_guard<std::mutex> lock(ui_mutex_);
        notifications_.clear();
    }
    apply_hardcore_from_config();
    update_status();
}

void Client::shutdown() {
    stop_session(true);
    active_identity_.clear();
    wanted_active_ = false;
    last_error_.clear();
    hash_.clear();
    hash_error_.clear();
    hash_ready_ = false;
    state_ = "Stopped";
    dirty_ = true;
    update_status();
}

void Client::retry() {
    if (!wanted_active_) {
        update_status();
        return;
    }
    stop_session(true);
    start_session();
    update_status();
}

void Client::stop_session(bool clear_notifications) {
    ++generation_;
    if (inbox_) {
        std::lock_guard<std::mutex> lock(inbox_->mutex);
        inbox_->entries.clear();
    }
    if (rc_client_) {
        rc_client_destroy(rc_client_);
        rc_client_ = nullptr;
    }
    logged_in_ = false;
    login_in_progress_ = false;
    load_requested_ = false;
    challenge_lines_.clear();
    progress_lines_.clear();
    leaderboard_lines_.clear();
    achievement_cache_.clear();
    achievements_dirty_ = true;
    if (clear_notifications) {
        std::lock_guard<std::mutex> lock(ui_mutex_);
        notifications_.clear();
    }
    dirty_ = true;
}

void Client::refresh_hash() {
    hash_.clear();
    hash_error_.clear();
    hash_ready_ = false;
    if (!config_.hash.empty()) {
        std::string normalized;
        if (rahash::normalize(config_.hash, normalized)) {
            hash_ = normalized;
            hash_ready_ = true;
            return;
        }
        hash_error_ = "ra_hash must be 32 hexadecimal characters";
        return;
    }
    std::string disc_error;
    if (!disc_path_.empty() && rahash::from_file(disc_path_, hash_, disc_error)) {
        hash_ready_ = true;
        return;
    }
    std::string program_error;
    if (!program_path_.empty() && program_path_ != disc_path_ &&
        rahash::from_file(program_path_, hash_, program_error)) {
        hash_ready_ = true;
        return;
    }
    hash_.clear();
    std::string detail = !disc_error.empty() ? disc_error : program_error;
    if (detail.empty()) detail = "no disc image or program file given";
    hash_error_ = "Cannot identify game: " + detail;
}

void Client::start_session() {
    logged_in_ = false;
    login_in_progress_ = false;
    load_requested_ = false;
    last_error_.clear();
    challenge_lines_.clear();
    progress_lines_.clear();
    leaderboard_lines_.clear();
    achievement_cache_.clear();
    achievements_dirty_ = true;
    refresh_hash();

    rc_client_ = rc_client_create(&Client::read_memory_cb, &Client::server_call_cb);
    if (!rc_client_) {
        state_ = "Cannot start RetroAchievements";
        push_notification("RETROACHIEVEMENTS", "Cannot start", "The RetroAchievements client could not be created.", "");
        dirty_ = true;
        return;
    }
    rc_client_set_userdata(rc_client_, this);
    rc_client_set_event_handler(rc_client_, &Client::event_handler_cb);
    rc_client_set_get_time_millisecs_function(rc_client_, &Client::time_cb);
    rc_client_set_allow_background_memory_reads(rc_client_, 1);
    rc_client_set_encore_mode_enabled(rc_client_, 0);
    rc_client_set_unpromoted_enabled(rc_client_, 0);

    int log_level = RC_CLIENT_LOG_LEVEL_ERROR;
    if (const char *env = std::getenv("PS2_RA_LOG")) {
        if (*env) {
            if (std::strcmp(env, "verbose") == 0 || std::strcmp(env, "2") == 0)
                log_level = RC_CLIENT_LOG_LEVEL_VERBOSE;
            else if (std::strcmp(env, "0") == 0)
                log_level = RC_CLIENT_LOG_LEVEL_NONE;
            else
                log_level = RC_CLIENT_LOG_LEVEL_INFO;
        }
    }
    rc_client_enable_logging(rc_client_, log_level, &Client::log_callback_cb);

    // rc_client defaults to hardcore; always set the mode from keys.ini before login/load.
    rc_client_set_hardcore_enabled(rc_client_, config_.hardcore ? 1 : 0);

    state_ = "Signing in...";
    login_in_progress_ = true;
    dirty_ = true;
    if (!config_.token.empty()) {
        rc_client_begin_login_with_token(rc_client_, config_.username.c_str(), config_.token.c_str(),
                                         &Client::login_callback_cb, this);
    } else {
        rc_client_begin_login_with_password(rc_client_, config_.username.c_str(), config_.password.c_str(),
                                            &Client::login_callback_cb, this);
    }
}

void Client::apply_hardcore_from_config() {
    if (!rc_client_) return;
    const bool current = rc_client_get_hardcore_enabled(rc_client_) != 0;
    if (current == config_.hardcore) return;
    if (!config_.hardcore) {
        // Turning hardcore off is safe while a game runs: leaderboards just stop.
        rc_client_set_hardcore_enabled(rc_client_, 0);
        dirty_ = true;
        return;
    }
    // Turning hardcore on during a session needs a console reset in real emulators. This runner has no reset path, so
    // keep the current run softcore and use hardcore when the game starts again.
    const bool game_in_use = load_requested_ || login_in_progress_ || rc_client_get_game_info(rc_client_) != nullptr;
    if (game_in_use) return;
    rc_client_set_hardcore_enabled(rc_client_, 1);
    dirty_ = true;
}

void Client::frame() {
    drain_inbox();  // also drops late replies when no session is running
    if (rc_client_) rc_client_do_frame(rc_client_);
    const bool periodic = ++refresh_ticks_ >= 30;
    if (periodic) {
        refresh_ticks_ = 0;
        achievements_dirty_ = true;  // measured progress can change without an unlock event
    }
    if (dirty_ || periodic) update_status();
}

void Client::idle() {
    drain_inbox();
    if (rc_client_) rc_client_idle(rc_client_);
    const bool periodic = ++refresh_ticks_ >= 30;
    if (periodic) {
        refresh_ticks_ = 0;
        achievements_dirty_ = true;
    }
    if (dirty_ || periodic) update_status();
}

void Client::drain_inbox() {
    for (;;) {
        Inbox::Entry entry;
        {
            std::lock_guard<std::mutex> lock(inbox_->mutex);
            if (inbox_->entries.empty()) break;
            entry = std::move(inbox_->entries.front());
            inbox_->entries.pop_front();
        }
        if (entry.generation != generation_ || !rc_client_) continue;
        rc_api_server_response_t response{};
        response.body = entry.response.body.c_str();
        response.body_length = entry.response.body.size();
        response.http_status_code = entry.response.status;
        if (entry.callback) entry.callback(&response, entry.callback_data);
        if (!rc_client_) break;
    }
}

Status Client::snapshot() const {
    std::lock_guard<std::mutex> lock(ui_mutex_);
    return status_;
}

bool Client::take_notification(Notification &out) {
    std::lock_guard<std::mutex> lock(ui_mutex_);
    if (notifications_.empty()) return false;
    out = std::move(notifications_.front());
    notifications_.pop_front();
    return true;
}

void Client::push_notification(const std::string &header, const std::string &title, const std::string &detail,
                               const std::string &footer) {
    if (!config_.notifications) return;
    std::lock_guard<std::mutex> lock(ui_mutex_);
    if (notifications_.size() >= 32) notifications_.pop_front();
    notifications_.push_back(Notification{header, title, detail, footer});
}

void Client::update_status() {
    Status s;
    s.enabled = config_.enabled;
    s.notifications = config_.notifications;
    s.hardcore = config_.hardcore;
    s.active = rc_client_ != nullptr;
    s.logged_in = logged_in_;
    s.state = state_;
    s.last_error = last_error_;
    s.game_hash = hash_;
    s.account = "Not signed in";

    if (rc_client_) {
        s.hardcore = rc_client_get_hardcore_enabled(rc_client_) != 0;
        s.hardcore_pending = (s.hardcore != config_.hardcore);
        if (const rc_client_user_t *user = rc_client_get_user_info(rc_client_)) {
            s.logged_in = true;
            std::string name = event_text(user->display_name, "");
            if (name.empty()) name = event_text(user->username, config_.username.c_str());
            s.account = name + " - " + std::to_string(user->score) + " hardcore points, " +
                        std::to_string(user->score_casual) + " softcore points";
        }
        if (rc_client_is_game_loaded(rc_client_)) {
            const rc_client_game_t *game = rc_client_get_game_info(rc_client_);
            if (game) {
                s.game_loaded = true;
                s.game_title = event_text(game->title, "");
                if (game->hash && *game->hash) s.game_hash = game->hash;
            }
            rc_client_user_game_summary_t summary{};
            rc_client_get_user_game_summary(rc_client_, &summary);
            s.unlocked_count = summary.num_unlocked_achievements;
            s.total_count = summary.num_promoted_achievements;
            s.points_unlocked = summary.points_unlocked;
            s.points_available = summary.points_available;

            if (achievements_dirty_) {
                achievement_cache_.clear();
                if (rc_client_has_achievements(rc_client_)) {
                    rc_client_achievement_list_t *list = rc_client_create_achievement_list(
                        rc_client_, RC_CLIENT_ACHIEVEMENT_CATEGORY_PROMOTED, RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
                    if (list) {
                        for (uint32_t b = 0; b < list->num_buckets; ++b) {
                            const rc_client_achievement_bucket_t &bucket = list->buckets[b];
                            for (uint32_t i = 0; i < bucket.num_achievements; ++i) {
                                const rc_client_achievement_t *a = bucket.achievements[i];
                                if (!a) continue;
                                AchievementRow row;
                                row.title = event_text(a->title, "Achievement");
                                row.description = event_text(a->description, "");
                                row.progress = a->measured_progress;
                                row.points = a->points;
                                row.unlocked = a->unlocked != 0 || a->state == RC_CLIENT_ACHIEVEMENT_STATE_UNLOCKED;
                                achievement_cache_.push_back(std::move(row));
                            }
                        }
                        rc_client_destroy_achievement_list(list);
                    }
                }
                achievements_dirty_ = false;
            }
            s.achievements = achievement_cache_;
            if (rc_client_has_rich_presence(rc_client_)) {
                char buffer[256] = {};
                const size_t len = rc_client_get_rich_presence_message(rc_client_, buffer, sizeof(buffer));
                if (len > 0) {
                    std::string text(buffer, std::min(len, sizeof(buffer) - 1));
                    for (char &c : text) {
                        if (c == '\r' || c == '\n' || c == '\t') c = ' ';
                    }
                    s.rich_presence = trimmed(text);
                }
            }
        }
    }

    for (const auto &entry : challenge_lines_) s.hud_lines.push_back(entry.second);
    for (const auto &entry : progress_lines_) s.hud_lines.push_back(entry.second);
    for (const auto &entry : leaderboard_lines_) s.hud_lines.push_back("Leaderboard: " + entry.second);

    {
        std::lock_guard<std::mutex> lock(ui_mutex_);
        status_ = std::move(s);
    }
    dirty_ = false;
}

void Client::handle_event(const rc_client_event_t *event) {
    if (!event) return;
    switch (event->type) {
        case RC_CLIENT_EVENT_ACHIEVEMENT_TRIGGERED: {
            const rc_client_achievement_t *a = event->achievement;
            if (!a) break;
            const std::string title = event_text(a->title, "Achievement");
            const std::string detail = event_text(a->description, "");
            std::string footer;
            if (a->points > 0) footer = std::to_string(a->points) + (a->points == 1 ? " point" : " points");
            const bool hardcore = rc_client_get_hardcore_enabled(rc_client_) != 0;
            if (hardcore) footer += footer.empty() ? "Hardcore" : " - Hardcore";
            push_notification(hardcore ? "ACHIEVEMENT UNLOCKED (HARDCORE)" : "ACHIEVEMENT UNLOCKED", title, detail,
                              footer);
            challenge_lines_.erase(a->id);
            progress_lines_.erase(a->id);
            achievements_dirty_ = true;
            break;
        }
        case RC_CLIENT_EVENT_GAME_COMPLETED: {
            const rc_client_game_t *game = rc_client_get_game_info(rc_client_);
            const std::string title = event_text(game ? game->title : nullptr, "Game");
            rc_client_user_game_summary_t summary{};
            rc_client_get_user_game_summary(rc_client_, &summary);
            const std::string footer =
                summary.points_unlocked > 0 ? std::to_string(summary.points_unlocked) + " points" : "";
            push_notification("GAME COMPLETED", title, "All achievements unlocked", footer);
            break;
        }
        case RC_CLIENT_EVENT_SUBSET_COMPLETED: {
            const rc_client_game_t *game = rc_client_get_game_info(rc_client_);
            const std::string fallback = event_text(game ? game->title : nullptr, "Game");
            const std::string title =
                event->subset ? event_text(event->subset->title, fallback.c_str()) : fallback;
            push_notification("SUBSET COMPLETED", title, "All achievements unlocked", "");
            break;
        }
        case RC_CLIENT_EVENT_ACHIEVEMENT_CHALLENGE_INDICATOR_SHOW:
        case RC_CLIENT_EVENT_ACHIEVEMENT_CHALLENGE_INDICATOR_HIDE: {
            const rc_client_achievement_t *a = event->achievement;
            if (!a) break;
            if (event->type == RC_CLIENT_EVENT_ACHIEVEMENT_CHALLENGE_INDICATOR_HIDE)
                challenge_lines_.erase(a->id);
            else
                challenge_lines_[a->id] = "Challenge: " + event_text(a->title, "Achievement");
            break;
        }
        case RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_SHOW:
        case RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_UPDATE:
        case RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_HIDE: {
            const rc_client_achievement_t *a = event->achievement;
            if (!a) break;
            if (event->type == RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_HIDE) {
                progress_lines_.erase(a->id);
            } else {
                std::string line = event_text(a->title, "Achievement");
                if (a->measured_progress[0]) line += std::string(": ") + a->measured_progress;
                progress_lines_[a->id] = line;
            }
            break;
        }
        case RC_CLIENT_EVENT_LEADERBOARD_TRACKER_SHOW:
        case RC_CLIENT_EVENT_LEADERBOARD_TRACKER_UPDATE:
        case RC_CLIENT_EVENT_LEADERBOARD_TRACKER_HIDE: {
            const rc_client_leaderboard_tracker_t *t = event->leaderboard_tracker;
            if (!t) break;
            if (event->type == RC_CLIENT_EVENT_LEADERBOARD_TRACKER_HIDE)
                leaderboard_lines_.erase(t->id);
            else
                leaderboard_lines_[t->id] = t->display;
            break;
        }
        case RC_CLIENT_EVENT_LEADERBOARD_SCOREBOARD: {
            const rc_client_leaderboard_scoreboard_t *sb = event->leaderboard_scoreboard;
            if (!sb) break;
            const rc_client_leaderboard_t *lb = rc_client_get_leaderboard_info(rc_client_, sb->leaderboard_id);
            const std::string title = event_text(lb ? lb->title : nullptr, "Leaderboard");
            const std::string submitted = event_text(sb->submitted_score, "");
            const std::string best = event_text(sb->best_score, "");
            std::string detail;
            if (!submitted.empty()) detail = "Score " + submitted;
            if (!best.empty() && best != submitted)
                detail += (detail.empty() ? "" : " - ") + std::string("Best ") + best;
            std::string footer;
            if (sb->new_rank > 0) {
                footer = "Rank " + std::to_string(sb->new_rank);
                if (sb->num_entries > 0) footer += " of " + std::to_string(sb->num_entries);
            }
            push_notification("LEADERBOARD", title, detail, footer);
            break;
        }
        case RC_CLIENT_EVENT_RESET: {
            // rcheevos asks for a console reset when hardcore is enabled with a game loaded. This runner enables
            // hardcore only at the next game start, so this event should not occur. Do not call rc_client_reset here:
            // without a real console reset that would count progress reached in softcore as hardcore.
            challenge_lines_.clear();
            progress_lines_.clear();
            leaderboard_lines_.clear();
            break;
        }
        case RC_CLIENT_EVENT_SERVER_ERROR: {
            const rc_client_server_error_t *error = event->server_error;
            const std::string message = event_text(error ? error->error_message : nullptr, "Server error");
            last_error_ = message;
            push_notification("RETROACHIEVEMENTS", "Server error", message, "");
            break;
        }
        case RC_CLIENT_EVENT_DISCONNECTED:
            push_notification("RETROACHIEVEMENTS", "Connection problem",
                              "Pending unlocks will be sent when the connection returns.", "");
            break;
        case RC_CLIENT_EVENT_RECONNECTED:
            push_notification("RETROACHIEVEMENTS", "Connected again", "All pending unlocks are sent.", "");
            break;
        default:
            break;
    }
    dirty_ = true;
}

uint32_t RC_CCONV Client::read_memory_cb(uint32_t address, uint8_t *buffer, uint32_t num_bytes, rc_client_t *) {
    if (!buffer || num_bytes == 0) return 0;
    // PlayStation 2 scratchpad: rcheevos addresses it at 0x02000000..0x02003FFF; accept the real 0x70000000 mirror too.
    if ((address >> 14) == (ps2::kScratchpadBase >> 14)) {
        const uint32_t offset = address & (ps2::kScratchpadSize - 1);
        if (num_bytes > ps2::kScratchpadSize - offset) return 0;
        std::memcpy(buffer, ps2::g_spr + offset, num_bytes);
        return num_bytes;
    }
    if (address >= kScratchpadAliasBase && address < kScratchpadAliasBase + ps2::kScratchpadSize) {
        const uint32_t offset = address - kScratchpadAliasBase;
        if (num_bytes > ps2::kScratchpadSize - offset) return 0;
        std::memcpy(buffer, ps2::g_spr + offset, num_bytes);
        return num_bytes;
    }
    if (address < ps2::kRamSize) {
        if (num_bytes > ps2::kRamSize - address) return 0;
        std::memcpy(buffer, ps2::g_ram + address, num_bytes);
        return num_bytes;
    }
    return 0;
}

void RC_CCONV Client::server_call_cb(const rc_api_request_t *request, rc_client_server_callback_t callback,
                                     void *callback_data, rc_client_t *client) {
    Client *self = static_cast<Client *>(rc_client_get_userdata(client));
    if (!self || !request || !callback) return;
    rahttp::Request outgoing;
    if (request->url) outgoing.url = request->url;
    if (request->post_data) outgoing.post_data = request->post_data;
    if (request->content_type) outgoing.content_type = request->content_type;
    char clause[96] = {};
    const size_t clause_len = rc_client_get_user_agent_clause(client, clause, sizeof(clause));
    outgoing.user_agent = "ps2-native-recomp/1.0";
    if (clause_len > 0) {
        outgoing.user_agent += ' ';
        outgoing.user_agent += clause;
    }

    const uint64_t generation = self->generation_;
    std::shared_ptr<Inbox> inbox = self->inbox_;
    if (outgoing.url.empty()) {
        std::lock_guard<std::mutex> lock(inbox->mutex);
        inbox->entries.push_back(Inbox::Entry{generation, rahttp::Response{-1, "No request URL"}, callback, callback_data});
        return;
    }
    self->transport_->send(outgoing,
                           [inbox, generation, callback, callback_data](rahttp::Response response) {
                               std::lock_guard<std::mutex> lock(inbox->mutex);
                               inbox->entries.push_back(
                                   Inbox::Entry{generation, std::move(response), callback, callback_data});
                           });
}

void RC_CCONV Client::event_handler_cb(const rc_client_event_t *event, rc_client_t *client) {
    Client *self = static_cast<Client *>(rc_client_get_userdata(client));
    if (self) self->handle_event(event);
}

void RC_CCONV Client::login_callback_cb(int result, const char *error_message, rc_client_t *client, void *userdata) {
    Client *self = static_cast<Client *>(userdata);
    if (!self || self->rc_client_ != client) return;
    self->login_in_progress_ = false;
    self->dirty_ = true;
    if (result != RC_OK) {
        self->logged_in_ = false;
        const std::string message = event_text(error_message, "Unknown error");
        self->state_ = "Sign in failed: " + message;
        self->last_error_ = message;
        self->push_notification("RETROACHIEVEMENTS", "Sign in failed", message, "");
        return;
    }
    self->logged_in_ = true;
    const rc_client_user_t *user = rc_client_get_user_info(client);
    const std::string name = event_text(user ? user->display_name : nullptr,
                                        event_text(user ? user->username : nullptr,
                                                   self->config_.username.c_str())
                                            .c_str());
    if (!self->hash_ready_) {
        self->state_ = self->hash_error_.empty() ? "Cannot identify game" : self->hash_error_;
        self->last_error_ = self->state_;
        self->push_notification("RETROACHIEVEMENTS", "Game not identified", self->state_, "");
        return;
    }
    self->state_ = "Loading game...";
    self->load_requested_ = true;
    self->push_notification("RETROACHIEVEMENTS", "Signed in", name, "");
    rc_client_begin_load_game(client, self->hash_.c_str(), &Client::load_callback_cb, self);
}

void RC_CCONV Client::load_callback_cb(int result, const char *error_message, rc_client_t *client, void *userdata) {
    Client *self = static_cast<Client *>(userdata);
    if (!self || self->rc_client_ != client) return;
    self->load_requested_ = false;
    self->dirty_ = true;
    if (result != RC_OK) {
        const std::string message = event_text(error_message, "Unknown error");
        if (result == RC_NO_GAME_LOADED) {
            self->state_ = "No achievements for this game";
            self->last_error_.clear();
            self->push_notification("RETROACHIEVEMENTS", "No achievements for this game",
                                    self->hash_.empty() ? "Unknown game" : ("Hash " + self->hash_), "");
        } else {
            self->state_ = "Game load failed: " + message;
            self->last_error_ = message;
            self->push_notification("RETROACHIEVEMENTS", "Game load failed", message, "");
        }
        return;
    }
    const rc_client_game_t *game = rc_client_get_game_info(client);
    if (!game || !rc_client_is_game_loaded(client)) {
        self->state_ = "No achievements for this game";
        self->last_error_.clear();
        return;
    }
    self->logged_in_ = rc_client_get_user_info(client) != nullptr;
    self->achievements_dirty_ = true;
    self->state_ = "Playing";
    rc_client_user_game_summary_t summary{};
    rc_client_get_user_game_summary(client, &summary);
    const std::string title = event_text(game->title, "Game");
    std::string detail = "Achievements: " + std::to_string(summary.num_unlocked_achievements) + " of " +
                         std::to_string(summary.num_promoted_achievements);
    if (summary.points_available > 0) {
        detail += " - " + std::to_string(summary.points_unlocked) + " of " +
                  std::to_string(summary.points_available) + " points";
    }
    const bool hardcore = rc_client_get_hardcore_enabled(client) != 0;
    self->push_notification("GAME STARTED", title, detail, hardcore ? "Hardcore mode" : "Softcore mode");
}

rc_clock_t RC_CCONV Client::time_cb(const rc_client_t *) {
    using namespace std::chrono;
    return static_cast<rc_clock_t>(
        duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
}

void RC_CCONV Client::log_callback_cb(const char *message, const rc_client_t *) {
    if (!message || !*message) return;
    std::fprintf(stderr, "[ra] %s\n", message);
}

}  // namespace retroachievements
