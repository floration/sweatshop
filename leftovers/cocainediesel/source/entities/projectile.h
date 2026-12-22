#pragma once

#include "game/g_local.h"
#include "entities/entity.h"

struct ProjectileStats {
	int min_damage;
	int max_damage;
	int min_knockback;
	int max_knockback;
	int speed;
	Time timeout;
	float gravity_scale;
	float restitution;
	Vec2 spread;
	int splash_radius;
	DamageType damage_type;
	bool fencebang;
};

ProjectileStats WeaponProjectileStats( const Shot & shot, bool spread = true );
ProjectileStats GadgetProjectileStats( GadgetType gadget );

edict_t * FireProjectile( const Shot & shot, const ProjectileStats & stats );
// goes in a straight line, the client gets told where it started and works the rest out by itself
edict_t * FireLinearProjectile( const Shot & shot, const ProjectileStats & stats );

bool CanHit( const edict_t * projectile, const edict_t * target );
bool IsLiveProjectile( const edict_t * ent );

void SpawnFX( const edict_t * ent, Optional< Vec3 > normal, StringHash vfx, StringHash sfx );
void Explode( edict_t * ent, edict_t * other, Optional< Vec3 > normal );
void ExplodeOnTouch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask );
void HitOrStickToWall( edict_t * ent, edict_t * other, DamageType weapon, StringHash player_fx, StringHash wall_fx );
// returns true when it runs out of bounces
bool BounceProjectile( edict_t * ent, edict_t * other, Vec3 normal, u32 max_bounces, StringHash hit_fx, StringHash bounce_fx );

// for projectiles you should be able to run into the side of. trace the whole tick
// after everyone has moved instead of only checking where the projectile ends up
void TouchSweptProjectile( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask );
void SweepProjectile( edict_t * ent );

bool IsLivingEnemy( const edict_t * attacker, const edict_t * target );
Vec3 CenterOfMass( const edict_t * ent );
bool HasLineOfSight( Vec3 start, const edict_t * target, const edict_t * ignore );

// whoever is closest to dir, min_cos is how wide to look
edict_t * FindEnemy( const edict_t * owner, Vec3 origin, Vec3 dir, float range, float min_cos );
edict_t * FindNearestEnemy( const edict_t * owner, Vec3 origin, float range );
bool TurnTowards( Vec3 * dir, Vec3 wish, float max_radians );

// gun can be NULL, otherwise the client starts the beam at the end of their gun
void SpawnBeam( Vec3 start, Vec3 end, const edict_t * gun, Team team, StringHash material, float width, Time duration );

Vec3 EyePosition( const edict_t * ent );
Vec3 AimDirection( const edict_t * ent );
bool IsHoldingFire( const edict_t * ent, WeaponType weapon );
int CountOwned( EntityType type, const edict_t * owner );
void RemoveOldest( EntityType type, const edict_t * owner, int max ); // so people can't cover the map in them

// for things that move by themselves and don't collide with players, needs movetype none. hits everyone
// it went through, but nobody more often than once per cooldown. returns how many
int CutThroughPlayers( edict_t * ent, Vec3 start, Vec3 end, float radius, Time cooldown, StringHash hit_fx );
void StopMoving( edict_t * ent );

struct ProjectileLook {
	StringHash trail = EMPTY_HASH;
	float trail_width = 16.0f;
	Optional< Vec4 > color = NONE; // team color if you don't set it
	float light = 0.0f;
	bool model = true;
};

void DrawProjectile( ClientEntity * ent, const EntityClient * cl, const ProjectileLook & look );
