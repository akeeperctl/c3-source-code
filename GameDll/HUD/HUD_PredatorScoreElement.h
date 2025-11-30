#ifndef ___HUD_PREDATORSCORELEMENT___
#define ___HUD_PREDATORSCORELEMENT___

#include "HUD/Objects/HUDObject.h"
#include "Audio/AudioSignalPlayer.h"

#include "Network/Lobby/SessionNames.h"


#define ICONS_IN_ASSET 16

class CHUD_PredatorScoreElement : public CHUDObject
{
private:

	enum EIconColor
	{
		eIC_Blue,
		eIC_Red,
		eIC_Grey
	};

public :
	CHUD_PredatorScoreElement();

	// CHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );

	virtual void Draw( void );
	virtual void OnHUDEvent(const SHUDEvent& eventData);
	virtual void Update( float frameTime );
	// ~CHUDObject

private:

	enum EHunterTeam
	{
		eHT_None,
		eHT_Marines,
		eHT_Hunters
	};

	struct SPlayerData
	{
		SPlayerData()
			: m_bIsHunter(false)
			, m_positionIn3Last(0)
		{}

		CryFixedStringT<DISPLAY_NAME_LENGTH>	m_name;
		int																		m_positionIn3Last;
		bool																	m_bIsHunter;
	};

	typedef std::map<EntityId, SPlayerData> TPlayerDataMap;

	void ShowLast3Names();
	void HideLast3Names();
	void CrossOutName(const EntityId &playerId);
	
	void UpdateIcons();
	void UpdatePlayerIconColor(int index, bool bIsHunter, EIconColor color);
	void UpdateBattleStatus();

	void SoldiersLeftBigMessage() const;

	CAudioSignalPlayer					m_timeCountdown;

	TPlayerDataMap							m_playerData;

	IHUDAsset										*m_pAsset;
	IFlashVariableObject				*m_pGameTime;
	IFlashVariableObject				*m_pGameTimeText;
	IFlashVariableObject				*m_pRoundsNumbers;

	int													m_numRemainingSoldiers;
	int													m_numPredators;

	float												m_previousRemainingTime;

	bool												m_bForceAllMarinesDead;
	bool												m_bLocalPlayerIsSoldier;
	bool												m_bShowingLast3List;
	bool												m_bGracePeriod;
	bool												m_bBetweenRounds;
	bool												m_bRoundAboutToStart;
	bool												m_bMustUpdateRoundsNumber;
};

#endif // ___HUD_PREDATORSCORELEMENT___
