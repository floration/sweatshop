// Only used by the self test ("ai" part): talks to the connector from outside, the way real programs do.
#pragma once
static std::mutex g_fakeMx; static std::deque<std::string> g_fakeAnswers; static std::string g_fakeAsked;
static void fakeModel(SOCKET s, Request& r) { // stands in for a language model: hands out prepared answers and remembers the question
    std::lock_guard<std::mutex> l(g_fakeMx); g_fakeAsked = (r.h.count("x-api-key") ? r.path + " " + r.h["x-api-key"] + " " + r.h["anthropic-version"] : r.h["authorization"]) + "\n" + r.body;
    if (r.path == "/test/llm/models") return reply(s, 200, "{\"data\":[{\"id\":\"tiny\"},{\"id\":\"big\"}]}", "application/json");
    if (g_fakeAnswers.empty()) return reply(s, 500, "{\"error\":{\"message\":\"out of answers\"}}", "application/json");
    std::string a = g_fakeAnswers.front(); g_fakeAnswers.pop_front(); reply(s, 200, a, "text/event-stream");
}
// Starts "gg3d22d.exe --mcp" with pipes, sends `in`, and returns what it prints until `want` lines have come.
static std::string runMcp(const std::string& in, int want) {
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE}; HANDLE ir, iw, or_, ow; if (!CreatePipe(&ir, &iw, &sa, 0) || !CreatePipe(&or_, &ow, &sa, 0)) return "";
    SetHandleInformation(iw, HANDLE_FLAG_INHERIT, 0); SetHandleInformation(or_, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si{sizeof si}; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = ir; si.hStdOutput = ow; si.hStdError = ow; PROCESS_INFORMATION pi{};
    std::wstring cmd = L"\"" + selfExe() + L"\" --mcp --selftest=" + g_part;
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi)) return "";
    CloseHandle(ir); CloseHandle(ow); DWORD n; WriteFile(iw, in.data(), (DWORD)in.size(), &n, nullptr);
    std::string o; char t[65536]; ULONGLONG t0 = GetTickCount64();
    while (std::count(o.begin(), o.end(), '\n') < want && GetTickCount64() - t0 < 25000) { DWORD a = 0; if (!PeekNamedPipe(or_, nullptr, 0, nullptr, &a, nullptr)) break; if (!a) { Sleep(10); continue; } if (!ReadFile(or_, t, sizeof t, &n, nullptr) || !n) break; o.append(t, n); }
    CloseHandle(iw); bool ended = WaitForSingleObject(pi.hProcess, 3000) == WAIT_OBJECT_0; if (!ended) TerminateProcess(pi.hProcess, 1);
    CloseHandle(or_); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return o + (ended ? "" : "DID NOT QUIT\n");
}
static bool aiTest(SOCKET s, Request& r, const std::string& cmd) {
    if (cmd == "test/mcp") { reply(s, 200, runMcp(r.body, atoi(query(r.query, "want").c_str()))); return true; }
    if (cmd == "test/raw") { // the body is a complete HTTP request; returns the complete answer
        SOCKET c = dial(); if (c == INVALID_SOCKET) { reply(s, 200, "refused"); return true; }
        sendAll(c, r.body); std::string o; char t[65536]; int n; int cut = atoi(query(r.query, "cut").c_str()); // cut: hang up after so many ms
        if (cut) Sleep(cut); else while ((n = recv(c, t, sizeof t, 0)) > 0) o.append(t, n);
        closesocket(c); reply(s, 200, o); return true;
    }
    if (cmd == "test/home") { // pretend some AI programs are installed
        std::wstring h = g_data + L"\\home"; CreateDirectoryW(h.c_str(), nullptr); CreateDirectoryW((h + L"\\roaming").c_str(), nullptr); CreateDirectoryW((h + L"\\roaming\\Claude").c_str(), nullptr); CreateDirectoryW((h + L"\\.codex").c_str(), nullptr); CreateDirectoryW((h + L"\\.cursor").c_str(), nullptr);
        writeFile(h + L"\\roaming\\Claude\\claude_desktop_config.json", "{\"theme\":\"dark\",\"mcpServers\":{\"other\":{\"command\":\"x.exe\"}}}"); writeFile(h + L"\\.codex\\config.toml", "model = \"m\"\n\n[mcp_servers.other]\ncommand = \"x\"\n"); writeFile(h + L"\\.cursor\\mcp.json", "{ // mine\n}");
        reply(s, 200, "ok"); return true;
    }
    if (cmd == "test/size") { SetWindowPos(g_wnd, nullptr, 0, 0, atoi(query(r.query, "w").c_str()), atoi(query(r.query, "h").c_str()), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS); reply(s, 200, "ok"); return true; }
    if (cmd == "test/answers") { std::lock_guard<std::mutex> l(g_fakeMx); g_fakeAnswers.push_back(r.body); reply(s, 200, "ok"); return true; }
    if (cmd == "test/asked") { std::lock_guard<std::mutex> l(g_fakeMx); reply(s, 200, g_fakeAsked); return true; }
    return false;
}
