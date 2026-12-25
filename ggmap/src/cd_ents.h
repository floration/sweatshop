// cd_ents.h - the Cocaine Diesel entity list, and a reader for Radiant .ent files (the XML kind that TrenchBroom and NetRadiant use)
#pragma once

// Same classes and keys as base/dev/trenchbroom/entities.ent of github.com/mikejsavage/cocainediesel (the file goochie sent is the
// same one), plus path_corner, func_rotating and post_match_camera, which its game code knows too. That repository is the only
// reference, no fork: the texts are ours, checked against what its source/game really does with each key.
static const char* const CD_ENT = R"ENT(<classes>
<group name="worldspawn" color="0 0 0">The world
  <string key="gametype" name="Gametype">gladiator makes this a gladiator map. Empty is a bomb map</string>
  <boolean key="randomize_arena" name="Random arenas">Only for the map that picks gladiator arenas</boolean>
  <color key="outline_color" name="Outline color">Red green blue 0-255, or #hex</color>
</group>
<point name="spawn_gladiator" color="0 0.2 1" box="-16 -16 -24 16 16 40">Gladiator start. The game drops it to the floor
  <angle key="angle" name="Direction">Where the player looks</angle>
</point>
<point name="spawn_bomb_attacking" color="0 0.2 1" box="-16 -16 -24 16 16 40">Attackers start here, and so does the bomb
  <angle key="angle" name="Direction">Where the player looks</angle>
</point>
<point name="spawn_bomb_defending" color="1 0.1 0.25" box="-16 -16 -24 16 16 40">Defenders start here
  <angle key="angle" name="Direction">Where the player looks</angle>
</point>
<point name="bomb_site" color=".5 .5 .5" box="-8 -8 -8 8 8 8">A bomb site. Its plant_area points here
  <targetname key="targetname" name="Name">The plant_area's target is this name</targetname>
  <targetname key="deadcam" name="Dead camera">Name of the deadcam that dead players look through</targetname>
</point>
<group name="plant_area" color=".5 .5 0">Where the bomb can be planted
  <target key="target" name="Target">Name of a bomb_site</target>
</group>
<point name="misc_capture_area_indicator" color=".5 .5 .5" box="-8 -8 -8 8 8 8">The old name of bomb_site. The game still takes it, carfentanil uses it
  <targetname key="targetname" name="Name">The trigger_capture_area's target is this name</targetname>
  <targetname key="deadcam" name="Dead camera">Name of the deadcam that dead players look through</targetname>
</point>
<group name="trigger_capture_area" color=".5 .5 0">The old name of plant_area. The game still takes it
  <target key="target" name="Target">Name of a misc_capture_area_indicator or bomb_site</target>
</group>
<point name="deadcam" color="0.5 0.5 0.5" box="-4 -8 -4 4 14 4">Dead players look through this
  <targetname key="targetname" name="Name">The bomb_site's deadcam key is this name</targetname>
  <angles key="angles" name="Pitch yaw roll">Where it looks</angles>
</point>
<point name="post_match_camera" color="0.5 0.5 0.5" box="-4 -8 -4 4 14 4">What everybody sees after the match. Without one the game picks any deadcam
  <angles key="angles" name="Pitch yaw roll">Where it looks</angles>
</point>
<point name="jumppad" color="0 .5 0" box="-32 -32 0 32 32 24">A jump pad. Give it a target_position, or a power
  <target key="target" name="Target">Name of the target_position at the top of the jump</target>
  <angles key="angles" name="Pitch yaw roll">How the pad lies</angles>
  <real key="power" name="Power">Strength without a target. 512 when empty</real>
  <flag key="PAINKILLER" name="Keep speed" bit="0">The player keeps the sideways speed</flag>
</point>
<group name="trigger_push" color=".5 .5 .5">Jump pad made of a brush. Needs a target_position
  <target key="target" name="Target">Name of the target_position at the top of the jump</target>
  <sound key="noise" name="Sound">Instead of the usual one. silent for none</sound>
  <flag key="PAINKILLER" name="Keep speed" bit="0">The player keeps the sideways speed</flag>
</group>
<point name="target_position" color="0 .5 0" box="-8 -8 -8 8 8 8">Something to aim at. Put it at the highest point of a jump
  <targetname key="targetname" name="Name">What points here uses this name</targetname>
</point>
<group name="trigger_hurt" color=".5 .5 .5">Hurts everybody inside
  <integer key="dmg" name="Damage">Points each time. 5 when empty</integer>
  <real key="wait" name="Repeat">Milliseconds between hits. 100 when empty</real>
  <sound key="noise" name="Sound">silent for none</sound>
  <flag key="START_OFF" name="Starts off" bit="0">Has to be triggered first, which only works with Toggle on</flag>
  <flag key="TOGGLE" name="Toggle" bit="1">Can be switched on and off</flag>
  <flag key="SILENT" name="Silent" bit="2">No sizzling</flag>
  <flag key="NO_PROTECTION" name="No protection" bit="3">Hurts protected players too</flag>
  <flag key="SLOW" name="Slow" bit="4">Always every 100 milliseconds, whatever Repeat says</flag>
  <flag key="KILL" name="Kills" bit="5">Dead at once</flag>
  <flag key="FALL" name="Fall" bit="6">For pits</flag>
</group>
<group name="func_door" color="0 .4 1">Sliding door. Opens when somebody comes near, or when triggered
  <direction key="angle" name="Direction">Way it opens, as a compass angle. For up set angles to -90 0 0</direction>
  <angles key="angles" name="Pitch yaw roll">Way it opens. -90 0 0 is up, 90 0 0 is down</angles>
  <target key="target" name="Target">Triggers everything with this name when it opens</target>
  <targetname key="targetname" name="Name">With a name it only opens when triggered</targetname>
  <real key="speed" name="Speed">Units per second. 1500 when empty</real>
  <real key="wait" name="Stay open">Milliseconds before it closes. 2000 when empty, -1 stays open</real>
  <real key="lip" name="Lip">How much stays visible. 8 when empty</real>
  <flag key="START_OPEN" name="Starts open" bit="0">Works the other way around</flag>
  <flag key="CRUSHER" name="Crusher" bit="2">Does not turn back when something is in the way</flag>
</group>
<group name="func_train" color="0 .4 1">Moves along path_corner entities
  <target key="target" name="Target">Name of the first path_corner, where it also starts</target>
  <targetname key="targetname" name="Name">With a name it waits until triggered</targetname>
  <real key="speed" name="Speed">Units per second. 100 when empty</real>
  <flag key="START_ON" name="Starts on" bit="0">Moves from the start</flag>
  <flag key="TOGGLE" name="Toggle" bit="1">Can be stopped again</flag>
  <flag key="BLOCK_STOPS" name="Harmless" bit="2">Does not hurt what is in the way</flag>
</group>
<point name="path_corner" color="0 .5 0" box="-8 -8 -8 8 8 8">A stop on the way of a func_train
  <targetname key="targetname" name="Name">Has to have one</targetname>
  <target key="target" name="Target">Name of the next path_corner</target>
  <real key="wait" name="Wait">Milliseconds the train stops here</real>
  <flag key="TELEPORT" name="Teleport" bit="0">The train jumps here</flag>
</point>
<group name="func_rotating" color="0 .4 1">Turns all the time
  <targetname key="targetname" name="Name">To switch it on and off</targetname>
  <real key="speed" name="Speed">100 when empty</real>
  <integer key="dmg" name="Damage">2 when empty</integer>
  <flag key="START_OFF" name="Starts off" bit="0">Waits until triggered</flag>
  <flag key="REVERSE" name="Reverse" bit="1">Turns the other way</flag>
  <flag key="ROLL" name="Roll" bit="2">Rolls over sideways instead of turning like a carousel</flag>
  <flag key="PITCH" name="Pitch" bit="3">Tips over forward instead of turning like a carousel</flag>
  <flag key="TOUCH_PAIN" name="Hurts" bit="4">Hurts whoever touches it while it turns</flag>
</group>
<group name="window" color=".5 .5 .5">Glass that breaks when it is shot</group>
<group name="func_group" color="0 .4375 .7">Only keeps brushes together in the editor. The game sees them as part of the world</group>
<point name="light" color="1 1 1" box="-4 -4 -4 4 4 4">A light
  <color key="color" name="Color" value="255 255 255">Red green blue 0-255, or #hex</color>
  <real key="intensity" name="Intensity" value="10000">A rocket explosion is 1000000, a bullet hit 500</real>
</point>
<point name="model" color="1 .5 .25" box="-16 -16 -16 16 16 16">A model out of the game folder
  <model key="model" name="Model">Like models/map/barrel.glb</model>
  <angles key="angles" name="Pitch yaw roll" value="0 0 0">How it stands</angles>
  <real key="modelscale" name="Size" value="1">1 is as it was made</real>
  <real3 key="modelscale_vec" name="Size x y z">Three sizes. Counts instead of Size when it comes later</real3>
  <color key="color" name="Color" value="255 255 255 255">Red green blue alpha 0-255, or #hex</color>
</point>
<point name="misc_model" color="1 .5 .25" box="-16 -16 -16 16 16 16">The same as model, under the name Radiant insists on
  <model key="model" name="Model">Like models/map/barrel.glb</model>
  <angles key="angles" name="Pitch yaw roll" value="0 0 0">How it stands</angles>
  <real key="modelscale" name="Size" value="1">1 is as it was made</real>
  <real3 key="modelscale_vec" name="Size x y z">Three sizes. Counts instead of Size when it comes later</real3>
  <color key="color" name="Color" value="255 255 255 255">Red green blue alpha 0-255, or #hex</color>
</point>
<point name="decal" color="1 0 0" box="-8 -8 0 8 8 16">A picture on a wall or floor
  <texture key="material" name="Material">Name of the material</texture>
  <angles key="angles" name="Pitch yaw roll">How it lies</angles>
  <real key="modelscale" name="Radius" value="16">In units. Decals only know one size, not three</real>
  <color key="color" name="Color" value="255 255 255 255">Red green blue alpha 0-255, or #hex</color>
</point>
<point name="spike" color="1 0 0" box="-16 -16 -16 16 16 16">One spike that shoots out when touched
  <angles key="angles" name="Pitch yaw roll">Way it points</angles>
  <flag key="ALWAYS_EXTENDED" name="Always out" bit="0">Never goes back in</flag>
</point>
<point name="spikes" color="1 0 0" box="-16 -16 -16 16 16 16">A field of spikes, 128 units wide
  <angles key="angles" name="Pitch yaw roll">Way they point</angles>
  <flag key="ALWAYS_EXTENDED" name="Always out" bit="0">Never goes back in</flag>
</point>
<point name="target_laser" color="0 0.5 0" box="-8 -8 -8 8 8 8">A laser that hurts
  <target key="target" name="Target">Name of a target_position to aim at</target>
  <targetname key="targetname" name="Name">To switch it on and off</targetname>
  <angles key="angles" name="Pitch yaw roll">Way it points without a target</angles>
  <real key="size" name="Width">8 when empty</real>
  <color key="rgba" name="Color">In the game's own list, but the game does not read it: lasers are always white</color>
  <flag key="START_ON" name="Starts on" bit="0">On from the start</flag>
</point>
<point name="shooter" color="1 0 0" box="-8 -8 -8 8 8 8">Fires a weapon every two seconds
  <angles key="angles" name="Pitch yaw roll">Way it shoots</angles>
  <string key="weapon" name="Weapon">Short name of the weapon, like bazooka. In the game's own list, but the original game does not read it yet, so nothing is fired</string>
</point>
<point name="speaker_wall" color="1 1 0" box="-32 -32 -16 32 32 16">A speaker. Put the middle on the wall
  <angles key="angles" name="Pitch yaw roll">Way it points</angles>
</point>
<point name="cinematic_mapname" color="1 1 1" box="0 -1 0 1824 1 256">The name of the map in huge letters
  <angles key="angles" name="Pitch yaw roll">How it stands</angles>
</point>
</classes>)ENT";

static std::vector<EntClass> parseEnt(const std::string& s) {
    std::vector<EntClass> out; bool open = false; int key = -1; size_t p = 0;
    auto plain = [](std::string t) { for (auto& r : { std::make_pair("&quot;", '"'), std::make_pair("&apos;", '\''), std::make_pair("&lt;", '<'), std::make_pair("&gt;", '>'), std::make_pair("&amp;", '&') }) for (size_t q; (q = t.find(r.first)) != std::string::npos;) t.replace(q, strlen(r.first), 1, r.second); std::string o; for (char c : t) { if ((u8)c <= 32) { if (!o.empty() && o.back() != ' ') o += ' '; } else o += c; } while (!o.empty() && o.back() == ' ') o.pop_back(); return o; };
    while (p < s.size()) {
        size_t a = s.find('<', p); if (a == std::string::npos) break;
        if (open && a > p) { std::string t = plain(s.substr(p, a - p)); if (!t.empty()) { std::string& d = key >= 0 ? out.back().keys[key].desc : out.back().desc; d += (d.empty() ? "" : " ") + t; } }
        if (s.compare(a, 4, "<!--") == 0) { size_t e = s.find("-->", a); if (e == std::string::npos) break; p = e + 3; continue; }
        size_t e = a + 1; char q = 0; while (e < s.size() && (q || s[e] != '>')) { if (q) { if (s[e] == q) q = 0; } else if (s[e] == '"' || s[e] == '\'') q = s[e]; e++; } if (e >= s.size()) break; std::string t = s.substr(a + 1, e - a - 1); p = e + 1;
        if (t.empty() || t[0] == '?' || t[0] == '!') continue; bool closed = t.back() == '/'; if (closed) t.pop_back(); size_t ne = t.find_first_of(" \t\r\n"); std::string tag = lower(t.substr(0, ne));
        if (tag[0] == '/') { if (tag == "/point" || tag == "/group") open = false; key = -1; continue; }
        std::map<std::string, std::string> at; for (size_t k = ne; k < t.size();) { while (k < t.size() && (u8)t[k] <= 32) k++; size_t eq = t.find('=', k); if (eq == std::string::npos) break; std::string n = plain(t.substr(k, eq - k)); size_t b = t.find_first_of("\"'", eq); if (b == std::string::npos) break; size_t z = t.find(t[b], b + 1); if (z == std::string::npos) break; at[n] = plain(t.substr(b + 1, z - b - 1)); k = z + 1; }
        if (tag == "point" || tag == "group") {
            EntClass c; c.name = at["name"]; c.point = tag == "point"; c.model = slashes(at["model"]); double v[6]; if (sscanf(at["color"].c_str(), "%lf %lf %lf", v, v + 1, v + 2) == 3) { u32 r = 0; for (int i = 0; i < 3; i++) r = r << 8 | (u32)(std::max(0., std::min(1., v[i])) * 255 + .5); c.col = r; }
            if (sscanf(at["box"].c_str(), "%lf %lf %lf %lf %lf %lf", v, v + 1, v + 2, v + 3, v + 4, v + 5) == 6) { c.mn = V3(v[0], v[1], v[2]); c.mx = V3(v[3], v[4], v[5]); } out.push_back(c); open = !closed; key = -1; continue;
        }
        if (!open || at["key"].empty()) continue; EntKey k; k.key = at["key"]; k.label = at["name"]; k.def = at["value"]; if (tag == "flag") k.bit = std::max(0, std::min(31, atoi(at["bit"].c_str()))); out.back().keys.push_back(k); key = closed ? -1 : (int)out.back().keys.size() - 1;
    }
    // What a freshly placed entity gets. Not the three sizes, they would win over the single one, and not the stand-in models.
    std::vector<EntClass> r; for (auto& c : out) { if (c.name.empty()) continue; if (c.point) for (auto& k : c.keys) { if (k.bit >= 0 || k.key == "modelscale_vec" || k.key == "model") continue; if (!k.def.empty()) c.def.push_back({ k.key, k.def }); else if (k.key == "angle") c.def.push_back({ "angle", "0" }); else if (k.key == "angles") c.def.push_back({ "angles", "0 0 0" }); } r.push_back(c); } return r;
}
