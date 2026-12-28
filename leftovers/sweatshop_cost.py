# What every sweatshop channel would have cost at Claude API prices.
# Reads Claude Code's session logs (never changes them), prints a summary and
# saves it to obj/cost.txt next to this file. Prices: USD per million tokens,
# from platform.claude.com/docs/en/about-claude/pricing on 2026-12-27.
import datetime, glob, json, os

# model prefix: input, 5 min cache write, 1 h cache write, cache read, output
PRICES = {
    "claude-fable-5-2": (8, 10, 16, 0.20, 40),
    "claude-fable-5-1": (10, 12.5, 20, 0.25, 50),
    "claude-fable-5": (10, 12.5, 20, 1, 50),
    "claude-opus-5-6": (4, 5, 8, 0.20, 20),
    "claude-opus-5-5": (4, 5, 8, 0.20, 20),
    "claude-opus-5": (5, 6.25, 10, 0.50, 25),
    "claude-opus-4-8": (5, 6.25, 10, 0.50, 25),
    "claude-opus-4-7": (5, 6.25, 10, 0.50, 25),
    "claude-opus-4-6": (5, 6.25, 10, 0.50, 25),
    "claude-opus-4-5": (5, 6.25, 10, 0.50, 25),
    "claude-sonnet-5-6": (2, 2.5, 4, 0.10, 10),
    "claude-sonnet-5-5": (2, 2.5, 4, 0.10, 10),
    "claude-sonnet-5": (2, 2.5, 4, 0.20, 10),
    "claude-sonnet-4-6": (3, 3.75, 6, 0.30, 15),
    "claude-sonnet-4-5": (3, 3.75, 6, 0.30, 15),
    "claude-haiku-5-5": (0.10, 0.125, 0.20, 0.01, 0.50),
    "claude-haiku-4-5": (1, 1.25, 2, 0.10, 5),
}
HAIKU55_LONG = (0.50, 0.625, 1, 0.05, 2.50)     # prompts over 100k tokens
FAST = {"claude-opus-5-6": 2, "claude-fable-5-2": 2}
SEARCH = 0.01                                   # per web search


def price_key(model):
    for k in sorted(PRICES, key=len, reverse=True):
        if model == k or model.startswith(k + "-") or model.startswith(k + "["):
            return k
    return None


def num(d, k):
    return d.get(k) or 0


def main():
    root = os.path.join(os.path.expanduser("~"), ".claude", "projects")
    pre = "C--Users-user-Desktop-Goochie-sweatshop"
    calls = {}          # one API call can span several log lines and files
    compacts = {}
    bad = 0
    for d in sorted(glob.glob(os.path.join(root, pre + "*"))):
        name = os.path.basename(d)[len(pre):].lstrip("-") or "(top folder)"
        for f in glob.glob(os.path.join(d, "**", "*.jsonl"), recursive=True):
            with open(f, encoding="utf-8", errors="replace") as fh:
                for line in fh:
                    if '"usage"' not in line and '"compact_boundary"' not in line:
                        continue
                    try:
                        e = json.loads(line)
                    except ValueError:
                        bad += 1
                        continue
                    if not isinstance(e, dict):
                        continue
                    if e.get("subtype") == "compact_boundary":
                        meta = e.get("compactMetadata") or {}
                        compacts[e.get("uuid")] = num(meta, "preTokens")
                        continue
                    m = e.get("message")
                    if not isinstance(m, dict) or not isinstance(m.get("usage"), dict):
                        continue
                    model = m.get("model") or "?"
                    if model == "<synthetic>" or not m.get("id"):
                        continue
                    old = calls.get(m["id"])
                    # keep the line with the most output (earlier ones can be partial)
                    if old and num(old[2], "output_tokens") >= num(m["usage"], "output_tokens"):
                        continue
                    calls[m["id"]] = (old[0] if old else name, model, m["usage"],
                                      e.get("timestamp") or "")

    chan, models, unknown = {}, {}, {}
    kinds = [0.0] * 6                           # dollars: in, w5, w1h, read, out, search
    toks = [0] * 5
    for name, model, u, ts in calls.values():
        cc = u.get("cache_creation") or {}
        write = num(u, "cache_creation_input_tokens")
        w1 = num(cc, "ephemeral_1h_input_tokens")
        t = (num(u, "input_tokens"), max(write - w1, 0), w1,
             num(u, "cache_read_input_tokens"), num(u, "output_tokens"))
        k = price_key(model)
        if k is None:
            unknown[model] = unknown.get(model, 0) + sum(t)
            continue
        p = PRICES[k]
        if k == "claude-haiku-5-5" and sum(t[:4]) > 100000:
            p = HAIKU55_LONG
        mult = FAST.get(k, 1) if u.get("speed") == "fast" else 1
        if u.get("inference_geo") == "us":
            mult *= 1.1
        parts = [a * b * mult / 1e6 for a, b in zip(t, p)]
        parts.append(num(u.get("server_tool_use") or {}, "web_search_requests") * SEARCH)
        cost = sum(parts)
        for i in range(6):
            kinds[i] += parts[i]
        for i in range(5):
            toks[i] += t[i]
        for table, key in ((chan, name), (models, k)):
            r = table.setdefault(key, [0.0, 0, 0])
            r[0] += cost
            r[1] += sum(t)
            r[2] += 1

    out = []
    total = sum(kinds)
    stamps = sorted(c[3] for c in calls.values() if c[3])
    out.append("SWEATSHOP TOTAL AT API PRICES: $%.2f" % total)
    out.append("%d calls, %.1fM tokens" % (len(calls), sum(toks) / 1e6))
    if stamps:
        out.append("logs from %s to %s (UTC)" % (stamps[0][:16], stamps[-1][:16]))
    out.append("")
    labels = ("new input", "cache write 5m", "cache write 1h", "cache read", "output")
    for i, l in enumerate(labels):
        out.append("%-16s %10.1fM  $%10.2f" % (l, toks[i] / 1e6, kinds[i]))
    out.append("%-16s %11s  $%10.2f" % ("web searches", "", kinds[5]))
    for title, table in (("MODEL", models), ("CHANNEL", chan)):
        out.append("")
        out.append("%-34s %11s %10s %7s" % (title, "cost", "tokens", "calls"))
        for k, r in sorted(table.items(), key=lambda kv: -kv[1][0]):
            out.append("%-34s $%10.2f %9.1fM %7d" % (k, r[0], r[1] / 1e6, r[2]))
    out.append("")
    out.append("Not included: %d chat summaries the logs don't price (%.1fM tokens read)"
               % (len(compacts), sum(compacts.values()) / 1e6))
    for k, n in unknown.items():
        out.append("NO PRICE KNOWN, not included: %s (%.1fM tokens)" % (k, n / 1e6))
    if bad:
        out.append("Unreadable log lines skipped: %d" % bad)
    text = "\n".join(out)
    print(text)
    dest = os.path.join(os.path.dirname(os.path.abspath(__file__)), "obj")
    os.makedirs(dest, exist_ok=True)
    with open(os.path.join(dest, "cost.txt"), "w", encoding="utf-8") as fh:
        fh.write(text + "\n")
    print("\nsaved, now just say 'done' in the channel")


if __name__ == "__main__":
    print("reading the logs, this can take a few minutes...\n"
          "started %s\n" % datetime.datetime.now().strftime("%H:%M"))
    main()
