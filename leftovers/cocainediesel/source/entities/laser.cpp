#include "qcommon/base.h"
#include "game/g_local.h"

static void Think( edict_t *self ) {
	trace_t tr;
	Vec3 point;
	Vec3 last_movedir;

	// our lifetime has expired
	if( self->delay != Time { } && self->wait < level.time ) {
		if( self->r.owner && self->r.owner->use ) {
			G_CallUse( self->r.owner, self, self->activator );
		}

		G_FreeEdict( self );
		return;
	}

	if( self->enemy ) {
		last_movedir = self->moveinfo.movedir;

		MinMax3 bounds = EntityBounds( ServerCollisionModelStorage(), &self->enemy->s );
		point = self->enemy->s.origin + Center( bounds );
		self->moveinfo.movedir = point - self->s.origin;
		self->moveinfo.movedir = Normalize( self->moveinfo.movedir );
		if( self->moveinfo.movedir != last_movedir ) {
			self->spawnflags |= 0x80000000;
		}
	}

	const edict_t * ignore = self;
	Vec3 start = self->s.origin;
	Vec3 end = start + self->moveinfo.movedir * 2048.0f;
	while( true ) {
		tr = G_Trace( start, MinMax3( 0.0f ), end, ignore, SolidMask_Shot );
		if( tr.HitNothing() ) {
			break;
		}

		// hurt it if we can
		if( game.edicts[tr.ent].takedamage ) {
			if( game.edicts[tr.ent].r.client && self->activator->r.client ) {
				if( game.edicts[tr.ent].s.team != self->activator->s.team ) {
					G_Damage( &game.edicts[tr.ent], self, self->activator, self->moveinfo.movedir, self->moveinfo.movedir, tr.endpos, 5, 0, 0, WorldDamage_Laser );
				}
			} else {
				G_Damage( &game.edicts[tr.ent], self, self->activator, self->moveinfo.movedir, self->moveinfo.movedir, tr.endpos, 5, 0, 0, WorldDamage_Laser );
			}
		}

		// if we hit something that's not a monster or player or is immune to lasers, we're done
		if( !game.edicts[tr.ent].r.client ) {
			if( self->spawnflags & 0x80000000 ) {
				self->spawnflags &= ~0x80000000;
				// G_SpawnEvent( EV_LASER_SPARKS, DirToU64( tr.plane.normal ), &tr.endpos );
			}
			break;
		}

		ignore = &game.edicts[tr.ent];
		start = tr.endpos;
	}

	self->s.origin2 = tr.endpos;

	MinMax3 bounds = MinMax3::Empty();
	constexpr Vec3 size = Vec3( 8.0f );
	bounds = Union( bounds, self->s.origin - size );
	bounds = Union( bounds, self->s.origin + size );
	bounds = Union( bounds, self->s.origin2 - size );
	bounds = Union( bounds, self->s.origin2 + size );

	self->s.override_collision_model = CollisionModelAABB( bounds );

	GClip_LinkEntity( self );

	self->nextThink = NextTick();
}

static void TurnOn( edict_t *self ) {
	if( !self->activator ) {
		self->activator = self;
	}
	self->spawnflags |= 0x80000001;
	self->s.svflags &= ~SVF_NOCLIENT;
	self->wait = level.time + self->delay;
	Think( self );
}

static void TurnOff( edict_t *self ) {
	self->spawnflags &= ~1;
	self->s.svflags |= SVF_NOCLIENT;
	self->nextThink = { };
}

static void Use( edict_t *self, edict_t *other, edict_t *activator ) {
	self->activator = activator;
	if( self->spawnflags & 1 ) {
		TurnOff( self );
	} else {
		TurnOn( self );
	}
}

static void Start( edict_t *self ) {
	self->movetype = MOVETYPE_NONE;
	self->s.solidity = Solid_NotSolid;
	self->s.type = ET_LASER;
	self->s.svflags = EntityFlags( 0 );
	self->s.sound = "sounds/gladiator/laser_hum";

	if( !self->enemy ) {
		if( self->target != EMPTY_HASH ) {
			edict_t * target = G_Find( NULL, &edict_t::name, self->target );
			if( !target ) {
				Com_GGPrint( "{} at {}: {} is a bad target", self->classname, self->s.origin, self->target );
			}
			self->enemy = target;
		} else {
			G_SetMovedir( &self->s.angles, &self->moveinfo.movedir );
		}
	}
	self->use = Use;
	self->think = Think;

	if( !self->dmg ) {
		self->dmg = 1;
	}

	if( self->spawnflags & 1 ) {
		TurnOn( self );
	} else {
		TurnOff( self );
	}
}

static void Spawn( edict_t * ent, const spawn_temp_t * st ) {
	// let everything else get spawned before we start firing
	ent->think = Start;
	ent->nextThink = NextTick();
	ent->count = WorldDamage_Laser;
	ent->s.radius = st->size > 0 ? st->size : 8;
}

static void LerpLaser( ClientEntity * ent, const EntityClient * cl ) {
	ent->interpolated.origin = Lerp( ent->prev.origin, cl->lerp_frac, ent->current.origin );
	ent->interpolated.origin2 = Lerp( ent->prev.origin2, cl->lerp_frac, ent->current.origin2 );
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	Vec3 start = ent->interpolated.origin;
	Vec3 end = ent->interpolated.origin2;
	cl->DrawBeam( start, end, ent->current.radius, Vec4( 1.0f ), "entities/laser/laser" );
	cl->LoopSoundAlongLine( ent, start, end );
}

REGISTER_ENTITY( .type = ET_LASER, .classname = "target_laser", .spawn = Spawn, .lerp = LerpLaser, .draw = Draw );
