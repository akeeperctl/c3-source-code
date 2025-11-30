#ifndef __NETWORKDEFINES_H__
#define __NETWORKDEFINES_H__

//---------------------------------------------------------------------------

#if !(defined(_XBOX) || defined(_PS3))
#define IMPLEMENT_PC_BLADES 1
#define USE_SERVER_IMAGE_CACHE 1
#define USE_BLAZE_PC USE_BLAZE
#else
#define IMPLEMENT_PC_BLADES 0
#define USE_SERVER_IMAGE_CACHE 0
#define USE_BLAZE_PC 0
#endif 

#if /*!defined(PROFILE) && */!defined(_RELEASE)
#define GFM_ENABLE_EXTRA_DEBUG 1
#else
#define GFM_ENABLE_EXTRA_DEBUG 0
#endif

#ifdef USE_BLAZE
 #define ONLINE_NAME_RESTRICT_CHARS "\"-~^\\\\"			// TODO: Get blaze name restrict chars
 #define ONLINE_PASSWORD_RESTRICT_CHARS "!-~^\\\\"	// TODO: Get blaze password restrict chars
#elif USE_CRYLOBBY_GAMESPY
 #define ONLINE_NAME_RESTRICT_CHARS "\"-~^\\\\"
 #define ONLINE_PASSWORD_RESTRICT_CHARS "!-~^\\\\"
#else
 #define ONLINE_NAME_RESTRICT_CHARS ""
 #define ONLINE_PASSWORD_RESTRICT_CHARS ""
#endif

//---------------------------------------------------------------------------

#endif // __NETWORKDEFINES_H__
