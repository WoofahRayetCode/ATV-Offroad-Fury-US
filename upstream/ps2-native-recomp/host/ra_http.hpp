#pragma once

// The HTTPS transport of the RetroAchievements client (host/retroachievements.cpp). rcheevos builds each request (URL, form
// body, content type) and expects a server callback; this layer only sends it and hands the response back. Windows uses
// WinHTTP (no extra library to ship); other systems get a transport that reports that RetroAchievements is unavailable.
// A test can give the RetroAchievements client another Transport, so the whole login/game/achievement path runs without a
// network.

#include <functional>
#include <memory>
#include <string>

namespace rahttp {

struct Request {
    std::string url;
    std::string post_data;
    std::string content_type;
    std::string user_agent;
};

struct Response {
    // HTTP status code, or RC_API_SERVER_RESPONSE_CLIENT_ERROR (-1) / RC_API_SERVER_RESPONSE_RETRYABLE_CLIENT_ERROR (-2)
    // for a request that got no HTTP response.
    int status = 0;
    std::string body;
};

class Transport {
public:
    // May call `done` at once or later, from any thread. The RetroAchievements client moves the callback to its own thread.
    using Done = std::function<void(Response)>;
    virtual void send(const Request &request, Done done) = 0;
    virtual ~Transport() = default;
};

// WinHTTP on Windows, with one worker thread so the emulation thread never waits for the network; a transport that answers
// "not available" on other systems.
std::unique_ptr<Transport> make_default_transport();

}  // namespace rahttp
