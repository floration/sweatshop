// aitools.h - what an AI can ask of the program: the list of tools, and the Model Context Protocol they are offered by. Nothing in here
// touches the program itself, because "ggscapes.exe --mcp" uses it too, without a window: see ai.h.
#pragma once
#include "json.h"

struct AiTool {
    const char *name, *about, *par; // par: name|type|about; ... A ! after the type: it has to be there
    bool looks;                     // it changes nothing
};
// s text, n number, i whole number, b yes or no, p list of [x, z] or [x, y], o object, a list of objects, e:a,b,c one of these
static const AiTool AI_TOOLS[] = {
    { "state", "What is on show right now: the land, seed, layout, style, sky, camera, chosen tool, open list, whether it is still growing. Start here.", "", true },
    { "screenshot", "A picture of the window as it is now, after waiting until the land has grown. Positions in it are the x, y that click, drag and scroll take.", "panels|b|false: only the view, without panels (then its positions cannot be clicked);wait|b|false: do not wait until it has grown", true },
    { "controls", "Lists the buttons, sliders, switches, colors, text lines, cards and node handles there are right now, with ids, values and ranges, also those scrolled out of sight. This is how to find the id for click and set. Each tab, tool and chosen node brings its own controls.", "find|s|only those with this in their id, name, section or value;kind|s|only this kind: button, slider, switch, color, text, card, item, node, handle, area;words|b|true: also all other text on the panels;from|i|skip so many", true },
    { "click", "Clicks a control by id or name (it is scrolled into sight first), or any place x, y of the screenshot. This presses any button in the program.", "target|s|id or name of a control;x|n|or a place;y|n|;button|e:left,right,middle|right on a slider or color: back to its default. Right on the node board: menus;double|b|a double click;shift|b|;ctrl|b|", false },
    { "set", "Gives any control a value: a slider a number or the name of a choice, a switch on or off, a text line text, a color #rrggbb. On a button that opens a list it opens it and takes the item with that name. 'default' puts a slider or color back.", "target|s!|id or name of a control;value|s!|", false },
    { "drag", "Holds a mouse button down from one place to another, or along several points: turns the camera, draws with the brush tools, drags nodes and wires (from out:3 to in:5.0), dots and handles.", "from|s|a control to start at;to|s|a control to end at;points|p|or places [x, y] of the screenshot;button|e:left,right,middle|left turns the camera, right looks around, middle shifts it;shift|b|;ctrl|b|;seconds|n|how long it takes", false },
    { "scroll", "Turns the mouse wheel over a place or control. In the view it moves closer (positive) or away.", "amount|n!|steps, positive is up or closer;target|s|;x|n|;y|n|", false },
    { "key", "Presses a key or a combination like ctrl+z, delete, tab, f, g, or holds one down for some seconds: w a s d q e fly or walk, shift makes it faster.", "keys|s!|for example ctrl+shift+z, w, shift+w, escape;seconds|n|hold it for so long", false },
    { "type", "Types into the text line or list that is open.", "text|s!|;enter|b|press Enter afterwards", false },
    { "catalog", "The names of everything the catalog has: whole lands, skies, objects, styles, and what was saved.", "what|e:lands,skies,objects,styles,saved!|;find|s|only names with this in them", true },
    { "show", "Opens something from the catalog by its name: a land, a sky over the land, an object by itself, a style over what is on show, or a saved one.", "what|e:lands,skies,objects,styles,saved!|;name|s!|a name as catalog gives it", false },
    { "camera", "Flies the camera to look at a point of the land. The tile is 512 by 512 meters, x is east, z is south. What is left out stays.", "x|n|;z|n|;y|n|height of that point, or on the ground there if left out;yaw|n|degrees, 0 looks north, 90 east;pitch|n|degrees, negative looks down;distance|n|meters from the point;frame|b|true: the usual view of the whole thing", false },
    { "ground", "Height of the ground and the water at x, z in meters, or what point of the land lies under px, py of the screenshot.", "x|n|;z|n|;px|n|;py|n|", true },
    { "nodes", "Reads the graph of nodes that grows the land: every node with its number, type, inputs and the parameters that are not at their default.", "", true },
    { "node_types", "The kinds of nodes there are, with what they do. With a type: its inputs and parameters with ranges.", "find|s|only those with this in the name or description;type|s|one or several ids, separated by commas: all about them", true },
    { "node_add", "Adds a node to the graph and says its number.", "type|s!|id from node_types;params|o|parameter names and values;what|s|for nodes that place things, roads, skies, formulas: which one;into|s|;label|s|a name of its own;in|o|input name or number: number of the node that feeds it", false },
    { "node_set", "Changes parameters of a node.", "node|i!|;params|o|names and values. dots: [[x, z], ...] for spots, lines and roads;what|s|;into|s|;label|s|;on|b|false switches it off", false },
    { "node_connect", "Runs a wire from the output of one node into an input of another.", "from|i!|;to|i!|;input|s|name or number of the input, or the first that fits if left out", false },
    { "node_remove", "Deletes a node, or with input only pulls out the wire that goes in there. The numbers of later nodes move down by one.", "node|i!|;input|s|", false },
    { "graph_write", "Replaces the whole graph with a new one, node by node, so that a new land grows from it. One node has to be of type world: its first input is the height of the ground. Read node_types for the types you use first.", "nodes|a!|list of {type, params, what, into, label, in: {input name or number: index in this list}}", false },
    { "place", "Puts an object on the ground at each of the points.", "item|s!|a name from catalog objects;at|p!|points [x, z] in meters, 0 to 512;size|n|1 is its own size;turn|n|degrees, or any way if left out;vary|n|sizes differ by, 0 to 0.9", false },
    { "brush", "Shapes or paints the ground along a path.", "tool|e:raise,lower,smooth,flatten,paint,clear,restore!|clear takes things away, restore brings back what was there;path|p!|points [x, z] in meters;radius|n|meters, 2 to 120;strength|n|0 to 1;soft|n|0 to 1;seconds|n|how long it is held; longer does more;color|s|#rrggbb for paint", false },
    { "road", "Builds a road, path or power line through the points. It finds its own way round hills.", "points|p!|two or more [x, z] in meters;kind|s|for example country road. catalog objects lists them", false },
    { "undo", "Takes back the last steps. A negative number does them again.", "steps|i|1 if left out", false },
    { "save", "Saves what is on show, so that it is in the catalog under saved.", "name|s|", false },
    { "export", "Writes a file into the exports folder: a .glb model, .vox blocks, the sky, a set sky for the catalog, a cubemap, height maps, or a picture.", "what|e:model,blocks,sky,set sky,cubemap,height maps,picture!|", false },
    { "drop", "Drops a file of this PC onto the window: an .hdr panorama becomes a sky in the catalog and is put over the land.", "path|s!|the whole path of the file", false },
    { "wait", "Waits until everything has grown and is on show.", "seconds|n|at most so long, 60 if left out", true },
    { "say", "Shows a line to the person who is watching: what you are about to do, or what you think of it.", "text|s!|", true },
};
static const int AI_N = sizeof AI_TOOLS / sizeof *AI_TOOLS;
static const char* const AI_HOW =
    "ggscapes grows landscapes, skies and objects, and you work it together with a person who watches every step in its window. "
    "Begin with state. catalog and show open ready-made things; set and click work any control (find ids with controls); camera, place, brush and road work on the land in meters: "
    "one tile is 512 by 512 m, x east, z south, y up, and the middle is 256, 256. Lands are grown from a graph of nodes: read it with nodes, look types up with node_types, build with node_add, node_set, node_connect or graph_write. "
    "Take a screenshot after changes that matter and judge it like an artist would. Everything can be undone. Give a short why with each step, it is shown to the person.";

static std::vector<std::string> aiSplit(const std::string& s, char c) {
    std::vector<std::string> o(1);
    for (char q : s)
        if (q == c) o.push_back("");
        else o.back() += q;
    return o;
}
static Json aiSchema(const AiTool& t) {
    Json props = Json::obj(), must = Json::arr();
    if (*t.par)
        for (const std::string& one : aiSplit(t.par, ';')) {
            std::vector<std::string> f = aiSplit(one, '|');
            f.resize(3);
            Json q = Json::obj();
            std::string ty = f[1];
            if (!ty.empty() && ty.back() == '!') ty.pop_back(), must.add(f[0]);
            const char c = ty.empty() ? 's' : ty[0];
            if (c == 'p') q.set("type", "array").set("items", Json::obj().set("type", "array").set("items", Json::obj().set("type", "number")));
            else if (c == 'a') q.set("type", "array").set("items", Json::obj().set("type", "object"));
            else q.set("type", c == 'n' ? "number" : c == 'i' ? "integer" : c == 'b' ? "boolean" : c == 'o' ? "object" : "string");
            if (c == 'e') {
                Json e = Json::arr();
                for (const std::string& v : aiSplit(ty.substr(2), ',')) e.add(v);
                q.set("enum", e);
            }
            if (!f[2].empty()) q.set("description", f[2]);
            props.set(f[0], q);
        }
    if (strcmp(t.name, "say")) props.set("why", Json::obj().set("type", "string").set("description", "a few words for the person watching"));
    return Json::obj().set("type", "object").set("properties", props).set("required", must);
}
static const AiTool* aiTool(const std::string& name) {
    for (const AiTool& t : AI_TOOLS)
        if (name == t.name) return &t;
    return 0;
}
static Json aiFunctions() { // the way OpenAI, Ollama, LM Studio and llama.cpp want them
    Json o = Json::arr();
    for (const AiTool& t : AI_TOOLS) o.add(Json::obj().set("type", "function").set("function", Json::obj().set("name", t.name).set("description", t.about).set("parameters", aiSchema(t))));
    return o;
}

// ---- MCP: JSON-RPC 2.0
static Json rpcError(const Json& id, int code, const std::string& say) { return Json::obj().set("jsonrpc", "2.0").set("id", id).set("error", Json::obj().set("code", code).set("message", say)); }
static Json rpcAnswer(const Json& id, const Json& r) { return Json::obj().set("jsonrpc", "2.0").set("id", id).set("result", r); }
static Json mcpText(const std::string& text, bool bad) { return Json::obj().set("content", Json::arr().add(Json::obj().set("type", "text").set("text", text))).set("isError", bad); }
// Answers everything but tools/call, which is left to whoever can do it. True: o is the answer, unless it is empty and there is none to give
static bool mcpAnswer(const Json& m, Json& o) {
    o = Json();
    const std::string how = m["method"].str();
    const bool wants = m.has("id");
    const Json& id = m["id"];
    if (how.empty()) { // an answer to something never asked
        if (!m.has("result") && !m.has("error")) o = rpcError(id, -32600, "not a request");
        return true;
    }
    if (!wants) return true;
    if (how == "initialize") {
        static const char* const V[] = { "2024-11-05", "2025-03-26", "2025-06-18", "2025-11-25" };
        std::string v = V[3];
        for (const char* q : V)
            if (m["params"]["protocolVersion"].str() == q) v = q;
        o = rpcAnswer(id, Json::obj().set("protocolVersion", v).set("capabilities", Json::obj().set("tools", Json::obj().set("listChanged", false))).set("serverInfo", Json::obj().set("name", "ggscapes").set("title", "ggscapes").set("version", "1.0")).set("instructions", AI_HOW));
    } else if (how == "ping") o = rpcAnswer(id, Json::obj());
    else if (how == "tools/list") {
        Json l = Json::arr();
        for (const AiTool& t : AI_TOOLS) l.add(Json::obj().set("name", t.name).set("description", t.about).set("inputSchema", aiSchema(t)).set("annotations", Json::obj().set("readOnlyHint", t.looks).set("openWorldHint", false)));
        o = rpcAnswer(id, Json::obj().set("tools", l));
    } else if (how == "resources/list") o = rpcAnswer(id, Json::obj().set("resources", Json::arr()));
    else if (how == "resources/templates/list") o = rpcAnswer(id, Json::obj().set("resourceTemplates", Json::arr()));
    else if (how == "prompts/list") o = rpcAnswer(id, Json::obj().set("prompts", Json::arr()));
    else if (how == "tools/call") {
        if (aiTool(m["params"]["name"].str())) return false;
        o = rpcError(id, -32602, "there is no tool called " + m["params"]["name"].str());
    } else o = rpcError(id, -32601, "no such method: " + how);
    return true;
}
