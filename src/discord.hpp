// What the player's Discord profile shows about the game (Rich Presence).
#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

// "Application ID" of the game at https://discord.com/developers/applications. It is public. While it is empty, nothing is sent.
inline const char* const DISCORD_APP = "1586135510592782408";

// Talks to the Discord app open on this computer, in a thread of its own: the game never waits for it, and goes on the same without it.
class Discord {
public:
    ~Discord() { stop(); }
    void start(const std::string& app); void stop();
    void show(const std::string& text);  // the line under the game's name; "" takes the game off the profile
    bool settled() const { return ok; }  // the profile already has the last text
private:
    std::string id, text; std::mutex mx; std::condition_variable cv; std::thread worker; std::atomic<bool> ok{false}; bool quit = false; void run();
};
