// Single-file Cocaine Diesel.
//
// The finished exe is this program with the whole game packed on the end. On first run it unpacks
// to %LOCALAPPDATA%\CocaineDiesel and starts client.exe from there; later runs start straight away.
//
// build.bat also uses it as the packer and the tester:
//   --pack <game folder> <output exe>     append the packed game to a copy of this exe
//   --selftest <game folder> <temp dir>   unpack, compare every byte, damage a file, repair it
//
// Payload: index, chunks, trailer.
//   index    u32 count, then per file: u16 path length, UTF-8 path, u64 size
//   chunks   u32 count, then per chunk: u32 raw size, u32 packed size, LZMS data
//   trailer  8 byte magic, u64 payload offset, u64 id (hash of the index and all raw data)

// Where it unpacks to, under %LOCALAPPDATA%. Each edition needs its own.
#ifndef INSTALL_NAME
#define INSTALL_NAME "CocaineDiesel"
#endif

#ifndef UNICODE
#define UNICODE
#endif
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <compressapi.h>
#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;
using Bytes = std::vector< uint8_t >;

static const char MAGIC[ 9 ] = "CDPACK01";
static const size_t CHUNK_SIZE = 16 * 1024 * 1024;
static const size_t TRAILER_SIZE = 24;

static std::atomic< int > g_percent( 0 );

struct Entry {
	std::string path;
	uint64_t size;
};

struct Payload {
	std::ifstream file; // positioned at the chunks
	std::vector< Entry > entries;
	Bytes index;
	uint64_t id = 0;
	uint64_t total = 0;
};

static void Fail( const std::string & what ) {
	throw std::runtime_error( what );
}

static const uint64_t HASH_SEED = 14695981039346656037ull;

static uint64_t Hash( uint64_t h, const uint8_t * p, size_t n ) {
	for( size_t i = 0; i < n; i++ )
		h = ( h ^ p[ i ] ) * 1099511628211ull;
	return h;
}

template< typename T >
static void Put( Bytes & out, T v ) {
	const uint8_t * p = ( const uint8_t * ) &v;
	out.insert( out.end(), p, p + sizeof( T ) );
}

template< typename T >
static T Get( std::istream & in ) {
	T v = { };
	in.read( ( char * ) &v, sizeof( T ) );
	if( !in ) Fail( "The exe is incomplete. Download it again." );
	return v;
}

static Bytes ReadWholeFile( const fs::path & path ) {
	std::ifstream f( path, std::ios::binary );
	if( !f ) Fail( "Can't read " + path.u8string() );
	Bytes data( ( size_t ) fs::file_size( path ) );
	if( !data.empty() ) f.read( ( char * ) data.data(), data.size() );
	if( !f ) Fail( "Can't read " + path.u8string() );
	return data;
}

static fs::path ExePath() {
	std::wstring buf( 32768, L'\0' );
	buf.resize( GetModuleFileNameW( NULL, &buf[ 0 ], ( DWORD ) buf.size() ) );
	return buf;
}

// ---- packing ----

static Bytes Pack( const uint8_t * data, size_t n ) {
	COMPRESSOR_HANDLE c;
	if( !CreateCompressor( COMPRESS_ALGORITHM_LZMS, NULL, &c ) ) Fail( "CreateCompressor failed" );
	DWORD block = ( DWORD ) CHUNK_SIZE;
	SetCompressorInformation( c, COMPRESS_INFORMATION_CLASS_BLOCK_SIZE, &block, sizeof( block ) );
	SIZE_T size = 0;
	Compress( c, data, n, NULL, 0, &size );
	Bytes out( size );
	bool ok = Compress( c, data, n, out.data(), out.size(), &size ) != 0;
	CloseCompressor( c );
	if( !ok ) Fail( "Compress failed" );
	out.resize( size );
	return out;
}

// Files the game needs, as paths relative to its folder.
static std::vector< Entry > ListGame( const fs::path & game ) {
	std::vector< Entry > entries;
	for( const char * exe : { "client.exe", "server.exe" } )
		entries.push_back( { exe, fs::file_size( game / exe ) } );
	std::vector< Entry > assets;
	for( const auto & it : fs::recursive_directory_iterator( game / "base" ) ) {
		if( !it.is_regular_file() ) continue;
		std::string path = it.path().lexically_relative( game ).generic_u8string();
		if( path == "base/config.cfg" || it.path().filename() == ".gitignore" ) continue;
		assets.push_back( { path, it.file_size() } );
	}
	// similar files next to each other pack better
	std::sort( assets.begin(), assets.end(), []( const Entry & a, const Entry & b ) {
		std::string ea = fs::u8path( a.path ).extension().u8string(), eb = fs::u8path( b.path ).extension().u8string();
		return ea != eb ? ea < eb : a.path < b.path;
	} );
	entries.insert( entries.end(), assets.begin(), assets.end() );
	return entries;
}

static void PackGame( const fs::path & game, const fs::path & output ) {
	std::vector< Entry > entries = ListGame( game );
	Bytes index, raw;
	Put( index, ( uint32_t ) entries.size() );
	for( const Entry & e : entries ) {
		Put( index, ( uint16_t ) e.path.size() );
		index.insert( index.end(), e.path.begin(), e.path.end() );
		Put( index, e.size );
		Bytes data = ReadWholeFile( game / fs::u8path( e.path ) );
		if( data.size() != e.size ) Fail( "File changed while packing: " + e.path );
		raw.insert( raw.end(), data.begin(), data.end() );
	}
	uint64_t id = Hash( Hash( HASH_SEED, index.data(), index.size() ), raw.data(), raw.size() );

	Bytes out = ReadWholeFile( ExePath() );
	uint64_t offset = out.size();
	out.insert( out.end(), index.begin(), index.end() );
	size_t chunks = ( raw.size() + CHUNK_SIZE - 1 ) / CHUNK_SIZE;
	auto chunk_size = [ & ]( size_t i ) { return std::min( CHUNK_SIZE, raw.size() - i * CHUNK_SIZE ); };
	// packing is slow, so chunks are packed side by side on up to half the cores
	std::vector< Bytes > packed( chunks );
	std::atomic< size_t > next( 0 );
	std::atomic< bool > failed( false );
	std::vector< std::thread > workers;
	size_t num_workers = std::min( chunks, ( size_t ) std::max( 1u, std::thread::hardware_concurrency() / 2 ) );
	for( size_t t = 0; t < num_workers; t++ ) {
		workers.emplace_back( [ & ]() {
			try {
				for( size_t i = next++; i < chunks; i = next++ )
					packed[ i ] = Pack( raw.data() + i * CHUNK_SIZE, chunk_size( i ) );
			}
			catch( const std::exception & ) { failed = true; }
		} );
	}
	for( std::thread & t : workers ) t.join();
	if( failed ) Fail( "Compress failed" );
	Put( out, ( uint32_t ) chunks );
	for( size_t i = 0; i < chunks; i++ ) {
		Put( out, ( uint32_t ) chunk_size( i ) );
		Put( out, ( uint32_t ) packed[ i ].size() );
		out.insert( out.end(), packed[ i ].begin(), packed[ i ].end() );
	}
	out.insert( out.end(), MAGIC, MAGIC + 8 );
	Put( out, offset );
	Put( out, id );

	std::ofstream f( output, std::ios::binary | std::ios::trunc );
	f.write( ( const char * ) out.data(), out.size() );
	f.close();
	if( !f ) Fail( "Can't write " + output.u8string() );
	printf( "Packed %u files, %.1f MB into %.1f MB\n", ( unsigned ) entries.size(), raw.size() / 1048576.0, out.size() / 1048576.0 );
}

// ---- unpacking ----

static void OpenPayload( Payload & p ) {
	fs::path exe = ExePath();
	uint64_t exe_size = fs::file_size( exe );
	p.file.open( exe, std::ios::binary );
	if( !p.file ) Fail( "Can't read the game exe." );
	p.file.seekg( exe_size - TRAILER_SIZE );
	char magic[ 8 ];
	p.file.read( magic, 8 );
	if( !p.file || memcmp( magic, MAGIC, 8 ) != 0 ) Fail( "The exe is incomplete. Download it again." );
	uint64_t offset = Get< uint64_t >( p.file );
	p.id = Get< uint64_t >( p.file );
	if( offset >= exe_size ) Fail( "The exe is damaged. Download it again." );

	p.file.seekg( offset );
	uint32_t count = Get< uint32_t >( p.file );
	Put( p.index, count );
	for( uint32_t i = 0; i < count; i++ ) {
		uint16_t len = Get< uint16_t >( p.file );
		std::string path( len, '\0' );
		p.file.read( &path[ 0 ], len );
		uint64_t size = Get< uint64_t >( p.file );
		if( path.empty() || path[ 0 ] == '/' || path.find( ".." ) != std::string::npos || path.find( ':' ) != std::string::npos )
			Fail( "The exe is damaged. Download it again." );
		Put( p.index, len );
		p.index.insert( p.index.end(), path.begin(), path.end() );
		Put( p.index, size );
		p.entries.push_back( { path, size } );
		p.total += size;
	}
}

static std::string IdText( uint64_t id ) {
	char buf[ 32 ];
	snprintf( buf, sizeof( buf ), "%016llx", ( unsigned long long ) id );
	return buf;
}

static bool IsInstalled( const Payload & p, const fs::path & dir ) {
	std::ifstream f( dir / "unpacked.txt" );
	std::string id;
	if( !( f >> id ) || id != IdText( p.id ) ) return false;
	for( const Entry & e : p.entries ) {
		std::error_code ec;
		uint64_t size = fs::file_size( dir / fs::u8path( e.path ), ec );
		if( ec || size != e.size ) return false;
	}
	return true;
}

static void Install( Payload & p, const fs::path & dir ) {
	Bytes raw;
	raw.reserve( ( size_t ) p.total );
	DECOMPRESSOR_HANDLE d;
	if( !CreateDecompressor( COMPRESS_ALGORITHM_LZMS, NULL, &d ) ) Fail( "Windows couldn't start unpacking." );
	uint32_t chunks = Get< uint32_t >( p.file );
	for( uint32_t i = 0; i < chunks; i++ ) {
		uint32_t n = Get< uint32_t >( p.file );
		Bytes packed( Get< uint32_t >( p.file ) );
		p.file.read( ( char * ) packed.data(), packed.size() );
		size_t at = raw.size();
		if( !p.file || n > CHUNK_SIZE || at + n > p.total ) Fail( "The exe is damaged. Download it again." );
		raw.resize( at + n );
		SIZE_T got = 0;
		if( !Decompress( d, packed.data(), packed.size(), raw.data() + at, n, &got ) || got != n )
			Fail( "The exe is damaged. Download it again." );
		g_percent = int( 60 * ( i + 1 ) / chunks );
	}
	CloseDecompressor( d );
	if( raw.size() != p.total || Hash( Hash( HASH_SEED, p.index.data(), p.index.size() ), raw.data(), raw.size() ) != p.id )
		Fail( "The exe is damaged. Download it again." );

	// the marker goes away first and comes back last, so a half-finished unpack is always redone
	std::error_code ec;
	fs::create_directories( dir, ec );
	fs::remove( dir / "unpacked.txt", ec );
	size_t at = 0;
	for( size_t i = 0; i < p.entries.size(); i++ ) {
		const Entry & e = p.entries[ i ];
		fs::path path = dir / fs::u8path( e.path );
		fs::create_directories( path.parent_path(), ec );
		std::ofstream f( path, std::ios::binary | std::ios::trunc );
		if( e.size > 0 ) f.write( ( const char * ) raw.data() + at, ( std::streamsize ) e.size );
		f.close();
		if( !f ) Fail( "Can't write " + path.u8string() + "\n\nIf the game is already running, close it. Otherwise check that the disk isn't full." );
		at += ( size_t ) e.size;
		g_percent = 60 + int( 40 * ( i + 1 ) / p.entries.size() );
	}
	std::ofstream f( dir / "unpacked.txt", std::ios::trunc );
	f << IdText( p.id ) << "\n";
	f.close();
	if( !f ) Fail( "Can't write to " + dir.u8string() );
}

// ---- running ----

static LRESULT CALLBACK WindowProc( HWND w, UINT msg, WPARAM wp, LPARAM lp ) {
	if( msg == WM_CLOSE ) return 0; // it only takes a few seconds
	return DefWindowProcW( w, msg, wp, lp );
}

static void InstallWithWindow( Payload & p, const fs::path & dir ) {
	INITCOMMONCONTROLSEX icc = { sizeof( icc ), ICC_PROGRESS_CLASS };
	InitCommonControlsEx( &icc );
	HINSTANCE inst = GetModuleHandleW( NULL );
	WNDCLASSW wc = { };
	wc.lpfnWndProc = WindowProc;
	wc.hInstance = inst;
	wc.hIcon = LoadIconW( inst, MAKEINTRESOURCEW( 1000 ) );
	wc.hCursor = LoadCursorW( NULL, IDC_ARROW );
	wc.hbrBackground = ( HBRUSH ) ( COLOR_BTNFACE + 1 );
	wc.lpszClassName = L"CocaineDieselUnpack";
	RegisterClassW( &wc );
	RECT r = { 0, 0, 440, 64 };
	DWORD style = WS_OVERLAPPED | WS_CAPTION;
	AdjustWindowRect( &r, style, FALSE );
	int width = r.right - r.left, height = r.bottom - r.top;
	HWND w = CreateWindowW( wc.lpszClassName, L"Unpacking Cocaine Diesel (first run only)", style,
		( GetSystemMetrics( SM_CXSCREEN ) - width ) / 2, ( GetSystemMetrics( SM_CYSCREEN ) - height ) / 2, width, height, NULL, NULL, inst, NULL );
	HWND bar = CreateWindowW( PROGRESS_CLASSW, L"", WS_CHILD | WS_VISIBLE, 20, 20, 400, 24, w, NULL, inst, NULL );
	ShowWindow( w, SW_SHOW );

	std::string error;
	std::atomic< bool > done( false );
	std::thread worker( [ & ]() {
		try { Install( p, dir ); }
		catch( const std::exception & e ) { error = e.what(); if( error.empty() ) error = "Unpacking failed."; }
		done = true;
	} );
	while( !done ) {
		MSG msg;
		while( PeekMessageW( &msg, NULL, 0, 0, PM_REMOVE ) ) {
			TranslateMessage( &msg );
			DispatchMessageW( &msg );
		}
		SendMessageW( bar, PBM_SETPOS, g_percent, 0 );
		Sleep( 15 );
	}
	worker.join();
	DestroyWindow( w );
	if( !error.empty() ) Fail( error );
}

static void Run( const wchar_t * args ) {
	wchar_t * appdata = NULL;
	if( SHGetKnownFolderPath( FOLDERID_LocalAppData, 0, NULL, &appdata ) != S_OK ) Fail( "Can't find your AppData folder." );
	fs::path dir = fs::path( appdata ) / INSTALL_NAME;
	CoTaskMemFree( appdata );

	// a second double click waits for the first one to finish unpacking
	HANDLE mutex = CreateMutexA( NULL, FALSE, INSTALL_NAME "Unpack" );
	WaitForSingleObject( mutex, INFINITE );
	{
		Payload p;
		OpenPayload( p );
		if( !IsInstalled( p, dir ) ) InstallWithWindow( p, dir );
	}
	ReleaseMutex( mutex );
	CloseHandle( mutex );

	std::wstring rest = args;
	const std::wstring server_flag = L"--server";
	bool server = rest.compare( 0, server_flag.size(), server_flag ) == 0;
	if( server ) rest.erase( 0, server_flag.size() );
	fs::path exe = dir / ( server ? "server.exe" : "client.exe" );
	std::wstring cmd = L"\"" + exe.wstring() + L"\" " + rest;
	STARTUPINFOW si = { };
	si.cb = sizeof( si );
	PROCESS_INFORMATION pi = { };
	if( !CreateProcessW( exe.c_str(), &cmd[ 0 ], NULL, NULL, FALSE, server ? CREATE_NEW_CONSOLE : 0, NULL, dir.c_str(), &si, &pi ) )
		Fail( "Windows wouldn't start " + exe.u8string() + "\n\nYour antivirus may have blocked it." );
	CloseHandle( pi.hThread );
	CloseHandle( pi.hProcess );
}

// ---- build checks ----

static void SelfTest( const fs::path & game, const fs::path & dir ) {
	auto install = [ & ]() { Payload p; OpenPayload( p ); Install( p, dir ); };
	auto installed = [ & ]() { Payload p; OpenPayload( p ); return IsInstalled( p, dir ); };
	auto compare = [ & ]() {
		std::vector< Entry > entries = ListGame( game );
		for( const Entry & e : entries )
			if( ReadWholeFile( game / fs::u8path( e.path ) ) != ReadWholeFile( dir / fs::u8path( e.path ) ) )
				Fail( "Unpacked file differs: " + e.path );
		return entries.size();
	};
	fs::remove_all( dir );
	if( installed() ) Fail( "An empty folder counts as installed" );
	ULONGLONG start = GetTickCount64();
	install();
	double seconds = ( GetTickCount64() - start ) / 1000.0;
	size_t n = compare();
	if( !installed() ) Fail( "A finished unpack doesn't count as installed" );

	std::ofstream( dir / "base/config.cfg" ) << "mine";
	fs::resize_file( dir / "base/default.cfg", 3 );
	if( installed() ) Fail( "A damaged file wasn't noticed" );
	install();
	compare();
	if( !installed() ) Fail( "The repair didn't work" );
	if( ReadWholeFile( dir / "base/config.cfg" ).size() != 4 ) Fail( "Player settings were overwritten" );
	fs::remove_all( dir );
	printf( "Self test OK: %u files identical, unpacked in %.1f s, repair works, settings kept\n", ( unsigned ) n, seconds );
}

int WINAPI wWinMain( HINSTANCE, HINSTANCE, wchar_t * args, int ) {
	int argc = 0;
	wchar_t ** argv = CommandLineToArgvW( GetCommandLineW(), &argc );
	bool tool = argc == 4 && ( wcscmp( argv[ 1 ], L"--pack" ) == 0 || wcscmp( argv[ 1 ], L"--selftest" ) == 0 );
	if( tool ) freopen( "obj\\launcher.log", "w", stdout );
	try {
		if( !tool ) Run( args );
		else if( wcscmp( argv[ 1 ], L"--pack" ) == 0 ) PackGame( argv[ 2 ], argv[ 3 ] );
		else SelfTest( argv[ 2 ], argv[ 3 ] );
	}
	catch( const std::exception & e ) {
		if( tool ) printf( "FAILED: %s\n", e.what() );
		else MessageBoxW( NULL, fs::u8path( e.what() ).c_str(), L"Cocaine Diesel", MB_ICONERROR );
		fflush( stdout );
		return 1;
	}
	fflush( stdout );
	return 0;
}
