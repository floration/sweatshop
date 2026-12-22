#pragma once
namespace power {
struct Round {
	float hp[2] = {};
	int winner = -1;
	constexpr void start( int left, int right, int unit = 500 ) {
		hp[0] = hp[1] = float( unit * ( left > right ? left : right ) );
		winner = -1;
	}
	constexpr void hurt( int side, float before, float damage, bool falling ) {
		if( winner >= 0 || before <= 0 || damage <= 0 || side < 0 || side > 1 ) return;
		float cost = falling ? 50.0f : ( before < damage ? before : damage );
		hp[side] -= cost;
		if( hp[side] <= 0 ) {
			hp[side] = 0;
			winner = 1 - side;
		}
	}
};
constexpr bool won( int wins ) { return wins >= 3; }
constexpr bool check() {
	Round r;
	r.start( 2, 4 );
	if( r.hp[0] != 2000 || r.hp[1] != 2000 ) return false;
	r.hurt( 0, 1, 9999, true );
	r.hurt( 1, 145, 9999, true );
	if( r.hp[0] != 1950 || r.hp[1] != 1950 ) return false;
	r.hurt( 1, 12, 100, false );
	if( r.hp[1] != 1938 ) return false;
	r.hurt( 0, 1940, 1940, false );
	r.hurt( 0, 8, 9999, true );
	r.hurt( 1, 2000, 2000, false );
	return r.hp[0] == 0 && r.winner == 1 && r.hp[1] == 1938 && !won(2) && won(3);
}
static_assert( check() );
}
