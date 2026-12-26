#include "server/server.h"
#include "qcommon/locked.h"
#include "qcommon/time.h"
#include "qcommon/version.h"

#define CURL_STATICLIB
#include "curl/curl.h"

struct Heartbeat {
	u8 data[ 256 ];
	size_t n;
};

static Locked< Heartbeat > locked_heartbeat;
static Opaque< Semaphore > heartbeat_semaphore;

struct HeartbeatReply {
	char text[ 256 ];
	size_t n;
};

static size_t OnHeartbeatReply( char * data, size_t size, size_t nmemb, void * user_data ) {
	HeartbeatReply * reply = ( HeartbeatReply * ) user_data;
	size_t len = size * nmemb;
	size_t to_copy = Min2( len, sizeof( reply->text ) - 1 - reply->n );
	memcpy( reply->text + reply->n, data, to_copy );
	reply->n += to_copy;
	return len;
}

static CURLcode SendHeartbeat( CURL * curl, long ip_version ) {
	HeartbeatReply reply = { };
	curl_easy_setopt( curl, CURLOPT_IPRESOLVE, ip_version );
	curl_easy_setopt( curl, CURLOPT_WRITEDATA, &reply );

	CURLcode err = curl_easy_perform( curl );
	if( err != CURLE_OK ) {
		return err;
	}

	long http_status = 0;
	curl_easy_getinfo( curl, CURLINFO_RESPONSE_CODE, &http_status );
	if( http_status != 200 ) {
		Com_Printf( "Master server won't list us: %s\n", reply.text );
	}

	return CURLE_OK;
}

static void HeartbeatThread( void * data ) {
	TracyCSetThreadName( "Master server heartbeat" );

	CURL * curl = curl_easy_init();
	if( curl == NULL ) {
		Fatal( "curl_easy_init" );
	}

	curl_easy_setopt( curl, CURLOPT_URL, MASTER_SERVER_URL "/heartbeat" );
	curl_easy_setopt( curl, CURLOPT_WRITEFUNCTION, OnHeartbeatReply );
	curl_easy_setopt( curl, CURLOPT_NOSIGNAL, 1l );
	curl_easy_setopt( curl, CURLOPT_TIMEOUT, 15l );
	curl_easy_setopt( curl, CURLOPT_FORBID_REUSE, 1l ); // don't send the IPv6 heartbeat down the IPv4 connection

	while( true ) {
		Wait( &heartbeat_semaphore );

		Heartbeat heartbeat;
		DoUnderLock( &locked_heartbeat, [ &heartbeat ]( Heartbeat * locked ) {
			heartbeat = *locked;
		} );
		curl_easy_setopt( curl, CURLOPT_POSTFIELDS, heartbeat.data );
		curl_easy_setopt( curl, CURLOPT_POSTFIELDSIZE, long( heartbeat.n ) );

		// the master lists the address we connect from so send it over both,
		// lots of servers only have one so only complain if neither works
		CURLcode ipv4 = SendHeartbeat( curl, CURL_IPRESOLVE_V4 );
		CURLcode ipv6 = SendHeartbeat( curl, CURL_IPRESOLVE_V6 );
		if( ipv4 != CURLE_OK && ipv6 != CURLE_OK ) {
			Com_Printf( "Can't reach the master server: %s\n", curl_easy_strerror( ipv4 ) );
		}
	}
}

static Heartbeat MakeHeartbeat() {
	int num_players = 0;
	int num_bots = 0;
	for( int i = 0; i < sv_maxclients->integer; i++ ) {
		if( svs.clients[ i ].state >= CS_CONNECTED ) {
			if( svs.clients[ i ].edict->s.svflags & SVF_FAKECLIENT ) {
				num_bots++;
			}
			else {
				num_players++;
			}
		}
	}

	// these need to match ServerBrowserEntry
	Span< const char > name = MakeSpan( sv_hostname->value );
	Span< const char > map = MakeSpan( sv.mapname );
	name = name.slice( 0, Min2( name.n, size_t( 127 ) ) );
	map = map.slice( 0, Min2( map.n, size_t( 63 ) ) );

	Heartbeat heartbeat;
	msg_t msg = NewMSGWriter( heartbeat.data, sizeof( heartbeat.data ) );
	MSG_WriteUint32( &msg, APP_PROTOCOL_VERSION );
	MSG_WriteUint8( &msg, MASTER_SERVER_GAME );
	MSG_WriteUint16( &msg, checked_cast< u16 >( sv_port->integer ) );
	MSG_WriteString( &msg, name );
	MSG_WriteString( &msg, map );
	MSG_WriteUint8( &msg, checked_cast< u8 >( num_players ) );
	MSG_WriteUint8( &msg, checked_cast< u8 >( sv_maxclients->integer - num_bots ) );
	MSG_WriteUint8( &msg, StrEqual( Cvar_String( "sv_password" ), "" ) ? 0 : 1 );
	heartbeat.n = msg.cursize;
	return heartbeat;
}

void SV_MasterHeartbeat() {
	Time now = Now();
	if( !sv_public->integer || svc.nextHeartbeat > now ) {
		return;
	}
	svc.nextHeartbeat = now + Minutes( 5 );

	static bool started = false;
	if( !started ) {
		started = true;
		curl_global_init( CURL_GLOBAL_DEFAULT );
		InitMutex( &locked_heartbeat.mutex );
		InitSemaphore( &heartbeat_semaphore );
		// leak the thread because we can't shut it down quickly and reliably
		NewThread( HeartbeatThread );
	}

	Heartbeat heartbeat = MakeHeartbeat();
	DoUnderLock( &locked_heartbeat, [ &heartbeat ]( Heartbeat * locked ) {
		*locked = heartbeat;
	} );
	Signal( &heartbeat_semaphore );
}
