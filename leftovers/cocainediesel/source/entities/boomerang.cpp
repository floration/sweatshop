#include "qcommon/base.h"
#include "entities/projectile.h"

// cuts on the way out and on the way back. catching it gives you the ammo back

static void Catch( edict_t * owner ) {
	SyncPlayerState * ps = &owner->r.client->ps;
	for( WeaponSlot & slot : ps->weapons ) {
		if( slot.weapon == Weapon_Boomerang ) {
			slot.ammo = GetWeaponDefProperties( Weapon_Boomerang )->clip_size;
		}
	}

	// already got it, don't bother finishing the reload
	if( ps->weapon == Weapon_Boomerang && ps->weapon_state == WeaponState_Reloading ) {
		ps->weapon_state = WeaponState_Idle;
		ps->weapon_state_time = 0;
	}

	G_AddEvent( owner, EV_SOUND_ENT, StringHash( "loadout/boomerang/catch" ).hash, true );
}

static void Think( edict_t * ent ) {
	constexpr Time out_time = Milliseconds( 420 );
	constexpr float return_speed = 1500.0f;
	constexpr float catch_radius = 60.0f;

	edict_t * owner = ent->r.owner;
	bool owner_alive = owner->r.inuse && owner->r.client != NULL && !G_IsDead( owner ) && !G_ISGHOSTING( owner );
	if( level.time >= ent->timeout || ( ent->count != 0 && !owner_alive ) ) {
		SpawnFX( ent, NONE, "loadout/boomerang/hit", EMPTY_HASH );
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	Vec3 start = ent->s.origin;
	Vec3 * velocity = &ent->moveinfo.movedir;

	if( ent->count == 0 && level.time - ent->timeStamp > out_time ) {
		ent->count = 1;
	}

	if( ent->count != 0 ) {
		Vec3 to_owner = CenterOfMass( owner ) - start;
		*velocity += ( SafeNormalize( to_owner ) * return_speed - *velocity ) * Min2( 1.0f, 6.5f * FRAMETIME );
		if( Length( to_owner ) < catch_radius ) {
			Catch( owner );
			G_FreeEdict( ent );
			return;
		}
	}

	Vec3 end = start + *velocity * FRAMETIME;
	if( ent->count == 0 ) { // the trip back ignores walls so you always get it back
		trace_t trace = G_Trace( start, MinMax3( 3.0f ), end, ent, SolidMask_Opaque );
		if( trace.HitSomething() ) {
			end = trace.endpos;
			*velocity -= 1.9f * Dot( *velocity, trace.normal ) * trace.normal;
			ent->count = 1;
			ent->s.origin = end;
			SpawnFX( ent, trace.normal, "loadout/boomerang/hit", "loadout/boomerang/clang" );
		}
	}

	ent->s.origin = end;
	GClip_LinkEntity( ent );
	CutThroughPlayers( ent, start, end, 12.0f, Milliseconds( 400 ), "loadout/boomerang/hit" );
}

static void Fire( const Shot & shot ) {
	edict_t * boomerang = FireProjectile( shot, WeaponProjectileStats( shot ) );
	Vec3 dir, right;
	AngleVectors( shot.angles, &dir, &right, NULL );
	boomerang->moveinfo.movedir = dir * float( GetWeaponDefFire( Weapon_Boomerang, false )->speed );
	boomerang->s.type = ET_BOOMERANG;
	boomerang->classname = "boomerang";
	StopMoving( boomerang );
	boomerang->s.model = "loadout/boomerang/projectile";
	boomerang->s.sound = "loadout/boomerang/spin";
	boomerang->think = Think;
	boomerang->nextThink = NextTick();
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	Vec3 origin = ent->interpolated.origin;
	Vec4 color = cl->TeamColor( ent->current.team );
	float t = ToSeconds( cl->now );
	cl->DrawModelAt( "loadout/boomerang/projectile", Mat4Translation( origin ) * Mat4Rotation( EulerDegrees3( 12.0f, t * 1300.0f, 10.0f ) ), color );
	DrawProjectile( ent, cl, { .trail = "loadout/boomerang/trail", .trail_width = 18.0f, .light = 6000.0f, .model = false } );
}

REGISTER_WEAPON( Weapon_Boomerang, Fire );
REGISTER_ENTITY( .type = ET_BOOMERANG, .draw = Draw );
