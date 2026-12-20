// RetroAchievements (host/retroachievements.cpp, ra_hash.cpp, ra_http.hpp): the client with a fake server, no network and no
// window needed. Checks the game hash (ELF and, when a disc image is given on the command line, the real ISO), login with a
// password and with a token, loading a game, unlock notifications, progress and challenge trackers, leaderboard tracker and
// scoreboard toast, rich presence, achievement list data, hardcore deferral and retry, notification off, and login/unknown game
// errors. The fake transport records every rcheevos request and answers synchronously into the client's inbox.
#include "ps2/memory.hpp"
#include "ra_hash.hpp"
#include "ra_http.hpp"
#include "retroachievements.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace {

int failed = 0;
int checks = 0;

void check(bool ok, const char *what) {
    ++checks;
    if (!ok) {
        ++failed;
        std::printf("FAIL: %s\n", what);
    }
}

std::string form_value(const std::string &body, const std::string &key) {
    const std::string prefix = key + "=";
    std::size_t pos = 0;
    while (pos <= body.size()) {
        std::size_t end = body.find('&', pos);
        if (end == std::string::npos) end = body.size();
        const std::string part = body.substr(pos, end - pos);
        if (part.compare(0, prefix.size(), prefix) == 0) return part.substr(prefix.size());
        if (end == body.size()) break;
        pos = end + 1;
    }
    return "";
}

std::string request_action(const rahttp::Request &request) {
    std::string action = form_value(request.post_data, "r");
    if (action.empty()) {
        const std::size_t query = request.url.find('?');
        if (query != std::string::npos) action = form_value(request.url.substr(query + 1), "r");
    }
    return action;
}

class FakeTransport final : public rahttp::Transport {
public:
    struct Call {
        std::string action;
        std::string post_data;
        std::string url;
        std::string user_agent;
    };

    std::vector<Call> calls;
    std::function<rahttp::Response(const std::string &action, const rahttp::Request &request)> handler;

    void send(const rahttp::Request &request, Done done) override {
        const std::string action = request_action(request);
        calls.push_back(Call{action, request.post_data, request.url, request.user_agent});
        rahttp::Response response;
        if (handler) response = handler(action, request);
        else response = {200, "{\"Success\":true}"};
        if (done) done(std::move(response));
    }

    int count(const std::string &action) const {
        int n = 0;
        for (const Call &call : calls)
            if (call.action == action) ++n;
        return n;
    }
};

const char *kLoginOk =
    "{\"Success\":true,\"User\":\"Player\",\"Token\":\"authtoken\",\"Score\":120,\"SoftcoreScore\":80,\"Messages\":0}";

const char *kLoginBad =
    "{\"Success\":false,\"Error\":\"Invalid User/Password combination. Please try again.\",\"Status\":401,"
    "\"Code\":\"invalid_credentials\"}";

const char *kPatchData =
    "{\"Success\":true,\"GameId\":1234,\"Title\":\"Sample PS2 Game\",\"ConsoleId\":21,"
    "\"ImageIconUrl\":\"http://server/Images/112233.png\","
    "\"RichPresencePatch\":\"Display:\\r\\nPoints:@Number(0xH0003)\\r\\n\","
    "\"Sets\":[{\"AchievementSetId\":1111,\"GameId\":1234,\"Title\":null,\"Type\":\"core\","
    "\"ImageIconUrl\":\"http://server/Images/112233.png\",\"Achievements\":["
    "{\"ID\":5501,\"Title\":\"First Win\",\"Description\":\"Win the race\",\"Flags\":3,\"Points\":10,"
    "\"MemAddr\":\"0xH0001=3_0xH0002=7\",\"Author\":\"User1\",\"BadgeName\":\"00234\","
    "\"Created\":1367266583,\"Modified\":1376929305},"
    "{\"ID\":70,\"Title\":\"Collector\",\"Description\":\"Collect 100000 points\",\"Flags\":3,\"Points\":25,"
    "\"MemAddr\":\"M:0xX0010=100000\",\"Author\":\"User1\",\"BadgeName\":\"00070\","
    "\"Created\":1367266583,\"Modified\":1376929305},"
    "{\"ID\":7,\"Title\":\"No Damage\",\"Description\":\"Finish without damage\",\"Flags\":3,\"Points\":5,"
    "\"MemAddr\":\"T:0xH0007=7_0xH0001=1\",\"Author\":\"User1\",\"BadgeName\":\"00007\","
    "\"Created\":1367266583,\"Modified\":1376929305}"
    "],\"Leaderboards\":["
    "{\"ID\":44,\"Title\":\"Fast Lap\",\"Description\":\"Best lap time\","
    "\"Mem\":\"STA:0xH000B=1::CAN:0xH000C=1::SUB:0xH000D=1::VAL:0x 000E\",\"Format\":\"SCORE\"}"
    "]}]}";

const char *kPatchDataNotFound =
    "{\"Success\":false,\"Error\":\"Unknown game\",\"Code\":\"not_found\",\"Status\":404}";

const char *kScoreboard =
    "{\"Success\":true,\"Response\":{\"Score\":17,\"BestScore\":23,"
    "\"TopEntries\":[{\"User\":\"Player1\",\"Score\":44,\"Rank\":1},{\"User\":\"Player\",\"Score\":23,\"Rank\":2}],"
    "\"RankInfo\":{\"Rank\":2,\"NumEntries\":\"2\"}}}";

rahttp::Response default_response(const std::string &action) {
    if (action == "login2") return {200, kLoginOk};
    if (action == "achievementsets") return {200, kPatchData};
    if (action == "startsession") return {200, "{\"Success\":true,\"Unlocks\":[],\"HardcoreUnlocks\":[]}"};
    if (action == "awardachievement") {
        return {200, "{\"Success\":true,\"Score\":130,\"SoftcoreScore\":80,\"AchievementID\":5501,\"AchievementsRemaining\":2}"};
    }
    if (action == "submitlbentry") return {200, kScoreboard};
    if (action == "ping") return {200, "{\"Success\":true}"};
    return {200, "{\"Success\":true}"};
}

// A transport that holds every request until the test delivers the replies, to test stale in-flight responses.
class DeferredTransport final : public rahttp::Transport {
public:
    struct Pending {
        std::string action;
        Done done;
    };

    std::vector<Pending> pending;

    void send(const rahttp::Request &request, Done done) override {
        pending.push_back(Pending{request_action(request), std::move(done)});
    }

    void deliver_all() {
        std::vector<Pending> batch;
        batch.swap(pending);
        for (Pending &item : batch)
            if (item.done) item.done(default_response(item.action));
    }
};

void settle(retroachievements::Client &client, int rounds = 6) {
    for (int i = 0; i < rounds; ++i) {
        client.idle();
        client.frame();
    }
    client.idle();
}

std::vector<retroachievements::Notification> drain_notifications(retroachievements::Client &client) {
    std::vector<retroachievements::Notification> out;
    retroachievements::Notification notice;
    while (client.take_notification(notice)) out.push_back(std::move(notice));
    return out;
}

const retroachievements::Notification *find_notification(const std::vector<retroachievements::Notification> &list,
                                                         const std::string &header) {
    for (const auto &notice : list)
        if (notice.header == header) return &notice;
    return nullptr;
}

bool has_line(const std::vector<std::string> &lines, const std::string &needle) {
    for (const std::string &line : lines)
        if (line.find(needle) != std::string::npos) return true;
    return false;
}

const retroachievements::AchievementRow *find_achievement(const retroachievements::Status &status, const std::string &title) {
    for (const auto &row : status.achievements)
        if (row.title == title) return &row;
    return nullptr;
}

void test_hash(const char *disc_path) {
    std::string hash;
    check(rahash::normalize("0123456789ABCDEF0123456789abcdef", hash) && hash == "0123456789abcdef0123456789abcdef",
          "normalize lowers 32 hex digits");
    check(!rahash::normalize("0123456789abcdef", hash), "normalize rejects a short hash");
    check(!rahash::normalize("0123456789abcdef0123456789abcdeg", hash), "normalize rejects non-hex digits");

    std::error_code ec;
    const std::filesystem::path temp = std::filesystem::temp_directory_path(ec) / "ps2ra_test_boot.elf";
    std::filesystem::remove(temp, ec);
    {
        std::ofstream out(temp, std::ios::binary);
        const char bytes[] = "\x7f" "ELFhello";
        out.write(bytes, sizeof(bytes) - 1);
    }
    std::string error;
    const bool ok = rahash::from_file(temp.string(), hash, error);
    check(ok, "an ELF program file hashes by its name and bytes");
    if (ok) check(hash == "3cc9b6bf32fd1d1a8854e224e7894586", "ELF hash equals MD5(boot name + ELF bytes)");
    std::filesystem::remove(temp, ec);
    check(!rahash::from_file((temp.string() + ".missing"), hash, error) && !error.empty(), "a missing file reports an error");

    if (disc_path && *disc_path) {
        std::string disc_hash;
        std::string disc_error;
        const bool disc_ok = rahash::from_file(disc_path, disc_hash, disc_error);
        std::printf("disc hash: %s%s\n", disc_ok ? disc_hash.c_str() : "FAILED ", disc_ok ? "" : disc_error.c_str());
        check(disc_ok && disc_hash.size() == 32, "the real disc image hashes through rcheevos");
        check(!disc_ok || disc_hash == "c1e53c4cbf9f3970b121d5cc180709b3",
              "ATV Offroad Fury (USA) disc hash is c1e53c4cbf9f3970b121d5cc180709b3");
    }
}

void test_full_flow() {
    std::memset(ps2::g_ram, 0, 256);
    std::memset(ps2::g_spr, 0, 64);

    auto fake = std::make_unique<FakeTransport>();
    FakeTransport *transport = fake.get();
    transport->handler = [](const std::string &action, const rahttp::Request &request) -> rahttp::Response {
        if (action == "awardachievement") {
            const std::string id = form_value(request.post_data, "a");
            return {200, "{\"Success\":true,\"Score\":130,\"SoftcoreScore\":80,\"AchievementID\":" +
                             (id.empty() ? std::string("0") : id) + ",\"AchievementsRemaining\":2}"};
        }
        return default_response(action);
    };
    retroachievements::Client client(std::move(fake));

    retroachievements::Config config;
    config.enabled = true;
    config.username = "Player";
    config.password = "secret";
    config.hash = "0123456789ABCDEF0123456789ABCDEF";
    config.hardcore = true;
    config.notifications = true;
    client.configure(config, "", "");
    check(transport->count("login2") == 1, "configure starts the login");
    settle(client);

    check(transport->count("achievementsets") == 1, "login loads the game by hash");
    check(transport->count("startsession") == 1, "game load starts a session");
    check(!transport->calls.empty() && transport->calls[0].post_data.find("r=login2") != std::string::npos &&
              transport->calls[0].post_data.find("u=Player") != std::string::npos,
          "login sends the user name");
    check(transport->count("login2") == 1 && !transport->calls.empty() &&
              transport->calls[0].post_data.find("p=secret") != std::string::npos,
          "password login sends the password field");
    check(!transport->calls.empty() && transport->calls[0].user_agent.find("ps2-native-recomp") != std::string::npos,
          "requests carry the runner and rcheevos user agent");

    retroachievements::Status status = client.snapshot();
    check(status.enabled && status.active, "client is active");
    check(status.notifications, "notifications snapshot is on");
    check(status.logged_in, "logged in with the fake server");
    check(status.game_loaded, "game is loaded");
    check(status.state == "Playing", "state says Playing");
    check(status.account.find("Player") != std::string::npos && status.account.find("120") != std::string::npos,
          "account shows the display name and hardcore points");
    check(status.game_title == "Sample PS2 Game", "game title from the server");
    check(status.game_hash == "0123456789abcdef0123456789abcdef", "game hash is the override in lower case");
    check(status.total_count == 3 && status.unlocked_count == 0, "three achievements, none unlocked yet");
    check(status.points_available == 40, "40 points are available");
    check(status.hardcore && !status.hardcore_pending, "hardcore is in use");
    check(status.achievements.size() == 3, "achievement list has three rows");
    const auto *first_win = find_achievement(status, "First Win");
    check(first_win && first_win->description == "Win the race" && first_win->points == 10 && !first_win->unlocked,
          "achievement row has title, description, points and lock state");
    const auto *collector = find_achievement(status, "Collector");
    check(collector && collector->points == 25, "second achievement row");

    auto notes = drain_notifications(client);
    const auto *signed_in = find_notification(notes, "RETROACHIEVEMENTS");
    check(signed_in && signed_in->title == "Signed in" && signed_in->detail == "Player", "signed in notification");
    const auto *started = find_notification(notes, "GAME STARTED");
    check(started && started->title == "Sample PS2 Game" && started->footer == "Hardcore mode",
          "game started notification");
    check(started && started->detail.find("0 of 3") != std::string::npos, "game started shows the achievement count");

    // Rich presence reads the emulated memory (0xH0003 = 42) and shows the formatted text.
    ps2::g_ram[3] = 42;
    for (int i = 0; i < 32; ++i) client.frame();
    status = client.snapshot();
    check(status.rich_presence == "Points:42", "rich presence reads PS2 memory");

    // A measured achievement shows its progress in the HUD (0xX0010 = 12345, little endian).
    ps2::g_ram[0x10] = 0x39;
    ps2::g_ram[0x11] = 0x30;
    client.frame();
    status = client.snapshot();
    check(has_line(status.hud_lines, "Collector: 12,345/100,000"), "progress indicator shows in the HUD");
    for (int i = 0; i < 30; ++i) client.frame();  // the achievement list refreshes twice a second
    status = client.snapshot();
    const auto *collector_now = find_achievement(status, "Collector");
    check(collector_now && collector_now->progress == "12,345/100,000", "achievement row has measured progress");

    // A timed challenge indicator shows while its window is open (0xH0001 = 1).
    ps2::g_ram[1] = 1;
    client.frame();
    status = client.snapshot();
    check(has_line(status.hud_lines, "Challenge: No Damage"), "challenge indicator shows in the HUD");

    // Trigger First Win (0xH0001 = 3, 0xH0002 = 7): unlock notification and award request.
    ps2::g_ram[1] = 3;
    ps2::g_ram[2] = 7;
    client.frame();
    settle(client, 3);
    check(transport->count("awardachievement") == 1, "unlock sends the award request");
    notes = drain_notifications(client);
    const auto *unlocked = find_notification(notes, "ACHIEVEMENT UNLOCKED (HARDCORE)");
    check(unlocked && unlocked->title == "First Win" && unlocked->detail == "Win the race" &&
              unlocked->footer == "10 points - Hardcore",
          "achievement unlock notification with points and hardcore");
    status = client.snapshot();
    check(status.unlocked_count == 1, "unlocked count is one");
    const auto *first_win_now = find_achievement(status, "First Win");
    check(first_win_now && first_win_now->unlocked, "unlocked achievement row is marked");

    // Leaderboard tracker (start at 0xH000B = 1, value 17 at 0xH000E) and scoreboard toast on submit (0xH000D = 1).
    ps2::g_ram[0x0B] = 1;
    ps2::g_ram[0x0E] = 17;
    client.frame();
    status = client.snapshot();
    check(has_line(status.hud_lines, "Leaderboard: 000017"), "leaderboard tracker shows in the HUD");
    ps2::g_ram[0x0D] = 1;
    for (int i = 0; i < 6; ++i) {
        client.frame();
        client.idle();
    }
    check(transport->count("submitlbentry") == 1, "leaderboard submit sends the request");
    notes = drain_notifications(client);
    const auto *scoreboard = find_notification(notes, "LEADERBOARD");
    check(scoreboard && scoreboard->title == "Fast Lap" && scoreboard->detail == "Score 000017 - Best 000023" &&
              scoreboard->footer == "Rank 2 of 2",
          "leaderboard scoreboard toast shows score, best and rank");
    status = client.snapshot();
    check(!has_line(status.hud_lines, "Leaderboard:"), "leaderboard tracker hides after submit");
    settle(client, 2);

    // Hardcore off is live; hardcore on while a game runs waits for the next start; retry starts again in hardcore.
    config.hardcore = false;
    client.configure(config, "", "");
    settle(client, 1);
    status = client.snapshot();
    check(!status.hardcore && !status.hardcore_pending, "hardcore off applies live");
    config.hardcore = true;
    client.configure(config, "", "");
    settle(client, 1);
    status = client.snapshot();
    check(!status.hardcore && status.hardcore_pending, "hardcore on during a game waits for the next start");
    const int logins_before = transport->count("login2");
    client.retry();
    settle(client);
    status = client.snapshot();
    check(transport->count("login2") == logins_before + 1, "retry logs in again");
    check(status.game_loaded && status.hardcore && !status.hardcore_pending, "retry uses hardcore and loads the game");
    drain_notifications(client);

    // With notifications off an unlock stays silent. 0xH0001 = 1 and 0xH0007 = 7 trigger "No Damage".
    config.notifications = false;
    client.configure(config, "", "");
    settle(client, 1);
    ps2::g_ram[1] = 1;
    ps2::g_ram[7] = 7;
    settle(client, 4);
    notes = drain_notifications(client);
    check(notes.empty(), "notifications off produces no unlock toast");
    status = client.snapshot();
    check(!status.notifications, "snapshot notifications is off");
    const auto *no_damage = find_achievement(status, "No Damage");
    check(no_damage && no_damage->unlocked, "the achievement still unlocks with notifications off");
    client.shutdown();
}

void test_token_login() {
    auto fake = std::make_unique<FakeTransport>();
    FakeTransport *transport = fake.get();
    transport->handler = [](const std::string &action, const rahttp::Request &) { return default_response(action); };
    retroachievements::Client client(std::move(fake));
    retroachievements::Config config;
    config.username = "Player";
    config.token = "ApiToken";
    config.hash = "0123456789abcdef0123456789abcdef";
    client.configure(config, "", "");
    settle(client);
    check(!transport->calls.empty() && transport->calls[0].post_data.find("t=ApiToken") != std::string::npos &&
              transport->calls[0].post_data.find("p=") == std::string::npos,
          "token login sends the token field, not a password");
    check(client.snapshot().logged_in && client.snapshot().game_loaded, "token login loads the game");
    client.shutdown();
}

void test_async_lifecycle() {
    auto fake = std::make_unique<DeferredTransport>();
    DeferredTransport *transport = fake.get();
    retroachievements::Client client(std::move(fake));
    retroachievements::Config config;
    config.username = "Player";
    config.token = "ApiToken";
    config.hash = "0123456789abcdef0123456789abcdef";
    client.configure(config, "", "");
    check(transport->pending.size() == 1 && transport->pending[0].action == "login2",
          "async: sign-in request waits for the server");
    auto status = client.snapshot();
    check(status.active && !status.logged_in && status.state == "Signing in...", "async: state while sign-in waits");

    transport->deliver_all();
    client.idle();
    check(transport->pending.size() == 1 && transport->pending[0].action == "achievementsets",
          "async: delayed sign-in starts the game load");
    transport->deliver_all();
    client.idle();
    check(transport->pending.size() == 1 && transport->pending[0].action == "startsession",
          "async: delayed game load starts the session");
    transport->deliver_all();
    client.idle();
    status = client.snapshot();
    check(status.logged_in && status.game_loaded && status.state == "Playing", "async: delayed replies load the game");

    client.retry();
    check(transport->pending.size() == 1 && transport->pending[0].action == "login2", "async: retry sends a new sign-in");
    client.retry();
    check(transport->pending.size() == 2, "async: a second retry leaves two replies in flight");
    transport->deliver_all();
    client.idle();
    check(transport->pending.size() == 1 && transport->pending[0].action == "achievementsets",
          "async: the old reply is dropped and the new sign-in loads the game");
    transport->deliver_all();
    client.idle();
    transport->deliver_all();
    client.idle();
    status = client.snapshot();
    check(status.game_loaded && status.state == "Playing", "async: the new session is loaded");

    // Turn RetroAchievements off while a sign-in is in flight: the late reply must not start anything.
    client.retry();
    check(transport->pending.size() == 1, "async: sign-in request is in flight before turn-off");
    config.enabled = false;
    client.configure(config, "", "");
    transport->deliver_all();
    client.idle();
    client.frame();
    status = client.snapshot();
    check(status.state == "Off" && !status.active && !status.logged_in && !status.game_loaded,
          "async: a late reply after turn-off is ignored");
    check(transport->pending.empty(), "async: an ignored reply starts no new request");
    check(drain_notifications(client).empty(), "async: an ignored reply shows no notification");
    client.shutdown();
}

void test_errors_and_off() {
    // No credentials: nothing starts, no network request.
    {
        auto fake = std::make_unique<FakeTransport>();
        FakeTransport *transport = fake.get();
        retroachievements::Client client(std::move(fake));
        retroachievements::Config config;
        config.enabled = true;
        client.configure(config, "", "");
        settle(client, 1);
        const auto status = client.snapshot();
        check(!status.active && !status.logged_in, "no active client without credentials");
        check(status.state.find("Account not set") != std::string::npos, "state tells where to set the account");
        check(transport->calls.empty(), "no request without credentials");
        config.enabled = false;
        client.configure(config, "", "");
        check(!client.snapshot().active && client.snapshot().state == "Off", "disabled client says Off");
    }

    // Wrong password: the fake server answers 401; the state and a toast say sign in failed.
    {
        auto fake = std::make_unique<FakeTransport>();
        FakeTransport *transport = fake.get();
        transport->handler = [](const std::string &action, const rahttp::Request &) -> rahttp::Response {
            if (action == "login2") return {401, kLoginBad};
            return default_response(action);
        };
        retroachievements::Client client(std::move(fake));
        retroachievements::Config config;
        config.username = "Player";
        config.password = "wrong";
        config.hash = "0123456789abcdef0123456789abcdef";
        client.configure(config, "", "");
        settle(client);
        retroachievements::Status status = client.snapshot();
        check(status.active && !status.logged_in, "bad login is not logged in");
        check(status.state.find("Sign in failed") != std::string::npos, "state says sign in failed");
        check(!status.last_error.empty(), "last error is kept");
        const auto notes = drain_notifications(client);
        bool found = false;
        for (const auto &note : notes)
            if (note.title == "Sign in failed" && !note.detail.empty()) found = true;
        check(found, "sign in failed toast");
        retroachievements::Config disabled = config;
        disabled.enabled = false;
        client.configure(disabled, "", "");
        settle(client, 1);
        status = client.snapshot();
        check(status.state == "Off" && !status.active && status.last_error.empty() && status.game_hash.empty(),
              "turning off clears the old sign-in error and game hash");
    }

    // Unknown game: login works, the game hash has no set; no game is loaded and the user sees why.
    {
        auto fake = std::make_unique<FakeTransport>();
        FakeTransport *transport = fake.get();
        transport->handler = [](const std::string &action, const rahttp::Request &) -> rahttp::Response {
            if (action == "achievementsets") return {200, kPatchDataNotFound};
            return default_response(action);
        };
        retroachievements::Client client(std::move(fake));
        retroachievements::Config config;
        config.username = "Player";
        config.password = "secret";
        config.hash = "0123456789abcdef0123456789abcdef";
        client.configure(config, "", "");
        settle(client);
        const auto status = client.snapshot();
        check(status.logged_in && !status.game_loaded, "unknown game leaves the client logged in without a game");
        check(status.state == "No achievements for this game", "state says no achievements for this game");
        const auto notes = drain_notifications(client);
        bool found = false;
        for (const auto &note : notes)
            if (note.title == "No achievements for this game") found = true;
        check(found, "unknown game notification");
    }
}

}  // namespace

int main(int argc, char **argv) {
    test_hash(argc > 1 ? argv[1] : nullptr);
    test_full_flow();
    test_token_login();
    test_async_lifecycle();
    test_errors_and_off();
    std::printf("retroachievements: %d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
