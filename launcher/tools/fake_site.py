#!/usr/bin/env python3
"""Stands in for GitHub and Discord while testing the launcher, using this clone's own committed files.

  python3 tools/fake_site.py PORT HOOK_DIR [REV_FILE]

GitHub's calls are answered from git at the revision named in REV_FILE (default HEAD), so changing that file plays
the part of a push. Anything posted to /hook/... is saved in HOOK_DIR, and /hook/limit asks for a retry once first.
"""
import http.server, json, os, subprocess, sys, time

port, hooks = int(sys.argv[1]), sys.argv[2]
revfile = sys.argv[3] if len(sys.argv) > 3 else None
root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
git = lambda *a: subprocess.run(["git", "-C", root, *a], capture_output=True)
rev = lambda: git("rev-parse", open(revfile).read().strip() if revfile else "HEAD").stdout.decode().strip()
limited = set()


class H(http.server.BaseHTTPRequestHandler):
    def reply(self, code, body, kind="application/octet-stream", **h):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        for k, v in h.items():
            self.send_header(k.replace("_", "-"), v)
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        from urllib.parse import unquote
        p = unquote(self.path.split("?")[0]).strip("/").split("/")
        if p[0] == "hook":  # the message that lists the channels' links, from links.txt in HOOK_DIR
            links = open(os.path.join(hooks, "links.txt"), "rb").read()
            if p[-1] == "links.txt":
                return self.reply(200, links)
            url = "http://127.0.0.1:%d/hook/links.txt" % port
            return self.reply(200, json.dumps({"content": "", "attachments": [{"filename": "links.txt", "size": len(links), "url": url}]}).encode())
        if p[0] == "repos" and p[3] == "commits":
            return self.reply(200, rev().encode())
        if p[0] == "repos" and p[3:5] == ["git", "trees"]:
            tree = []
            for l in git("ls-tree", "-r", "-l", "-z", p[5]).stdout.decode().split("\0"):
                if l:
                    meta, path = l.split("\t", 1)
                    mode, kind, sha, size = meta.split()
                    tree.append({"path": path, "type": kind, "sha": sha, "size": int(size) if size != "-" else 0})
            return self.reply(200, json.dumps({"tree": tree, "truncated": False}).encode())
        if len(p) > 3 and p[2] == "commits" and p[-1].endswith(".atom"):
            folder = "/".join(p[4:])[:-5]
            log = git("log", "-12", "--format=<entry><title>%s</title><updated>%cI</updated></entry>", rev(), "--", folder).stdout
            return self.reply(200, b"<feed>" + log + b"</feed>")
        r = git("show", p[2] + ":" + "/".join(p[3:]))
        self.reply(404, b"") if r.returncode else self.reply(200, r.stdout)

    def do_POST(self):
        body = self.rfile.read(int(self.headers["Content-Length"]))
        if self.path.startswith("/hook/limit") and "x" not in limited:
            limited.add("x")
            return self.reply(429, b'{"retry_after":1}', Retry_After="1")
        if self.path.startswith("/hook/gone"):
            return self.reply(404, b"{}")
        os.makedirs(hooks, exist_ok=True)
        open(os.path.join(hooks, "%d.txt" % time.time_ns()), "wb").write(self.headers["Content-Type"].encode() + b"\n" + body)
        self.reply(200, b'{"id":"1"}')

    def log_message(self, *a):
        pass


http.server.ThreadingHTTPServer(("127.0.0.1", port), H).serve_forever()
