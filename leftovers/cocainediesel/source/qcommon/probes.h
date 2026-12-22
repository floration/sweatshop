#pragma once

#include "qcommon/types.h"

// hooks for tests to look inside a running game, see server/game_tests.cpp. they're
// all NULL outside of tests and get compiled out entirely in public builds

struct edict_t;
struct UserCommand;

struct Probes {
	// server RNGs normally get reseeded from the CSPRNG, set this to make games repeatable
	Optional< u64 > rng_seed;

	bool dont_sleep;

	void ( *sim_tick )( u32 msec );
	void ( *snapshot_sent )();
	void ( *bot_think )( edict_t * bot, UserCommand * cmd );
};

#if PUBLIC_BUILD
constexpr Probes probes = { };
#else
inline Probes probes = { };
#endif

#define PROBE( name, ... ) do { if( probes.name != NULL ) probes.name( __VA_ARGS__ ); } while( false )
