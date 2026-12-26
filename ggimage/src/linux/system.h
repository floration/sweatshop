// Files, folders, dialogs, and other programs that decode the formats we don't read ourselves.
#pragma once
#include "../simple.h"
#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;
const char kSlash = '/';

inline double seconds() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

// ---------------------------------------------------------------- files

inline bool readFile(const std::string& path, Buffer& b) {
    int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK);     // a pipe called .png must not block
    if (fd < 0) return false;
    struct stat s;
    bool ok = fstat(fd, &s) == 0 && S_ISREG(s.st_mode) && s.st_size < 1ll << 32 && b.make((size_t)s.st_size);
    for (size_t at = 0; ok && at < b.n;) {
        ssize_t got = read(fd, b.p.get() + at, std::min<size_t>(b.n - at, 1 << 28));
        if (got < 0 && errno == EINTR) continue;
        if (got < 0) ok = false;
        else if (!got) b.n = at;        // it got shorter meanwhile
        else at += (size_t)got;
    }
    close(fd);
    return ok;
}
inline std::vector<std::string> listFiles(const std::string& folder) {
    std::vector<std::string> names;
    DIR* d = opendir(folder.c_str());
    if (!d) return names;
    while (dirent* e = readdir(d)) {
        if (e->d_name[0] == '.' || e->d_type == DT_DIR) continue;
        struct stat s;
        if (e->d_type != DT_REG && (stat((folder + e->d_name).c_str(), &s) || !S_ISREG(s.st_mode))) continue;
        names.push_back(e->d_name);
    }
    closedir(d);
    return names;
}
// 2 before 10, and no difference between A and a
inline int compareNames(const std::string& a, const std::string& b) {
    auto digit = [](char c) { return c >= '0' && c <= '9'; };
    auto lower = [](char c) { return (uint8_t)(c >= 'A' && c <= 'Z' ? c + 32 : c); };
    size_t i = 0, k = 0;
    while (i < a.size() && k < b.size()) {
        if (digit(a[i]) && digit(b[k])) {
            while (i < a.size() && a[i] == '0') i++;
            while (k < b.size() && b[k] == '0') k++;
            size_t i0 = i, k0 = k;
            while (i < a.size() && digit(a[i])) i++;
            while (k < b.size() && digit(b[k])) k++;
            if (i - i0 != k - k0) return i - i0 < k - k0 ? -1 : 1;
            if (int c = a.compare(i0, i - i0, b, k0, k - k0)) return c;
        } else {
            if (lower(a[i]) != lower(b[k])) return lower(a[i]) < lower(b[k]) ? -1 : 1;
            i++;
            k++;
        }
    }
    if (i < a.size() || k < b.size()) return i < a.size() ? 1 : -1;
    return a.compare(b);
}
inline void sortNames(std::vector<std::string>& names) {
    std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) { return compareNames(a, b) < 0; });
}
inline void startThread() { setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 5); }

// ---------------------------------------------------------------- other programs

// The full path, empty = not installed
inline std::string findProgram(const std::string& name) {
    const char* path = getenv("PATH");
    std::string dirs = path ? path : "/usr/local/bin:/usr/bin:/bin";
    for (size_t at = 0, end; at <= dirs.size(); at = end + 1) {
        end = std::min(dirs.find(':', at), dirs.size());
        std::string file = dirs.substr(at, end - at) + "/" + name;
        struct stat s;
        if (end > at && !stat(file.c_str(), &s) && S_ISREG(s.st_mode) && !access(file.c_str(), X_OK)) return file;
    }
    return "";
}
// Runs a program and takes what it writes. input: a file for it to read. limit: seconds until it is stopped, 0 = none
inline bool outputOf(const std::vector<std::string>& args, const std::string& input, double limit, std::string& out) {
    int p[2];
    if (args[0].empty() || pipe2(p, O_CLOEXEC)) return false;
    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_addopen(&files, 0, input.empty() ? "/dev/null" : input.c_str(), O_RDONLY, 0);
    posix_spawn_file_actions_adddup2(&files, p[1], 1);
    posix_spawn_file_actions_addopen(&files, 2, "/dev/null", O_WRONLY, 0);
    std::vector<char*> list;
    for (auto& a : args) list.push_back((char*)a.c_str());
    list.push_back(nullptr);
    pid_t pid = 0;
    bool ok = posix_spawn(&pid, list[0], &files, nullptr, list.data(), environ) == 0;
    posix_spawn_file_actions_destroy(&files);
    close(p[1]);
    double end = seconds() + limit;
    std::vector<char> b(1 << 16);
    while (ok) {
        pollfd f = {p[0], POLLIN, 0};
        int r = poll(&f, 1, limit ? (int)std::max(0.0, (end - seconds()) * 1000) : -1);
        if (r < 0 && errno == EINTR) continue;
        ssize_t n = r > 0 ? read(p[0], b.data(), b.size()) : -1;
        if (n < 0 && r > 0 && errno == EINTR) continue;
        if (n == 0) break;
        if (n < 0 || out.size() > (size_t)MAX_PIXELS * 4) { kill(pid, SIGKILL); ok = false; break; }
        out.append(b.data(), (size_t)n);
    }
    close(p[0]);
    int status = -1;
    if (pid) while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    return ok && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

// ImageMagick and ffmpeg can be on a PC or not
struct Helpers {
    std::string magick, ffmpeg;
    Helpers() {
        magick = findProgram("magick");
        if (magick.empty()) magick = findProgram("convert");
        ffmpeg = findProgram("ffmpeg");
    }
    // what ImageMagick calls the format, empty = not one of those it is asked for
    static std::string formatOf(const std::string& e) {
        static const char* const names[][2] = {{".heic", "heic"}, {".heif", "heic"}, {".hif", "heic"}, {".avif", "avif"}, {".jxl", "jxl"}, {".jp2", "jp2"}, {".j2k", "j2k"}, {".jpf", "jp2"}, {".dds", "dds"},
                                               {".exr", "exr"}, {".hdr", "hdr"}, {".pcx", "pcx"}, {".xcf", "xcf"},
                                               {".jpg", "jpeg"}, {".jpeg", "jpeg"}, {".jpe", "jpeg"}, {".jfif", "jpeg"}, {".tif", "tiff"}, {".tiff", "tiff"}, {".psd", "psd"}, {".tga", "tga"}, {".webp", "webp"}};
        for (auto& n : names) if (e == n[0]) return n[1];
        return "";
    }
};
inline const Helpers& helpers() { static const Helpers h; return h; }

inline bool systemExtension(const std::string& e) { return !Helpers::formatOf(e).empty() && (!helpers().magick.empty() || !helpers().ffmpeg.empty()); }

inline ImagePtr systemDecode(Bytes, const std::string& path, const std::string& e) {
    std::string format = Helpers::formatOf(e), out;
    if (format.empty()) return nullptr;
    // the file is its input and not a word in the command, so odd names can't mean anything
    if (outputOf({helpers().magick, format + ":-[0]", "-auto-orient", "-depth", "8", "png:-"}, path, 30, out))
        if (ImagePtr im = decodePng({(const uint8_t*)out.data(), out.size()})) return im;
    out.clear();
    if (outputOf({helpers().ffmpeg, "-v", "error", "-nostdin", "-i", "file:" + path, "-frames:v", "1", "-c:v", "pam", "-pix_fmt", "rgba", "-f", "image2pipe", "-"}, "", 30, out))
        return decodePnm({(const uint8_t*)out.data(), out.size()});
    return nullptr;
}

// ---------------------------------------------------------------- dialogs

struct Dialogs {
    std::string kdialog = findProgram("kdialog"), zenity;
    bool kde = false;
    Dialogs() {
        for (const char* n : {"zenity", "qarma", "matedialog"}) if (zenity.empty()) zenity = findProgram(n);
        const char* desktop = getenv("XDG_CURRENT_DESKTOP");
        kde = !kdialog.empty() && (zenity.empty() || (desktop && strstr(desktop, "KDE")));
    }
};
inline void say(const char* text) {
    fprintf(stderr, "ggimage: %s\n", text);
    Dialogs d;
    std::string out;
    if (d.kde) outputOf({d.kdialog, "--title", "ggimage", "--msgbox", text}, "", 0, out);
    else outputOf({d.zenity, "--info", "--title=ggimage", std::string("--text=") + text}, "", 0, out);
}
// Empty when cancelled
inline std::string pickFolder() {
    Dialogs d;
    if (!d.kde && d.zenity.empty()) {
        fprintf(stderr, "ggimage: picking a folder needs zenity or kdialog. Without them: ggimage <folder>\n");
        return "";
    }
    const char* home = getenv("HOME");
    std::string out;
    bool ok = d.kde ? outputOf({d.kdialog, "--title", "Pick a folder with images", "--getexistingdirectory", home ? home : "/"}, "", 0, out)
                    : outputOf({d.zenity, "--file-selection", "--directory", "--title=Pick a folder with images"}, "", 0, out);
    if (!out.empty() && out.back() == '\n') out.pop_back();
    return ok && !out.empty() && out[0] == '/' ? out : "";
}
