#ifndef __HUD_INTERACTIVE_H__
#define __HUD_INTERACTIVE_H__

#include "HUD/HUDTypes.h"
#include "HUD/Objects/HUDObject.h"
#include "HUD/ControllerButtons.h"
#include "HUD/WeaponIcon.h"
#include "FrontEnd/FlashFrontEndTypes.h"

//-----------------------------------------------------------------------------------------------------

class CHUDInteractionDisplay
{
public:
	enum eInteractiveObjType
	{
		eIOT_NONE = 0,
		eIOT_PICKUP_ITEM,
		eIOT_EXCHANGE_ITEM,
		eIOT_THROW_OBJ,
		eIOT_STOP_USING_OBJ,
		eIOT_GRAB_ENEMY,
		eIOT_LOOKAT,
		eIOT_KICK,
	};

	CHUDInteractionDisplay()
	: m_message(L"")
	, m_class("None")
	, m_duration(0.0f)
	, m_timer(0.0f)
	, m_entityId(0)
	, m_dirty(false)
	, m_bUseLowOpacityAlpha(false)
	, m_interactiveObjType(eIOT_NONE)
	, m_bShouldSerialize(false)
	{

	}

	virtual ~CHUDInteractionDisplay()
	{
	}

	void SetDuration(const float duration)
	{
		m_duration = duration;
		m_timer = duration;
	}

	void Update(float frameTime)
	{
		if(m_timer>0.0f)
			m_timer -= frameTime;
	}

	bool IsActive() const
	{
		return m_timer>0.0f || m_duration==-1.0f;
	}

	void Clear()
	{
		m_duration = 0.0f;
		m_timer = -1.0f;
		m_dirty = true;
	}

	void Serialize(TSerialize ser, const char* objName)
	{
		if(ser.BeginOptionalGroup(objName, true))
		{
			SerializeData(ser);
			ser.EndGroup();
		}
	}

protected:
	virtual void SerializeData(TSerialize ser)
	{
		ser.Value("m_messageId",m_messageId);

		m_specialParseKeyData.SerializeData(ser);

		ser.Value("m_class",m_class);
		ser.Value("m_duration",m_duration);
		ser.Value("m_timer",m_timer);
		ser.Value("m_entityId",m_entityId);
		ser.Value("m_dirty",m_dirty);
		ser.Value("m_interactiveObjType",m_interactiveObjType);
		ser.Value("m_shouldSerialize", m_bShouldSerialize);
		ser.EndGroup();
	}

public:
	TInteractiveMsgLocalizedStr					m_message;
	TInteractiveMsgStr									m_messageId;						
	CryFixedStringT<32>									m_class;
	SInteractiveMsgSpecialParseKeyData	m_specialParseKeyData;
	float																m_duration;
	float																m_timer;
	EntityId														m_entityId;
	bool																m_bShouldSerialize;
	bool																m_dirty;
	bool																m_bUseLowOpacityAlpha;
	uint16															m_interactiveObjType;
};

//-----------------------------------------------------------------------------------------------------

struct IFlashPlayer;

class CHUD_Interactive : public CHUDObject
{
public:

	enum eReasonsToHide
	{
		eHide_None = 0,
		eHide_SuitMenu = BIT(0),
		eHide_BattleAreaWarning = BIT(1),
		eHide_CutScene = BIT(2),
		eHide_CustomizationMenu = BIT(3),
	};

	enum eReasonToShow
	{
		eShow_None = 0,
		eShow_FlowGraph = BIT(1),
	};

	enum EEffectState
	{
		eES_None = 0,
		eES_FadingIn	= BIT(1),
		eES_Showing		=	BIT(2),
		eES_FadingOut = BIT(3),
	};

	CHUD_Interactive();
	virtual ~CHUD_Interactive();

	virtual void Init();
	virtual void PreDelete();
	virtual void Update(float frameTime);
	virtual bool NeedSerialize() {return true;}
	virtual void Serialize(TSerialize ser);

	virtual void OnHUDEvent(const SHUDEvent& event);

protected:
	virtual void						CreateInteractionDisplays();
	virtual void            Show(const bool show);
	virtual void						ShowOnDemand(const bool bShow);
	virtual void						UpdateWaitingConsoleFields();
	void										InitElements();
	void										DestroyInteractionDisplays();
	void										InitFromFlashPlayer(IFlashPlayer* pFlashPlayer);
	void										UpdateDisplay(const float frameTime);
	void										UpdateDisplayFields( CHUDInteractionDisplay* pCurrent );
	void										UpdateUsable(const bool activate, EntityId usable, EntityId swapEntityId, EInteractionType interactionType, const char* customMsg, const float duration);
	const char*							GetItemName(const EntityId item) const;
	void										InteractionRequest(const bool activate, const char* message,  const char* action, const char* actionmap, const float duration, const bool bGameRulesRequest, const bool bShouldSerialize); // Deprecated, SetInteractionMsg should be used instead in future
	void										SetInteractionTypeMsg(const EHUDInteractionMsgType interactionType, const char* message, const float duration, const bool bShouldSerialize, const char* action, const char* actionmap, const char* szExtraParam1);
	void										SetInteractionMsg(const EHUDInteractionMsgType interactionType, 
																			      const char* message, 
																						const float duration, 
																						const bool bShouldSerialize, 
																						const char* interactionAction,									// Interaction types only (But don't need if using new method (i.e. message="Press [[ACTIONNAME,ACTIONMAPNAME]] to do action")
																						const char* interactionActionmap,								// Interaction types only (But don't need if using new method (i.e. message="Press [[ACTIONNAME,ACTIONMAPNAME]] to do action")
																						const EntityId usableEntityId,									// Usable types only
																						const EntityId usableSwapEntityId,							// Usable types only
																						const EInteractionType usableInteractionType,   // Usable types only
																						const char* szExtraParam1);											// Used as a parameter for %2 for non usable msgs
	void										ClearInteractionMsg(const EHUDInteractionMsgType interactionType, const char* onlyRemoveMsg, const float fadeOutTime=-1.f);
	void										ClearInteractionMsg(CHUDInteractionDisplay* pDisplay, const float fadeOutTime=-1.f);

	CHUDInteractionDisplay*	GetInteractionDisplay(const int iTypeIndex);
	CHUDInteractionDisplay*	GetActiveInteractionDisplay();

	bool										DetermineSpecialParseKey(CHUDInteractionDisplay* pDisplay, const char* action, const char* actionmap);
	
	void SetEffectState(const EEffectState effectState, const float overrideTime=-1.f);
	void UpdateEffect(const float fFrameTime, CHUDInteractionDisplay* pCurrent);
	void OnReloaded(const bool bFromDynamicLoad);

	void StopCustomInputAction();
	void UpdateCustomInputAction(const float fFrameTime);
	ILINE bool IsCustomInputActionActive() const { return m_bCustomInputActionActive; }

	typedef std::vector<CHUDInteractionDisplay*> TInteractionTypes;
	TInteractionTypes				m_interactionTypes;
	SInteractiveMsgFlashObjects m_msgFlashObjects;
	CHUDInteractionDisplay*	m_pLastActiveCHUDInteractionDisplay;

	CWeaponIcon							m_weaponIcon;

	IHUDAsset*							m_pInteractiveAsset;

	float										m_fFadeOutTime;
	float										m_fCurrentEffectTime;

	float										m_fCustomInputActionTime;

	EEffectState						m_effectState;
	EntityId								m_currentHighlightedUsableEntity;
	EntityId								m_stopUsingEntity;
	int               			m_forceDraw;
	int											m_iNumInteractionTypes;
	uint16									m_forceHide;
	uint16									m_forceShow;

	bool										m_showing;
	bool									  m_bfirstTimeActionHackeuhmFix; // Strange issue with flash "fix"
	bool										m_bLocked;
	bool										m_bWaitingForConsoleObjUpdate;
	bool										m_bTrackingUseHold;
	bool										m_bCustomInputActionActive;
};

#endif

