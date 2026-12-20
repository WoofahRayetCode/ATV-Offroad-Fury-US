#include "ra_http.hpp"

#include <algorithm>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <winhttp.h>
#endif

namespace rahttp {
namespace {

#ifdef _WIN32
constexpr int kRetryableClientError = -2;
constexpr size_t kMaxResponseBytes = 16u << 20;

std::wstring widen(const std::string &text) {
    if (text.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring out(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), size);
    return out;
}

Response http_post(const Request &req) {
    Response out;
    const std::wstring url = widen(req.url);
    if (url.empty()) {
        out.status = kRetryableClientError;
        out.body = "The request URL is not valid UTF-8";
        return out;
    }
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    wchar_t host[256] = {};
    wchar_t path[4096] = {};
    wchar_t extra[4096] = {};
    parts.lpszHostName = host;
    parts.dwHostNameLength = static_cast<DWORD>(std::size(host));
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = static_cast<DWORD>(std::size(path));
    parts.lpszExtraInfo = extra;
    parts.dwExtraInfoLength = static_cast<DWORD>(std::size(extra));
    if (!WinHttpCrackUrl(url.c_str(), static_cast<DWORD>(url.size()), 0, &parts)) {
        out.status = kRetryableClientError;
        out.body = "Cannot parse the request URL";
        return out;
    }
    std::wstring target(path, parts.dwUrlPathLength);
    target.append(extra, parts.dwExtraInfoLength);
    if (target.empty()) target = L"/";
    const bool secure = parts.nScheme == INTERNET_SCHEME_HTTPS;

    const std::wstring agent = widen(req.user_agent.empty() ? std::string("ps2-native-recomp") : req.user_agent);
    HINTERNET session = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                                    WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) {
        session = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                              WINHTTP_NO_PROXY_BYPASS, 0);
    }
    if (!session) {
        out.status = kRetryableClientError;
        out.body = "Cannot start WinHTTP";
        return out;
    }
    WinHttpSetTimeouts(session, 3000, 5000, 10000, 10000);

    HINTERNET connect = WinHttpConnect(session, std::wstring(host, parts.dwHostNameLength).c_str(), parts.nPort, 0);
    if (!connect) {
        out.status = kRetryableClientError;
        out.body = "Cannot connect to RetroAchievements (WinHTTP error " + std::to_string(GetLastError()) + ")";
        WinHttpCloseHandle(session);
        return out;
    }
    HINTERNET request = WinHttpOpenRequest(connect, L"POST", target.c_str(), nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);
    if (!request) {
        out.status = kRetryableClientError;
        out.body = "Cannot open the HTTPS request";
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return out;
    }

    const std::wstring content_type = widen(req.content_type.empty() ? std::string("application/x-www-form-urlencoded") : req.content_type);
    const std::wstring headers = L"Content-Type: " + content_type + L"\r\nAccept: application/json\r\n";
    WinHttpAddRequestHeaders(request, headers.c_str(), static_cast<DWORD>(headers.size()),
                             WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);

    BOOL ok = WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, req.post_data.empty() ? nullptr : const_cast<char *>(req.post_data.data()),
                                 static_cast<DWORD>(req.post_data.size()), static_cast<DWORD>(req.post_data.size()), 0);
    if (ok) ok = WinHttpReceiveResponse(request, nullptr);
    if (!ok) {
        const DWORD code = GetLastError();
        out.status = kRetryableClientError;
        out.body = "Cannot reach RetroAchievements (WinHTTP error " + std::to_string(code) + ")";
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return out;
    }

    DWORD status = 0, status_size = sizeof(status);
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status,
                             &status_size, WINHTTP_NO_HEADER_INDEX)) {
        status = 0;
    }
    out.status = static_cast<int>(status);
    for (;;) {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request, &available) || available == 0) break;
        const DWORD want = std::min<DWORD>(available, 65536);
        std::string chunk(want, '\0');
        DWORD got = 0;
        if (!WinHttpReadData(request, chunk.data(), want, &got) || got == 0) break;
        out.body.append(chunk.data(), got);
        if (out.body.size() >= kMaxResponseBytes) break;
    }
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    if (out.status <= 0) {
        out.status = kRetryableClientError;
        if (out.body.empty()) out.body = "No HTTP response from RetroAchievements";
    }
    return out;
}
#endif

// One worker thread, so a slow server never holds up a frame. Jobs and responses use shared state: if the program leaves
// while a request is waiting for the network, the detached worker only touches the shared state (never the client).
class DefaultTransport final : public Transport {
public:
    DefaultTransport() : state_(std::make_shared<State>()) {
        std::shared_ptr<State> state = state_;
        std::thread([state] { run(state.get()); }).detach();  // the worker holds the state until it leaves
    }

    ~DefaultTransport() override {
        {
            std::lock_guard<std::mutex> lock(state_->mutex);
            state_->stopping = true;
            state_->jobs.clear();
        }
        state_->cv.notify_all();
    }

    void send(const Request &request, Done done) override {
        {
            std::lock_guard<std::mutex> lock(state_->mutex);
            if (state_->stopping) return;
            state_->jobs.push_back(Job{request, std::move(done)});
        }
        state_->cv.notify_one();
    }

private:
    struct Job {
        Request request;
        Done done;
    };
    struct State {
        std::mutex mutex;
        std::condition_variable cv;
        std::deque<Job> jobs;
        bool stopping = false;
    };

    static void run(State *s) {
        for (;;) {
            Job job;
            {
                std::unique_lock<std::mutex> lock(s->mutex);
                s->cv.wait(lock, [s] { return s->stopping || !s->jobs.empty(); });
                if (s->stopping) {  // drop queued requests at shutdown; an in-flight request finishes on its own
                    s->jobs.clear();
                    return;
                }
                job = std::move(s->jobs.front());
                s->jobs.pop_front();
            }
            Response response;
#ifdef _WIN32
            response = http_post(job.request);
#else
            response.status = -1;
            response.body = "RetroAchievements needs Windows (WinHTTP) in this build";
#endif
            if (job.done) job.done(std::move(response));
        }
    }

    std::shared_ptr<State> state_;
};

}  // namespace

std::unique_ptr<Transport> make_default_transport() { return std::make_unique<DefaultTransport>(); }

}  // namespace rahttp
