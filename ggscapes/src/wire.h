// wire.h - the network, for ai.h: a small web server that only this PC can reach, a client for models, and a few things of Windows' own.
// It is a file of its own because winsock2.h does not get along with being included late.
#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <vector>

namespace wire {
struct Request {
    std::string method, path, body;
    std::vector<std::pair<std::string, std::string>> head; // names in small letters
    std::string get(const char* name) const {
        for (const auto& h : head)
            if (h.first == name) return h.second;
        return "";
    }
};
struct Conn { // who asked
    unsigned long long sock;
    std::string cors; // header lines for a web page of this PC: without them its browser keeps the answer to itself
    bool send(const std::string& d);
    void reply(int code, const char* type, const std::string& body, const std::string& more = ""); // more: header lines, each with \r\n
    bool stream();                                                                                 // starts a text/event-stream
    bool gone();                                                                                   // they hung up
};
typedef std::function<void(const Request&, Conn&)> Handler;
int serve(int port, int tries, Handler h); // on 127.0.0.1. The port it got, or 0
void unserve();
bool strange(const Request& q); // it comes from a web page, or by a name that is not this PC's: not to be answered

struct Call { // so that another thread can cut it short
    std::atomic<bool> stop{ false };
    std::atomic<void*> open{ nullptr };
    std::string head; // the header lines of the answer
    void cut();
};
// 0 and why, or the status. got: the answer, as it comes in
int fetch(const char* method, const std::string& url, const std::string& headers, const std::string& body, std::function<void(const char*, size_t)> got, Call& call, std::string& why, int timeoutMs = 600000);

std::string jpeg(const unsigned char* rgb, int w, int h, float quality);
std::string lock(const std::string& secret);   // so that only this Windows user can read it, as hex
std::string unlock(const std::string& hex);
}
