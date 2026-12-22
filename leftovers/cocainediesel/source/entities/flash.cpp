#include "qcommon/base.h"
#include "entities/projectile.h"

static void ExplodeFlash( edict_t * grenade ) {
	const GadgetDef * def = GetGadgetDef( Gadget_Flash );
	constexpr float flash_distance = 2000.0f;

	SpawnFX( grenade, NONE, "loadout/flash/explode", "loadout/flash/explode" );

	int touch[ MAX_EDICTS ];
	int numtouch = GClip_FindInRadius4D( grenade->s.origin, def->splash_radius + playerbox_stand_viewheight, touch, ARRAY_COUNT( touch ), grenade->timeDelta );

	for( int i = 0; i < numtouch; i++ ) {
		edict_t * other = &game.edicts[ touch[ i ] ];
		if( other->s.type != ET_PLAYER )
			continue;

		SyncPlayerState * ps = &other->r.client->ps;
		Vec3 eye = other->s.origin + Vec3( 0.0f, 0.0f, ps->viewheight );

		trace_t grenade_to_eye = G_Trace4D( grenade->s.origin, MinMax3( 0.0f ), eye, grenade, SolidMask_AnySolid, grenade->timeDelta );
		if( grenade_to_eye.fraction == 1.0f ) {
			float distance = Length( eye - grenade->s.origin );
			u16 distance_flash = Lerp( 0_u16, Unlerp01( flash_distance, distance, float( def->min_damage ) ), U16_MAX );

			Vec3 forward;
			AngleVectors( ps->viewangles, &forward, NULL, NULL );
			float theta = Dot( SafeNormalize( grenade->s.origin - eye ), forward );
			float angle_scale = Lerp( 0.25f, Unlerp( -1.0f, theta, 1.0f ), 1.0f );

			ps->flashed = Min2( u32( ps->flashed ) + u32( distance_flash * angle_scale ), u32( U16_MAX ) );
			if( other->s.team == grenade->s.team ) {
				ps->flashed *= 0.25;
			}
		}
	}

	G_RadiusKnockback( def->knockback, def->min_knockback, def->splash_radius, grenade, grenade->s.origin, NONE, 0 );

	G_FreeEdict( grenade );
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( CanHit( ent, other ) && other->takedamage ) {
		G_Damage( other, ent, ent->r.owner, ent->velocity, ent->velocity, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, Gadget_Flash );
		ExplodeFlash( ent );
	}
}

static void Throw( const Shot & shot ) {
	const GadgetDef * def = GetGadgetDef( Gadget_Flash );

	ProjectileStats stats = GadgetProjectileStats( Gadget_Flash );
	stats.speed = shot.dead ? 1 : Lerp( def->min_speed, Unlerp01( u64( 0 ), shot.charge_time, u64( def->cook_time ) ), def->speed );

	edict_t * grenade = FireProjectile( shot, stats );
	grenade->s.type = ET_FLASH;
	grenade->classname = "flash";
	grenade->s.model = "loadout/flash/projectile";
	grenade->movetype = MOVETYPE_BOUNCE;
	grenade->avelocity = EulerDegrees3( 360.0f, 0.0f, 0.0f );
	grenade->touch = Touch;
	grenade->think = ExplodeFlash;
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	DrawProjectile( ent, cl, { .trail = "loadout/flash/trail", .light = 6400.0f } );
}

REGISTER_GADGET( Gadget_Flash, Throw );
REGISTER_ENTITY( .type = ET_FLASH, .extrapolate = true, .draw = Draw );
