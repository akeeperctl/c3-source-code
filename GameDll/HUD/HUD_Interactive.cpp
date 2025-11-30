#include "StdAfx.h"

#include "HUD_Interactive.h"

#include "HUD/HUDDefines.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDSilhouettes.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUD_Serializer.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontendUtils.h"
#include "FrontEnd/StoryInfoPopup.h"

#include "Game.h"
#include "IItemSystem.h"
#include "Utility/CryWatch.h"
#include "Player.h"
#include "IVehicleSystem.h"
#include "PlayerPlugin_Interaction.h"
#include "HackingManager.h"

//////////////////////////////////////////////////////////////////////////

// Special parse key to replace %1 in text_ui_messages
#define SPECIALPARSEKEY "[key]"
#define SPECIALPARSEKEYW L"[key]"
#define SPECIALPARSEKEYLENGTH 5

#define ALPHA_LOWOPACITY 50.0f
#define ALPHA_NORMALOPACITY 100.0f

#define MSGTYPESERIALIZENAME_INTERACTION "Interaction"
#define MSGTYPESERIALIZENAME_HELPERHINT_HIGHPRIORITY "HelperHighPriority"
#define MSGTYPESERIALIZENAME_INTERACTION_GAMERULES "GameRulesInteraction"

CHUD_Interactive::CHUD_Interactive()
: m_forceDraw( 0 )
, m_iNumInteractionTypes(0)
, m_forceShow( eShow_None)
, m_forceHide (eHide_None)
, m_pLastActiveCHUDInteractionDisplay(NULL)
, m_pInteractiveAsset(NULL)
, m_bfirstTimeActionHackeuhmFix(false)
, m_bLocked(false)

, m_currentHighlightedUsableEntity(0)
, m_stopUsingEntity(0)

, m_bWaitingForConsoleObjUpdate(false)

, m_showing(false)

, m_fFadeOutTime(0.0f)
, m_fCurrentEffectTime(0.0f)
, m_fCustomInputActionTime(0.0f)
, m_effectState(eES_None)
, m_bTrackingUseHold(false)
, m_bCustomInputActionActive(false)
{
	REGISTER_CVAR2("hud_forceInteractive", &m_forceDraw, m_forceDraw, 0, "Draw safe areas.");
}



CHUD_Interactive::~CHUD_Interactive()
{
	DestroyInteractionDisplays();
	gEnv->pConsole->UnregisterVariable("hud_forceInteractive", true);
}



void CHUD_Interactive::Init()
{
	CreateInteractionDisplays();

	InitElements();
}



void CHUD_Interactive::InitElements()
{
	IHUDAsset* pAsset = GetAsset("text2D");
	IFlashPlayer* pFlashPlayer = NULL;
	if (pAsset->IsLoaded())
	{
		pFlashPlayer = pAsset->GetFlashPlayer();
	}

	if(pFlashPlayer)
	{
		pFlashPlayer->StereoEnforceFixedProjectionDepth(true);
		pFlashPlayer->EnableMaskedRendering(true);
		pFlashPlayer->StereoSetCustomMaxParallax(MAX_STEREO_PARALAX);
	}

	InitFromFlashPlayer(pFlashPlayer);

	m_pInteractiveAsset = pAsset;
	m_weaponIcon.Setup(pAsset, "Root_Interaction_Text", "Weapons");
}



void CHUD_Interactive::PreDelete()
{
	m_msgFlashObjects.Clear();
	m_weaponIcon.Clear();
	m_pInteractiveAsset = NULL;
}



void CHUD_Interactive::Update(float frameTime)
{
	UpdateCustomInputAction(frameTime);

	for (int i = 0; i < m_iNumInteractionTypes; i++)
	{
		m_interactionTypes[i]->Update(frameTime);
	}
	
	#if ENABLE_HUD_EXTRA_DEBUG
		if( m_forceDraw )
		{
			if(m_interactionTypes[eHIMT_INTERACTION]->IsActive() )
			{
				m_interactionTypes[eHIMT_INTERACTION]->SetDuration(0.0f);
				m_interactionTypes[eHIMT_USABLE]->SetDuration(1.0f);
				m_interactionTypes[eHIMT_USABLE_LOOK]->SetDuration(1.0f);
				m_interactionTypes[eHIMT_HELPERHINT_HIGHPRIORITY]->SetDuration(1.0f);
			}
			else
			{
				m_interactionTypes[eHIMT_INTERACTION]->SetDuration(1.0f);
				m_interactionTypes[eHIMT_USABLE]->SetDuration(0.0f);
				m_interactionTypes[eHIMT_USABLE_LOOK]->SetDuration(0.0f);
				m_interactionTypes[eHIMT_HELPERHINT_HIGHPRIORITY]->SetDuration(0.0f);
			}
		}
	#endif //ENABLE_HUD_EXTRA_DEBUG
	if (m_bfirstTimeActionHackeuhmFix && !m_bLocked)
	{
		m_bWaitingForConsoleObjUpdate = true;
		UpdateWaitingConsoleFields();
		m_bLocked = true;
	}

	if(g_pGame->GetFlashFrontEnd()->IsCustomizing())
	{
		m_forceHide |= eHide_CustomizationMenu;
	}
	else
	{
		m_forceHide &= ~eHide_CustomizationMenu;
	}

	UpdateDisplay(frameTime);

	if(m_pInteractiveAsset && m_pInteractiveAsset->IsLoaded())
	{
		m_pInteractiveAsset->Update(frameTime);
	}
}

void CHUD_Interactive::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
	case eHUDEvent_OnInteractiveHintDraw:
		{
			if(m_pInteractiveAsset && m_pInteractiveAsset->IsLoaded())
			{
				m_pInteractiveAsset->Draw();
			}
		}
		break;
	case eHUDEvent_OnInteractionUseHoldTrack:
		{
			const bool bActiveated = event.GetData(0).GetBool();
			m_bTrackingUseHold = bActiveated;

			if (m_msgFlashObjects.IsInited())
			{
				if (m_msgFlashObjects.m_bButton1IsUseAction)
				{
					m_msgFlashObjects.m_pButton->SetDisplayButtonHolds(bActiveated);
				}

				if (m_msgFlashObjects.m_bButton2IsUseAction)
				{
					m_msgFlashObjects.m_pButton2->SetDisplayButtonHolds(bActiveated);
				}
			}
		}
		break;
	case eHUDEvent_OnInteractionUseHoldActivated:
		{
			const bool bSuccessful = event.GetData(0).GetBool();
			if (m_msgFlashObjects.IsInited())
			{
				if (m_msgFlashObjects.m_bButton1IsUseAction)
				{
					m_msgFlashObjects.m_pButton->HoldTriggered(bSuccessful);
					m_msgFlashObjects.m_pButton->SetDisplayButtonHolds(false);
				}

				if (m_msgFlashObjects.m_bButton2IsUseAction)
				{
					m_msgFlashObjects.m_pButton2->HoldTriggered(bSuccessful);
					m_msgFlashObjects.m_pButton2->SetDisplayButtonHolds(false);
				}
			}
			
			const float triggeredAnimFadeTime = 0.35f;
			ClearInteractionMsg(eHIMT_USABLE, NULL, bSuccessful ? triggeredAnimFadeTime : -1.f); // override fade out time to match triggered animation time

			m_bTrackingUseHold = false;
		}
		break;
	case eHUDEvent_OnUsableChanged :
		{
			const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();

			const SInteractionInfo* pInteractionInfo = (const SInteractionInfo*)event.GetData(0).GetPtr();
			CRY_ASSERT(pInteractionInfo != NULL);
			if (pInteractionInfo)
			{
				bool lookAt = event.GetData(1).GetBool();
				bool bShowHint = !pInteractionInfo->lookAtInfo.forceLookAt;
				bool activate = true;
				if (lookAt)
				{
					if (pInteractionInfo->lookAtInfo.lookAtTargetId == 0)
					{
						activate = false;
					}

					if (bShowHint)
					{
						if (activate && pCvars->hud_interactive_enable) // Only showing msg is blocked from cvar, not hiding
						{
							SetInteractionTypeMsg(eHIMT_USABLE_LOOK, "@ui_interaction_lookAt", -1.0f, false, "lookAt", "crysis2_common", "");
						}
						else
						{
							ClearInteractionMsg(eHIMT_USABLE_LOOK, NULL);
						}
					}
				}
				else
				{
					if (bShowHint)
					{
						UpdateUsable(activate, pInteractionInfo->interactiveEntityId, pInteractionInfo->swapEntityId, pInteractionInfo->interactionType, pInteractionInfo->interactionCustomMsg.c_str(), pInteractionInfo->displayTime);
					}
				}
			}
		}
		break;
	case eHUDEvent_OnInteractionRequest :
		{
			const bool activate = event.GetData(0).GetBool();

			const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
			if (activate == false || pCvars->hud_interactive_enable) // Only showing msg is blocked from cvar, not hiding
			{
				const char* msg = static_cast<const char*>(event.GetData(1).GetPtr());
				const char* action = static_cast<const char*>(event.GetData(2).GetPtr());
				const char* actionmap = static_cast<const char*>(event.GetData(3).GetPtr());
				const float duration = event.GetData(4).GetFloat();
				const bool bGameRulesRequest = event.GetData(5).GetBool();
				const bool bFlowgraphReq = event.GetData(6).GetBool();
				const bool bShouldSerialize = event.GetData(7).GetBool();
				m_forceShow = (bFlowgraphReq ? eShow_FlowGraph : m_forceShow);
				InteractionRequest( activate, msg, action, actionmap, duration, bGameRulesRequest, bShouldSerialize );
			}
		}
		break;
	case eHUDEvent_OnSetInteractionMsg :
		{
			const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
			if (pCvars->hud_interactive_enable)
			{
				const EHUDInteractionMsgType interactionType = static_cast<const EHUDInteractionMsgType>(event.GetData(0).GetInt());
				const char* message = static_cast<const char*>(event.GetData(1).GetPtr());
				const float duration = event.GetData(2).GetFloat();
				const bool bShouldSerialize = event.GetData(3).GetBool();
				const char* interactionAction = static_cast<const char*>(event.GetData(4).GetPtr());
				const char* interactionActionmap = static_cast<const char*>(event.GetData(5).GetPtr());
				const EntityId usableEntityId = static_cast<const EntityId>(event.GetData(6).GetInt());
				const EntityId usableSwapEntityId = static_cast<const EntityId>(event.GetData(7).GetInt());
				const EInteractionType usableInteractionType = static_cast<const EInteractionType>(event.GetData(8).GetInt());
				const char* szExtraParam1 = static_cast<const char*>(event.GetData(9).GetPtr());
				const bool bFlowgraphReq = event.GetData(10).GetBool();
				m_forceShow = (bFlowgraphReq ? eShow_FlowGraph : m_forceShow);

				SetInteractionMsg(interactionType,
													message,
													duration,
													bShouldSerialize,
													interactionAction,
													interactionActionmap,
													usableEntityId,
													usableSwapEntityId,
													usableInteractionType,
													szExtraParam1);
			}
		}
		break;
	case eHUDEvent_OnClearInteractionMsg :
		{
			const EHUDInteractionMsgType interactionType = static_cast<const EHUDInteractionMsgType>(event.GetData(0).GetInt());
			const char* onlyRemoveMsg = static_cast<const char*>(event.GetData(1).GetPtr());
			float fadeOutTime = -1.0f;
			if(event.GetDataSize()>2)
			{
				fadeOutTime = event.GetData(2).GetFloat();
			}
			ClearInteractionMsg(interactionType, onlyRemoveMsg, fadeOutTime);
		}
		break;
	case eHUDEvent_LeavingBattleArea :
		m_forceHide |= eHide_BattleAreaWarning;
		break;
	case eHUDEvent_ReturningToBattleArea :
		m_forceHide &= ~eHide_BattleAreaWarning;
		break;
	case eHUDEvent_OnBeginCutScene:
		m_forceHide |= eHide_CutScene;
		break;
	case eHUDEvent_OnEndCutScene:
		m_forceHide &= ~eHide_CutScene;
		break;
	/*case eHUDEvent_OnSuitMenuOpened :
		m_forceHide |= eHide_SuitMenu;
		break;
	case eHUDEvent_OnSuitMenuClosed :
		m_forceHide &= ~eHide_SuitMenu;
		break;*/
	case eHUDEvent_OnEndActivateNewState	:
		Show(false); // Force hide, if 'interacting' the next update will show the interaction again.
		break;
	case eHUDEvent_OnControlSchemeSwitch	:
		if (m_showing)
		{
			const EControlScheme curControlScheme = static_cast<EControlScheme>(event.GetData(0).GetInt());
			const EControlScheme prevControlScheme = static_cast<EControlScheme>(event.GetData(1).GetInt());

			// Text will need to change depending on control scheme
			CHUDInteractionDisplay* pCurrent = GetActiveInteractionDisplay();
			if (pCurrent != NULL)
			{
				if ( (curControlScheme != eControlScheme_Keyboard && curControlScheme != eControlScheme_KeyboardMouse) ||
					   (prevControlScheme != eControlScheme_Keyboard && prevControlScheme != eControlScheme_KeyboardMouse) ) // Don't need a visual update for keyboard + keyboardmouse
				{
					pCurrent->m_dirty = true;
				}
			}
		}
		break;
	case eHUDEvent_OnItemSelected:
		{
			EntityId selectedItem = (EntityId)event.eventIntData;
			if (selectedItem && selectedItem != m_stopUsingEntity)
			{
				m_stopUsingEntity = 0;
			}
		}
		break;
	case eHUDEvent_ShowNoAmmoWarning:
		{
			if (event.GetDataSize())
			{
				const bool bDropping = event.GetData(0).GetBool();
				if (!bDropping)
				{
					m_stopUsingEntity = 0;
				}
			}
		}
		break;
	case eHUDEvent_OnHUDReload :
		{
			const bool bFromDynamicLoad = event.GetData(1).GetBool();
			OnReloaded(bFromDynamicLoad);
		}
		break;
	case eHUDEvent_OnLocalPlayerDeath :
		{		
			// Show the input needed to load from last saved game
			if (!gEnv->bMultiplayer)
			{
				SetInteractionMsg(eHIMT_INTERACTION_ESSENTIAL, "@ui_interaction_loadlastsavegame", -1.0f, false, "respawn", "crysis2_common", 0, 0, eInteraction_None, "");
			}
		}
		break;
	case eHUDEvent_OnSetCustomInputAction:
		{
			const char* szCustomInputAction = static_cast<const char*>(event.GetData(0).GetPtr());
			if (szCustomInputAction)
			{
				if (strcmp(szCustomInputAction, "storyinfo_openitem") == 0)
				{
					const int iCustomInputActionEnabled = GetGameConstCVar(g_storyinfo_openitem_enabled);
					if (iCustomInputActionEnabled != 0)
					{
						if (!IsCustomInputActionActive())
						{
							bool bCanUseCustomInputAction = true;
							CHUDInteractionDisplay*	pEssentialHint = GetInteractionDisplay(eHIMT_INTERACTION_ESSENTIAL);
							CHUDInteractionDisplay*	pHighestHint = GetInteractionDisplay(eHIMT_INTERACTION_HIGHESTPRIORITY);
							if ((pEssentialHint && pEssentialHint->IsActive()) || (pHighestHint && pHighestHint->IsActive())) // Only showing if no super high priority hints
							{
								bCanUseCustomInputAction = false;
							}

							if (bCanUseCustomInputAction)
							{
								const float fActionActiveTime = event.GetData(1).GetFloat();
								SetInteractionMsg(eHIMT_CUSTOMACTION, "@ui_interaction_storyinfo_openitem", fActionActiveTime, false, "menu_storyinfo_openitem", "menu", 0, 0, eInteraction_None, "");
								m_fCustomInputActionTime = fActionActiveTime;
								m_bCustomInputActionActive = true;
							}
						}
					}
				}
			}
		}
		break;
	case eHUDEvent_OnCustomInputAction:
		{
			if (IsCustomInputActionActive())
			{
				m_fCustomInputActionTime = 0.0f;

				const char* szCustomInputAction = static_cast<const char*>(event.GetData(0).GetPtr());
				if (szCustomInputAction)
				{
					if (strcmp(szCustomInputAction, "storyinfo_openitem") == 0)
					{
						const int iCustomInputActionEnabled = GetGameConstCVar(g_storyinfo_openitem_enabled);
						if (iCustomInputActionEnabled != 0)
						{
							StopCustomInputAction();
							CStoryInfoPopup::ShowAndFocusOnContent(CStoryInfoPopup::GetStoredFocusContentId(), false, true);
						}
					}
				}
			}
		}
		break;
	}
}

void CHUD_Interactive::CreateInteractionDisplays()
{
	m_interactionTypes.reserve(eHIMT_NUMTYPES);
	for (int i = 0; i < eHIMT_NUMTYPES; i++)
	{
		m_interactionTypes.push_back(new CHUDInteractionDisplay());
	}
	m_iNumInteractionTypes = eHIMT_NUMTYPES;

	m_interactionTypes[eHIMT_USABLE_LOOK]->m_interactiveObjType = CHUDInteractionDisplay::eIOT_LOOKAT;
}

void CHUD_Interactive::DestroyInteractionDisplays()
{
	for (size_t i = 0; i < m_interactionTypes.size(); i++)
	{
		CHUDInteractionDisplay* pInteractionDisplay = m_interactionTypes[i];
		SAFE_DELETE(pInteractionDisplay);
	}

	m_interactionTypes.clear();
	m_iNumInteractionTypes = 0;
}

void CHUD_Interactive::InitFromFlashPlayer(IFlashPlayer* pFlashPlayer)
{
	m_msgFlashObjects.Init(pFlashPlayer, "_root");
}

void CHUD_Interactive::UpdateDisplay(const float frameTime)
{
	bool bShow = m_forceHide==eHide_None;
	if (!bShow)
	{
		bShow = m_forceShow != eShow_None;
	}
	
	CHUDInteractionDisplay* pCurrent = GetActiveInteractionDisplay();
	if (pCurrent == NULL)
	{
		bShow = false;
	}

	const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	assert(pCvars != NULL);
	if (bShow && !pCvars->hud_inputprompts_enabled)
	{
		bShow = false;
	}

	Show(bShow);

	if (!bShow) // Don't need to update if hidden
	{
		return;
	}

	CRY_ASSERT(pCurrent != NULL); // Return above if was null

	if (pCurrent != m_pLastActiveCHUDInteractionDisplay || pCurrent->m_dirty == true)
	{
		m_bWaitingForConsoleObjUpdate = false; // Possible need to ignore update if dirty happened before frame update

		float fActionIconAlpha;
		if (!pCurrent->m_bUseLowOpacityAlpha)
		{
			fActionIconAlpha = ALPHA_NORMALOPACITY;
		}
		else
		{
			fActionIconAlpha = ALPHA_LOWOPACITY;
		}

		switch (pCurrent->m_interactiveObjType)
		{
			case CHUDInteractionDisplay::eIOT_PICKUP_ITEM:
			case CHUDInteractionDisplay::eIOT_EXCHANGE_ITEM:
				{
					m_weaponIcon.SetIcon(pCurrent->m_entityId, fActionIconAlpha, "Empty");
				}
				break;
		case CHUDInteractionDisplay::eIOT_THROW_OBJ:
		case CHUDInteractionDisplay::eIOT_STOP_USING_OBJ:
		case CHUDInteractionDisplay::eIOT_GRAB_ENEMY:
		case CHUDInteractionDisplay::eIOT_LOOKAT:
		case CHUDInteractionDisplay::eIOT_KICK:
			m_weaponIcon.SetIcon("None", fActionIconAlpha);
			break;
		default:
			m_weaponIcon.SetIcon(pCurrent->m_class.c_str(), fActionIconAlpha);
			break;
		}

		UpdateDisplayFields(pCurrent);

		pCurrent->m_dirty = false;

		SetEffectState(eES_FadingIn);
		m_pLastActiveCHUDInteractionDisplay = pCurrent;
	}
	else
	{
		UpdateWaitingConsoleFields();
	}

	UpdateEffect(frameTime, pCurrent);

	// Update Buttons holds - animation of hold duration on the button icon
	if (m_bTrackingUseHold)
	{
		if (pCurrent)
		{
			if (m_msgFlashObjects.m_bButton1IsUseAction)
			{
				if (m_msgFlashObjects.IsInited())
				{
					m_msgFlashObjects.m_pButton->UpdateHoldProgress();
				}
			}

			if (m_msgFlashObjects.m_bButton2IsUseAction)
			{
				if (m_msgFlashObjects.IsInited())
				{
					m_msgFlashObjects.m_pButton2->UpdateHoldProgress();	
				}
			}
		}
	}
}



void CHUD_Interactive::UpdateDisplayFields( CHUDInteractionDisplay* pCurrent )
{
	assert(pCurrent != NULL);
	if (pCurrent == NULL)
		return;

	if (!m_msgFlashObjects.IsInited())
		return;

	// There is now separate controls for keyboard/mouse and console controller, set the needed one
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd == NULL)
		return;

	EControlScheme curControlScheme = pFlashFrontEnd->GetCurControlScheme();

	const bool bUseLowOpacityAlpha = pCurrent->m_bUseLowOpacityAlpha;

	SInteractiveMsgSpecialParseKeyData& specialParseKeyData = pCurrent->m_specialParseKeyData;
	const TInteractiveMsgSingleSpecialParseKeyData& innerParseKeyData = pCurrent->m_specialParseKeyData.m_data;
	TInteractiveMsgLocalizedStr	parsedMessage; // Need to reset to pre parsed string since might need to refresh because of key bind
	FrontEndUtils::ParseAndSetInteractiveText(pCurrent->m_message, parsedMessage, specialParseKeyData, curControlScheme, m_msgFlashObjects);

	// Text is already parsed and flash elements set, now do the additional things like alpha + holding feature
	
	// Set alpha depending on if was an important or a not so important action
	SFlashDisplayInfo displayInfo;
	if (!bUseLowOpacityAlpha)
	{
		displayInfo.SetAlpha(ALPHA_NORMALOPACITY);
	}
	else
	{
		displayInfo.SetAlpha(ALPHA_LOWOPACITY);
	}

	const size_t numParseData = MIN(innerParseKeyData.size(), INTERACTIVEMSG_MAXSPECIALPARSEKEYS);
	if (numParseData == 0 || curControlScheme == eControlScheme_Keyboard || curControlScheme == eControlScheme_KeyboardMouse) // No special keys, just display text centered
	{
		m_msgFlashObjects.m_pObjectRoot2DKeyboardMouseText->SetDisplayInfo(displayInfo);
		m_msgFlashObjects.m_pObjectRoot->SetVisible(true);
	}
	else if (curControlScheme == eControlScheme_XBoxController ||
					 curControlScheme == eControlScheme_PS3Controller )
	{
		if (numParseData == 1) // Only showing 1 input
		{
			if (m_bTrackingUseHold && m_msgFlashObjects.m_bButton1IsUseAction)
			{
				m_msgFlashObjects.m_pButton->SetDisplayButtonHolds(true);
			}
			else
			{
				m_msgFlashObjects.m_pButton->SetDisplayButtonHolds(false);
			}
		}
		else // Max is 2 for now
		{
			if (m_bTrackingUseHold && m_msgFlashObjects.m_bButton1IsUseAction)
			{
				m_msgFlashObjects.m_pButton->SetDisplayButtonHolds(true);
			}
			else
			{
				m_msgFlashObjects.m_pButton->SetDisplayButtonHolds(false);
			}

			if (m_bTrackingUseHold && m_msgFlashObjects.m_bButton2IsUseAction)
			{
				m_msgFlashObjects.m_pButton2->SetDisplayButtonHolds(true);
			}
			else
			{
				m_msgFlashObjects.m_pButton2->SetDisplayButtonHolds(false);
			}
		}

		// Now text is set, center everything, but can't do it till next frame when object is updated
		m_bWaitingForConsoleObjUpdate = true;

		m_msgFlashObjects.m_pObjectRoot2DConsoleController->SetDisplayInfo(displayInfo);
	}
	else
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_Interactive::Update: Can't handle control scheme");
	}
}



void CHUD_Interactive::UpdateWaitingConsoleFields()
{
	if (m_bWaitingForConsoleObjUpdate == false)
		return;

	// Waited to avoid getting back from flash on same frame
	m_bWaitingForConsoleObjUpdate = false;

	IHUDAsset* p2DAsset = GetAsset("text2D");
	if (p2DAsset != NULL)
	{
		FrontEndUtils::CenterInteractiveText(m_msgFlashObjects, g_pGame->GetFlashMenu()->GetCurControlScheme());

		m_bfirstTimeActionHackeuhmFix = true;
	}
	
	IFlashVariableObject* pObjectRoot = m_msgFlashObjects.m_pObjectRoot;
	if (pObjectRoot)
	{
		pObjectRoot->SetVisible(true);
	}
}



void CHUD_Interactive::UpdateUsable(const bool activate, EntityId usable, EntityId swapEntityId, EInteractionType interactionType, const char* customMsg, const float duration)
{
	CRY_TODO( 20, 09, 2011, "CHUD_Interactive::UpdateUsable: Completely rewrite this function" );

 	CHUDSilhouettes* pHUDSilhouettes = g_pGame->GetHUD()->GetSilhouettes();
	assert(pHUDSilhouettes != NULL);
	if (pHUDSilhouettes == NULL)
		return;

	// Reset the highlighting if usable entity currently highlighted
	if (m_currentHighlightedUsableEntity != 0)
	{
		pHUDSilhouettes->ResetSilhouette(m_currentHighlightedUsableEntity);
		m_currentHighlightedUsableEntity = 0;
	}

	CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
	if(!pPlayer)
		return;

	bool bShowUsable = true;

	CHUDInteractionDisplay* pInteractionDisplay = GetInteractionDisplay(eHIMT_USABLE);
	CRY_ASSERT(pInteractionDisplay != NULL);

	const bool bMultiplayer = gEnv->bMultiplayer;
	const char* action = "use";
	const char* actionMap = bMultiplayer ? "player_mp" : "player_sp";
	bool bUseLowOpacityAlpha = false;

	pInteractionDisplay->m_class = "None";

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(usable);
	if(pEntity)
	{
		//if the entity doesn't have an interaction type, don't highlight it and in MP don't highlight stealth kill or stop using
		const bool bIsStealthKill = interactionType == eInteraction_Stealthkill;
		if(interactionType != eInteraction_None && interactionType != eInteraction_StopUsing
				&& !(bMultiplayer && bIsStealthKill))
		{
			IEntityClass* pClass = pEntity->GetClass();
			if(pClass)
			{
				CryFixedStringT<32> classname = pClass->GetName();
				CRY_TODO( 27, 08, 2010, "Add a HasPickupPrompt() function to the entity instead of doing this string compare." );
				if( stricmp( classname.c_str(), "dogtag") != 0 )
				{ // don't do any interactions for the dogtag, HAX, pickupable flag is set so it can be picked up.
					pInteractionDisplay->m_class = classname;
					const EntityId entityID = pEntity->GetId();

					//no highlight in mp
					if(!bMultiplayer && !bIsStealthKill && !(interactionType == eInteraction_GrabEnemy))
					{
						// Highlight the object which action needs to be performed on
						m_currentHighlightedUsableEntity = entityID;
						const ColorF& objectHighlightColor = CHUDUtils::GetHUDColor();
						pHUDSilhouettes->SetSilhouette(pEntity, objectHighlightColor.r, objectHighlightColor.g, objectHighlightColor.b, objectHighlightColor.a, -1.0f);
					}					
				}
				else
				{
					interactionType = eInteraction_None;
				}
			}
		}

		// If this entity is hackable by usable, msg setting will be handled by HackingManager so ignore here
		CHackingManager* pHackingManager = g_pGame->GetHackingManager();
		CRY_ASSERT(pHackingManager != NULL);
		if (pHackingManager->IsHackableByUsable(usable))
		{
			return;
		}

		pInteractionDisplay->m_interactiveObjType = CHUDInteractionDisplay::eIOT_NONE;

		// First parameter passed replaces %1 with parse key used later to either show keyboard key or used as position text splitter for console controller
		// Fourth parameter passed replaces %4 with activation type (i.e. Press or Hold)
		switch (interactionType)
		{
		case eInteraction_GameRulesPickup:
		case eInteraction_GameRulesDrop:
			{
				pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW(customMsg, SPECIALPARSEKEY);
			}
			break;

		case eInteraction_PickupItem:
			{
				pInteractionDisplay->m_interactiveObjType = CHUDInteractionDisplay::eIOT_PICKUP_ITEM;

				// Hack, show different hint for HMG since it shouldn't be pickup but don't want to change underlying interactor
				bool bHintSet = false;
				IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(usable);
				if (pItem && pEntity)
				{
					if(IEntityClass* pClass = pEntity->GetClass())
					{
						const char* szItemName = pClass->GetName();
						if (stricmp(szItemName, "hmg") == 0)
						{
							CItem* pHMGItem = static_cast<CItem*>(pItem);
							CRY_ASSERT(pHMGItem);
							if (pHMGItem->IsMounted()) // Otherwise gets the pickup hint
							{
								pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_mounthmg", SPECIALPARSEKEY);
								bHintSet = true;
							}
						}
					}
				}

				if (!bHintSet)
				{
					pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_pickup", SPECIALPARSEKEY, GetItemName(usable));
				}
				
				action = "itemPickup";
				actionMap = "crysis2_common";
			}
			break;

		case eInteraction_ExchangeItem:
			{
				pInteractionDisplay->m_interactiveObjType = CHUDInteractionDisplay::eIOT_EXCHANGE_ITEM;
				pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_exchange", SPECIALPARSEKEY, GetItemName(swapEntityId), GetItemName(usable));
				action = "itemPickup";
				actionMap = "crysis2_common";
			}
			break;
		case eInteraction_Grab:
		case eInteraction_GrabSpear:
			pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_grab", SPECIALPARSEKEY);
			if (!bMultiplayer)
			{
				bUseLowOpacityAlpha = true;
			}
			break;
		case eInteraction_GrabEnemy:
			pInteractionDisplay->m_interactiveObjType = CHUDInteractionDisplay::eIOT_GRAB_ENEMY;
			pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_grab", SPECIALPARSEKEY);
			break;
		case eInteraction_Use:
		case eInteraction_ZipLine:
			if (customMsg && customMsg[0]) // Has custom msg
			{
				pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW(customMsg, SPECIALPARSEKEY, GetItemName(usable));
			}
			else
			{
				pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_use", SPECIALPARSEKEY, GetItemName(usable));
			}
			break;
		case eInteraction_LetGo:
			pInteractionDisplay->m_interactiveObjType = CHUDInteractionDisplay::eIOT_THROW_OBJ;
			action = "throwfromgrab";
			actionMap = "crysis2_common";
			pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_throw", SPECIALPARSEKEY, GetItemName(usable));
			break;
		case eInteraction_StopUsing:
			if (!m_stopUsingEntity || (usable && usable!=m_stopUsingEntity)) // Only show stop using once, until the weapon is switched or out of ammo
			{
				m_stopUsingEntity = usable;

				action = "stopusing";
				actionMap = "crysis2_common";
				pInteractionDisplay->m_interactiveObjType = CHUDInteractionDisplay::eIOT_STOP_USING_OBJ;
				pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_stopusing", SPECIALPARSEKEY, GetItemName(usable));
			}
			else
			{
				bShowUsable = false;
			}

			break;
		case eInteraction_Stealthkill:
			{
				bool bIsTick = (stricmp(pEntity->GetClass()->GetName(), "AlienTick") == 0);
				if (!bIsTick)
				{
					pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_stealthkill", SPECIALPARSEKEY);
				}
				else
				{
					pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_squash", SPECIALPARSEKEY);
				}
				action = "special";
				actionMap = "crysis2_common";
			}
			break;
		case eInteraction_LargeObject:
			if (IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(usable))
			{
				if (pVehicle->IsUsable(pPlayer->GetEntityId()))
				{
					pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_car", SPECIALPARSEKEY); //I leave this to @ui_interaction_car so it's allready ready by the time we have a multiple button interaction ready
					break;
				}
			}
			pInteractionDisplay->m_interactiveObjType = CHUDInteractionDisplay::eIOT_KICK;
			pInteractionDisplay->m_message = gEnv->bMultiplayer ? CHUDUtils::LocalizeStringW("@ui_mp_interaction_kick", SPECIALPARSEKEY) : CHUDUtils::LocalizeStringW("@ui_interaction_kick", SPECIALPARSEKEY);
			action = "special";
			actionMap = "crysis2_common";
			break;
		case eInteraction_HijackVehicle:
			{
				pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW("@ui_interaction_vehiclekill", SPECIALPARSEKEY);

				action = "ripout";
				actionMap = "player_mp";
			}
			break;

		default:
			bShowUsable = false;
		}
	}
	else
	{
		bShowUsable = false;
	}

	if (bShowUsable)
	{
		pInteractionDisplay->m_entityId = usable;
		pInteractionDisplay->SetDuration(duration);
		pInteractionDisplay->m_specialParseKeyData.Clear();
		if (action != NULL && strcmp(action, "") != 0)
		{
			DetermineSpecialParseKey(pInteractionDisplay, action, actionMap);
		}
		FrontEndUtils::DetermineInTextParseKeys(pInteractionDisplay->m_message, pInteractionDisplay->m_specialParseKeyData);
		pInteractionDisplay->m_bUseLowOpacityAlpha = bUseLowOpacityAlpha;
		pInteractionDisplay->m_dirty = true;
		
		SHUDEvent event(eHUDEvent_ShowingUsablePrompt);
		event.AddData((int)usable);
		CHUDEventDispatcher::CallEvent(event);
	}
	else
	{
		ClearInteractionMsg(pInteractionDisplay);

		SHUDEvent event(eHUDEvent_HidingUsablePrompt);
		CHUDEventDispatcher::CallEvent(event);
	}
}



const char * CHUD_Interactive::GetItemName(const EntityId item) const
{
	const char * reply = "??";
	IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(item);

	if (pItem)
	{
		reply = pItem->GetDisplayName();

		assert (reply);
		if (reply[0] == '\0')
		{
			if(IEntity* pEntity = pItem->GetEntity())
			{
				if(IEntityClass* pClass = pEntity->GetClass())
				{
					reply = pClass->GetName();
				}
			}
		}
	}

	return reply;
}



void CHUD_Interactive::InteractionRequest(const bool activate, const char* message, const char* action, const char* actionmap, const float duration, const bool bGameRulesRequest, const bool bShouldSerialize)
{
	 // Deprecated, SetInteractionMsg should be used instead in future

	EHUDInteractionMsgType interactionType = (bGameRulesRequest ? eHIMT_INTERACTION_GAMERULES : eHIMT_INTERACTION);
	CHUDInteractionDisplay* pDisplay = GetInteractionDisplay(interactionType);
	CRY_ASSERT(pDisplay != NULL);

	if(pDisplay && !activate)
	{
		pDisplay->SetDuration(0.0f);
		m_interactionTypes[eHIMT_USABLE]->m_dirty = true;
		m_interactionTypes[eHIMT_USABLE_LOOK]->m_dirty = true;
		m_forceShow = eShow_None;
		return;
	}

	SetInteractionTypeMsg(interactionType, message, duration, bShouldSerialize, action, actionmap, "");
}



void CHUD_Interactive::SetInteractionTypeMsg(const EHUDInteractionMsgType interactionType, const char* message, const float duration, const bool bShouldSerialize, const char* action, const char* actionmap, const char* szExtraParam1)
{
	if (interactionType == eHIMT_INTERACTION_HIGHESTPRIORITY || interactionType == eHIMT_INTERACTION_ESSENTIAL)
	{
		StopCustomInputAction();
	}

	CHUDInteractionDisplay* pInteractionDisplay = GetInteractionDisplay(interactionType);
	CRY_ASSERT(pInteractionDisplay != NULL);

	pInteractionDisplay->m_messageId = message;

	CRY_ASSERT( message );
	pInteractionDisplay->m_message = CHUDUtils::LocalizeStringW(message, SPECIALPARSEKEY, szExtraParam1);

	pInteractionDisplay->m_specialParseKeyData.Clear();
	DetermineSpecialParseKey(pInteractionDisplay, action, actionmap);
	FrontEndUtils::DetermineInTextParseKeys(pInteractionDisplay->m_message, pInteractionDisplay->m_specialParseKeyData);

	pInteractionDisplay->m_bShouldSerialize = bShouldSerialize;
	pInteractionDisplay->SetDuration(duration);
	pInteractionDisplay->m_dirty = true;
}



void CHUD_Interactive::Show(const bool show)
{
	if(m_showing != show)
	{
		m_showing = show;
		SetVisible(show);

		if (show == false)
		{
			if (m_msgFlashObjects.IsInited())
			{
				m_msgFlashObjects.m_pObjectRoot->SetVisible(false);
				m_msgFlashObjects.m_pObjectRoot2DKeyboardMouse->SetVisible(false);
				m_msgFlashObjects.m_pObjectRoot2DConsoleController->SetVisible(false);
			}

			// Need to reset dirty flag so when shown again, could be a change by then
			// (Fixes going to menu and coming back the text won't be shown)
			CHUDInteractionDisplay* pCurrent = GetActiveInteractionDisplay();

			if (pCurrent != NULL)
				pCurrent->m_dirty = true;

			ShowOnDemand(false);
		}
		else
		{
			ShowOnDemand(true);

			// do not display the flash asset yet we need to wait until it is updated
			if (m_msgFlashObjects.m_pObjectRoot)
			{
				m_msgFlashObjects.m_pObjectRoot->SetVisible(false);
			}
		}
	}
}



void CHUD_Interactive::ShowOnDemand(const bool bShow)
{
	if (bShow)
	{
		IHUDAsset* pAsset = GetAsset("text2D");
		if (pAsset && !pAsset->IsLoaded())
		{
			pAsset->LoadOnDemand();
			InitElements();
		}
	}
	else
	{
		IHUDAsset* pAsset = GetAsset("text2D");
		if (pAsset && pAsset->IsLoaded() && pAsset->IsLoadableOnDemand())
		{
			PreDelete();
			pAsset->UnloadOnDemand();
		}
	}
}



void CHUD_Interactive::SetInteractionMsg(const EHUDInteractionMsgType interactionType, 
																				 const char* message, 
																				 const float duration, 
																				 const bool bShouldSerialize, 
																				 const char* interactionAction,
																				 const char* interactionActionmap,
																				 const EntityId usableEntityId,
																				 const EntityId usableSwapEntityId,
																				 const EInteractionType usableInteractionType,
																				 const char* szExtraParam1)
{
	CRY_ASSERT(interactionType >= 0 && interactionType < m_iNumInteractionTypes);
	CRY_ASSERT(m_interactionTypes.size() == m_iNumInteractionTypes);

	switch (interactionType)
	{
	case eHIMT_USABLE: // Serialize is false by default
		{
			UpdateUsable(true, usableEntityId, usableSwapEntityId, usableInteractionType, message, duration);
		}
		break;
	default:
		{
			SetInteractionTypeMsg(interactionType, message, duration, bShouldSerialize, interactionAction, interactionActionmap, szExtraParam1);
		}
		break;
	}
}



void CHUD_Interactive::ClearInteractionMsg(const EHUDInteractionMsgType interactionType, const char* onlyRemoveMsg, const float fadeOutTime/*=-1.f*/)
{
	CHUDInteractionDisplay* pInteractionDisplay = NULL;
	// TODO: onlyRemoveMsg will always fail for USABLE AND USABLELOOK, do later if actually needed since needs many little changes for it, currently looks like
	// only INTERACTION AND GAMERULES will be needed

	pInteractionDisplay = GetInteractionDisplay(interactionType);
	CRY_ASSERT(pInteractionDisplay != NULL);

	if (onlyRemoveMsg != NULL && strcmp(onlyRemoveMsg, "") != 0)
	{
		if (strcmp(pInteractionDisplay->m_messageId, onlyRemoveMsg) != 0) // Only want to clear if msg matches
		{
			return;
		}
	}

	ClearInteractionMsg(pInteractionDisplay, fadeOutTime);
}



void CHUD_Interactive::ClearInteractionMsg(CHUDInteractionDisplay* pDisplay, const float fadeOutTime)
{
	CRY_ASSERT(pDisplay != NULL);
	if (pDisplay && pDisplay->IsActive())
	{
		if (m_pLastActiveCHUDInteractionDisplay != NULL && (m_pLastActiveCHUDInteractionDisplay == pDisplay))
		{
			const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
			assert(pCvars != NULL);

			const float fFadeOutTimeAndDuration = fadeOutTime >= 0.f ? fadeOutTime : pCvars->hud_interactive_fadeout;
			SetEffectState(eES_FadingOut, fFadeOutTimeAndDuration);

			// Possible previously had an unlimited duration, assign updated time
			
			pDisplay->SetDuration(fFadeOutTimeAndDuration);
		}
		else // Clearing display but not active one
		{
			pDisplay->Clear();
		}
	}
}


CHUDInteractionDisplay*	CHUD_Interactive::GetInteractionDisplay(const int iTypeIndex)
{
	CHUDInteractionDisplay* pDisplay = NULL;

	CRY_ASSERT(iTypeIndex >= 0 && iTypeIndex < m_iNumInteractionTypes);
	if (iTypeIndex >= 0 && iTypeIndex < m_iNumInteractionTypes)
	{
		pDisplay = m_interactionTypes[iTypeIndex];
	}

	return pDisplay;
}



CHUDInteractionDisplay* CHUD_Interactive::GetActiveInteractionDisplay()
{
	// Get the active in order of priority defined in EHUDInteractionMsgType
	for (int i = 0; i < m_iNumInteractionTypes; i++)
	{
		CHUDInteractionDisplay* pInteractionDisplay = m_interactionTypes[i];
		if (pInteractionDisplay->IsActive())
		{
			return pInteractionDisplay;
		}
	}

	return NULL;
}



bool CHUD_Interactive::DetermineSpecialParseKey(CHUDInteractionDisplay* pDisplay, const char* action, const char* actionmap)
{
	if (action == NULL || actionmap == NULL)
		return false;

	CRY_ASSERT(pDisplay != NULL);

	int foundSpecialParseKeyIndex = pDisplay->m_message.find(SPECIALPARSEKEYW);
	if (foundSpecialParseKeyIndex != -1)
	{
		SInteractiveMsgSingleSpecialParseKeyData parseKeyData;
		parseKeyData.m_iParseKeyFoundIndex = foundSpecialParseKeyIndex;
		parseKeyData.m_iParseKeyEndIndex = foundSpecialParseKeyIndex + SPECIALPARSEKEYLENGTH - 1;
		parseKeyData.m_action = action;
		parseKeyData.m_actionMap = actionmap;
		parseKeyData.m_bIsSystematicParseKey = true; // Remember for serializing
		pDisplay->m_specialParseKeyData.m_data.push_back(parseKeyData);

		return true;
	}

	return false;
}



void CHUD_Interactive::Serialize(TSerialize ser)
{
	if (ser.IsReading())
	{
		int effectStateInt = (int) m_effectState;
		ser.Value("m_effectState", effectStateInt);
		m_effectState = (EEffectState)effectStateInt;
		ser.Value("m_fCurrentEffectTime", m_fCurrentEffectTime);
	}
	else
	{
		CHUDInteractionDisplay* pActiveDisplay = GetActiveInteractionDisplay();
		if (pActiveDisplay && pActiveDisplay->m_bShouldSerialize)
		{
			int effectStateInt = (int) m_effectState;
			ser.Value("m_effectState", effectStateInt);
			ser.Value("m_fCurrentEffectTime", m_fCurrentEffectTime);
		}
	}

	// TODO: Make serializing support usable types, below code (HUD_Serializer::AddInteractionRequest) needs to be modified (But currently not needed)
	for (int i = 0; i < m_iNumInteractionTypes; i++)
	{
		CHUDInteractionDisplay* pInteractionDisplay = m_interactionTypes[i];
		if (!pInteractionDisplay->m_bShouldSerialize)
		{
			continue;
		}

		if(ser.IsReading())
		{
			ClearInteractionMsg(EHUDInteractionMsgType(i),NULL);
		}

		const char* msgTypeSerializeName = NULL;
		bool bIsGameRules = false;
		switch (i)
		{
		case eHIMT_INTERACTION:
			{
				msgTypeSerializeName = MSGTYPESERIALIZENAME_INTERACTION;
			}
			break;
		case eHIMT_HELPERHINT_HIGHPRIORITY:
			{
				msgTypeSerializeName = MSGTYPESERIALIZENAME_HELPERHINT_HIGHPRIORITY;
			}
			break;
		case eHIMT_INTERACTION_GAMERULES:
			{
				msgTypeSerializeName = MSGTYPESERIALIZENAME_INTERACTION_GAMERULES;
				bIsGameRules = true;
			}
			break;
		}

		if (msgTypeSerializeName == NULL)
		{
			GameWarning("CHUD_Interactive::Serialize: Failed to serialize interaction type: %d, serialize was set to true but type doesn't have a name set up", i);
			continue;
		}

		if(pInteractionDisplay->IsActive() && ser.IsReading())
		{
			const char* action = "";
			const char* actionMap = "";
			const TInteractiveMsgSingleSpecialParseKeyData&	specialParseKeyData = pInteractionDisplay->m_specialParseKeyData.m_data;
			if (specialParseKeyData.size() > 0)
			{
				const SInteractiveMsgSingleSpecialParseKeyData& singleSpecialParseKeyData = specialParseKeyData[0];
				if (singleSpecialParseKeyData.m_bIsSystematicParseKey == true) // If has systematic parse key, must be at first index
				{
					action = singleSpecialParseKeyData.m_action;
					actionMap = singleSpecialParseKeyData.m_actionMap;
				}
			}

			HUD_Serializer::AddInteractionRequest(pInteractionDisplay->m_messageId.c_str(), action, actionMap,
																						pInteractionDisplay->m_duration, bIsGameRules);
			pInteractionDisplay->m_dirty = true;
		}
	}
}



void CHUD_Interactive::SetEffectState(const EEffectState effectState, const float overrideTime/*=-1.f*/)
{
	const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	assert(pCvars != NULL);

	if (effectState == m_effectState)
		return;

	if (effectState == eES_FadingIn)
	{
		if (m_effectState == eES_FadingOut) // Need to maintain current alpha for smooth transition
		{
			IFlashVariableObject* pObjectRoot = m_msgFlashObjects.m_pObjectRoot;
			if(pObjectRoot)
			{
				SFlashDisplayInfo info;
				pObjectRoot->GetDisplayInfo(info);
				const float fCurAlphaRatio = info.GetAlpha() / 100.0f;
				m_fCurrentEffectTime = fCurAlphaRatio*pCvars->hud_interactive_fadein;
			}
			else
			{
				m_fCurrentEffectTime = pCvars->hud_interactive_fadein;
			}
		}
		else
		{
			m_fCurrentEffectTime = 0.0f;
		}
	}
	else if (effectState == eES_FadingOut)
	{
		m_fFadeOutTime = (overrideTime >= 0.f ? overrideTime : pCvars->hud_interactive_fadeout);

		if (m_effectState == eES_None) // Doesn't make sense to fade out if already hidden
		{
			return;
		}
		else if (m_effectState == eES_FadingIn) // Need to maintain current alpha for smooth transition
		{
			IFlashVariableObject* pObjectRoot = m_msgFlashObjects.m_pObjectRoot;
			if(pObjectRoot)
			{
				SFlashDisplayInfo info;
				pObjectRoot->GetDisplayInfo(info);
				const float fCurAlphaRatio = info.GetAlpha() / 100.0f;
				m_fCurrentEffectTime = (1.0f - fCurAlphaRatio)*m_fFadeOutTime;
			}
			else
			{
				m_fCurrentEffectTime = 0.f;
			}
		}
		else
		{
			m_fCurrentEffectTime = 0.0f;
		}
	}

	m_effectState = effectState;
}



void CHUD_Interactive::UpdateEffect(const float frameTime, CHUDInteractionDisplay* pCurrent)
{
	const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	assert(pCvars != NULL);

	if ( (pCurrent->m_duration > FLT_EPSILON) && 
			 (pCurrent->m_timer <= pCvars->hud_interactive_fadeout) ) // Time ran out
	{
		if ( (m_effectState != eES_FadingOut) && 
				 (m_effectState != eES_None) )
		{
			SetEffectState(eES_FadingOut);
		}
	}

	if (m_effectState & eES_FadingIn)
	{
		const float fEffectLength = pCvars->hud_interactive_fadein;
		const float alpha = LERP(0.f, 100.f, m_fCurrentEffectTime * __fres(fEffectLength));
		SFlashDisplayInfo info;
		info.SetAlpha(alpha);
		IFlashVariableObject* pObjectRoot = m_msgFlashObjects.m_pObjectRoot;
		if(pObjectRoot)
		{
			pObjectRoot->SetDisplayInfo(info);
		}

		if (m_fCurrentEffectTime >= fEffectLength)
		{
			m_effectState = eES_Showing;
		}
		else
		{
			m_fCurrentEffectTime += frameTime;
		}
	}
	else if (m_effectState & eES_FadingOut)
	{
		const float fFadeOutLength = m_fFadeOutTime;
		const float alpha = LERP(100.f, 0.f, m_fCurrentEffectTime * __fres(fFadeOutLength));
		SFlashDisplayInfo info;
		info.SetAlpha(alpha);
		IFlashVariableObject* pObjectRoot = m_msgFlashObjects.m_pObjectRoot;
		if(pObjectRoot)
		{
			pObjectRoot->SetDisplayInfo(info);
		}

		if (m_fCurrentEffectTime < fFadeOutLength) // Removal is done from CHUDInteractionDisplay::Update
		{
			m_fCurrentEffectTime += frameTime;
		}
	}
}

void CHUD_Interactive::OnReloaded(const bool bFromDynamicLoad)
{
	Show(false); // Clear currently showing from flash

	if (!bFromDynamicLoad)
	{
		StopCustomInputAction();
		m_forceShow = eShow_None;
		m_forceHide = eHide_None;
		m_pLastActiveCHUDInteractionDisplay = NULL;
		m_bfirstTimeActionHackeuhmFix = false;
		m_bLocked = false;
		m_currentHighlightedUsableEntity = 0;
		m_bWaitingForConsoleObjUpdate = false;
		m_fFadeOutTime = 0.0f;
		m_fCurrentEffectTime = 0.0f;
		m_effectState = eES_None;
		m_bTrackingUseHold = false;

		// Clear all the active interaction displays
		for(int i=0; i<eHIMT_NUMTYPES; ++i)
		{
			CHUDInteractionDisplay* pInteractionDisplay = GetInteractionDisplay((EHUDInteractionMsgType)i);
			if (pInteractionDisplay && pInteractionDisplay->IsActive())
			{
				pInteractionDisplay->Clear();
			}
		}
	}
}

void CHUD_Interactive::StopCustomInputAction()
{
	if (IsCustomInputActionActive())
	{
		ClearInteractionMsg(eHIMT_CUSTOMACTION, NULL);
		m_fCustomInputActionTime = 0.0f;
		m_bCustomInputActionActive = false;
	}
}

void CHUD_Interactive::UpdateCustomInputAction(const float fFrameTime)
{
	if (IsCustomInputActionActive())
	{
		const float fCustomInputActionTime = m_fCustomInputActionTime - fFrameTime;
		if (fCustomInputActionTime <= 0.0f)
		{
			StopCustomInputAction();
		}
		else
		{
			m_fCustomInputActionTime = fCustomInputActionTime;
		}
	}
}