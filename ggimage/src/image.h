// Opens any image file, lists the ones in a folder, and loads the neighbors of the current one ahead.
#pragma once
#include "simple.h"
#include "webp.h"
#include <deque>
#include <map>
#ifdef _WIN32
#include "windows/system.h"
#else
#include "linux/system.h"
#endif

// What it is says the content, not the name. known: whether it is one of the formats read here
inline ImagePtr decodeOwn(Bytes f, bool& known) {
    known = true;
    if (f.is(0, "\x89PNG\r\n\x1a\n")) return decodePng(f);
    if (f.is(0, "\xff\xd8\xff")) return decodeJpeg(f);
    if (f.is(0, "GIF8")) return decodeGif(f);
    if (f.is(0, "RIFF") && f.is(8, "WEBP")) return decodeWebp(f);
    if (f.is(0, "8BPS")) return decodePsd(f);
    if (f.is(0, "qoif")) return decodeQoi(f);
    if (f.is(0, "BM") && f.le32(14) >= 12 && f.le32(14) <= 1000) return decodeBmp(f);
    if ((f.is(0, "II*") || f.is(0, "MM")) && (f.le32(0) == 0x2a4949 || f.be32(0) == 0x4d4d002a)) return decodeTiff(f);
    if ((f.le32(0) == 0x10000 || f.le32(0) == 0x20000) && f.le16(4) && f.le32(18) >= 22 && f.le32(18) < f.n) if (ImagePtr im = decodeIco(f)) return im;
    if (f.u8(0) == 'P' && f.u8(1) >= '1' && f.u8(1) <= '7' && f.u8(2) <= ' ') return decodePnm(f);
    if (looksLikeTga(f)) return decodeTga(f);
    known = false;
    return nullptr;
}

inline std::string extensionOf(const std::string& path) {
    size_t dot = path.rfind('.'), slash = path.find_last_of("/\\");
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return "";
    std::string e = path.substr(dot);
    for (char& c : e) if (c >= 'A' && c <= 'Z') c += 32;
    return e;
}
inline bool ownExtension(const std::string& e) {
    for (const char* x : {".png", ".apng", ".jpg", ".jpeg", ".jpe", ".jfif", ".jif", ".gif", ".webp", ".bmp", ".dib", ".rle", ".ico", ".cur", ".tif", ".tiff", ".tga", ".icb", ".vda", ".vst",
                          ".psd", ".pbm", ".pgm", ".ppm", ".pnm", ".pam", ".qoi"}) if (e == x) return true;
    return false;
}

// Null when the file can't be read as an image
inline ImagePtr loadImage(const std::string& path) {
    try {
        Buffer data;
        if (!readFile(path, data) || !data.n) return nullptr;
        Bytes f = data.bytes();
        std::string e = extensionOf(path);
        // camera files often look like a TIFF with a tiny preview in it
        bool foreign = !ownExtension(e), known = false;
        if (foreign) if (ImagePtr im = systemDecode(f, path, e)) return im;
        if (ImagePtr im = decodeOwn(f, known)) return im;
        return foreign ? nullptr : systemDecode(f, path, e);
    } catch (const std::bad_alloc&) {
        return nullptr;
    }
}

// In the order the file manager shows them: 2.png before 10.png
inline std::vector<std::string> listImages(std::string folder) {
    if (folder.empty() || folder.back() != kSlash) folder += kSlash;
    std::vector<std::string> names = listFiles(folder);
    std::map<std::string, bool> seen;
    names.erase(std::remove_if(names.begin(), names.end(), [&](const std::string& n) {
        std::string e = extensionOf(n);
        auto it = seen.find(e);
        if (it == seen.end()) it = seen.emplace(e, ownExtension(e) || systemExtension(e)).first;
        return !it->second;
    }), names.end());
    sortNames(names);
    for (std::string& n : names) n = folder + n;
    return names;
}

class Loader {
    struct Slot {
        std::mutex m;
        std::condition_variable ready;
        bool taken = false, done = false;
        ImagePtr image;
    };
    typedef std::shared_ptr<Slot> SlotPtr;
    std::map<int, SlotPtr> slots;               // only touched by the window's thread
    std::mutex m;
    std::condition_variable work;
    std::deque<std::pair<std::string, std::weak_ptr<Slot>>> queue;
    bool started = false;

    static bool take(Slot& s) { std::lock_guard<std::mutex> l(s.m); if (s.taken) return false; return s.taken = true; }
    static void load(Slot& s, const std::string& path) {
        ImagePtr im = loadImage(path);
        std::lock_guard<std::mutex> l(s.m);
        s.image = im;
        s.done = true;
        s.ready.notify_all();
    }
    void run() {
        startThread();
        for (;;) {
            std::pair<std::string, std::weak_ptr<Slot>> job;
            {
                std::unique_lock<std::mutex> l(m);
                work.wait(l, [&] { return !queue.empty(); });
                job = std::move(queue.front());
                queue.pop_front();
            }
            // someone clicking quickly is past this one already when the slot is gone
            if (SlotPtr s = job.second.lock()) if (take(*s)) load(*s, job.first);
        }
    }
    SlotPtr& slot(int i) { SlotPtr& s = slots[i]; if (!s) s = std::make_shared<Slot>(); return s; }

public:
    std::vector<std::string> files;

    void open(std::vector<std::string> list) { files = std::move(list); slots.clear(); }

    // Waits for it when it isn't there yet
    ImagePtr get(int i) {
        SlotPtr s = slot(i);
        if (take(*s)) load(*s, files[i]);
        std::unique_lock<std::mutex> l(s->m);
        s->ready.wait(l, [&] { return s->done; });
        return s->image;
    }
    // i is on screen and dir the way we came: forget what is far away, get what will probably come next
    void settle(int i, int dir, const Image& current) {
        int n = (int)files.size();
        std::vector<int> want;
        // giant images: don't hold many of them
        int most = current.pixels() > 100000000 ? 0 : current.pixels() > 40000000 ? 1 : 3;
        for (int d : {dir, dir * 2, -dir}) if ((int)want.size() < most) want.push_back(((i + d) % n + n) % n);
        for (auto it = slots.begin(); it != slots.end();)
            if (it->first != i && std::find(want.begin(), want.end(), it->first) == want.end()) it = slots.erase(it); else ++it;
        std::lock_guard<std::mutex> l(m);
        queue.clear();
        for (int w : want) queue.push_back({files[w], slot(w)});
        if (!started) for (int k = 0; k < 2; k++) std::thread([this] { run(); }).detach();
        started = true;
        work.notify_all();
    }
};
