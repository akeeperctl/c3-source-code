#ifndef ___HUD_SPECTATORCAMNAVIGATION___
#define ___HUD_SPECTATORCAMNAVIGATION___

#include "HUD/Objects/HUDObject.h"

//------------------------------------------------------

#include "HUD/HUDUtils.h"
#include <CryFixedArray.h>
#include "FrontEnd/FlashFrontEnd.h"
#include "HUD/ControllerButtons.h"
//------------------------------------------------------

class CHUD_SpectatorCamNavigation : public CHUDObject
{
	enum EButtons
	{
		eB_PrevMode,
		eB_NextMode,
		eB_PrevCam,
		eB_NextCam,
		eB_View,

		eB_NumControllerButtons
	};

	enum EUpdateFlags
	{
		eUF_SpecMode			=BIT(0),
		eUF_FollowEntity	=BIT(1),
		eUF_Controls			=BIT(2),

		eUF_All						=BIT(3)-1
	};

	struct SButtonInfo
	{
		const char* pFlashAsset;
		const char* pAction;
		const char* pActionMap;
	};

	static const SButtonInfo s_kButtonInfos[eB_NumControllerButtons];

public :

	CHUD_SpectatorCamNavigation();
	~CHUD_SpectatorCamNavigation();

	// CHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void Update( float fdeltatime );
	virtual void Draw( void );
	virtual void StateActivated( const bool active );
	//~CHUDObject


private :
	CHUDUtils::SFlashShadowedString  m_modeNameText;
	CHUDUtils::SFlashShadowedString  m_playerNameText;
	IFlashVariableObject* m_buttonText_Mode;
	IFlashVariableObject* m_buttonText_View;
	IFlashVariableObject* m_buttonText_Camera;
	
	CControllerButtons m_controllerIcon[eB_NumControllerButtons];
	EControlScheme m_controlScheme;
	EntityId m_followingId;
	uint8 m_specMode;


	uint8 m_updateFlags;
};

#endif //___HUD_SPECTATORCAMNAVIGATION___
