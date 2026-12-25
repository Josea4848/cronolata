// Discord's local channel: a named pipe on Windows, a socket on Linux. The format is in https://docs.discord.com/developers/topics/rpc
#include "discord.hpp"
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif

namespace {
using namespace std::chrono_literals;
constexpr auto RETRY = 15s, GAP = 4s;  // between two attempts to find Discord; between two changes of text (it accepts five every 20 s)
constexpr const char* ICON = "https://raw.githubusercontent.com/Josea4848/cronolata/master/packaging/discord.png";
enum Op : uint32_t { HANDSHAKE, FRAME, CLOSE, PING, PONG };

struct Pipe {  // no call here waits: with nothing to read, receive gives 0; with the other side gone, -1
#ifdef _WIN32
    HANDLE h = INVALID_HANDLE_VALUE; bool on() const { return h != INVALID_HANDLE_VALUE; }
    bool open() { for (int n = 0; n < 10 && !on(); n++) h = CreateFileW((L"\\\\?\\pipe\\discord-ipc-" + std::to_wstring(n)).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr); return on(); }
    void close() { if (on()) CloseHandle(h); h = INVALID_HANDLE_VALUE; }
    bool send(const std::string& s) { DWORD n = 0; return WriteFile(h, s.data(), (DWORD)s.size(), &n, nullptr) && n == s.size(); }
    int receive(char* p, int max) { DWORD has = 0, n = 0; if (!PeekNamedPipe(h, nullptr, 0, nullptr, &has, nullptr)) return -1; if (!has) return 0; return ReadFile(h, p, has < (DWORD)max ? has : (DWORD)max, &n, nullptr) ? (int)n : -1; }
    static unsigned long self() { return GetCurrentProcessId(); }
#else
    int h = -1; bool on() const { return h >= 0; }
    bool open() {
        for (const char* v : {"XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP", ""}) { const char* d = *v ? getenv(v) : "/tmp"; if (!d || !*d) continue;
            for (const char* in : {"", "app/com.discordapp.Discord/", "snap.discord/"}) for (int n = 0; n < 10; n++) {  // the last two: Discord from Flatpak and from Snap
                sockaddr_un a{}; a.sun_family = AF_UNIX; const std::string p = std::string(d) + "/" + in + "discord-ipc-" + std::to_string(n); if (p.size() >= sizeof a.sun_path) break; memcpy(a.sun_path, p.c_str(), p.size());
                h = socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0); if (on() && connect(h, (sockaddr*)&a, sizeof a) == 0) return true; close(); } } return false; }
    void close() { if (on()) ::close(h); h = -1; }
    bool send(const std::string& s) { return ::send(h, s.data(), s.size(), MSG_NOSIGNAL) == (ssize_t)s.size(); }
    int receive(char* p, int max) { const ssize_t n = recv(h, p, max, 0); return n > 0 ? (int)n : n < 0 && (errno == EAGAIN || errno == EINTR) ? 0 : -1; }
    static unsigned long self() { return (unsigned long)getpid(); }
#endif
    ~Pipe() { close(); }
};
void put(std::string& s, uint32_t v) { for (int i = 0; i < 4; i++) s += (char)(v >> i * 8); }
uint32_t get(const std::string& s, size_t at) { uint32_t v = 0; for (int i = 0; i < 4; i++) v |= (uint32_t)(uint8_t)s[at + i] << i * 8; return v; }
std::string frame(uint32_t op, const std::string& json) { std::string s; put(s, op); put(s, (uint32_t)json.size()); return s + json; }
}  // namespace

void Discord::start(const std::string& app) { if (app.empty() || worker.joinable()) return; id = app; quit = false; worker = std::thread([this] { run(); }); }
void Discord::stop() { { std::lock_guard l(mx); quit = true; } cv.notify_all(); if (worker.joinable()) worker.join(); }
void Discord::show(const std::string& t) { std::lock_guard l(mx); if (t != text) text = t, ok = false; }

void Discord::run() {
    using clk = std::chrono::steady_clock; const std::string since = std::to_string((long long)time(nullptr));  // Discord counts the time played from here
    Pipe p; std::string in, shown; bool ready = false; int nonce = 0; clk::time_point next = clk::now(), sent = next - GAP;
    while (true) {
        std::string want; { std::unique_lock l(mx); if (cv.wait_for(l, 250ms, [&] { return quit; })) return; want = text; if (want.empty() && !p.on()) ok = true; }
        if (want.empty()) { if (p.on()) p.close(), shown.clear(); next = clk::now(); continue; }  // Discord clears the profile when the channel closes
        if (!p.on()) { if (clk::now() < next) continue; next = clk::now() + RETRY; ready = false; in.clear(); shown.clear(); if (!p.open()) continue; if (!p.send(frame(HANDSHAKE, "{\"v\":1,\"client_id\":\"" + id + "\"}"))) { p.close(); continue; } }
        char b[4096]; int n; while ((n = p.receive(b, sizeof b)) > 0) in.append(b, n); bool lost = n < 0;
        while (!lost && in.size() >= 8) {
            const uint32_t op = get(in, 0), len = get(in, 4); if (len > 1 << 20) { lost = true; break; } if (in.size() < 8 + len) break; const std::string j = in.substr(8, len); in.erase(0, 8 + len);
            if (op == CLOSE) lost = true; else if (op == PING) lost = !p.send(frame(PONG, j)); else if (op == FRAME) ready = true;  // the first one is READY; the others only confirm
        }
        if (!lost && ready && want != shown && clk::now() - sent >= GAP) {  // the texts are the game's own and have no quotes to escape
            lost = !p.send(frame(FRAME, "{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\"" + std::to_string(++nonce) + "\",\"args\":{\"pid\":" + std::to_string(Pipe::self()) + ",\"activity\":{\"details\":\"" + want + "\",\"timestamps\":{\"start\":" + since + "},\"assets\":{\"large_image\":\"" + ICON + "\",\"large_text\":\"Cronolata\"}}}}"));
            if (!lost) { shown = want; sent = clk::now(); std::lock_guard l(mx); ok = text == shown; }
        }
        if (lost) p.close();
    }
}
