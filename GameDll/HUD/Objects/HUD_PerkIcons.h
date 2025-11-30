#ifndef ___HUD_PERKICONS_H___
#define ___HUD_PERKICONS_H___

#include "HUD/Objects/HUDObject.h"

// defined before HUD_PerkIconInstance.h which uses it
#define HUD_PERKS_PLAY_IN_FLASH 0 

#include "HUD/Objects/HUD_PerkIconInstance.h"

#define HUD_PERK_SLOTS 3
#define HUD_TEAM_PERK_SLOTS 1
#define HUD_FATALITY_PERK_SLOTS 1

class CHUD_PerkIcons : public CHUDObject
{
private :
	typedef CHUDObject inherited;

	enum EPIT {
		EPIT_UNKNOWN = -1,
		EPIT_PLAYER_PERK=0,
		EPIT_TEAM_PERK,
		EPIT_FATALITY,
		EPIT_NUM_TYPES // KEEP LAST
	};

public :
	CHUD_PerkIcons();
	virtual ~CHUD_PerkIcons();

	//CHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void Update( float deltaftime );
	virtual void Draw( void );
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void SetVisible( const bool show );
	//~CHUDObject

	void GotoAndStop( const int frameId );
	void GotoAndPlay( const int frameId );

private :

	CHUD_PerkIcon* IsPerkUsed( const EPerks perkId, CHUD_PerkIcon* perkArray, const int arraySize ) const;
	CHUD_PerkIcon* GetFirstFreeIcon( CHUD_PerkIcon* perkArray, const int arraySize ) const;

	void OnPerkIconChanged( const EPerks perkId, const bool active, const bool allowMultipleOfSamePerk);
	void UpdatePerkIcons( const EPerks perkId, CPlayer* pLocalPlayer, CHUD_PerkIcon* perkArray, const int arraySize, const EPIT type, const bool active, float timeRemaining, const bool allowMultipleOfSamePerk);

private :
	
	IHUDAsset *m_perksAsset;
	//IHUDAsset *m_teamPerkAsset;
	IHUDAsset *m_fatalityPerkAsset;

	IFlashVariableObject* m_rootClip;
	//IFlashVariableObject* m_teamPerkRootClip;
	IFlashVariableObject* m_fatalityPerkRootClip;

	CHUD_PerkIcon m_perkReps[HUD_PERK_SLOTS];
	//CHUD_PerkIcon m_teamPerkReps[HUD_TEAM_PERK_SLOTS];
	CHUD_PerkIcon m_fatalityPerkReps[HUD_FATALITY_PERK_SLOTS];

	int           m_perkCounts[EPIT_NUM_TYPES];
	
	enum PerksAssetState
	{
		PERK_ASSET_STATE_NOT_STARTED=0,
		PERK_ASSET_STATE_DISPLAYING,
		PERK_ASSET_STATE_HIDDEN,
	};

	PerksAssetState m_state;

	float					m_perksTimeout;
#if !HUD_PERKS_PLAY_IN_FLASH
	float					m_frameAdvanceRemainder;
#endif

};

#endif //___HUD_PERKICONS_H___
