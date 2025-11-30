#ifndef ___HUD_SPECTATORCAMKILLEDBY___
#define ___HUD_SPECTATORCAMKILLEDBY___

#include "HUD/Objects/HUDObject.h"

//------------------------------------------------------

#include "HUD/HUDUtils.h"
#include <CryFixedArray.h>
#include "FrontEnd/FlashFrontEnd.h"
#include "Network/Lobby/SessionNames.h"

//------------------------------------------------------

typedef CHUDObject THOSpectatorKilledByParent;

//------------------------------------------------------

class CHUD_SpectatorCamKilledBy : public THOSpectatorKilledByParent
{
public :

	CHUD_SpectatorCamKilledBy();
	~CHUD_SpectatorCamKilledBy();

	//THOSpectatorKilledByParent
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void StateActivated( const bool active );
	virtual void Update( float fdeltatime );
	virtual void Draw( void );
	//~THOSpectatorKilledByParent


private :

	bool RetrieveStatsAndUpdateStrings( EntityId a, EntityId b );
	void UpdateChangingStrings( EntityId a, EntityId b );

	IFlashVariableObject* m_playerNameText;
	IFlashVariableObject* m_playerScoreText;

	IFlashVariableObject* m_killerNameText;
	IFlashVariableObject* m_killerName2Text;
	IFlashVariableObject* m_killerScoreText;

	IFlashVariableObject* m_healthBar;
	IFlashVariableObject* m_healthBarText;
	IFlashVariableObject* m_healthBarValue;

	IFlashVariableObject* m_armourBar;
	IFlashVariableObject* m_armourBarText;
	IFlashVariableObject* m_armourBarValue;

	CryFixedStringT<DISPLAY_NAME_LENGTH> m_killerName;

	bool m_valid;
};

#endif //___HUD_SPECTATORCAMKILLEDBY___
