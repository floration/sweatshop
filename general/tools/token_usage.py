# Tally Claude token usage per sweatshop channel over the last N days (default 7),
# from Claude Code's session logs in %USERPROFILE%\.claude\projects.
# Usage: python token_usage.py [days]
import json, glob, os, sys, datetime

days = float(sys.argv[1]) if len(sys.argv) > 1 else 7
root = os.path.join(os.path.expanduser("~"), ".claude", "projects")
cut = datetime.datetime.now(datetime.timezone.utc) - datetime.timedelta(days=days)
pre = "C--Users-user-Desktop-Goochie-sweatshop-"
tot = {}
for d in glob.glob(os.path.join(root, pre + "*")):
    name = os.path.basename(d)[len(pre):]
    seen = set()
    for f in glob.glob(os.path.join(d, "**", "*.jsonl"), recursive=True):
        with open(f, encoding="utf-8", errors="replace") as fh:
            for line in fh:
                if '"usage"' not in line:
                    continue
                try:
                    e = json.loads(line)
                except Exception:
                    continue
                m = e.get("message") or {}
                u = m.get("usage")
                ts = e.get("timestamp")
                if not isinstance(u, dict) or not ts:
                    continue
                try:
                    t = datetime.datetime.fromisoformat(ts.replace("Z", "+00:00"))
                except Exception:
                    continue
                if t < cut:
                    continue
                key = (m.get("id"), e.get("requestId"))   # one API call can span several log lines
                if key in seen:
                    continue
                seen.add(key)
                r = tot.setdefault(name, [0, 0, 0, 0, 0])
                r[0] += u.get("input_tokens", 0) or 0
                r[1] += u.get("cache_creation_input_tokens", 0) or 0
                r[2] += u.get("cache_read_input_tokens", 0) or 0
                r[3] += u.get("output_tokens", 0) or 0
                r[4] += 1

def fmt(n):
    return "%.1fM" % (n / 1e6) if n >= 1e6 else "%.0fk" % (n / 1e3)

rows = sorted(tot.items(), key=lambda kv: -sum(kv[1][:4]))
print("%-30s %9s %11s %11s %9s %7s" % ("channel", "input", "cache-write", "cache-read", "output", "calls"))
for k, r in rows:
    print("%-30s %9s %11s %11s %9s %7d" % (k, fmt(r[0]), fmt(r[1]), fmt(r[2]), fmt(r[3]), r[4]))
s = [sum(r[i] for r in tot.values()) for i in range(5)]
print("%-30s %9s %11s %11s %9s %7d" % ("TOTAL", fmt(s[0]), fmt(s[1]), fmt(s[2]), fmt(s[3]), s[4]))
input("\npress enter to close")
