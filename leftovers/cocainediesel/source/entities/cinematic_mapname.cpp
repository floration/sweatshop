#include "qcommon/base.h"
#include "game/g_local.h"

// the big map name you see in the intro

static void Spawn( edict_t * mapname, const spawn_temp_t * st ) {
	mapname->s.svflags &= ~SVF_NOCLIENT;
	mapname->s.solidity = Solid_NotSolid;
	mapname->s.type = ET_CINEMATIC_MAPNAME;
	GClip_LinkEntity( mapname );
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	cl->DrawText3D( cl->map_name, 256.0f, ent->current.origin, ent->current.angles, Vec4( 1.0f ) );
}

REGISTER_ENTITY( .type = ET_CINEMATIC_MAPNAME, .classname = "cinematic_mapname", .spawn = Spawn, .draw = Draw );
