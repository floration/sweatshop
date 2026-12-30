#!/usr/bin/env python3
"""Lets a local model or an API model paint in GGPaint. Needs only Python 3.8+, no packages.

First tick "Let AI programs use GGPaint" under AI in GGPaint's menu bar. Then:

  Ollama, LM Studio, llama.cpp... (any server that speaks the OpenAI chat format and has a model that can call tools):
    python ask.py "draw a lighthouse at night"
    python ask.py --model qwen3-vl --base-url http://localhost:11434/v1 "draw a lighthouse at night"
  An online API in the same format (key in the environment variable AI_API_KEY):
    python ask.py --base-url https://api.example.com/v1 --model some-model "draw a lighthouse at night"
  Claude (key in the environment variable ANTHROPIC_API_KEY):
    python ask.py --anthropic "draw a lighthouse at night"

Every step is shown here and in GGPaint while it happens. Ctrl+C here or Esc in GGPaint stops it.
"""
import argparse, json, os, sys, urllib.error, urllib.request

SYSTEM = ("You paint in GGPaint, a paint program that is open on the user's screen, by calling its tools. Canvas coordinates are pixels, (0,0) is the top left "
          "corner, y goes down. Call get_state first. Use draw with many strokes per call, look at the picture now and then and fix what is off. "
          "Never throw away or overwrite the user's work unless they asked for it. When the picture is done, say so in one short sentence and stop.")


def default_info():
    return os.path.join(os.environ.get("APPDATA") or os.path.expanduser("~/.config"), "ggpaint", "ai.txt")


def fetch(url, body=None, headers=None, timeout=900):
    data = None if body is None else json.dumps(body).encode()
    h = {"Content-Type": "application/json"}
    h.update(headers or {})
    req = urllib.request.Request(url, data=data, headers=h)
    # this PC's own addresses never go through a proxy
    local = req.host.split(":")[0] in ("127.0.0.1", "localhost")
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({})) if local else urllib.request.build_opener()
    return opener.open(req, timeout=timeout)


def fetch_json(url, body=None, headers=None):
    with fetch(url, body, headers) as r:
        return json.load(r)


class Paint:
    """GGPaint's side: the list of tools, and calling one while printing its steps."""

    def __init__(self, info):
        try:
            with open(info, encoding="utf-8") as f:
                port, key = f.read().split()[:2]
        except (OSError, ValueError):
            sys.exit('GGPaint\'s connector is off. Open GGPaint, click AI in the menu bar and tick "Let AI programs use GGPaint".')
        self.url = "http://127.0.0.1:" + port
        self.headers = {"Authorization": "Bearer " + key}

    def tools(self):
        return fetch_json(self.url + "/tools", headers=self.headers)

    def call(self, name, args, who):
        """returns (ok, text, picture as base64 PNG or None)"""
        print("* " + name, flush=True)
        h = dict(self.headers, Accept="text/event-stream")
        h["X-GGPaint-Client"] = who
        try:
            with fetch(self.url + "/api/call", {"name": name, "arguments": args}, h) as r:
                event = ""
                for raw in r:
                    line = raw.decode("utf-8", "replace").rstrip("\r\n")
                    if line.startswith("event: "):
                        event = line[7:]
                    elif line.startswith("data: "):
                        d = json.loads(line[6:])
                        if event == "step":
                            print("    %s/%s %s" % (d["step"], d["total"], d["message"]), flush=True)
                        else:
                            if not d["ok"]:
                                print("    ! " + d["text"], flush=True)
                            return d["ok"], d["text"], (d.get("image") or {}).get("base64")
        except urllib.error.HTTPError as e:   # a tool or arguments GGPaint doesn't know: the model gets to read why
            try:
                text = json.load(e)["text"]
            except (ValueError, KeyError):
                text = "GGPaint answered with error %d" % e.code
            print("    ! " + text, flush=True)
            return False, text, None
        return False, "GGPaint stopped answering", None


def run_openai(paint, a):
    base = a.base_url.rstrip("/")
    key = os.environ.get("AI_API_KEY", "")
    headers = {"Authorization": "Bearer " + key} if key else {}
    model = a.model
    if not model:
        found = fetch_json(base + "/models", headers=headers).get("data") or []
        if not found:
            sys.exit("The model server has no models. Get one that can call tools first, or name it with --model.")
        model = found[0]["id"]
        print("Using " + model)
    tools, msgs = paint.tools(), [{"role": "system", "content": SYSTEM}, {"role": "user", "content": a.what}]
    for _ in range(a.turns):
        m = fetch_json(base + "/chat/completions", {"model": model, "messages": msgs, "tools": tools}, headers)["choices"][0]["message"]
        calls = m.get("tool_calls") or []
        if m.get("content"):
            print(m["content"])
        if not calls:
            return
        msgs.append({"role": "assistant", "content": m.get("content") or "", "tool_calls": calls})
        pictures = []
        for c in calls:
            f = c["function"]
            _, text, png = paint.call(f["name"], f.get("arguments") or {}, model)
            msgs.append({"role": "tool", "tool_call_id": c.get("id", ""), "content": text})
            if png:
                pictures.append(png)
        if pictures and not a.no_pictures:
            for old in msgs:   # small models forget the task when old pictures fill their memory: only the newest stay
                if old["role"] == "user" and isinstance(old["content"], list):
                    old["content"] = "(an older picture was here)"
            msgs.append({"role": "user", "content": [{"type": "text", "text": "This is what it looks like now:"}] +
                         [{"type": "image_url", "image_url": {"url": "data:image/png;base64," + p}} for p in pictures]})
    print("Stopped after %d turns (--turns raises that)." % a.turns)


def run_anthropic(paint, a):
    key = os.environ.get("ANTHROPIC_API_KEY", "")
    if not key:
        sys.exit("Put your key in the environment variable ANTHROPIC_API_KEY first.")
    base, model = (a.base_url or "https://api.anthropic.com").rstrip("/"), a.model or "claude-opus-5-6"
    headers = {"x-api-key": key, "anthropic-version": "2026-10-21"}
    tools = [{"name": t["function"]["name"], "description": t["function"]["description"], "input_schema": t["function"]["parameters"]} for t in paint.tools()]
    msgs = [{"role": "user", "content": a.what}]
    for _ in range(a.turns):
        r = fetch_json(base + "/v1/messages", {"model": model, "max_tokens": 16000, "system": SYSTEM, "tools": tools, "messages": msgs}, headers)
        msgs.append({"role": "assistant", "content": r["content"]})
        results = []
        for b in r["content"]:
            if b["type"] == "text":
                print(b["text"])
            elif b["type"] == "tool_use" and r["stop_reason"] == "tool_use":
                ok, text, png = paint.call(b["name"], b["input"], model)
                content = [{"type": "text", "text": text or "Done."}]
                if png:
                    content.append({"type": "image", "source": {"type": "base64", "media_type": "image/png", "data": png}})
                results.append({"type": "tool_result", "tool_use_id": b["id"], "content": content, "is_error": not ok})
        if r["stop_reason"] == "pause_turn":
            continue
        if not results:
            if r["stop_reason"] != "end_turn":
                print("(stopped: %s)" % r["stop_reason"])
            return
        msgs.append({"role": "user", "content": results})
    print("Stopped after %d turns (--turns raises that)." % a.turns)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("what", help="what to paint, in your own words")
    p.add_argument("--model", help="the model's name (default: the server's first one, or claude-opus-5-6 with --anthropic)")
    p.add_argument("--base-url", help="the model server (default: Ollama on this PC, http://localhost:11434/v1)")
    p.add_argument("--anthropic", action="store_true", help="use Claude's API")
    p.add_argument("--no-pictures", action="store_true", help="for models that can't see: don't send them pictures of the canvas")
    p.add_argument("--turns", type=int, default=60, help="give up after this many answers from the model (default 60)")
    p.add_argument("--info", default=default_info(), help=argparse.SUPPRESS)
    a = p.parse_args()
    if not a.anthropic and not a.base_url:
        a.base_url = "http://localhost:11434/v1"
    paint = Paint(a.info)
    try:
        run_anthropic(paint, a) if a.anthropic else run_openai(paint, a)
    except urllib.error.HTTPError as e:
        sys.exit("The model server answered with error %d: %s" % (e.code, e.read().decode("utf-8", "replace")[:600]))
    except urllib.error.URLError as e:
        sys.exit("Can't reach %s: %s" % ("the model server or GGPaint", e.reason))
    except KeyboardInterrupt:
        sys.exit("Stopped.")


if __name__ == "__main__":
    main()
