#include "qcommon/base.h"
#include "qcommon/srgb.h"
#include "game/g_local.h"

static void Spawn( edict_t * ent, const spawn_temp_t * st ) {
	ent->s.svflags &= ~SVF_NOCLIENT;
	ent->s.type = ET_DECAL;
	GClip_LinkEntity( ent );
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	const SyncEntityState & s = ent->current;
	cl->DrawDecal( s.origin, EulerDegrees3ToQuaternion( s.angles ), s.scale.x, s.material, sRGBToLinear( s.color ) );
}

REGISTER_ENTITY( .type = ET_DECAL, .classname = "decal", .spawn = Spawn, .lerp = EntityDoesntMove, .draw = Draw );
