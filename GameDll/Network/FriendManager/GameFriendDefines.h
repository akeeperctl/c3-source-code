#ifndef __CGAMEFRIENDDEFINES_H__
#define __CGAMEFRIENDDEFINES_H__

//---------------------------------------------------------------------------

#if defined(XENON)
	#define GAME_MAX_FRIENDS 100
	#define GAME_MAX_PARTY_FRIENDS 8
	#define GAME_MAX_FRIEND_REQUESTS 0
#elif defined(PS3)
	#define GAME_MAX_FRIENDS 100
	#define GAME_MAX_PARTY_FRIENDS 0
	#define GAME_MAX_FRIEND_REQUESTS 0
#else
	#define GAME_MAX_FRIENDS 100
	#define GAME_MAX_PARTY_FRIENDS 0
	#define GAME_MAX_FRIEND_REQUESTS 50
#endif

//---------------------------------------------------------------------------

#endif //__CGAMEFRIENDDEFINES_H__
