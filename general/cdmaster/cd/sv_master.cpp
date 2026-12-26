#include "server/server.h"
#include "qcommon/threads.h"
#include "qcommon/time.h"

#define CURL_STATICLIB
#include "curl/curl.h"

static Opaque< Semaphore > heartbeat_semaphore;

struct AnnounceReply {
	char text[ 256 ];
	size_t n;
};

static size_t OnAnnounceReply( char * data, size_t size, size_t nmemb, void * user_data ) {
	AnnounceReply * reply = ( AnnounceReply * ) user_data;
	size_t len = size * nmemb;
	size_t to_copy = Min2( len, sizeof( reply->text ) - 1 - reply->n );
	memcpy( reply->text + reply->n, data, to_copy );
	reply->n += to_copy;
	return len;
}

static CURLcode Announce( CURL * curl, long ip_version ) {
	AnnounceReply reply = { };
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

	char body[ 32 ];
	snprintf( body, sizeof( body ), "port=%d", int( uintptr_t( data ) ) );

	CURL * curl = curl_easy_init();
	if( curl == NULL ) {
		Fatal( "curl_easy_init" );
	}

	curl_easy_setopt( curl, CURLOPT_URL, MASTER_SERVER_URL "/announce" );
	curl_easy_setopt( curl, CURLOPT_POSTFIELDS, body );
	curl_easy_setopt( curl, CURLOPT_WRITEFUNCTION, OnAnnounceReply );
	curl_easy_setopt( curl, CURLOPT_NOSIGNAL, 1l );
	curl_easy_setopt( curl, CURLOPT_TIMEOUT, 15l );
	curl_easy_setopt( curl, CURLOPT_FORBID_REUSE, 1l ); // don't send the IPv6 announce down the IPv4 connection

	while( true ) {
		Wait( &heartbeat_semaphore );

		// the master lists the address we connect from so announce over both,
		// lots of servers only have one so only complain if neither works
		CURLcode ipv4 = Announce( curl, CURL_IPRESOLVE_V4 );
		CURLcode ipv6 = Announce( curl, CURL_IPRESOLVE_V6 );
		if( ipv4 != CURLE_OK && ipv6 != CURLE_OK ) {
			Com_Printf( "Can't reach the master server: %s\n", curl_easy_strerror( ipv4 ) );
		}
	}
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
		InitSemaphore( &heartbeat_semaphore );
		// leak the thread because we can't shut it down quickly and reliably
		NewThread( HeartbeatThread, ( void * ) uintptr_t( sv_port->integer ) );
	}

	Signal( &heartbeat_semaphore );
}
