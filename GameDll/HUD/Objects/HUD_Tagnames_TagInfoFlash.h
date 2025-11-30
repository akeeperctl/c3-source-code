#ifndef __HUD_TAGNAMES_INFO_FLASH_H__
#define __HUD_TAGNAMES_INFO_FLASH_H__

//////////////////////////////////////////////////////////////////////////

#include "HUD/HUDUtils.h"
#include "HUD/HUDDefines.h"
#include <IFlashPlayer.h>

#include "Network/Lobby/GameLobby.h"

//////////////////////////////////////////////////////////////////////////

#undef DEBUG_TAGNAMES
#if ENABLE_HUD_EXTRA_DEBUG
#include "Utility/CryWatch.h"
#define DEBUG_TAGNAMES_NEW(level, ...) { HUD_CRYDEBUGWATCH_EQU( level, hud_tagnames_debug, "TAGNAMES",  __VA_ARGS__); }
#define DEBUG_TAGNAMES(...) { DEBUG_TAGNAMES_NEW( 1,  __VA_ARGS__); }
#define DEBUG_TAGNAME_OCCLUSION(...) { HUD_CRYDEBUGWATCH( hud_tagnames_occlude_debug, "TAGNAME OCCLUSION",  __VA_ARGS__); }
static const ColorF COLOR_DEBUG_TagNames(1.0f,0.8f,0.0f);
#else
#define DEBUG_TAGNAMES_NEW(level, ...) (0)
#define DEBUG_TAGNAMES(...) (0)
#define DEBUG_TAGNAME_OCCLUSION(...) (0)
#endif

//////////////////////////////////////////////////////////////////////////

class CHUDCVars;

//////////////////////////////////////////////////////////////////////////

struct SFlashTagFrame
{
	IFlashVariableObject* vo_name;
	IFlashVariableObject* vo_healthbar;
	IFlashVariableObject* vo_vehicleHealthbar;
	IFlashVariableObject* vo_isspeakingicon;

	SFlashTagFrame();

	void Init(IHUDAsset* pAsset, const char* nameTextPath, const char* pathHealthBar, const char* pathVehicleHealthBar, const char* rankIcon, const char* isSpeakingIcon);
	void PreDelete();

	// should only be called when the entity is added/removed.
	void SetName( const char* name, IFlashVariableObject* pRankIcon, IFlashVariableObject* pDeflectionIcon );

	void SetNameVisible( const bool show );

	// Should only be called when the health has changed.
	void SetHealth( const int healthPercent );

	// Should only be called when showing the health.
	void SetHealthVisible( const bool show );

	// Should only be called when the vehicle health has changed.
	void SetVehicleHealth( const int healthPercent );

	// Should only be called when showing the vehicle health.
	void SetVehicleHealthVisible( const bool show );

	// Should be called when the player's speaking state changes.
	void SetIsSpeaking( const bool isSpeaking );

	// Called when depths are swapped.
	void ZSwapWith( SFlashTagFrame& inout_tn );

	void Align(IFlashVariableObject* pRankIcon, IFlashVariableObject* pDeflectionIcon);
};

struct STagInfoFlashRep
{
private :

	typedef CryFixedStringT<DISPLAY_NAME_LENGTH> TPlayerDisplayName; 
	typedef CryFixedStringT<128> TFormattingString; // 128 to fit in the html (64 should be enough but double it!)

public :

	enum ETagInfoFrame{
		eTIF_Friendly      = 1,
		eTIF_FriendlySquad = 2,
		eTIF_Enemy         = 3,
		eTIF_LocalClient   = 5,
		eTIF_NumTags       = eTIF_LocalClient,	// All but dead need storing
		eTIF_Dead          = 6,
		eTIF_Max,
	};

private :

	enum ETagInfoUpdateFlags{
		eTIUF_None            = 0,
		eTIUF_Frame           = BIT(0),
		eTIUF_Name            = BIT(1),
		eTIUF_Health          = BIT(2),
		eTIUF_Rank            = BIT(3),
		eTIUF_NameVisiblity   = BIT(4),
		eTIUF_HealthVisiblity = BIT(5),
		eTIUF_OverallVis      = BIT(6),
		eTIUF_Pos             = BIT(7),
		eTIUF_Speaking        = BIT(8),
		eTIUF_Scale           = BIT(9),
		eTIUF_Alpha           = BIT(10),
		eTIUF_RankVisibility  = BIT(11),
		eTIUF_VehicleHealth   = BIT(11),
		eTIUF_VehicleHealthVis= BIT(12),
		eTIUF_Deflection			= BIT(13),
		eTIUF_ALL             = 0xFFFF
	};

public :

	STagInfoFlashRep();
	void Init(IHUDAsset* pAsset, const int tagidx);
	void PreDelete();
	void Reset(); // should be called when [re]assigning or clearing a tag.
	void ZSwapWith(STagInfoFlashRep& inout_ti);
	void PostZSortUpdate(const EntityId playerId, const CHUDCVars* const pCvars);
	void ForceUpdate();

	void SetFrame(const ETagInfoFrame newFrame);
	void SetOverallVisible(const bool visible);
	void SetHealthVisible(const bool visible);
	void SetVehicleHealthVisible(const bool visible);
	void SetNameVisible(const bool visible);
	void SetPosition(const Vec3 posScreenSpace);
	void SetScale(const float scale, const CHUDCVars* const pCvars);
	void SetAlpha(const float alpha);
	void SetHealth(const int newHealthPercent);
	void SetVehicleHealth(const int newHealthPercent);
	void SetRank(const int newRankId, const int newReincarnationNum);
	void SetRankVisible(const bool visible);
	void SetIsSpeaking(const bool isSpeaking);
	void SetName(const TPlayerDisplayName& name);
	void SetDeflection(const bool bHasDeflection);

	const Vec2 RetDimensions() const { return CHUDUtils::GetMCDimensions(vo_tagname);}

private :

	const TFormattingString GetFormattedRankString(const int rankdId, const ETagInfoFrame curFrame, const CHUDCVars* const pCvars) const;

private :

	// There are 5 frames, but only 4 have content we're interested in.
	// The fifth, the 'death' frame, currently only has an is-dead-icon which does 
	// not need to be modified at run time
	static const uint8   k_numberOfTagnameFrames = eTIF_NumTags;

	SFlashTagFrame        vos_tagnames[k_numberOfTagnameFrames]; // flash pointer to each frame's data one each for friend, squad, enemy, deflection.
	IFlashVariableObject* vo_tagname; // flash object to apply di_tagname's properties to 

	IFlashVariableObject* vo_rankicon; // root container for all rankicons
	IFlashVariableObject* vo_rankiconFriend;
	IFlashVariableObject* vo_rankiconFriendSquad;
	IFlashVariableObject* vo_rankiconEnemy;
	IFlashVariableObject* vo_rankiconLocalPlayer;
	IFlashVariableObject* vo_deflectionIcon;

public :

	ETagInfoFrame         m_curFrame; // which frame are we one.
	SFlashDisplayInfo     m_di_tagname; // pos, alpha, size, etc. in scaleform terms.

	// data stored so we can send to flash only if necessary
	TPlayerDisplayName		m_name;
	float                 m_alpha;
	float                 m_scale;
	int                   m_health;
	int                   m_vehicleHealth;
	int                   m_rankId;
	int                   m_reincarnationNum;

	// flash update flags and state
	int16     m_flags;

public :
	int8     m_curDepth;

//private :

	bool     m_visible;        // currently being drawn
	bool     m_nameVisible;    // currently being drawn
	bool     m_healthVisible;  // currently being drawn
	bool     m_vehicleHealthVisible;  // currently being drawn
	bool     m_rankVisible;  // currently being drawn
	bool     m_isSpeaking;
	bool		 m_bDeflectionIconVisible;
};

#endif // __HUD_TAGNAMES_INFO_FLASH_H__
