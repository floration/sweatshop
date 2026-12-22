#include "qcommon/base.h"
#include "qcommon/srgb.h"
#include "game/g_local.h"

static void Spawn( edict_t * ent, const spawn_temp_t * st ) {
	ent->s.svflags &= ~SVF_NOCLIENT;
	ent->s.type = ET_LIGHT;
	GClip_LinkEntity( ent );
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	cl->DrawLight( ent->current.origin, sRGBToLinear( ent->current.color.rgb() ), ent->current.radius );
}

REGISTER_ENTITY( .type = ET_LIGHT, .classname = "light", .spawn = Spawn, .lerp = EntityDoesntMove, .draw = Draw );
