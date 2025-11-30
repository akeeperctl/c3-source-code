#include "StdAfx.h"
#include "WarningsManager.h"

#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/ControllerButtons.h"
#include "HUD/HUDCVars.h"

#include "TypeInfo_impl.h"
#include "Graphics/2DRenderUtils.h"
#include "GameActions.h"
#include "ItemSystem.h"

#include "Flash/Flash.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FrontEndAudio.h"

// Custom warnings
#include "FrontEnd/Multiplayer/Squads/QuickSquadPopUp.h"
#include "FrontEnd/Multiplayer/ChallengeCardPopUp.h"
#include "FrontEnd/Multiplayer/MatchInvitePopupWidget.h"
#include "FrontEnd/StoryInfoPopup.h"
#include "FrontEnd/CreditsEffectsPopup.h"
#include "FrontEnd/MinigameFramework/MinigameLoaderPopup.h"
#include "Multiplayer/MPMenuHub.h"

#include <IActionMapManager.h>

//////////////////////////////////////////////////////////////////////////

static const float	POPUP_DISTANCE = 20.0f;
static const int		MAX_NUM_POPUPS = 4;
static const int		NO_CLEAR_WARNING = 100;			// warnings with a priority >= this will not be cleared (if user is signed in)
static const int		NEVER_CLEAR_WARNING = 200;	// warnings with a priority >= this never be cleared, only RemoveWarning will remove these

#define ASSETNAME_BUTTON1 "_root.POPUP_MC.curButton0.Controls_Loader_MC"
#define ASSETNAME_BUTTON2 "_root.POPUP_MC.curButton1.Controls_Loader_MC"
#define ASSETNAME_BUTTON3 "_root.POPUP_MC.curButton2.Controls_Loader_MC"
#define ASSETNAME_BUTTON4 "_root.POPUP_MC.curButton3.Controls_Loader_MC"

//////////////////////////////////////////////////////////////////////////


CWarningsManager::CWarningsManager()
: m_previousGameSFXVolume(1.0f),
	m_wasPaused(false),
	m_musicPaused(false),
	m_inputLocked(false),
	m_mouseEnabled(false)
{
	m_pCurrentCustomWarning = NULL;
	m_pMatchInvitePopup = NULL;
	m_lastRenderWidth = 0;
	m_lastRenderHeight = 0;
	m_removeCustomPopup = false;

	SAFE_HARDWARE_MOUSE_FUNC(AddListener(this));
	m_stack.reserve(MAX_NUM_POPUPS);
	m_remove.reserve(MAX_NUM_POPUPS);
	m_warningFlashPlayers.reserve(MAX_NUM_POPUPS);
	LoadWarnings();
	m_infoPopupId = GetWarningId("InfoPopUp");

	m_pMatchInvitePopup = new CMatchInvitePopupWidget();
	CRY_ASSERT(m_pMatchInvitePopup);
}



CWarningsManager::~CWarningsManager()
{
	SAFE_HARDWARE_MOUSE_FUNC(RemoveListener(this));

	ReleaseCustomWarnings();

	SAFE_DELETE(m_pMatchInvitePopup);
}

void CWarningsManager::ReleaseCustomWarnings()
{
	// Remove current if there
	CheckRemoveCustomPopup(true);

	// Delete custom warnings and clear list
	TCustomWarningPopUps::iterator iter = m_customWarnings.begin();
	const TCustomWarningPopUps::const_iterator iterEnd = m_customWarnings.end();
	for(; iter!=iterEnd; ++iter)
	{
		SAFE_DELETE(*iter);
	}

	m_customWarnings.clear();
}


bool CWarningsManager::IsActive() const
{
	bool mpWantsToDisconnect=false;

	if (gEnv->bMultiplayer)
	{
		CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
		mpWantsToDisconnect = pErrorHandling && pErrorHandling->HasError();
	}

	const bool warningInstancesBeingShown = (m_stack.size() > 0);

	return ((warningInstancesBeingShown || (m_pCurrentCustomWarning)) && !mpWantsToDisconnect);
}



void CWarningsManager::OnHardwareMouseEvent(int iX,int iY, EHARDWAREMOUSEEVENT eHardwareMouseEvent, int wheelDelta)
{
	if(!IsActive())
		return;

	SFlashCursorEvent::ECursorState eCursorState = SFlashCursorEvent::eCursorMoved;
	if(HARDWAREMOUSEEVENT_LBUTTONDOWN == eHardwareMouseEvent)
	{
		eCursorState = SFlashCursorEvent::eCursorPressed;
	}
	else if(HARDWAREMOUSEEVENT_LBUTTONUP == eHardwareMouseEvent)
	{
		eCursorState = SFlashCursorEvent::eCursorReleased;
	}

	IFlashPlayer* pCurrent = GetCurrentFlashPlayer();
	if(pCurrent)
	{
		int x(iX), y(iY);
		pCurrent->ScreenToClient(x,y);
		pCurrent->SendCursorEvent(SFlashCursorEvent(eCursorState,x,y));
	}
}


void CWarningsManager::HandleFSCommand(const char* pCommand, const char* pArgs, void* pUserData)
{
	if(!IsActive())
		return;

	const bool warningInstancesBeingShown = (m_stack.size() > 0);
	if(warningInstancesBeingShown)
	{
		int intId = (int32)atoi(pCommand);
		THUDWarningId id = (THUDWarningId)intId;

		CryLog("FSCommand: '%d' '%s'", id, pArgs);

		const SHUDWarningInstance* pWarningInstance = GetWarningInstance(id);
		if(!pWarningInstance)
		{
			return;
		}

		// Play audio and return if was a play audio command
		//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		if (pFlashFrontEnd)
		{
			CFrontEndAudio* pAudio = pFlashFrontEnd->GetAudio();
			if (pAudio)
			{
				if (pAudio->HandleCommand(pArgs) == true)
				{
					return;
				}
			}
		}

		IGameWarningsListener* pListener = pWarningInstance->m_pListener;
		bool remove = true;
		if(pListener)
		{
			remove = pListener->OnWarningReturn(id, pArgs);
		}

		if (remove)
		{
			RemoveWarning(id);
		}
	}
	else if (m_pCurrentCustomWarning)
	{
		// Play audio and return if was a play audio command
		//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		if (pFlashFrontEnd)
		{
			CFrontEndAudio* pAudio = pFlashFrontEnd->GetAudio();
			if (pAudio)
			{
				if (pAudio->HandleCommand(pCommand) == true)
				{
					return;
				}
			}
		}

		m_pCurrentCustomWarning->OnCommand(pCommand,pArgs);
	}
}



// Called from FlashFrontEnd - Not a listener
bool CWarningsManager::OnInputEvent(const SInputEvent &rInputEvent)
{
	bool handled = !m_stack.empty();

	const SHUDWarningInstance* pCurrentWarningInstance = NULL;
	if(m_stack.size())
	{
		pCurrentWarningInstance = &m_stack.back();	
	}
	else if (m_pCurrentCustomWarning)
	{
		return m_pCurrentCustomWarning->OnInputEvent(rInputEvent);
	}
	else
	{
		return handled;
	}

	if(rInputEvent.state==eIS_Pressed)
	{
		IFlashPlayer* pPlayer = GetCurrentFlashPlayer();
		if(pPlayer)
		{
			bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
			EKeyId ePS3KeyIdConfirm = forwardBackSwapped? eKI_PS3_Circle : eKI_PS3_Cross;
			EKeyId ePS3KeyIdDecline = forwardBackSwapped? eKI_PS3_Cross : eKI_PS3_Circle;

			const bool confirmInput = (rInputEvent.keyId == eKI_Enter || rInputEvent.keyId == eKI_NP_Enter);
			const bool cancelInput = rInputEvent.keyId == eKI_Escape;



			if (confirmInput)
			{
				// confirm (Enter on PC only) will fire whatever the first button is
				pPlayer->Invoke1("inputEvent", 0);
				handled = true;
			}
			else if( rInputEvent.keyId == eKI_XI_A ||
				rInputEvent.keyId == eKI_XI_Start ||
				rInputEvent.keyId == ePS3KeyIdConfirm ||
				rInputEvent.keyId == eKI_PS3_Start)
			{
				if (pCurrentWarningInstance->m_btnAIdx != INVALID_WARNING_INSTANCE_INDEX)
				{
					pPlayer->Invoke1("inputEvent", pCurrentWarningInstance->m_btnAIdx);
					handled = true;
				}
			}
			else if( rInputEvent.keyId == eKI_XI_B ||
				rInputEvent.keyId == ePS3KeyIdDecline || cancelInput)
			{
				if (pCurrentWarningInstance->m_btnBIdx != INVALID_WARNING_INSTANCE_INDEX)
				{
					pPlayer->Invoke1("inputEvent", pCurrentWarningInstance->m_btnBIdx);
					handled = true;
				}
			}
			else if( rInputEvent.keyId == eKI_XI_X ||
				rInputEvent.keyId == eKI_PS3_Square )
			{
				if (pCurrentWarningInstance->m_btnXIdx != INVALID_WARNING_INSTANCE_INDEX)
				{
					pPlayer->Invoke1("inputEvent", pCurrentWarningInstance->m_btnXIdx);
					handled = true;
				}
			}
			else if( rInputEvent.keyId == eKI_XI_Y ||
				rInputEvent.keyId == eKI_PS3_Triangle )
			{
				if (pCurrentWarningInstance->m_btnYIdx != INVALID_WARNING_INSTANCE_INDEX)
				{
					pPlayer->Invoke1("inputEvent", pCurrentWarningInstance->m_btnYIdx);
					handled = true;
				}
			}
		}
	}
	if(rInputEvent.deviceType == eIDT_Keyboard)
	{
		if(eIS_Pressed == rInputEvent.state || eIS_Released == rInputEvent.state)
		{
			IFlashPlayer* pPlayer = GetCurrentFlashPlayer();
			if(pPlayer)
			{
				m_input.Input(pPlayer, rInputEvent);
				handled = true;
			}
		}
	}

	return handled;
}



bool CWarningsManager::OnInputEventUI(const SInputEvent &rInputEvent)
{
	if (m_stack.size() == 0 && m_pCurrentCustomWarning) // If stack size > 0, means have a warning and want warning to process all input, ignore passing into custom warning which passes to minigame
	{
		bool bResult = m_pCurrentCustomWarning->OnInputEventUI(rInputEvent);
		if (bResult)
			return true;
	}

	IFlashPlayer* pPlayer = GetCurrentFlashPlayer();

	if(pPlayer)
	{
		m_input.Input(pPlayer, rInputEvent);
	}

	return false;
}

// Called from FlashFrontEnd - Not a listener
bool CWarningsManager::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	if (m_pCurrentCustomWarning)
	{
		return m_pCurrentCustomWarning->OnAction(action, activationMode, value, inputEvent);
	}

	return false;
}

const char* CWarningsManager::GetButtonAssetnameFromButtonIndex(const int buttonIndex)
{
	switch (buttonIndex)
	{
		case 0:
			return ASSETNAME_BUTTON1;
		case 1:
			return ASSETNAME_BUTTON2;
		case 2:
			return ASSETNAME_BUTTON3;
		case 3:
			return ASSETNAME_BUTTON4;
	};

	CRY_ASSERT_MESSAGE(0,"Invalid Button Index");

	return NULL;
}

void CWarningsManager::SetMouseEnabled(const bool enable)
{
	if(m_mouseEnabled != enable)
	{
		if(enable)
		{
			SAFE_HARDWARE_MOUSE_FUNC(IncrementCounter());
		}
		else
		{
			SAFE_HARDWARE_MOUSE_FUNC(DecrementCounter());
		}
		m_mouseEnabled = enable;
	}
}

void CWarningsManager::OnControlSchemeChanged( const EControlScheme curControlScheme )
{
	if(!IsActive())
		return;

	if(m_pCurrentCustomWarning)
	{
		m_pCurrentCustomWarning->OnControlSchemeChanged(curControlScheme);
	}

	const bool bWarningInstancesBeingShown = (m_stack.size() > 0);
	if (bWarningInstancesBeingShown || (m_pCurrentCustomWarning && m_pCurrentCustomWarning->IsUseGrabInputAndPause())) // Only
	{
		switch (curControlScheme)
		{
		case eControlScheme_Keyboard:
		case eControlScheme_KeyboardMouse:
			{
				SetMouseEnabled(true);
			}
			break;
		case eControlScheme_XBoxController:
		case eControlScheme_PS3Controller:
			{
				SetMouseEnabled(false);
			}
			break;
		}
	}

	TWarningsStack::iterator it = m_stack.begin();
	const TWarningsStack::const_iterator end = m_stack.end();
	for(; it!=end; ++it)
	{
		SHUDWarningInstance& instance = *it;
		IFlashPlayer* pPlayer = instance.m_pPlayer;
		if (!pPlayer)
			continue;

		const SHUDWarning* pWarning = GetWarning(instance.m_id);
		if(!pWarning)
		{
			CryLog("CWarningsManager::OnControlSchemeChanged failed to find warning: %d", instance.m_id);
			continue;
		}

		if(instance.m_btnAIdx != INVALID_WARNING_INSTANCE_INDEX)
		{
			const char* pAssetname = GetButtonAssetnameFromButtonIndex(instance.m_btnAIdx);
			if (pAssetname)
			{
				CControllerButtons buttonA;
				buttonA.SetAsset(pPlayer, pAssetname);
				buttonA.UpdateVisibility();
				buttonA.ClearAsset();
			}
		}

		if(instance.m_btnBIdx != INVALID_WARNING_INSTANCE_INDEX)
		{
			const char* pAssetname = GetButtonAssetnameFromButtonIndex(instance.m_btnBIdx);
			if (pAssetname)
			{
				CControllerButtons buttonB;
				buttonB.SetAsset(pPlayer, pAssetname);
				buttonB.UpdateVisibility();
				buttonB.ClearAsset();
			}
		}

		if(instance.m_btnXIdx != INVALID_WARNING_INSTANCE_INDEX)
		{
			const char* pAssetname = GetButtonAssetnameFromButtonIndex(instance.m_btnXIdx);
			if (pAssetname)
			{
				CControllerButtons buttonX;
				buttonX.SetAsset(pPlayer, pAssetname);
				buttonX.UpdateVisibility();
				buttonX.ClearAsset();
			}
		}

		if(instance.m_btnYIdx != INVALID_WARNING_INSTANCE_INDEX)
		{
			const char* pAssetname = GetButtonAssetnameFromButtonIndex(instance.m_btnYIdx);
			if (pAssetname)
			{
				CControllerButtons buttonY;
				buttonY.SetAsset(pPlayer, pAssetname);
				buttonY.UpdateVisibility();
				buttonY.ClearAsset();
			}
		}
	}
}

void CWarningsManager::UpdateResolution(const int renderWidth, const int renderHeight)
{
	CryLog("CWarningsManager::UpdateResolution() %dx%d -> %dx%d", m_lastRenderWidth, m_lastRenderHeight, renderWidth, renderHeight);
	//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
	if(CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu())
	{
		if (m_pCurrentCustomWarning)
		{
			pFrontEnd->UpdateResolution(m_pCurrentCustomWarning->GetFlashPlayer(), renderWidth, renderHeight, false);
		}

		TWarningsStack::const_iterator it = m_stack.begin();
		const TWarningsStack::const_iterator end = m_stack.end();
		for(; it!=end; ++it)
		{
			const SHUDWarningInstance& instance = (*it);
			IFlashPlayer* pPlayer = instance.m_pPlayer;
			pFrontEnd->UpdateResolution(pPlayer, renderWidth, renderHeight, false);
		}
	}

	// Update notification popup
	IFlashPlayer* pMatchInvitePlayer = m_pMatchInvitePopup->GetPopupFlashPlayer();
	if (pMatchInvitePlayer) // It dynamically loads + unloads player instance
	{
		const float assetWidth = (float)pMatchInvitePlayer->GetWidth();
		const float assetHeight = (float)pMatchInvitePlayer->GetHeight();

		const float pixelAR = gEnv->pRenderer->GetPixelAspectRatio();
		// <------------- render width -------------->
		// 
		//				<------- popup width -------> 
		//
		// <----->														 <----->	
		//   30%									  						 30%
		int viewPortWidth=(int)(renderWidth*0.4f);
		pMatchInvitePlayer->SetViewport((int)(renderWidth*0.3f), (int)(renderHeight*0.7f), viewPortWidth, (int)assetHeight, pixelAR);
	}

	m_lastRenderWidth = renderWidth;
	m_lastRenderHeight = renderHeight;
}

void CWarningsManager::Update(float frameTime)
{
	CryAutoCriticalSection oCS(m_oCS);

	CheckRemoveCustomPopup(false);

	if(m_pMatchInvitePopup)
	{
		m_pMatchInvitePopup->Update(frameTime); // tick the MatchPopup
	}

	const int renderWidth = gEnv->pRenderer->GetWidth();
	const int renderHeight = gEnv->pRenderer->GetHeight();

	if (renderWidth != m_lastRenderWidth || renderHeight != m_lastRenderHeight)
	{
		UpdateResolution(renderWidth, renderHeight);
	}

	// update deferred warnings even when we're not active, but NOT when we're currently transitioning away from MP into SP
	bool mpWantsToDisconnect=false;
	if (gEnv->bMultiplayer)
	{
		CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
		mpWantsToDisconnect = pErrorHandling && pErrorHandling->HasError();
	}

	if (m_deferredWarning.m_id != 0 && !mpWantsToDisconnect)
	{
#ifndef _RELEASE
		const SHUDWarning* pWarning = GetWarning(m_deferredWarning.m_id);
		CryLog("CWarningsManager::Update() we have a warning %s that's been deferred %d frames left", pWarning->m_debugIdName.c_str(), m_deferredWarning.m_framesLeft); 
#endif

		--m_deferredWarning.m_framesLeft;

		if (m_deferredWarning.m_framesLeft <= 0)
		{
			CryLog("CWarningsManager::Update() our deferred warning has been deferred long enough. Time to properly add it");
			AddWarningWStr(m_deferredWarning.m_id, m_deferredWarning.m_pListener, m_deferredWarning.m_paramMessage.c_str(), m_deferredWarning.m_flags, true);
			m_deferredWarning.Clear();
		}
	}
	else
	{
		//CryLog("CWarningsManager::Update() no deferred warning");
	}

	if(!IsActive())
		return;

	ProcessRemoveList();

	TWarningsStack::iterator it = m_stack.begin();
	const TWarningsStack::const_iterator end = m_stack.end();
	for(; it!=end; ++it)
	{
		SHUDWarningInstance& instance = *it;
		IFlashPlayer* pPlayer = instance.m_pPlayer;
		if(pPlayer)
		{
			pPlayer->Advance(frameTime);
			pPlayer->ResetDirtyFlags();
		}
	}

	if (m_pCurrentCustomWarning)
	{
		m_pCurrentCustomWarning->Update(frameTime);
	}
}



void CWarningsManager::ProcessRemoveList()
{
	TRemoveSchedule::const_iterator removeIt = m_remove.begin();
	TRemoveSchedule::const_iterator removeEnd = m_remove.end();

	for(; removeIt!=removeEnd; ++removeIt)
	{
		DeleteWarning((THUDWarningId)*removeIt);
	}

	m_remove.clear();
}



void CWarningsManager::Draw(bool bAllowLockless, bool drawFriendsWidget /*= true*/)
{
	CryAutoCriticalSection oCS(m_oCS);

	if(IsActive())
	{
		CRY_TODO(4,11,2009, "Lowtec: Darken the background of Popup Warnings in a more nice way.");
		const bool warningInstancesBeingShown = (m_stack.size() > 0);
		if (warningInstancesBeingShown || (m_pCurrentCustomWarning && m_pCurrentCustomWarning->IsUseWarningScreenDarken()))
		{
			CHUD* pHud = g_pGame->GetHUD();
			if(pHud)
			{
				C2DRenderUtils* pRenderUtils = pHud->Get2DRenderUtils();
				ScreenLayoutManager* pLayoutManager = pHud->GetLayoutManager();
				if(pRenderUtils != NULL && pLayoutManager != NULL)
				{
					pRenderUtils->PreRender();
					ScreenLayoutStates previous = pLayoutManager->GetState();
					pLayoutManager->SetState(eSLO_FullScreen);
					pRenderUtils->DrawQuad(0.0f, 0.0f, 800.0f, 600.0f, ColorF(0.0f, 0.0f, 0.0f, 0.8f));
					pLayoutManager->SetState(previous);
					pRenderUtils->PostRender();
				}
			}
		}

		const int renderWidth = gEnv->pRenderer->GetWidth();
		const int renderHeight = gEnv->pRenderer->GetHeight();

		const int size = m_stack.size();

		const TRemoveSchedule::const_iterator remove_endit = m_remove.end();
		const TRemoveSchedule::const_iterator remove_beginit = m_remove.begin();

		// draw custom popup first, should always be behind warnings, always.
		if (m_pCurrentCustomWarning)
		{
			bool bDraw = true;

			TRemoveSchedule::const_iterator remove_it = std::find(remove_beginit, remove_endit, m_pCurrentCustomWarning->GetID());
			if (remove_it != remove_endit)
			{
				bDraw = false;
			}

			if (bDraw)
			{
				m_pCurrentCustomWarning->Draw();
				DrawPopupInstance(m_pCurrentCustomWarning->GetFlashPlayer(), bAllowLockless);
			}
		}

		TWarningsStack::const_iterator it = m_stack.begin();
		const TWarningsStack::const_iterator end = m_stack.end();
		for(; it!=end; ++it)
		{
			const SHUDWarningInstance& instance = (*it);

			bool bDraw = true;

			TRemoveSchedule::const_iterator remove_it = std::find(remove_beginit, remove_endit, instance.m_id);
			if (remove_it != remove_endit)
			{
				bDraw = false;
			}

			if (bDraw)
			{
				IFlashPlayer* pPlayer = instance.m_pPlayer;
				DrawPopupInstance(pPlayer, bAllowLockless);
			}
		}
	}

	if (m_pMatchInvitePopup->IsActive() && drawFriendsWidget)
	{
		m_pMatchInvitePopup->Draw(bAllowLockless);
	}
}

THUDWarningId CWarningsManager::AddInputFieldWarning(const char* stringId, IGameWarningsListener* pListener, uint32 maxCharacters, const char* defaultText/*=NULL*/, const char* restrictChars/*=NULL*/, bool isPassword/*=false*/)
{
	CryAutoCriticalSection oCS(m_oCS);

	if (gEnv->IsDedicated())
	{
		CryLog("Dedicated trying to AddInputWarning '%s', max chars '%u', default text '%s', ignoring.", stringId?stringId:"<null>", maxCharacters, defaultText?defaultText:"<null>");
		return 0;
	}

#ifndef _RELEASE
	CryLog("WarningsManager::AddWarning '%s', max chars '%u', default text '%s' restrict chars '%s', %s", stringId?stringId:"<null>", maxCharacters, defaultText?defaultText:"<null>", restrictChars?restrictChars:"<null>", isPassword?"is a password":"is not a password");
#endif

	THUDWarningId result = AddWarning(GetWarningId(stringId), pListener, NULL);

	const SHUDWarningInstance* warningInstance = GetWarningInstance(result);
	if (warningInstance)
	{
		SFlashVarValue pArgs[4] = {
			defaultText ? defaultText : "",
			maxCharacters,
			restrictChars ? restrictChars : "",
			isPassword
		};
		warningInstance->m_pPlayer->Invoke("SetTextInput", pArgs, 4);
	}

	return result;
}


void CWarningsManager::AddButtonToFlash(IFlashPlayer *pFlashPlayer, const wchar_t *pCaption, const char *pReturn, const char *pPadIcon, const int curIndex, const int totalButtons, const int buttonTextOffset, const bool isInputOk)
{
	SFlashVarValue args[] = {
		pCaption
		, pReturn
		, pPadIcon
		, curIndex
		, totalButtons 
		, buttonTextOffset
		, isInputOk
	};
	pFlashPlayer->Invoke("addButton", args, ARRAY_COUNT(args));
}


THUDWarningId CWarningsManager::AddWarningUTF8(const THUDWarningId id, IGameWarningsListener* pListener, const char *paramMessage/* = NULL*/, uint8 flags /*= eWarningFlag_Default*/, bool isDeferredAdd/*=false*/)
{
	wstring localizedParam(L"");
	if(paramMessage)
	{
		if(paramMessage[0]=='@')
			localizedParam = CHUDUtils::LocalizeStringW(paramMessage);
		else
			localizedParam = CryStringUtils::UTF8ToWStr(paramMessage);
	}
	return AddWarningWStr(id, pListener, localizedParam.c_str(), flags, isDeferredAdd);
}


THUDWarningId CWarningsManager::AddWarning(const THUDWarningId id, IGameWarningsListener* pListener, const char *paramMessage/* = NULL*/, uint8 flags /*= eWarningFlag_Default*/, bool isDeferredAdd/*=false*/)
{
	CryFixedWStringT<256> localizedParam = CHUDUtils::LocalizeStringW(paramMessage);
	return AddWarningWStr(id, pListener, localizedParam.c_str(), flags, isDeferredAdd);
}


THUDWarningId CWarningsManager::AddWarningWStr(const THUDWarningId id, IGameWarningsListener* pListener, const wchar_t* paramMessage/* = NULL*/, uint8 flags /*= eWarningFlag_Default*/, bool isDeferredAdd/*=false*/)
{
	CryAutoCriticalSection oCS(m_oCS);

	const int stackSize = m_stack.size();
	CRY_ASSERT(stackSize<MAX_NUM_POPUPS);
	if(stackSize>=MAX_NUM_POPUPS)
		return 0;

	if (gEnv->IsDedicated())
	{
		CryLog("Dedicated trying to AddWarning, ignoring.");
		return 0;
	}

	const SHUDWarningInstance* pInstance = GetWarningInstance(id);
	if(pInstance)
	{
		CryLog("CWarningsManager::AddWarning failed to add, instance already exists");
		return 0;
	}

	const SHUDWarning* pWarning = GetWarning(id);
	if(!pWarning)
	{
		CryLog("CWarningsManager::AddWarning failed to find warning");
		return 0;
	}

#ifndef _RELEASE
	CryLog("[JRB] CWarningsManager::AddWarning() debugIdName=%s; title=%s; message=%s", pWarning->m_debugIdName.c_str(), pWarning->m_title.c_str(), pWarning->m_message.c_str());
#else
	CryLog("[JRB] CWarningsManager::AddWarning() title=%s; message=%s", pWarning->m_title.c_str(), pWarning->m_message.c_str());
#endif

	// This is a deferred warning
	if (isDeferredAdd)
	{
		CryLog("CWarningsManager::AddWarning() is doing a deferred add of warning");
	}
	else if (pWarning->m_numFramesToDefer > 0 )
	{
		CryLog("CWarningsManager::AddWarning() is adding a warning with non zero numFramesToDefer=%d", pWarning->m_numFramesToDefer);

		if (m_deferredWarning.m_id == id)
		{
			CryLog("CWarningsManager::AddWarning() failed to add deferred warning, it's already in our deferred slot!");
			return 0;
		}
		else
		{
			if (m_deferredWarning.m_id != 0)
			{
				const SHUDWarning* pDeferredWarning = GetWarning(m_deferredWarning.m_id);
				if (pDeferredWarning)
				{
#ifndef _RELEASE
					CryLog("CWarningsManager::AddWarning() adding deferred warning %s with priority %d and we already have a warning %s in the deferred slot with priority %d", pWarning->m_debugIdName.c_str(), pWarning->m_priority, pDeferredWarning->m_debugIdName.c_str(), pDeferredWarning->m_priority);
#endif

					if (pWarning->m_priority > pDeferredWarning->m_priority)
					{
						CryLog("CWarningsManager::AddWarning() new warning has higher priority than existing deferred warning. Replacing deferred warning with this warning");
						
						// the caller will have assumed the warning was added when this deferred warning was added.
						// if it was platformOS it will have set overlapped
						// we need to send removed so the caller has chance to tidy itself up properly
						if (m_deferredWarning.m_pListener)
						{
							m_deferredWarning.m_pListener->OnWarningRemoved(m_deferredWarning.m_id);
						}
						
						m_deferredWarning.Set(id, pListener, paramMessage, flags, pWarning->m_numFramesToDefer);
						return id;
					}
					else
					{
						CryLog("CWarningsManager::AddWarning() existing deferred warning has higher priority than new warning. Failed to add this warning");
						return 0;
					}
				}
			}
			else
			{
				CryLog("CWarningsManager::AddWarning() adding deferred warning and we have NO warning in the deferred slot");
	
				m_deferredWarning.Set(id, pListener, paramMessage, flags, pWarning->m_numFramesToDefer);
				return id;
			}
		}
	}
	else
	{
		CryLog("CWarningsManager::AddWarning() is adding a normal non-deferred warning");

		if (m_deferredWarning.m_id != 0)
		{
			const SHUDWarning* pDeferredWarning = GetWarning(m_deferredWarning.m_id);
			if (pDeferredWarning)
			{
#ifndef _RELEASE
				CryLog("CWarningsManager::AddWarning() adding normal warning %s with priority %d and we already have a warning %s in the deferred slot with priority %d", pWarning->m_debugIdName.c_str(), pWarning->m_priority, pDeferredWarning->m_debugIdName.c_str(), pDeferredWarning->m_priority);
#endif
				if (pWarning->m_priority > pDeferredWarning->m_priority)
				{
					CryLog("CWarningsManager::AddWarning() new warning has higher priority than existing deferred warning. Removing deferred warning!");

					// the caller will have assumed the warning was added when this deferred warning was added.
					// if it was platformOS it will have set overlapped
					// we need to send removed so the caller has chance to tidy itself up properly
					if (m_deferredWarning.m_pListener)
					{
						m_deferredWarning.m_pListener->OnWarningRemoved(m_deferredWarning.m_id);
					}

					m_deferredWarning.Clear();
				}
				else
				{
					CryLog("CWarningsManager::AddWarning() existing deferred warning has higher priority than new warning. Failed to add this warning");
					return 0;
				}
			}
		}
	}

	const bool loadStandardPopup = (id!=m_infoPopupId);

	SHUDWarningInstance newWarningInstance;

	newWarningInstance.m_id = id;
	newWarningInstance.m_pListener = pListener;
	//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
	if(g_pGame->GetFlashMenu())
	{
		newWarningInstance.m_pPlayer = CFlash::CreateSafeFlashPlayerInstance(loadStandardPopup ? "/libs/ui/menu/popup.gfx" : "/libs/ui/menu/infopopup.gfx", IFlashPlayer::eCat_Temp_TessHeavy);
		CryLog("  created new warning flash player instance (is NULL = %s)", newWarningInstance.m_pPlayer == CFlash::GetNullPlayer() ? "true" : "false");
	}
	else
	{
		CryLog("  failed to create new flash player - no menu!");
	}
	newWarningInstance.m_priority = pWarning->m_priority;
	InitPopupFlashPlayerInstance(newWarningInstance.m_pPlayer);

	CryFixedWStringT<64> title(L"");
	CryFixedWStringT<256> msg(L"");
	if(loadStandardPopup)
	{
		title = CHUDUtils::LocalizeStringW(pWarning->m_title.c_str());
		msg = CHUDUtils::LocalizeStringWWStr(pWarning->m_message.c_str(), paramMessage);
	}
	else
	{
		title = paramMessage;
		msg = paramMessage;
	}
	CryFixedWStringT<64> btnA = pWarning->m_btnA.empty() ? L"" : CHUDUtils::LocalizeStringW(pWarning->m_btnA.c_str());
	CryFixedWStringT<64> btnB = pWarning->m_btnB.empty() ? L"" : CHUDUtils::LocalizeStringW(pWarning->m_btnB.c_str());
	CryFixedWStringT<64> btnX = pWarning->m_btnX.empty() ? L"" : CHUDUtils::LocalizeStringW(pWarning->m_btnX.c_str());
	CryFixedWStringT<64> btnY = pWarning->m_btnY.empty() ? L"" : CHUDUtils::LocalizeStringW(pWarning->m_btnY.c_str());

	newWarningInstance.m_pPlayer->Invoke1("setColor", pWarning->m_color.c_str());

	const bool isInput = (stricmp(pWarning->m_icon.c_str(), "input")==0);

	SFlashVarValue args[] = {
		(int32)pWarning->m_id
		, title.c_str()
		, msg.c_str()
		, pWarning->m_icon.c_str()
		, isInput
	};
	newWarningInstance.m_pPlayer->Invoke("Set", args, sizeof(args)/sizeof(*args));
	newWarningInstance.m_pPlayer->Invoke1("setTimer", pWarning->m_timer);

	if (pWarning->m_showError)
	{
		ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online);
		ICrysis3Lobby *pC3Lobby = pLobbyService ? pLobbyService->GetCrysis3Lobby() : NULL;
		if (pC3Lobby)
		{
			int errorCode;
			bool bAlreadyShown = pC3Lobby->GetLastErrorCode(errorCode);
			if ((errorCode != 0) && !bAlreadyShown)
			{
				CryFixedStringT<32> errorString;
				errorString.Format("[0x%X]", errorCode);
				newWarningInstance.m_pPlayer->Invoke1("setErrorMessage", errorString.c_str());
			}
		}
	}

	int numValid = 0;
	const bool bButtonAValid = !pWarning->m_btnA.empty();
	const bool bButtonBValid = !pWarning->m_btnB.empty();
	const bool bButtonXValid = !pWarning->m_btnX.empty();
	const bool bButtonYValid = !pWarning->m_btnY.empty();

	if (bButtonAValid)
		++numValid;

	if (bButtonBValid)
		++numValid;

	if (bButtonXValid)
		++numValid;

	if (bButtonYValid)
		++numValid;

	int buttonPositions[] = { 0, 2, 3, 4 };
	if (numValid==1)
	{
		// When there is only 1 button it uses position 1 (handled in the flash)
		buttonPositions[0] = 1; 
	}

	int currentIndex = 0;
	if(bButtonAValid)	// A is alway first
	{
		AddButtonToFlash(newWarningInstance.m_pPlayer, btnA.c_str(), pWarning->m_btnAreturn.c_str(), "A", buttonPositions[currentIndex], numValid, 40, isInput);
		newWarningInstance.m_btnAIdx = currentIndex;
		++currentIndex;
	}

	if(bButtonXValid)
	{
		AddButtonToFlash(newWarningInstance.m_pPlayer, btnX.c_str(), pWarning->m_btnXreturn.c_str(), "X", buttonPositions[currentIndex], numValid, 40, false);
		newWarningInstance.m_btnXIdx = currentIndex;
		++currentIndex;
	}

	if(bButtonYValid)
	{
		AddButtonToFlash(newWarningInstance.m_pPlayer, btnY.c_str(), pWarning->m_btnYreturn.c_str(), "Y", buttonPositions[currentIndex], numValid, 40, false);
		newWarningInstance.m_btnYIdx = currentIndex;
		++currentIndex;
	}

	if(bButtonBValid) // B is always last
	{
		AddButtonToFlash(newWarningInstance.m_pPlayer, btnB.c_str(), pWarning->m_btnBreturn.c_str(), "B", buttonPositions[currentIndex], numValid, 40, false);
		newWarningInstance.m_btnBIdx = currentIndex;
		++currentIndex;
	}

	if((flags&eWarningFlag_PauseGame)!=0)
	{
		GrabInputAndPause(pWarning->m_overrideAudio);
	}

	if((flags&eWarningFlag_PauseMusic)!=0)
	{
		PauseMusic();
	}

	if (m_pCurrentCustomWarning && (stackSize==0))
	{
		// First warning added on top of custom warning
		if (IFlashPlayer *pCustomFlashPlayer = m_pCurrentCustomWarning->GetFlashPlayer())
		{
			pCustomFlashPlayer->Invoke0("fadeMenuOut");
		}
	}

	if(newWarningInstance.m_btnAIdx != INVALID_WARNING_INSTANCE_INDEX)
	{
		const char* pAssetname = GetButtonAssetnameFromButtonIndex(newWarningInstance.m_btnAIdx);
		if (pAssetname)
		{
			CControllerButtons buttonA;
			buttonA.SetAsset(newWarningInstance.m_pPlayer, pAssetname);
			buttonA.SetMenuButton("confirm");
			buttonA.UpdateVisibility();
			buttonA.ClearAsset();
		}
	}

	if(newWarningInstance.m_btnBIdx != INVALID_WARNING_INSTANCE_INDEX)
	{
		const char* pAssetname = GetButtonAssetnameFromButtonIndex(newWarningInstance.m_btnBIdx);
		if (pAssetname)
		{
			CControllerButtons buttonB;
			buttonB.SetAsset(newWarningInstance.m_pPlayer, pAssetname);
			buttonB.SetMenuButton("back");
			buttonB.UpdateVisibility();
			buttonB.ClearAsset();
		}
	}

	if(newWarningInstance.m_btnXIdx != INVALID_WARNING_INSTANCE_INDEX)
	{
		const char* pAssetname = GetButtonAssetnameFromButtonIndex(newWarningInstance.m_btnXIdx);
		if (pAssetname)
		{
			CControllerButtons buttonX;
			buttonX.SetAsset(newWarningInstance.m_pPlayer, pAssetname);
			buttonX.SetMenuButton("x");
			buttonX.UpdateVisibility();
			buttonX.ClearAsset();
		}
	}

	if(newWarningInstance.m_btnYIdx != INVALID_WARNING_INSTANCE_INDEX)
	{
		const char* pAssetname = GetButtonAssetnameFromButtonIndex(newWarningInstance.m_btnYIdx);
		if (pAssetname)
		{
			CControllerButtons buttonY;
			buttonY.SetAsset(newWarningInstance.m_pPlayer, pAssetname);
			buttonY.SetMenuButton("y");
			buttonY.UpdateVisibility();
			buttonY.ClearAsset();
		}
	}

	m_stack.push_back(newWarningInstance);
	std::sort(m_stack.begin(), m_stack.end());

	return id;
}


ICustomWarningPopUp* CWarningsManager::AddCustomWarningPopUp(const char* pCustomWarningName)
{
	if (gEnv->IsDedicated())
	{
		CryLog("Dedicated trying to AddWarning, ignoring.");
		return NULL;
	}

	ICustomWarningPopUp *pCustomWarning = NULL;

	TCustomWarningPopUps::iterator iter = m_customWarnings.begin();
	const TCustomWarningPopUps::const_iterator iterEnd = m_customWarnings.end();
	for(; iter!=iterEnd; ++iter)
	{
		ICustomWarningPopUp *pIterCustomWarning = *iter;
		if (pIterCustomWarning && stricmp(pIterCustomWarning->GetName(), pCustomWarningName)==0)
		{
			pCustomWarning = pIterCustomWarning;
			break;
		}
	}

	CRY_ASSERT_MESSAGE(pCustomWarning, "CustomWarning not found");

	if (pCustomWarning)
	{
		CheckRemoveCustomPopup(true); // If there's one open, override it

		const bool bSuccessful = pCustomWarning->AddWarningPopUp();
		if (bSuccessful)
		{
			if (pCustomWarning->IsUseGrabInputAndPause())
			{
				// TODO - add override audio bool to custom warning if required
				GrabInputAndPause(true); // Setup input blocking
			}
			
			m_pCurrentCustomWarning = pCustomWarning;

			pCustomWarning->InitWarningPopUp();

			return pCustomWarning;
		}
	}

	return NULL;
}

void CWarningsManager::RemoveCustomWarningPopUp(const char* pCustomWarningName/*=NULL*/)
{
	if(m_pCurrentCustomWarning)
	{
		if (!pCustomWarningName || stricmp(m_pCurrentCustomWarning->GetName(), pCustomWarningName)==0)
		{
			m_removeCustomPopup = true;
		}
	}
}

bool CWarningsManager::IsCustomWarningActive(const char* pWarningName) const
{
	if (pWarningName && m_pCurrentCustomWarning && stricmp(m_pCurrentCustomWarning->GetName(), pWarningName)==0)
	{
		return true;
	}

	return false;
}

void CWarningsManager::CheckRemoveCustomPopup(bool bForceRemove)
{
	if(m_pCurrentCustomWarning && (m_removeCustomPopup || bForceRemove))
	{
		m_removeCustomPopup = false;
		const bool bUseGrabInputAndPause = m_pCurrentCustomWarning->IsUseGrabInputAndPause();
		m_pCurrentCustomWarning->RemoveWarningPopUp();
		m_pCurrentCustomWarning = NULL;

		if (bUseGrabInputAndPause)
		{
			FreeInputIfDone(true);
		}
	}
}

void CWarningsManager::RemoveCustomPopupWithExceptions(const THUDWarningId exceptions[], const int numExceptions)
{
	if(m_pCurrentCustomWarning)
	{
		if (exceptions && (numExceptions > 0))
		{
			for (int i=0; i<numExceptions; i++)
			{
				if (m_pCurrentCustomWarning->GetID() == exceptions[i])
				{
					// Warning within exceptions, don't remove it
					return;
				}
			}
		}
		m_removeCustomPopup = false;
		const bool bUseGrabInputAndPause = m_pCurrentCustomWarning->IsUseGrabInputAndPause();
		m_pCurrentCustomWarning->RemoveWarningPopUp();
		m_pCurrentCustomWarning = NULL;

		if (bUseGrabInputAndPause)
		{
			FreeInputIfDone(true);
		}
	}
}


THUDWarningId CWarningsManager::GetWarningId(const char* stringId) const
{
	return CryStringUtils::CalculateHash(stringId);
}



bool CWarningsManager::RemoveWarning(const THUDWarningId id)
{
	CryAutoCriticalSection oCS(m_oCS);

	if (IsActive())
	{
		// Is the warning actually on the stack?
		TWarningsStack::const_iterator it = m_stack.begin();
		TWarningsStack::const_iterator end = m_stack.end();
		for(; it!=end; ++it)
		{
			const SHUDWarningInstance& instance = (*it);
			if(instance.m_id == id)
			{
				m_remove.push_back(id);
				return true;
			}
		}
	}
	return false;
}

bool CWarningsManager::RemoveWarningImmediate(const THUDWarningId id)
{
	CryAutoCriticalSection oCS(m_oCS);

	if (IsActive())
	{
		// Is the warning actually on the stack?
		TWarningsStack::const_iterator it = m_stack.begin();
		TWarningsStack::const_iterator end = m_stack.end();
		for(; it!=end; ++it)
		{
			const SHUDWarningInstance& instance = (*it);
			if(instance.m_id == id)
			{
				CryLog("Warnings: About to remove-immediate warning %d", (int)instance.m_id);
				DeleteWarning(id);
				return true;
			}
		}
	}
	return false;
}

bool CWarningsManager::IsWarningActive(const THUDWarningId id) const
{
	// Is the warning actually on the stack?
	TWarningsStack::const_iterator it = m_stack.begin();
	TWarningsStack::const_iterator end = m_stack.end();
	for(; it!=end; ++it)
	{
		const SHUDWarningInstance& instance = (*it);
		if(instance.m_id == id)
		{
			return true;
		}
	}

	return false;
}


void CWarningsManager::DeleteWarning(const THUDWarningId id)
{
	CryAutoCriticalSection oCS(m_oCS);

	if(!IsActive())
		return;

	TWarningsStack::iterator it = m_stack.begin();
	const TWarningsStack::const_iterator end = m_stack.end();

	for(; it!=end; ++it)
	{
		SHUDWarningInstance& instance = (*it);
		if(instance.m_id == id)
		{
			SAFE_RELEASE(instance.m_pPlayer);
			if(instance.m_pListener)
			{
				instance.m_pListener->OnWarningRemoved(instance.m_id);
			}
			m_stack.erase(it);
			break;
		}
	}

	const SHUDWarning* pWarning = GetWarning(id);
	FreeInputIfDone(pWarning->m_overrideAudio);

	if (m_pCurrentCustomWarning && (m_stack.empty()))
	{
		// Last warning removed except a custom warning
		if (IFlashPlayer *pCustomFlashPlayer = m_pCurrentCustomWarning->GetFlashPlayer())
		{
			pCustomFlashPlayer->Invoke0("fadeMenuIn");
		}
	}
}



static bool UserSignedIn()
{
	unsigned int exclusizeControllerIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	// Only ignore high priority warnings if the user is signed in.
	return  (exclusizeControllerIndex != IPlatformOS::Unknown_User)
	  &&    GetISystem()->GetPlatformOS()->UserIsSignedIn(exclusizeControllerIndex);
}



void CWarningsManager::ClearCurrentWarnings(bool forceClearAll)
{
	CryAutoCriticalSection oCS(m_oCS);

	TWarningsStack::const_reverse_iterator it = m_stack.rbegin(); 
	const TWarningsStack::const_reverse_iterator end = m_stack.rend();
	for(; it!=end; ++it)
	{
		const SHUDWarningInstance& inst = *it;
		bool inExceptions = UserSignedIn() && inst.m_priority >= NO_CLEAR_WARNING;
		inExceptions |= inst.m_priority >= NEVER_CLEAR_WARNING;
		if(!inExceptions || forceClearAll)
		{
			m_remove.push_back(inst.m_id); // may get dupes.
		}
	}

	CheckRemoveCustomPopup(true);

	ProcessRemoveList();
}



void CWarningsManager::ClearCurrentWarningsWithExceptions(const THUDWarningId exceptions[], const int numExceptions, const bool forceClearAllOthers)
{
	CryAutoCriticalSection oCS(m_oCS);

	if (exceptions && (numExceptions > 0))
	{
		ProcessRemoveList();  // even if a warning's in the exception list, if it's already in the remove list then it should still get removed

		TWarnings::const_reverse_iterator  rit = m_warnings.rbegin();
		TWarnings::const_reverse_iterator  rend = m_warnings.rend();
		for (; rit!=rend; ++rit)
		{
			bool inExceptions = false;

			if (!forceClearAllOthers) // Force clear means even clear very high priority warnings
			{
				inExceptions = UserSignedIn() && rit->m_priority >= NO_CLEAR_WARNING;
				inExceptions |= rit->m_priority >= NEVER_CLEAR_WARNING;
			}

			if(!inExceptions)
			{
				for (int i=0; i<numExceptions; i++)
				{
					if (rit->m_id == exceptions[i])
					{
						inExceptions = true;
						break;
					}
				}
			}

			if (!inExceptions)
			{
				DeleteWarning(rit->m_id);
			}
		}

		RemoveCustomPopupWithExceptions(exceptions, numExceptions);
	}
	else
	{
		ClearCurrentWarnings(false);
	}
}



const SHUDWarning* CWarningsManager::GetWarning(const THUDWarningId id) const
{
	TWarnings::const_iterator it = m_warnings.begin();
	TWarnings::const_iterator end = m_warnings.end();
	for(; it!=end; ++it)
	{
		if(it->m_id == id)
		{
			const SHUDWarning& warning = *it;
			return &warning;
		}
	}
	return NULL;
}



const SHUDWarningInstance* CWarningsManager::GetWarningInstance(const THUDWarningId id) const
{
	TWarningsStack::const_iterator it = m_stack.begin();
	const TWarningsStack::const_iterator end = m_stack.end();
	for(; it!=end; ++it)
	{
		const SHUDWarningInstance& instance = (*it);
		if(instance.m_id == id)
		{
			return &instance;
		}
	}
	return NULL;
}



void CWarningsManager::LoadWarnings()
{
	const char* warningsFile = "Libs/UI/Warnings.xml";
	XmlNodeRef xml = GetISystem()->LoadXmlFromFile(warningsFile);
	if(!xml)
	{
		FrontendWarning( "MENUS: Failed to load Warning Popups xml file '%s'", warningsFile);
		return;
	}

	m_warnings.clear();
	ReleaseCustomWarnings();

	IItemParamsNode *paramNode = g_pGame->GetIGameFramework()->GetIItemSystem()->CreateParams();
	paramNode->ConvertFromXML(xml);

	// Standard Warnings
	const IItemParamsNode* warningsNode = paramNode->GetChild("Warnings");

	// To not break all the menus because the xml format has changed and people's assets are out of date, this should allow them to carry on using the old asset. Fallbacks to use paramNode instead should be removed then.
	CRY_TODO(28, 10, 2011, "Remove fallback to 'paramNode' code once asset changes have bedded in");

	if (warningsNode || paramNode) // Remove some of this code once asset has bedded in
	{
		const int warningChildXmlNodeCount = (warningsNode ? warningsNode->GetChildCount() : paramNode->GetChildCount()); // Remove some of this code once asset has bedded in
		m_warnings.reserve(warningChildXmlNodeCount);
		for(int i = 0; i < warningChildXmlNodeCount; ++i)
		{
			const IItemParamsNode* child = (warningsNode ? warningsNode->GetChild(i) : paramNode->GetChild(i)); // Remove some of this code once asset has bedded in
			if( stricmp("Warning", child->GetName())==0 )
			{
				const char* stringId = child->GetAttribute( "id" );
				if(!stringId)
					continue;

				SHUDWarning warning;
				warning.m_id = CryStringUtils::CalculateHash(stringId);
				warning.m_title = child->GetAttribute( "title" );

#ifndef _RELEASE
				warning.m_debugIdName = stringId;
#endif

#if defined(XENON)
				warning.m_message = child->GetAttribute( "message360" );
#elif defined(PS3)
				warning.m_message = child->GetAttribute( "messagePS3" );
#else
				warning.m_message.clear();
#endif
				if (warning.m_message.length() == 0)
				{
					warning.m_message = child->GetAttribute( "message" );
				}

				const char* btnA = child->GetAttribute( "buttonA" );
				const char* btnAReturn = child->GetAttribute( "buttonAreturn" );
				warning.m_btnA = btnA!=NULL ? btnA : "";
				warning.m_btnAreturn = btnAReturn!=NULL ? btnAReturn : "";

				const char* btnB = child->GetAttribute( "buttonB" );
				const char* btnBReturn = child->GetAttribute( "buttonBreturn" );
				warning.m_btnB = btnB!=NULL ? btnB : "";
				warning.m_btnBreturn = btnBReturn!=NULL ? btnBReturn : "";

				const char* btnX = child->GetAttribute( "buttonX" );
				const char* btnXReturn = child->GetAttribute( "buttonXreturn" );
				warning.m_btnX = btnX!=NULL ? btnX : "";
				warning.m_btnXreturn = btnXReturn!=NULL ? btnXReturn : "";

				const char* btnY = child->GetAttribute( "buttonY" );
				const char* btnYReturn = child->GetAttribute( "buttonYreturn" );
				warning.m_btnY = btnY!=NULL ? btnY : "";
				warning.m_btnYreturn = btnYReturn!=NULL ? btnYReturn : "";

				child->GetAttribute("priority", warning.m_priority);
				child->GetAttribute("timer", warning.m_timer);
				child->GetAttribute("deferNumFrames", warning.m_numFramesToDefer); // nb. that deferred warnings may NOT be shown if higher priority warnings occur!

				if (const char *icon = child->GetAttribute( "icon" ))
				{
					warning.m_icon = icon;
				}

				if(const char *color = child->GetAttribute( "color" ))
				{
					warning.m_color = color;
				}

				int showErrorInt = 0;
				if (bool bFound = child->GetAttribute( "showError", showErrorInt ))
				{
					warning.m_showError = showErrorInt != 0;
				}

				int overrideAudio = 1;
				if ( bool bFound = child->GetAttribute("overrideAudio", overrideAudio))
				{
					warning.m_overrideAudio = overrideAudio != 0;
				}

				m_warnings.push_back(warning);
			}
		}
	}

	// Custom Warnings e.g. PC friends, quick squad
	const IItemParamsNode* customWarningsNode = paramNode->GetChild("CustomWarnings");
	if (customWarningsNode)
	{
		const int customWarningChildXmlNodeCount = customWarningsNode->GetChildCount();
		m_customWarnings.reserve(customWarningChildXmlNodeCount);
		for(int i = 0; i < customWarningChildXmlNodeCount; ++i)
		{
			ICustomWarningPopUp* pNewCustomWarning = NULL;

			const IItemParamsNode* pChild = customWarningsNode->GetChild(i);
			const char* pChildName = pChild->GetName();

			if( stricmp(CQuickSquadPopUp::GetQuickSquadPopUpName(), pChildName)==0 )
			{
				pNewCustomWarning = new CQuickSquadPopUp();
			}
			else if( stricmp(CChallengeCardPopUp::GetChallengeCardPopUpName(), pChildName)==0 )
			{
				pNewCustomWarning = new CChallengeCardPopUp();
			}
			else if( stricmp(CStoryInfoPopup::GetStoryInfoPopupName(), pChildName)==0 )
			{
				pNewCustomWarning = new CStoryInfoPopup();
			}
			else if( stricmp(CCreditsEffectsPopup::GetCreditsEffectsPopupName(), pChildName)==0 )
			{
				pNewCustomWarning = new CCreditsEffectsPopup();
			}
			else if( stricmp(CMinigameLoaderPopup::GetPopupName(), pChildName)==0 )
			{
				pNewCustomWarning = new CMinigameLoaderPopup();
			}

			if (pNewCustomWarning)
			{
				pNewCustomWarning->InitFromXml(pChild);
				m_customWarnings.push_back(pNewCustomWarning);
			}
		}
	}

	paramNode->Release();
}

void CWarningsManager::PreloadWarnings()
{
	CFlash::Preload("/libs/ui/menu/popup.gfx");

	// Preload custom warnings
	TCustomWarningPopUps::iterator iter = m_customWarnings.begin();
	const TCustomWarningPopUps::const_iterator iterEnd = m_customWarnings.end();
	for(; iter!=iterEnd; ++iter)
	{
		ICustomWarningPopUp *pIterCustomWarning = *iter;
		const char* pCustomWarningFlashPath = pIterCustomWarning->GetFlashPath();
		if (pCustomWarningFlashPath && pCustomWarningFlashPath[0] != 0)
		{
			CFlash::Preload(pCustomWarningFlashPath);
		}
	}
}


IFlashPlayer* CWarningsManager::GetCurrentFlashPlayer()
{
	CryAutoCriticalSection oCS(m_oCS);

	IFlashPlayer* pRetFlashPlayer = NULL;
	if(!m_stack.empty())
	{
		SHUDWarningInstance& instance = m_stack.back();
		pRetFlashPlayer = instance.m_pPlayer;
	}
	else if (m_pCurrentCustomWarning)
	{
		pRetFlashPlayer = m_pCurrentCustomWarning->GetFlashPlayer();
	}

	/*assert(pRetFlashPlayer);  should only ever enter this function when IsActive() 
	                            which should mean we always have a IFlashPlayer instance
	                            to render to */
	return pRetFlashPlayer;
}



void CWarningsManager::PauseMusic()
{
	CryAutoCriticalSection oCS(m_oCS);

	IMusicSystem* pMusicSystem = gEnv->pMusicSystem;
	if(pMusicSystem)
	{
		if(!pMusicSystem->IsPaused())
		{
			pMusicSystem->Pause(true);
			m_musicPaused = true;
		}
	}
}



void CWarningsManager::GrabInputAndPause(bool overrideAudio)
{
	CryAutoCriticalSection oCS(m_oCS);

	//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
	CFlashFrontEnd* pFlashMenu = g_pGame->GetFlashMenu();

	// we have to always set and unset our overrides so our refcounts are correct
	if(pFlashMenu && overrideAudio)
	{
		if (CFrontEndAudio* pAudio = pFlashMenu->GetAudio())
		{
			pAudio->SetAudioOverrideFromScreen(pAudio->GetAudioIndex("menu"), eFFES_unknown);
		}
	}

	if(!IsActive() && !m_inputLocked) // only need to do this if we haven't already
	{
		IActionFilter* pFilterNoMouse = g_pGameActions->FilterNoMouse();
		if(pFilterNoMouse)
		{
			pFilterNoMouse->Enable(true);
		}

		IActionFilter* pFilterWarningPopup = g_pGameActions->FilterWarningPopup();
		if(pFilterWarningPopup)
		{
			pFilterWarningPopup->Enable(true);
		}

		IActionMapManager* pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
		if (pActionMapManager)
		{
			pActionMapManager->RemoveAllRefireData();
		}

		if(pFlashMenu)
		{
			pFlashMenu->WarningCountChanged(true, false);
			switch (pFlashMenu->GetCurControlScheme())
			{
			case eControlScheme_Keyboard:
			case eControlScheme_KeyboardMouse:
				{
					SetMouseEnabled(true);
				}
				break;
			case eControlScheme_XBoxController:
			case eControlScheme_PS3Controller:
				{
					SetMouseEnabled(false);
				}
				break;
			}
		}

		if(gEnv->pConsole)
		{
			ICVar* pCVar = gEnv->pConsole->GetCVar("s_GameSFXVolume");
			if(pCVar)
			{
				m_previousGameSFXVolume = pCVar->GetFVal();
				pCVar->Set(1.0f);
			}
		}

		// In SP pause the game on the first warning popup
		if(!gEnv->bMultiplayer)
		{
			IGameFramework* pGameFrameWork = gEnv->pGame->GetIGameFramework();
			if(pGameFrameWork != NULL && pGameFrameWork->StartedGameContext())
			{
				const bool wasPaused = pGameFrameWork->IsGamePaused();
				if(!wasPaused)
				{
					pGameFrameWork->PauseGame(true, false);
					m_wasPaused = true;
				}
			}
		}

		m_inputLocked = true;
	}
}



void CWarningsManager::FreeInputIfDone(bool overrideAudio)
{
	CryAutoCriticalSection oCS(m_oCS);
	
	//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
	CFlashFrontEnd* pFlashFrontend = g_pGame->GetFlashMenu();

	if(pFlashFrontend && overrideAudio)
	{
		if(CFrontEndAudio* pAudio = pFlashFrontend->GetAudio())
		{
			pAudio->UnSetAudioOverride();
		}
	}

	if(!IsActive() && m_inputLocked) // m_stack may have instances or a custom popup may still be displaying/active.
	{
		if (g_pGameActions)
		{
			g_pGameActions->FilterNoMouse()->Enable(false);
		}

		if(pFlashFrontend)
		{
			pFlashFrontend->WarningCountChanged(false, true);
		}

		IActionFilter* pFilterWarningPopup = g_pGameActions->FilterWarningPopup();
		if(pFilterWarningPopup)
		{
			pFilterWarningPopup->Enable(false);
		}

		SetMouseEnabled(false);

		if(m_wasPaused)
		{
			IGameFramework* pGameFramework = gEnv->pGame->GetIGameFramework();
			if( pGameFramework != NULL && pGameFramework->IsGamePaused() )
			{
				pGameFramework->PauseGame(false, false);
				m_wasPaused = false;
			}
		}

		if(gEnv->pConsole)
		{
			ICVar* pCVar = gEnv->pConsole->GetCVar("s_GameSFXVolume");
			if(pCVar)
			{
				pCVar->Set(m_previousGameSFXVolume);
			}
		}

		if(m_musicPaused)
		{
			IMusicSystem* pMusicSystem = gEnv->pMusicSystem;
			if(pMusicSystem && pMusicSystem->IsPaused())
			{
				pMusicSystem->Pause(false);
				m_musicPaused = false;
			}
		}

		m_inputLocked = false;
	}
}



void CWarningsManager::InitPopupFlashPlayerInstance(IFlashPlayer* pPlayer)
{
	CryAutoCriticalSection oCS(m_oCS);

	assert(pPlayer);
	if(pPlayer)
	{
		pPlayer->SetBackgroundAlpha(0.0f);
		pPlayer->SetFSCommandHandler(this);
		pPlayer->Invoke0("clearButtons");

		//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
		if (CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu())
		{
			pFlashFrontEnd->SetSharedMenuVariables(pPlayer);
			pFlashFrontEnd->UpdateResolution(pPlayer, gEnv->pRenderer->GetWidth(), gEnv->pRenderer->GetHeight(), false);
		}
	}
}



void CWarningsManager::DrawPopupInstance(IFlashPlayer* pPlayer, const bool allowLockless) const
{
	IF_UNLIKELY(!pPlayer || !gEnv->pRenderer)
	{
		return;
	}

	if (allowLockless)
	{
		pPlayer->RenderRecordLockless();
		pPlayer->RenderPlaybackLockless(true);
	} else {
		pPlayer->Render(true);
	}
}



void CWarningsManager::GetMemoryUsage( ICrySizer *pSizer ) const
{
	pSizer->AddContainer(m_warnings);
	pSizer->AddContainer(m_stack);
	pSizer->AddContainer(m_remove);
	pSizer->AddContainer(m_warningFlashPlayers);
}



void CWarningsManager::UpdateWarningParam( const THUDWarningId id, const char *paramMessage )
{
	const SHUDWarningInstance *pInstance = GetWarningInstance(id);
	if (pInstance)
	{
		const SHUDWarning* pWarning = GetWarning(id);
		if (pWarning)
		{
			CryFixedWStringT<256> msg(L"");
			msg = CHUDUtils::LocalizeStringW(pWarning->m_message.c_str(), paramMessage);
			pInstance->m_pPlayer->Invoke1("setMessage", msg.c_str());
		}
	}
}

void CWarningsManager::CancelCallbacks( IGameWarningsListener *pListener )
{
	TWarningsStack::iterator it = m_stack.begin();
	TWarningsStack::const_iterator end = m_stack.end();
	for(; it!=end; ++it)
	{
		SHUDWarningInstance& instance = (*it);
		if (instance.m_pListener == pListener)
		{
			instance.m_pListener = NULL;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
