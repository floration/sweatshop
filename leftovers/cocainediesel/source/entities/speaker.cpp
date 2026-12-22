#include "qcommon/base.h"
#include "game/g_local.h"

static void Spawn( edict_t * speaker, const spawn_temp_t * st ) {
	speaker->s.svflags &= ~SVF_NOCLIENT;
	speaker->s.solidity = Solid_NotSolid;
	speaker->s.model = "models/speakers/speaker_wall";
	speaker->s.type = ET_SPEAKER;
	GClip_LinkEntity( speaker );
}

static void Snapshot( ClientEntity * ent, const EntityClient * cl ) {
	cl->AnnounceFrom( ent );
}

REGISTER_ENTITY( .type = ET_SPEAKER, .classname = "speaker_wall", .spawn = Spawn, .snapshot = Snapshot, .draw = DrawEntityModelOnly );
