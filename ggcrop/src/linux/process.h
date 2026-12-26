// Starts other programs with pipes on them. ffmpeg does here what Media Foundation does on Windows.
#pragma once
#include "../base.h"
#include <spawn.h>
#include <sys/wait.h>

extern char** environ;

// the full path, empty = not installed. Next to ggcrop counts too
inline std::string findProgram(const std::string& name) {
    char self[4096];
    ssize_t n = readlink("/proc/self/exe", self, sizeof self);
    std::string dirs = n > 0 ? std::string(self, n) : "";
    dirs = dirs.substr(0, dirs.rfind('/') == std::string::npos ? 0 : dirs.rfind('/'));
    if (const char* path = getenv("PATH")) dirs += std::string(":") + path;
    for (size_t at = 0, end; at <= dirs.size(); at = end + 1) {
        end = std::min(dirs.find(':', at), dirs.size());
        std::string file = dirs.substr(at, end - at) + "/" + name;
        struct stat s;
        if (end > at && !stat(file.c_str(), &s) && S_ISREG(s.st_mode) && !access(file.c_str(), X_OK)) return file;
    }
    return "";
}

struct Process {
    enum { In = 1, OutPipe = 2, Err = 4 };
    pid_t pid = 0;
    int in = -1, out = -1, err = -1;    // our ends of the pipes

    Process() {}
    Process(const Process&) = delete;
    ~Process() { kill(); }

    // pipes: which of its three streams we want, the others lead nowhere
    bool start(const std::vector<std::string>& args, int pipes) {
        kill();
        int* mine[3] = { &in, &out, &err }, theirs[3] = { -1, -1, -1 };
        posix_spawn_file_actions_t files;
        posix_spawnattr_t attr;
        sigset_t normal;
        sigemptyset(&normal);
        sigaddset(&normal, SIGPIPE);
        posix_spawnattr_init(&attr);
        posix_spawnattr_setsigdefault(&attr, &normal);
        posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSIGDEF);
        posix_spawn_file_actions_init(&files);
        bool ok = true;
        for (int i = 0; i < 3; i++) {
            int p[2];
            if (!(pipes & 1 << i)) { posix_spawn_file_actions_addopen(&files, i, "/dev/null", i ? O_WRONLY : O_RDONLY, 0); continue; }
            if (pipe2(p, O_CLOEXEC)) { ok = false; break; }
            *mine[i] = p[i == 0];
            theirs[i] = p[i != 0];
            posix_spawn_file_actions_adddup2(&files, theirs[i], i);
        }
        std::vector<char*> list;
        for (auto& a : args) list.push_back((char*)a.c_str());
        list.push_back(0);
        if (ok) ok = posix_spawn(&pid, list[0], &files, &attr, list.data(), environ) == 0;
        for (int f : theirs) if (f >= 0) ::close(f);
        posix_spawn_file_actions_destroy(&files);
        posix_spawnattr_destroy(&attr);
        if (!ok) { pid = 0; closeAll(); }
        return ok;
    }
    // big pipes, and reading and writing that never waits
    void dontWait() {
        for (int f : { in, out, err }) if (f >= 0) fcntl(f, F_SETFL, fcntl(f, F_GETFL) | O_NONBLOCK);
        for (int f : { in, out }) if (f >= 0) fcntl(f, F_SETPIPE_SZ, 1 << 20);
    }
    bool writeAll(const uint8_t* p, size_t n) {
        while (n) {
            ssize_t k = ::write(in, p, n);
            if (k < 0 && errno == EINTR) continue;
            if (k <= 0) return false;
            p += k;
            n -= k;
        }
        return true;
    }
    static void close(int& f) { if (f >= 0) ::close(f); f = -1; }
    void closeAll() { close(in); close(out); close(err); }

    // lets it finish. Its exit code, 0 = all went well
    int wait() {
        if (!pid) return -1;
        close(in);
        int status = -1;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
        pid = 0;
        closeAll();
        return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    }
    void kill() {
        if (!pid) return;
        ::kill(pid, SIGKILL);
        wait();
    }
};

// everything a program writes, read to its end
inline std::string outputOf(const std::vector<std::string>& args) {
    Process p;
    std::string s;
    if (args[0].empty() || !p.start(args, Process::OutPipe)) return s;
    char b[4096];
    for (;;) {
        ssize_t n = read(p.out, b, sizeof b);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        s.append(b, n);
    }
    return p.wait() ? "" : s;
}
