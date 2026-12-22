#include "qcommon/base.h"
#include "qcommon/qcommon.h"
#include "gameshared/gs_weapons.h"

static constexpr int WEAPONDOWN_TIME = 50;
static constexpr int WEAPONUP_TIME_FAST = 150;
static constexpr int WEAPONUP_TIME_NORMAL = 350;
static constexpr int WEAPONUP_TIME_SLOW = 750;
static constexpr int HITSCAN_RANGE = 9001;

static constexpr float DEFAULT_ZOOM_MOVEMENT_SPEED = 0.5f;

static WeaponDef weapon_defs[] = {
	// Weapon_None
	WeaponDef {
		{
			.name = "",
			.category = WeaponCategory_Count,
		},
	},

	// claws, you get half of the damage back as health
	WeaponDef {
		{
			.name = "leech",
			.category = WeaponCategory_Melee,
			.switch_in_time = WEAPONUP_TIME_FAST,
			.switch_out_time = WEAPONDOWN_TIME,
		},

		{
			.projectile_count = 8,
			.refire_time = 260,
			.range = 95,
			.firing_mode = FiringMode_Auto,
			.damage = 14,
			.knockback = 10,
			.spread = 0.17f,
		},
	},

	// hold fire to keep it spinning out there, it follows your crosshair
	WeaponDef {
		{
			.name = "yoyo",
			.category = WeaponCategory_Melee,
			.switch_in_time = WEAPONUP_TIME_FAST,
			.switch_out_time = WEAPONDOWN_TIME,
		},

		{
			.refire_time = 550,
			.range = 400,
			.firing_mode = FiringMode_SemiAuto,
			.damage = 20,
			.knockback = 35,
			.speed = 1500,
		},
	},

	// swaps places with whoever it hits
	WeaponDef {
		{
			.name = "swapper",
			.category = WeaponCategory_Backup,
			.clip_size = 2,
			.reload_time = 1800,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 700,
			.range = 2500,
			.recoil_max = EulerDegrees2( 165.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 135.0f, -10.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 15,
			.knockback = 0,
			.speed = 1900,
			.gravity_scale = 0.0f,
		},
	},

	// drags people to you, or you to the wall if nobody is there
	WeaponDef {
		{
			.name = "magnet",
			.category = WeaponCategory_Backup,
			.clip_size = 2,
			.reload_time = 2200,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 900,
			.range = 1000,
			.recoil_max = EulerDegrees2( 110.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 90.0f, -10.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 15,
			.knockback = 0,
		},
	},

	// every shot gets replayed twice from wherever you fired it
	WeaponDef {
		{
			.name = "echo",
			.category = WeaponCategory_Secondary,
			.clip_size = 8,
			.reload_time = 1700,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 280,
			.range = 5000,
			.recoil_max = EulerDegrees2( 143.0f, 15.0f ),
			.recoil_min = EulerDegrees2( 117.0f, -15.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 14,
			.knockback = 15,
			.speed = 3200,
		},
	},

	// goes through walls
	WeaponDef {
		{
			.name = "haunt",
			.category = WeaponCategory_Secondary,
			.clip_size = 4,
			.reload_time = 2000,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 750,
			.range = 1900,
			.recoil_max = EulerDegrees2( 187.0f, 15.0f ),
			.recoil_min = EulerDegrees2( 153.0f, -15.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 36,
			.knockback = 30,
			.speed = 1150,
		},
	},

	// faster and nastier every bounce
	WeaponDef {
		{
			.name = "pinball",
			.category = WeaponCategory_Secondary,
			.clip_size = 4,
			.reload_time = 1900,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 600,
			.range = 7000,
			.recoil_max = EulerDegrees2( 198.0f, 15.0f ),
			.recoil_min = EulerDegrees2( 162.0f, -15.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 16,
			.self_damage_scale = 0.5f,
			.knockback = 60,
			.speed = 1000,
			.gravity_scale = 0.35f,
			.restitution = 1.0f,
		},
	},

	// sticky puddles, nobody runs or jumps out of these
	WeaponDef {
		{
			.name = "glue",
			.category = WeaponCategory_Secondary,
			.clip_size = 5,
			.reload_time = 2000,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 550,
			.range = 5000,
			.recoil_max = EulerDegrees2( 176.0f, 15.0f ),
			.recoil_min = EulerDegrees2( 144.0f, -15.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 16,
			.knockback = 0,
			.speed = 1200,
			.gravity_scale = 1.0f,
		},
	},

	// bounces off walls 4 times and hurts more after each one
	WeaponDef {
		{
			.name = "prism",
			.category = WeaponCategory_Primary,
			.clip_size = 6,
			.reload_time = 2000,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 700,
			.range = 5000,
			.recoil_max = EulerDegrees2( 165.0f, 20.0f ),
			.recoil_min = EulerDegrees2( 135.0f, -20.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 92,
			.knockback = 50,
			.min_damage = 28,
		},
	},

	// comes back. catch it to get the ammo back
	WeaponDef {
		{
			.name = "boomerang",
			.category = WeaponCategory_Backup,
			.clip_size = 1,
			.reload_time = 2500,
			.switch_in_time = WEAPONUP_TIME_FAST,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 400,
			.range = 4000,
			.recoil_max = EulerDegrees2( 99.0f, 20.0f ),
			.recoil_min = EulerDegrees2( 81.0f, -20.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 30,
			.knockback = 40,
			.speed = 1500,
		},
	},

	// point at the floor and something falls on it
	WeaponDef {
		{
			.name = "meteor",
			.category = WeaponCategory_Secondary,
			.clip_size = 2,
			.reload_time = 2300,
			.switch_in_time = WEAPONUP_TIME_SLOW,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 850,
			.range = 4000,
			.recoil_max = EulerDegrees2( 132.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 108.0f, -10.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 65,
			.self_damage_scale = 0.7f,
			.knockback = 130,
			.splash_radius = 170,
			.min_damage = 10,
			.min_knockback = 50,
		},
	},

	// flies wherever you look
	WeaponDef {
		{
			.name = "serpent",
			.category = WeaponCategory_Primary,
			.clip_size = 4,
			.reload_time = 650,
			.staged_reload = true,
			.switch_in_time = WEAPONUP_TIME_SLOW,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 900,
			.range = 6000,
			.recoil_max = EulerDegrees2( 220.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 180.0f, -10.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 48,
			.self_damage_scale = 0.7f,
			.knockback = 100,
			.splash_radius = 125,
			.min_damage = 10,
			.min_knockback = 50,
			.speed = 1050,
			.gravity_scale = 0.0f,
		},
	},

	// one shot turns into two turns into four turns into eight
	WeaponDef {
		{
			.name = "splitter",
			.category = WeaponCategory_Primary,
			.clip_size = 10,
			.reload_time = 1900,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 330,
			.range = 1600,
			.recoil_max = EulerDegrees2( 132.0f, 20.0f ),
			.recoil_min = EulerDegrees2( 108.0f, -20.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 17,
			.knockback = 20,
			.speed = 1900,
			.gravity_scale = 0.0f,
		},
	},

	// tie one to somebody and off they go
	WeaponDef {
		{
			.name = "balloon",
			.category = WeaponCategory_Backup,
			.clip_size = 2,
			.reload_time = 2300,
			.switch_in_time = WEAPONUP_TIME_FAST,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 500,
			.range = 1500,
			.recoil_max = EulerDegrees2( 88.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 72.0f, -10.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 8,
			.knockback = 0,
			.splash_radius = 0,
			.speed = 1700,
			.gravity_scale = 0.15f,
		},
	},

	// lightning finds people by itself and jumps to their friends
	WeaponDef {
		{
			.name = "tesla",
			.category = WeaponCategory_Primary,
			.clip_size = 45,
			.reload_time = 2200,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 100,
			.range = 800,
			.recoil_max = EulerDegrees2( 13.2f, 14.0f ),
			.recoil_min = EulerDegrees2( 10.8f, -14.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 5,
			.knockback = 4,
			.min_damage = 3,
		},
	},

	// weak up close, does 100 from the other side of the map
	WeaponDef {
		{
			.name = "longshot",
			.category = WeaponCategory_Primary,
			.clip_size = 3,
			.reload_time = 2200,
			.switch_in_time = WEAPONUP_TIME_SLOW,
			.switch_out_time = WEAPONDOWN_TIME,
			.zoom_type = Zoom_Scope,
			.zoom_fov = 25.0f,
			.unzoom_spread = 0.2f,
			.zoom_movement_speed = DEFAULT_ZOOM_MOVEMENT_SPEED,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 1000,
			.range = HITSCAN_RANGE,
			.recoil_max = EulerDegrees2( 286.0f, 5.0f ),
			.recoil_min = EulerDegrees2( 234.0f, -5.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 100,
			.wallbang_damage_scale = 1.0f,
			.knockback = 80,
			.min_damage = 18,
		},
	},

	// hold to put blades around you, let go to throw them all
	WeaponDef {
		{
			.name = "orbit",
			.category = WeaponCategory_Primary,
			.clip_size = 6,
			.reload_time = 1300,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 150,
			.range = 2000,
			.recoil_max = EulerDegrees2( 22.0f, 5.0f ),
			.recoil_min = EulerDegrees2( 18.0f, -5.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 22,
			.knockback = 30,
			.min_damage = 12,
			.speed = 2400,
			.gravity_scale = 0.0f,
		},
	},

	// whatever happens to you happens to them too
	WeaponDef {
		{
			.name = "voodoo",
			.category = WeaponCategory_Backup,
			.clip_size = 1,
			.reload_time = 2600,
			.switch_in_time = WEAPONUP_TIME_FAST,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 600,
			.range = 2000,
			.recoil_max = EulerDegrees2( 110.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 90.0f, -10.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 10,
			.knockback = 5,
			.speed = 2800,
			.gravity_scale = 0.0f,
		},
	},

	// ties people to the spot. shoot a wall and it waits for someone
	WeaponDef {
		{
			.name = "leash",
			.category = WeaponCategory_Secondary,
			.clip_size = 2,
			.reload_time = 2200,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 700,
			.range = 1500,
			.recoil_max = EulerDegrees2( 187.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 153.0f, -10.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 18,
			.knockback = 0,
			.speed = 2400,
			.gravity_scale = 0.0f,
		},
	},

	// leave them lying around
	WeaponDef {
		{
			.name = "mousetrap",
			.category = WeaponCategory_Backup,
			.clip_size = 3,
			.reload_time = 2600,
			.switch_in_time = WEAPONUP_TIME_FAST,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 450,
			.range = 30000,
			.recoil_max = EulerDegrees2( 66.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 54.0f, -10.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 40,
			.knockback = 0,
			.speed = 900,
			.gravity_scale = 1.0f,
		},
	},

	// hops after people and goes off
	WeaponDef {
		{
			.name = "frog",
			.category = WeaponCategory_Backup,
			.clip_size = 2,
			.reload_time = 2600,
			.switch_in_time = WEAPONUP_TIME_FAST,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 500,
			.range = 7000,
			.recoil_max = EulerDegrees2( 77.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 63.0f, -10.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 42,
			.self_damage_scale = 0.5f,
			.knockback = 110,
			.splash_radius = 130,
			.min_damage = 10,
			.min_knockback = 50,
			.speed = 700,
			.gravity_scale = 1.0f,
			.restitution = 0.0f,
		},
	},

	// angry
	WeaponDef {
		{
			.name = "bees",
			.category = WeaponCategory_Secondary,
			.clip_size = 3,
			.reload_time = 2300,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.projectile_count = 5,
			.refire_time = 800,
			.range = 4500,
			.recoil_max = EulerDegrees2( 121.0f, 15.0f ),
			.recoil_min = EulerDegrees2( 99.0f, -15.0f ),
			.firing_mode = FiringMode_SemiAuto,
			.damage = 6,
			.knockback = 6,
			.speed = 650,
			.gravity_scale = 0.0f,
			.restitution = 0.8f,
			.spread = 0.25f,
		},
	},

	// no idea what comes out
	WeaponDef {
		{
			.name = "jackpot",
			.category = WeaponCategory_Primary,
			.clip_size = 12,
			.reload_time = 1800,
			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
			.recoil_recovery = 1500.0f,
		},

		{
			.refire_time = 300,
			.range = 5000,
			.recoil_max = EulerDegrees2( 143.0f, 25.0f ),
			.recoil_min = EulerDegrees2( 117.0f, -25.0f ),
			.firing_mode = FiringMode_Auto,
			.damage = 22,
			.self_damage_scale = 0.5f,
			.knockback = 25,
			.splash_radius = 125,
			.min_damage = 8,
			.min_knockback = 20,
			.speed = 2800,
		},
	},

	// homing crystals that stick in people, enough of them at once detonate
	WeaponDef {
		{
			.name = "needle",
			.category = WeaponCategory_Special,

			.clip_size = 24,
			.reload_time = 1500,

			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,

			.recoil_recovery = 1000.0f,
		},

		{
			.refire_time = 85,
			.range = 2200,
			.recoil_max = EulerDegrees2( 40.0f, 30.0f ),
			.recoil_min = EulerDegrees2( 20.0f, -30.0f ),
			.firing_mode = FiringMode_Auto,

			.damage = 5,
			.self_damage_scale = 0.0f,
			.knockback = 4,

			.speed = 1300,
			.gravity_scale = 0.0f,
			.spread = 0.035f,
		},
	},

	// lobs an anvil, the further it falls the more it hurts
	WeaponDef {
		{
			.name = "anvil",
			.category = WeaponCategory_Special,

			.clip_size = 1,
			.reload_time = 1500,

			.switch_in_time = WEAPONUP_TIME_SLOW,
			.switch_out_time = WEAPONDOWN_TIME,

			.recoil_recovery = 500.0f,
		},

		{
			.refire_time = 300,
			.range = 6000,
			.recoil_max = EulerDegrees2( 110.0f, 20.0f ),
			.recoil_min = EulerDegrees2( 90.0f, -20.0f ),
			.firing_mode = FiringMode_SemiAuto,

			.damage = 50,
			.self_damage_scale = 0.3f,
			.knockback = 110,
			.splash_radius = 210,
			.min_damage = 10,
			.min_knockback = 50,

			.speed = 1050,
			.gravity_scale = 1.0f,
			.restitution = 0.0f,
		},
	},

	// slow orb that opens into a black hole
	WeaponDef {
		{
			.name = "cyclone",
			.category = WeaponCategory_Special,

			.clip_size = 1,
			.reload_time = 3200,

			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,

			.recoil_recovery = 500.0f,
		},

		{
			.refire_time = 400,
			.range = 650, // how long the orb flies before opening
			.recoil_max = EulerDegrees2( 80.0f, 10.0f ),
			.recoil_min = EulerDegrees2( 70.0f, -10.0f ),
			.firing_mode = FiringMode_SemiAuto,

			.damage = 40, // when it collapses
			.self_damage_scale = 0.5f,
			.knockback = 130,
			.splash_radius = 170,
			.min_damage = 10,
			.min_knockback = 60,

			.speed = 850,
			.gravity_scale = 0.0f,
			.restitution = 0.0f,
		},
	},

	// hold to charge, release for a beam that goes through everybody
	WeaponDef {
		{
			.name = "lance",
			.category = WeaponCategory_Special,

			.clip_size = 3,
			.reload_time = 2000,

			.switch_in_time = WEAPONUP_TIME_SLOW,
			.switch_out_time = WEAPONDOWN_TIME,

			.recoil_recovery = 500.0f,
		},

		{
			.refire_time = 350,
			.range = HITSCAN_RANGE,
			.recoil_max = EulerDegrees2( 120.0f, 15.0f ),
			.recoil_min = EulerDegrees2( 100.0f, -15.0f ),
			.firing_mode = FiringMode_SemiAuto,

			.damage = 85,
			.wallbang_damage_scale = 0.5f,
			.knockback = 120,
			.min_damage = 15,
			.min_knockback = 20,
		},
	},

	// shockwave swing. sends projectiles back and launches you off the floor
	WeaponDef {
		{
			.name = "hammer",
			.category = WeaponCategory_Special,

			.switch_in_time = WEAPONUP_TIME_NORMAL,
			.switch_out_time = WEAPONDOWN_TIME,
		},

		{
			.refire_time = 800,
			.range = 170,
			.firing_mode = FiringMode_Auto,

			.damage = 40,
			.knockback = 110,
			.min_damage = 15,
		},
	},
};

static_assert( ARRAY_COUNT( weapon_defs ) == Weapon_Count );

const WeaponDef * GS_GetWeaponDef( WeaponType weapon ) {
	Assert( weapon < Weapon_Count );
	return &weapon_defs[ weapon ];
}

const WeaponDef::Properties * GetWeaponDefProperties( WeaponType weapon ) {
	Assert( weapon < Weapon_Count );
	return &weapon_defs[ weapon ].properties;
}

bool HasAltFire( WeaponType weapon ) {
	Assert( weapon < Weapon_Count );
	return weapon_defs[ weapon ].altfire.exists;
}

const WeaponDef::Fire * GetWeaponDefFire( WeaponType weapon, bool altfire ) {
	Assert( weapon < Weapon_Count );
	Assert( weapon_defs[ weapon ].altfire.exists || !altfire ); // check the alt fire exists if you're looking for it
	return altfire ? &weapon_defs[ weapon ].altfire.value : &weapon_defs[ weapon ].fire;
}

const GadgetDef gadget_defs[] = {
	GadgetDef { },

	GadgetDef {
		.name = "axe",
		.uses = 2,
		.switch_in_time = WEAPONUP_TIME_FAST,
		.using_time = 50,
		.cook_time = 700,
		.switch_out_time = 400 + WEAPONDOWN_TIME,
		.damage = 60,
		.knockback = 100,
		.min_damage = 30,
		.timeout = 5000,
		.speed = 2500,
		.min_speed = 2000,
	},

	GadgetDef {
		.name = "martyr",
		.uses = 1,
	},

	GadgetDef {
		.name = "flash",
		.uses = 2,
		.drop_on_death = true,
		.switch_in_time = WEAPONUP_TIME_FAST,
		.using_time = 50,
		.cook_time = 1200,
		.switch_out_time = 400 + WEAPONDOWN_TIME,
		.damage = 10,
		.knockback = 80,
		.min_damage = 120,
		.splash_radius = 300,
		.timeout = 1500,
		.speed = 1500,
		.min_speed = 1000,
		.restitution = 0.5f,
	},

	GadgetDef {
		.name = "rocket",
		.uses = 2,
		.switch_in_time = 0,
		.using_time = 200,
		.switch_out_time = 50 + WEAPONDOWN_TIME,
		.damage = 10,
		.knockback = 100,
		.min_damage = 10,
		.min_knockback = 50,
		.splash_radius = 120,
		.timeout = 10000,
		.speed = 1400,
		.min_speed = 1400,
		.gravity_scale = 0.25f,
	},

	GadgetDef {
		.name = "shuriken",
		.uses = 4,
		.switch_in_time = 0,
		.using_time = 150,
		.switch_out_time = 200 + WEAPONDOWN_TIME,
		.damage = 25,
		.knockback = 60,
		.timeout = 5000,
		.speed = 4000,
		.gravity_scale = 0.0f,
	},
};

static_assert( ARRAY_COUNT( gadget_defs ) == Gadget_Count );

const GadgetDef * GetGadgetDef( GadgetType gadget ) {
	Assert( gadget < Gadget_Count );
	return &gadget_defs[ gadget ];
}

static PerkDef perk_defs[] = {
	PerkDef { },

	PerkDef {
		.name = "hooligan",
		.health = 100,
		.scale = Vec3( 1 ),
		.weight = 1.0f,
		.max_speed = 400.0f,
		.side_speed = 400.0f,
		.ground_accel = 24.0f,
		.air_accel = 0.5f,
		.ground_friction = 16.0f,
	},

	PerkDef {
		.name = "midget",
		.health = 70,
		.scale = Vec3( 0.8f, 0.8f, 0.75f ),
		.weight = 0.6f,
		.max_speed = 420.0f,
		.side_speed = 420.0f,
		.ground_accel = 18.0f,
		.air_accel = 0.5f,
		.ground_friction = 16.0f,
	},

	PerkDef {
		.name = "wheel",
		.health = 90,
		.scale = Vec3( 0.9f, 0.9f, 0.9f ),
		.weight = 0.9f,
		.max_speed = 1000.0f,
		.side_speed = 1000.0f,
		.ground_accel = 1.9f,
		.air_accel = 0.1f,
		.ground_friction = 2.5f,
	},

	PerkDef {
		.name = "jetpack",
		.health = 80,
		.scale = Vec3( 1 ),
		.weight = 1.0f,
		.max_speed = 300.0f,
		.side_speed = 300.0f,
		.ground_accel = 6.0f,
		.air_accel = 0.5f,
		.ground_friction = 4.5f,
	},

	PerkDef {
		.disabled = true,
		.name = "ninja",
		.health = 100,
		.scale = Vec3( 1 ),
		.weight = 1.0f,
		.max_speed = 400.0f,
		.side_speed = 320.0f,
		.ground_accel = 16.0f,
		.air_accel = 0.5f,
		.ground_friction = 16.0f,
	},

	PerkDef {
		.disabled = true,
		.name = "boomer",
		.health = 150,
		.scale = Vec3( 1.5f, 1.5f, 1.0f ),
		.weight = 1.5f,
		.max_speed = 300.0f,
		.side_speed = 300.0f,
		.ground_accel = 16.0f,
		.air_accel = 1.0f,
		.ground_friction = 16.0f,
	},
	// double jump, two blinks
	PerkDef {
		.name = "courier",
		.health = 75,
		.scale = Vec3( 1 ),
		.weight = 0.8f,
		.max_speed = 440.0f,
		.side_speed = 440.0f,
		.ground_accel = 26.0f,
		.air_accel = 0.8f,
		.ground_friction = 14.0f,
	},

	// shield, ground slam
	PerkDef {
		.name = "bastion",
		.health = 140,
		.scale = Vec3( 1 ),
		.weight = 1.8f,
		.max_speed = 320.0f,
		.side_speed = 300.0f,
		.ground_accel = 15.0f,
		.air_accel = 0.35f,
		.ground_friction = 16.0f,
	},
};
static_assert( ARRAY_COUNT( perk_defs ) == Perk_Count );
template< typename T, size_t N >
struct LiveTable {
	T ( &active )[N];
	T original[N];
	explicit LiveTable( T ( &data )[N] ) : active( data ) {
		for( size_t i = 0; i < N; i++ ) original[i] = data[i];
	}
	void reset() {
		for( size_t i = 0; i < N; i++ ) active[i] = original[i];
	}
	T & edit( size_t index ) { Assert( index < N ); return active[index]; }
};
static LiveTable< WeaponDef, Weapon_Count > guns( weapon_defs );
static LiveTable< PerkDef, Perk_Count > classes( perk_defs );
WeaponDef & DevWeapon( WeaponType w ) { return guns.edit( w ); }
PerkDef & DevClass( PerkType p ) { return classes.edit( p ); }
void ResetDevRules() { guns.reset(); classes.reset(); }

const PerkDef * GetPerkDef( PerkType perk ) {
	Assert( perk < Perk_Count );
	return &perk_defs[ perk ];
}
