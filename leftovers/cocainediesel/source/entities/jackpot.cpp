#include "qcommon/base.h"
#include "entities/projectile.h"

// s.radius is what sort of coin it is

enum CoinType {
	Coin_Gold,
	Coin_Bomb,
};

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( !CanHit( ent, other ) ) {
		return;
	}

	if( other->takedamage ) {
		Vec3 dir = SafeNormalize( ent->velocity );
		G_Damage( other, ent, ent->r.owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, Weapon_Jackpot );
	}
	SpawnFX( ent, normal, "loadout/jackpot/hit", "loadout/jackpot/hit" );
	G_FreeEdict( ent );
}

static void ThrowCoin( const Shot & shot, CoinType type, float damage, Vec2 spread ) {
	ProjectileStats stats = WeaponProjectileStats( shot, false );
	stats.spread = spread;
	stats.max_damage = damage;
	if( type == Coin_Bomb ) {
		stats.max_knockback = 110;
	}

	edict_t * coin = FireLinearProjectile( shot, stats );
	coin->s.type = ET_COIN;
	coin->classname = "coin";
	coin->s.model = "loadout/jackpot/coin";
	coin->s.radius = type;
	coin->projectileInfo.explosion_vfx = "loadout/jackpot/explode";
	coin->projectileInfo.explosion_sfx = "loadout/jackpot/explode";
	coin->touch = type == Coin_Bomb ? ExplodeOnTouch : Touch;
}

static void Fire( const Shot & shot ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( Weapon_Jackpot, shot.alt );
	const char * sound = NULL;
	Vec2 none = Vec2( 0.0f );

	u16 entropy = shot.self->r.client != NULL ? u16( shot.parm >> 16 ) : u16( Random32( &svs.rng ) );
	switch( SpinJackpot( entropy ) ) {
		case JackpotSpin_Coin:
			ThrowCoin( shot, Coin_Gold, fire->damage, none );
			break;

		case JackpotSpin_ThreeCoins:
			for( int i = -1; i <= 1; i++ ) {
				ThrowCoin( shot, Coin_Gold, fire->damage * 0.75f, Vec2( i * 0.035f, 0.0f ) );
			}
			break;

		case JackpotSpin_Bomb:
			ThrowCoin( shot, Coin_Bomb, 45.0f, none );
			sound = "loadout/jackpot/bomb";
			break;

		case JackpotSpin_Heal:
			if( shot.self->r.client != NULL && !G_IsDead( shot.self ) ) {
				shot.self->health = Min2( shot.self->max_health, shot.self->health + 25.0f );
			}
			SpawnFX( shot.self, NONE, "loadout/jackpot/heal", EMPTY_HASH );
			sound = "loadout/jackpot/heal";
			break;

		case JackpotSpin_Nothing:
			sound = "loadout/jackpot/nothing";
			break;

		case JackpotSpin_Jackpot:
			for( int i = 0; i < 16; i++ ) {
				ThrowCoin( shot, i % 4 == 0 ? Coin_Bomb : Coin_Gold, i % 4 == 0 ? 45.0f : float( fire->damage ), FixedSpreadPattern( i, 0.03f ) );
			}
			SpawnFX( shot.self, NONE, "loadout/jackpot/jackpot", EMPTY_HASH );
			sound = "loadout/jackpot/jackpot";
			break;
	}

	if( sound != NULL ) {
		edict_t * event = G_SpawnEvent( EV_SOUND_ORIGIN, StringHash( sound ).hash, shot.start );
		event->s.team = shot.self->s.team;
	}
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	constexpr Vec3 gold = Vec3( 1.0f, 0.72f, 0.12f );
	constexpr Vec3 red = Vec3( 1.0f, 0.15f, 0.05f );
	bool bomb = ent->current.radius == Coin_Bomb;
	Vec3 color = bomb ? red : gold;
	float t = ToSeconds( cl->now );

	EulerDegrees3 angles = ent->current.angles;
	angles.pitch = t * 1500.0f + ent->current.number * 40.0f;
	cl->DrawModelAt( bomb ? StringHash( "loadout/jackpot/bomb_coin" ) : StringHash( "loadout/jackpot/coin" ), Mat4Translation( ent->interpolated.origin ) * Mat4Rotation( angles ) * Mat4Scale( bomb ? 1.5f : 1.0f ), Vec4( 1.0f ) );
	DrawProjectile( ent, cl, { .trail = "loadout/jackpot/trail", .trail_width = bomb ? 14.0f : 7.0f, .color = Vec4( color, 0.5f ), .light = bomb ? 14000.0f : 5000.0f, .model = false } );
}

REGISTER_WEAPON( Weapon_Jackpot, Fire );
REGISTER_ENTITY( .type = ET_COIN, .draw = Draw );
