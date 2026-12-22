#include "server/server.h"
#include "qcommon/array.h"
#include "qcommon/fs.h"
#include "qcommon/hash.h"
#include "qcommon/probes.h"
#include "cgame/cg_public.h"
#include "gameshared/demo.h"
#include "gameshared/gs_weapons.h"

/*
 * tests that need a whole running game. they boot a real dedicated server, put two
 * bots in it and use the probes to drive them and see what comes out
 *
 * set DIESEL_GOLDEN=file to dump everything that got networked. run it before and
 * after a refactor and diff the files to see if you changed any behaviour
 */

#if !PUBLIC_BUILD

static constexpr const char * test_map = "carfentanil";

struct GameTests {
	bool ok;
	const char * name;

	// from the sim_tick probe
	u32 num_ticks;
	u32 min_tick, max_tick;
	s64 last_gametime;
	bool gametime_moves_with_ticks;

	// from the snapshot_sent probe
	u32 num_snapshots;
	u32 ticks_at_last_snapshot;
	u32 min_ticks_per_snapshot, max_ticks_per_snapshot;
	u64 snapshots_hash;
	FILE * golden;

	bool record_expected;
	NonRAIIDynamicArray< u64 > expected; // hash of every entity in every snapshot while recording a demo

	WeaponType weapon;
	bool attack, jump, ability;
};

static GameTests tests;

static void Check( bool ok, const char * what ) {
	if( !ok ) {
		printf( "\033[1;31m%s: %s\033[0m\n", tests.name, what );
		tests.ok = false;
	}
}

// encode the ent like it would be for the network, so exactly the synced fields matter
static u64 HashEntity( const SyncEntityState & ent, u64 basis ) {
	static u8 buf[ MAX_MSGLEN ];
	SyncEntityState null_state = { };
	msg_t msg = NewMSGWriter( buf, sizeof( buf ) );
	MSG_WriteDeltaEntity( &msg, &null_state, &ent, true );
	return Hash64( buf, msg.cursize, basis );
}

static void WriteGolden() {
	for( int i = 0; i < game.numentities; i++ ) {
		const edict_t * ent = &game.edicts[ i ];
		if( !ent->r.inuse )
			continue;

		fprintf( tests.golden, "%d %d type=%d (%.9g %.9g %.9g) v=(%.9g %.9g %.9g) hp=%.9g %016llx\n", int( sv.tick ), i, int( ent->s.type ),
			ent->s.origin.x, ent->s.origin.y, ent->s.origin.z,
			ent->velocity.x, ent->velocity.y, ent->velocity.z,
			ent->health, ( unsigned long long ) HashEntity( ent->s, 0 ) );
	}
}

static void OnTick( u32 msec ) {
	if( tests.golden != NULL ) {
		WriteGolden();
	}

	tests.min_tick = tests.num_ticks == 0 ? msec : Min2( tests.min_tick, msec );
	tests.max_tick = Max2( tests.max_tick, msec );
	if( tests.num_ticks > 0 && svs.gametime - tests.last_gametime != msec ) {
		tests.gametime_moves_with_ticks = false;
	}
	tests.last_gametime = svs.gametime;
	tests.num_ticks++;
}

static void OnSnapshot() {
	if( tests.num_snapshots > 0 ) {
		u32 ticks = tests.num_ticks - tests.ticks_at_last_snapshot;
		tests.min_ticks_per_snapshot = tests.num_snapshots == 1 ? ticks : Min2( tests.min_ticks_per_snapshot, ticks );
		tests.max_ticks_per_snapshot = Max2( tests.max_ticks_per_snapshot, ticks );
	}
	tests.ticks_at_last_snapshot = tests.num_ticks;
	tests.num_snapshots++;

	u64 hash = Hash64( &sv.framenum, sizeof( sv.framenum ) );
	for( int i = 0; i < game.numentities; i++ ) {
		const edict_t * ent = &game.edicts[ i ];
		if( ent->s.svflags & SVF_NOCLIENT )
			continue;

		hash = HashEntity( ent->s, hash );
	}

	tests.snapshots_hash = Hash64( &hash, sizeof( hash ), tests.snapshots_hash );

	if( tests.record_expected ) {
		tests.expected.add( hash );
	}
}

static void OnBotThink( edict_t * bot, UserCommand * cmd ) {
	if( ENTNUM( bot ) != 1 )
		return;

	cmd->entropy = u16( tests.num_ticks * 7919 );
	if( tests.attack ) cmd->buttons = cmd->buttons | Button_Attack1;
	if( tests.jump ) cmd->buttons = cmd->buttons | Button_Ability1;
	if( tests.ability ) cmd->buttons = cmd->buttons | Button_Ability2;
	cmd->weaponSwitch = tests.weapon;
}

static void StartTest( const char * name ) {
	FILE * golden = tests.golden;
	bool ok = tests.ok;
	tests = { };
	tests.name = name;
	tests.golden = golden;
	tests.ok = ok;
	tests.gametime_moves_with_ticks = true;
}

// run frames of all sorts of different lengths, nothing in the sim should be able to tell
static void RunGame( int ms ) {
	constexpr int frame_times[] = { 1, 7, 16, 33, 4, 2, 21, 8, 16, 50, 3 };
	size_t i = 0;
	while( ms > 0 ) {
		int dt = Min2( ms, frame_times[ i % ARRAY_COUNT( frame_times ) ] );
		SV_Frame( dt, dt );
		ms -= dt;
		i++;
	}
}

static bool BootServer() {
	probes.rng_seed = 1234_u64;
	if( SV_Running() ) {
		Cvar_ForceSet( "g_numbots", "0" );
	}
	if( !SV_Map( MakeSpan( test_map ), false ) )
		return false;

	Cvar_ForceSet( "g_numbots", "2" );
	RunGame( 4000 ); // bots wait a couple of seconds before joining
	return PF_GetClientState( 0 ) == CS_SPAWNED && PF_GetClientState( 1 ) == CS_SPAWNED;
}

static edict_t * ResetBots() {
	edict_t * shooter = &game.edicts[ 1 ];
	edict_t * target = &game.edicts[ 2 ];
	static constexpr Team teams[] = { Team_One, Team_Two };
	for( int i = 0; i < 2; i++ ) {
		edict_t * bot = &game.edicts[ i + 1 ];
		if( bot->r.client->team != teams[ i ] || G_IsDead( bot ) || G_ISGHOSTING( bot ) ) {
			bot->r.client->team = teams[ i ];
			G_ClientRespawn( bot, false );
		}
		bot->health = bot->max_health;
		bot->velocity = Vec3( 0.0f );
	}

	Vec3 forward;
	EulerDegrees3 angles = EulerDegrees3( 0.0f, shooter->s.angles.yaw, 0.0f );
	AngleVectors( angles, &forward, NULL, NULL );
	shooter->s.angles = angles;

	MinMax3 bounds = playerbox_stand;
	trace_t trace = G_Trace( shooter->s.origin, bounds, shooter->s.origin + forward * 250.0f, shooter, SolidMask_AnySolid );
	target->s.origin = trace.endpos;
	target->s.angles = EulerDegrees3( 0.0f, angles.yaw + 180.0f, 0.0f );
	GClip_LinkEntity( target );

	return shooter;
}

static void ExerciseWeapons() {
	for( int alt = 0; alt < 2; alt++ ) {
		for( WeaponType weapon = WeaponType( Weapon_None + 1 ); weapon < Weapon_Count; weapon++ ) {
			if( tests.golden != NULL ) {
				Span< const char > name = GetWeaponDefProperties( weapon )->name;
				fprintf( tests.golden, "# weapon %.*s alt %d\n", int( name.n ), name.ptr, alt );
			}

			if( alt == 1 && !HasAltFire( weapon ) )
				continue;

			edict_t * shooter = ResetBots();
			u64 parm = u64( weapon ) | u64( alt ) << 8 | u64( 12345 ) << 16 | u64( 255 ) << 48;
			G_PredictedEvent( ENTNUM( shooter ), EV_FIREWEAPON, parm );
			RunGame( 350 );

			// and one into the sky
			shooter->s.angles.pitch = -20.0f;
			shooter->s.angles.yaw += 70.0f;
			RunGame( 50 );
			G_PredictedEvent( ENTNUM( shooter ), EV_FIREWEAPON, parm );
			RunGame( 900 );
		}
	}

	for( int gadget = Gadget_None + 1; gadget < Gadget_Count; gadget++ ) {
		if( tests.golden != NULL ) {
			fprintf( tests.golden, "# gadget %d\n", gadget );
		}
		ResetBots();
		G_PredictedUseGadget( 1, GadgetType( gadget ), 100, false );
		RunGame( 2500 );
	}
}

// hold down the button and let the real state machine do its thing
static void ExerciseWeaponStates() {
	SyncPlayerState * ps = &game.edicts[ 1 ].r.client->ps;
	for( WeaponType weapon = WeaponType( Weapon_None + 1 ); weapon < Weapon_Count; weapon++ ) {
		ResetBots();
		memset( ps->weapons, 0, sizeof( ps->weapons ) );
		G_GiveWeapon( &game.edicts[ 1 ], weapon );
		G_SelectWeapon( &game.edicts[ 1 ], 0 );
		tests.attack = false;
		RunGame( 1100 );
		tests.attack = true;
		RunGame( 1200 );
		tests.attack = false;
		RunGame( 500 );
	}
}

static void ExercisePerks() {
	for( PerkType perk = PerkType( Perk_None + 1 ); perk < Perk_Count; perk++ ) {
		if( tests.golden != NULL ) {
			fprintf( tests.golden, "# perk %d\n", int( perk ) );
		}
		ResetBots();
		G_GivePerk( &game.edicts[ 1 ], perk );
		RunGame( 200 );
		tests.jump = true;
		RunGame( 150 );
		tests.jump = false;
		RunGame( 100 );
		tests.jump = true;
		RunGame( 400 );
		tests.jump = false;
		tests.ability = true;
		RunGame( 800 );
		tests.ability = false;
		RunGame( 600 );
	}
	G_GivePerk( &game.edicts[ 1 ], Perk_Hooligan );
}

static void ExerciseMapEntities() {
	struct TestEntity {
		const char * classname;
		const char * key;
		const char * value;
		bool on_top_of_target;
	};

	static constexpr TestEntity ents[] = {
		{ "jumppad", "power", "600", true },
		{ "jumppad", "target", "__test_target", true },
		{ "spike", "spawnflags", "0", true },
		{ "spikes", "spawnflags", "0", true },
		{ "spikes", "spawnflags", "1", true },
		{ "speaker_wall", "wait", "0", false },
		{ "cinematic_mapname", "wait", "0", false },
		{ "light", "intensity", "500", false },
		{ "decal", "material", "textures/blood_decals/blood1", false },
		{ "model", "model", "models/speakers/speaker_wall", false },
		{ "target_laser", "spawnflags", "1", false },
		{ "shooter", "weapon", "serpent", false },
	};

	{
		ResetBots();
		TempAllocator temp = svs.frame_arena.temp();
		Vec3 above = game.edicts[ 2 ].s.origin + Vec3( 50.0f, 0.0f, 150.0f );
		EntityKeyValue kvs[] = {
			{ "classname", "target_position" },
			{ "targetname", "__test_target" },
			{ "origin", temp.sv( "{} {} {}", above.x, above.y, above.z ) },
		};
		Check( G_SpawnMapEntity( StaticSpan( kvs ) ) != NULL, "target_position didn't spawn" );
	}

	for( const TestEntity & test : ents ) {
		if( tests.golden != NULL ) {
			fprintf( tests.golden, "# entity %s\n", test.classname );
		}

		const edict_t * shooter = ResetBots();
		const edict_t * where = test.on_top_of_target ? &game.edicts[ 2 ] : shooter;

		edict_t * ent;
		{
			TempAllocator temp = svs.frame_arena.temp();
			Vec3 origin = where->s.origin + ( test.on_top_of_target ? Vec3( 0.0f, 0.0f, -10.0f ) : Vec3( 0.0f, 0.0f, 40.0f ) );
			EntityKeyValue kvs[] = {
				{ "classname", MakeSpan( test.classname ) },
				{ "origin", temp.sv( "{} {} {}", origin.x, origin.y, origin.z ) },
				{ "angles", test.on_top_of_target ? "0 0 0"_sp : temp.sv( "0 {} 0", shooter->s.angles.yaw ) },
				{ MakeSpan( test.key ), MakeSpan( test.value ) },
			};
			ent = G_SpawnMapEntity( StaticSpan( kvs ) );
		}

		if( ent == NULL ) {
			printf( "%s\n", test.classname );
			Check( false, "map entity didn't spawn" );
			continue;
		}

		EntityID id = ent->s.id;
		RunGame( 2500 );
		if( ent->s.id == id ) {
			G_FreeEdict( ent );
		}
	}
}

static void TestTicks() {
	StartTest( "Fixed ticks" );
	RunGame( 5000 );

	Check( tests.num_ticks > 100, "the sim isn't running" );
	Check( tests.min_tick == tests.max_tick, "sim ticks aren't all the same length" );
	Check( tests.gametime_moves_with_ticks, "gametime doesn't move in whole ticks" );
	Check( tests.min_ticks_per_snapshot == tests.max_ticks_per_snapshot, "the snapshot rate isn't a multiple of the sim rate" );
	Check( tests.num_ticks * tests.max_tick <= 5000 + tests.max_tick && tests.num_ticks * tests.max_tick >= 5000 - tests.max_tick, "the sim runs at the wrong speed" );
	printf( "Fixed ticks: %u ticks of %u-%ums, %u-%u ticks per snapshot\n", tests.num_ticks, tests.min_tick, tests.max_tick, tests.min_ticks_per_snapshot, tests.max_ticks_per_snapshot );
}

static void TestLongFrame() {
	StartTest( "Long frame" );
	RunGame( 100 );
	SV_Frame( 5000, 5000 ); // alt tabbed, hit a breakpoint, etc
	Check( tests.num_ticks < 60, "server tried to simulate a whole hitch at once" );
	Check( tests.min_tick == tests.max_tick, "a hitch changed the tick length" );
	RunGame( 1000 );
}

static u64 PlayEverything() {
	ExerciseWeapons();
	ExerciseWeaponStates();
	ExercisePerks();
	ExerciseMapEntities();
	return tests.snapshots_hash;
}

static u32 num_decoded_snapshots;
static u32 num_matching_snapshots;
static s64 last_decoded_time;

static void TestDemo() {
	StartTest( "Demo" );
	ResetBots();

	tests.expected.init( sys_allocator );
	defer { tests.expected.shutdown(); };

	SV_Demo_Record( "__game_test" );
	tests.record_expected = true;
	ExerciseWeapons();
	tests.record_expected = false;
	SV_Demo_Stop( true );

	TempAllocator temp = svs.frame_arena.temp();
	const char * path = "demos/server/__game_test.cddemo";
	Span< u8 > demo = ReadFileBinary( sys_allocator, path );
	defer { Free( sys_allocator, demo.ptr ); };
	Check( demo.ptr != NULL, "demo didn't get written" );
	if( demo.ptr == NULL )
		return;
	[[maybe_unused]] bool removed = RemoveFile( &temp, path );

	num_decoded_snapshots = 0;
	num_matching_snapshots = 0;
	last_decoded_time = 0;

	DemoMetadata metadata = { };
	defer {
		Free( sys_allocator, metadata.game_version.ptr );
		Free( sys_allocator, metadata.server.ptr );
		Free( sys_allocator, metadata.map.ptr );
	};
	bool decoded = DecodeDemo( demo, &metadata, []( const snapshot_t & snapshot, void * data ) {
		if( snapshot.serverTime < last_decoded_time )
			return false;
		last_decoded_time = snapshot.serverTime;

		// the first snapshot is written when recording starts so there's nothing to compare it to
		if( num_decoded_snapshots > 0 && num_decoded_snapshots - 1 < tests.expected.size() ) {
			u64 hash = Hash64( &snapshot.serverFrame, sizeof( snapshot.serverFrame ) );
			for( int i = 0; i < snapshot.numEntities; i++ ) {
				hash = HashEntity( snapshot.parsedEntities[ i ], hash );
			}
			if( hash == tests.expected[ num_decoded_snapshots - 1 ] ) {
				num_matching_snapshots++;
			}
		}
		num_decoded_snapshots++;
		return true;
	}, NULL );

	Check( decoded, "demo didn't decode" );
	Check( StrEqual( metadata.map, MakeSpan( test_map ) ), "demo metadata is wrong" );
	Check( tests.expected.size() > 100, "demo is too short to mean anything" );
	Check( num_decoded_snapshots == tests.expected.size() + 1, "demo has the wrong number of snapshots" );
	Check( num_matching_snapshots == tests.expected.size(), "demo doesn't match what happened in the game" );
	printf( "Demo: %u/%u snapshots match, %zu bytes\n", num_matching_snapshots, u32( tests.expected.size() ), demo.n );
}

static void TestDeterminism() {
	u64 hashes[ 2 ];
	for( u64 & hash : hashes ) {
		FILE * golden = tests.golden;
		tests.golden = &hash == &hashes[ 0 ] ? golden : NULL;
		StartTest( "Determinism" );
		if( !BootServer() ) {
			Check( false, "server didn't restart" );
		}
		else {
			hash = PlayEverything();
		}
		tests.golden = golden;
	}

	Check( hashes[ 0 ] == hashes[ 1 ], "the same game played out differently the second time" );
}

static void TestServerLifetime() {
	StartTest( "Server lifetime" );

	// map changes with a game already going, a map that doesn't exist, shutting down twice, and starting again after that
	Check( BootServer(), "couldn't change maps" );
	Check( !SV_Map( "there is no map called this", false ), "loaded a map that doesn't exist" );
	Check( !SV_Running(), "server thinks it's still running after failing to load a map" );
	RunGame( 100 );
	SV_StopServer( "test", false );
	SV_StopServer( "test", false );
	RunGame( 100 );
	Check( BootServer(), "couldn't start again after shutting down" );

	// asking for a map in the middle of a tick has to wait for the tick to finish
	int64_t tick = sv.tick;
	probes.sim_tick = []( u32 msec ) {
		probes.sim_tick = NULL;
		int64_t before = sv.tick;
		SV_ChangeMap( MakeSpan( test_map ), false );
		Check( sv.tick == before && SV_Running(), "changed maps halfway through a tick" );
	};
	RunGame( 200 );
	Check( SV_Running() && sv.tick < tick, "didn't change maps" );
}

bool RunGameTests() {
	if( !FileExists( sys_allocator, "base/maps/carfentanil.cdmap.zst" ) && !FileExists( sys_allocator, "base/maps/carfentanil.cdmap" ) ) {
		printf( "Skipping game tests, run them from the folder with base in it\n" );
		return true;
	}

	const char * argv[] = {
		"server",
		"+set", "sv_defaultmap", test_map,
		"+set", "sv_port", "44499",
		"+set", "g_autorecord", "0",
		"+set", "g_numbots", "0",
		"+set", "sv_public", "0",
		"+set", "sv_demodir", "server",
		"+set", "logconsole", "",
	};
	Qcommon_Init( ARRAY_COUNT( argv ), const_cast< char ** >( argv ) );

	tests = { };
	tests.ok = true;

	const char * golden_path = getenv( "DIESEL_GOLDEN" );
	if( golden_path != NULL ) {
		tests.golden = OpenFile( sys_allocator, golden_path, OpenFile_WriteOverwrite );
	}

	probes.dont_sleep = true;
	probes.sim_tick = OnTick;
	probes.snapshot_sent = OnSnapshot;
	probes.bot_think = OnBotThink;

	tests.name = "Boot";
	Check( BootServer(), "server didn't start" );
	if( tests.ok ) {
		TestDeterminism();
		FILE * golden = tests.golden;
		tests.golden = NULL;
		TestTicks();
		TestLongFrame();
		TestDemo();
		TestServerLifetime();
		tests.golden = golden;
	}

	if( tests.golden != NULL ) {
		fclose( tests.golden );
	}

	bool ok = tests.ok;
	probes = { };
	Qcommon_Shutdown();

	printf( "%s\n", ok ? "Game tests passed" : "\033[1;31mGame tests failed\033[0m" );
	return ok;
}

#else

bool RunGameTests() { return true; }

#endif
