#include "StdAfx.h"
#include "HUD/Objects/HUD_Hacking.h"

#include "HUD/HUDAsset.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDTypes.h"
#include "HUD/HUDEventWrapper.h"

#include "Effects/GameEffects/SceneBlurGameEffect.h"
#include "HackingManager.h"

#include <GameXmlParamReader.h>

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/MinigameFramework/MinigameManager.h"
#include "FrontEnd/MinigameFramework/MinigameFramework.h"
#include "FrontEnd/MinigameFramework/MinigameLoaderPopup.h"

//////////////////////////////////////////////////////////////////////////

uint8 CHUD_Hacking::m_dirty = CHUD_Hacking::eDF_None;

CHUD_Hacking::CHUD_Hacking()
: m_videoPath("")
, m_tempFormatStr("")
, m_pCurrentAnimGroup(NULL)
, m_pCurrentAnim(NULL)
, m_pRootObject(NULL)
, m_pCenterObject(NULL)
, m_pScreenBasedObject(NULL)
, m_pProgressVideoObject(NULL)
, m_fHackingTime(0.0f)
, m_fHackingTimer(0.0f)

, m_fHackingSuccessTime(0.0f)
, m_fTextSucessLength(0.0f)
, m_fTextStartFromSucessTime(0.0f)
, m_fPercentMatchedStartFromSucessTime(0.0f)
, m_fSoundStartFromSuccessTime(0.0f)

, m_fHackingFailureTime(0.0f)
, m_fTextFailureLength(0.0f)
, m_fTextStartFromFailureTime(0.0f)
, m_fSoundStartFromFailureTime(0.0f)

, m_entity(0)
, m_hackingState(eHUDHackingState_None)
, m_bVisible(false)
, m_bHackingGame(false)
, m_bTextStartFromSuccessFailureTime(false)
,	m_bPercentMatchedStartFromSucessTime(false)
,	m_bSoundStartFromSuccessFailureTime(false)
{
	for(int i=0; i<NUM_HEXAGONS; ++i)
	{
		m_hexagons[i] = NULL;
	}

	bool bResult = InitDataFromXML();
	CRY_ASSERT(bResult);
	if (!bResult)
	{
		GameWarning("CHUD_Hacking::CHUD_Hacking: Failed loading data from xml");
	}

	m_hackingLoopSound.SetSignal("HUD_Hacking_Loop");
}



CHUD_Hacking::~CHUD_Hacking()
{
}



void CHUD_Hacking::Init()
{
	IHUDAsset* pAsset = GetAsset("hacking");
	HUD_FLASHVAROBJ_REG(pAsset, "_root", m_pRootObject);
	HUD_FLASHVAROBJ_REG(pAsset, "Hacking_Root", m_pCenterObject);
	HUD_FLASHVAROBJ_REG(pAsset, "Hacking_Screen", m_pScreenBasedObject);
	HUD_FLASHVAROBJ_REG(pAsset, "Hacking_Screen.HackingWaveVideo", m_pProgressVideoObject);

	CryFixedStringT<32> name;

	for(int i=0; i<NUM_HEXAGONS; ++i)
	{
		name.Format("Hacking_Root.Hexagon_%d", i);
		HUD_FLASHVAROBJ_REG(pAsset, name.c_str(), m_hexagons[i]);
	}
}



void CHUD_Hacking::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pRootObject);
	HUD_FLASHOBJ_SAFERELEASE(m_pProgressVideoObject);
	HUD_FLASHOBJ_SAFERELEASE(m_pScreenBasedObject);
	HUD_FLASHOBJ_SAFERELEASE(m_pCenterObject);
	for(int i=0; i<NUM_HEXAGONS; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_hexagons[i]);
	}
}



void CHUD_Hacking::SetVisible(const bool show)
{
	const bool bHacking = m_hackingState != eHUDHackingState_None;
	const bool bVisible = show && (m_bHackingGame || bHacking);
	CHUDObject::SetVisible(bVisible);
	if (m_pCenterObject)
	{
		m_pCenterObject->SetVisible(bVisible);
	}

	if (m_pScreenBasedObject)
	{
		m_pScreenBasedObject->SetVisible(bVisible);
	}

	m_bVisible = bVisible;
}



void CHUD_Hacking::OnMinigameEvent(const EMinigameEvent event)
{
	if (event == eMinigameEvent_Won)
	{
		StopHackingGame(true);
	}
	else if (event == eMinigameEvent_Lost)
	{
		StopHackingGame(false);
	}
}



void CHUD_Hacking::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnTimedHacking:
		{
			const CHackingManager::ETimedHackingEventType eventType = static_cast<CHackingManager::ETimedHackingEventType>(event.GetData(0).GetInt());
			if (eventType == CHackingManager::eETimedHackingEventType_Activate)
			{
				if (m_hackingState == eHUDHackingState_HackingInProgress) // Can't hack if already hacking
				{
					return;
				}
				else if (m_hackingState == eHUDHackingState_HackFailure || m_hackingState == eHUDHackingState_HackSuccess) // Shouldn't happen but if it does, don't block to be safe
				{
					SetHackingState(eHUDHackingState_None);
				}

				const EntityId entityID = (EntityId)event.GetData(1).GetInt();
				if(entityID)
				{
					CHackingManager* pHackingManager = g_pGame->GetHackingManager();
					CRY_ASSERT(pHackingManager != NULL);
					IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityID);
					if (!pEntity || !pHackingManager->IsCurrentlyHackable(entityID))
					{
						return;
					}

					m_entity = entityID;

					const float fTime = event.GetData(2).GetFloat();
					const char* szMovieFile = (const char*)event.GetData(3).GetPtr();
					const char* szAnimName = (const char*)event.GetData(4).GetPtr();

					m_fHackingTime = fTime;

					if (szMovieFile && szMovieFile[0])
					{
						m_videoPath = "/Videos/";
						m_videoPath += szMovieFile;
						m_videoPath += ".usm";
					}
					else // Grab default video
					{
						// Currently have one video for hacking human tech and one for hacking alien tech
						if (pHackingManager->IsCurrentHackingTypeAlien())
						{
							m_videoPath = "/Videos/HackingVideos/hackinghexagon_alien.usm";
						}
						else
						{
							m_videoPath = "/Videos/HackingVideos/hackinghexagon_human.usm";
						}
					}

					SHUDHackingAnimGroup*	pCurrentAnimGroup = NULL;
					if (szAnimName && szAnimName[0])
					{
						THUDHackingCustomAnimGroups::iterator customAnimGroupIter = m_customAnimGroups.find(szAnimName);
						if (customAnimGroupIter != m_customAnimGroups.end())
						{
							pCurrentAnimGroup = &customAnimGroupIter->second;
						}
						else
						{
							GameWarning("CHUD_Hacking::OnHUDEvent: Can't find CustomAnimationGroup: %s, unable to start hacking", szAnimName);
							return;
						}
					}
					else // Default for now
					{
						// Not using custom anim groups by name so determine timed animation group from closest matching time
						const size_t numTimedAnimGroups = m_timedAnimGroups.size();
						CRY_ASSERT(numTimedAnimGroups > 0);
						if (numTimedAnimGroups > 0)
						{
							float fCurTimeLength = -1.0f;
							
							size_t curPos = 0;
							do
							{
								SHUDHackingAnimGroupTimed* pCurrentAnimGroupTimed = &m_timedAnimGroups[curPos];
								pCurrentAnimGroup = pCurrentAnimGroupTimed;

								fCurTimeLength = pCurrentAnimGroupTimed->m_fTimeKey;
								if ((fCurTimeLength + FLT_EPSILON) >= fTime) // Want to have a group which can go at least as long as the hack, added FLT_EPSILON to be 100% sure if times are same, it will choose it
								{
									break;
								}

								curPos++;
							} while (curPos < numTimedAnimGroups);
						}
						else
						{
							GameWarning("CHUD_Hacking::OnHUDEvent: Must exist at least 1 TimedAnimationGroup, failed to start hacking");
							return;
						}
					}

					// Shouldn't be possible to be NULL if got here
					CRY_ASSERT(pCurrentAnimGroup != NULL);
					if (pCurrentAnimGroup != NULL)
					{
						// Randomly pick an animation from specified set at that time
						THUDHackingAnims& animations = pCurrentAnimGroup->m_animations;
						const size_t numAnimations = animations.size();
						CRY_ASSERT(numAnimations > 0);
						if (numAnimations > 0)
						{
							m_pCurrentAnimGroup = pCurrentAnimGroup;
							m_pCurrentAnim = &animations[cry_rand()%numAnimations];

							SetHackingState(eHUDHackingState_HackingInProgress);
						}
						else
						{
							GameWarning("CHUD_Hacking::OnHUDEvent: Animations must exist in animation group");
						}
					}
				}
			}
			else if (eventType == CHackingManager::eETimedHackingEventType_Deactivate)
			{
				if (!m_bHackingGame) // If its game, will be set anyway
				{
					SetHackingState(eHUDHackingState_HackFailure);
				}
			}
		}
		break;
	case eHUDEvent_OnGameHacking:
		{
			const HackingGameEvent hackingGameEventType = (HackingGameEvent)event.GetData(0).GetInt();

			if (hackingGameEventType == eHGE_Start)
			{
				if (m_hackingState == eHUDHackingState_HackingInProgress) // Can't hack if already hacking
				{
					return;
				}
				else if (m_hackingState == eHUDHackingState_HackFailure || m_hackingState == eHUDHackingState_HackSuccess) // Shouldn't happen but if it does, don't block to be safe
				{
					SetHackingState(eHUDHackingState_None);
				}

				const EntityId entityID = (EntityId)event.GetData(1).GetInt();
				if(entityID)
				{
					IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityID);
					if (!pEntity)
					{
						StopHackingGame(false);
						return;
					}

					m_entity = entityID;
				}

				const char* szGameName = (const char*)event.GetData(2).GetPtr();
				const char* szDifficultyKey = (const char*)event.GetData(3).GetPtr();
				StartHackingGame(szGameName, szDifficultyKey);
			}
			else if (hackingGameEventType == eHGE_Stop) // External terminate
			{
				if (m_bHackingGame)
				{
					CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
					CRY_ASSERT(pMinigameManager);
					CMinigame* pWaveMinigame = pMinigameManager->GetMinigame();
					CRY_ASSERT(pWaveMinigame);
					if (pWaveMinigame && pWaveMinigame->GetGameState() == eMinigameState_Playing)
					{
						pWaveMinigame->SetMainState(eMinigameState_Lost); // Will result in StopHackingGame from minigame event listener
					}
				}
			}		
		}
		break;
	case eHUDEvent_OnEndActivateNewState:
		{
			// Hacking unloads 2d hud and enters hacking hud state
			// Upon return, this will be set invisible, and then update won't happen if needing to play animations such as hacking fail etc and will be unable to hack again
			// Ensure visibility is set back to true to allow update to happen
			if (m_hackingState != eHUDHackingState_None)
			{
				SetVisible(true);
			}
		}
		break;
	}
}



void CHUD_Hacking::OnFSCommand(const char* command, const char* param)
{
	if(!stricmp(command, "hacking_hexagonmoviestart"))
	{
		SHUDEvent timedHackingEvent(eHUDEvent_OnTimedHacking);
		timedHackingEvent.AddData(SHUDEventData((int)CHackingManager::eETimedHackingEventType_OnHexagonMovieStart));
		CHUDEventDispatcher::CallEvent(timedHackingEvent);
	}
	else // Need to forward this flash player's events into minigame
	{
		CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
		CRY_ASSERT(pMinigameManager);
		if (pMinigameManager->IsMinigameActive())
		{
			pMinigameManager->OnCommand(command, param);
		}
	}
}



void CHUD_Hacking::Update(float frameTime)
{
#if !defined(_RELEASE)
	if(m_dirty & eDF_ReloadXML)
	{
		m_timedAnimGroups.clear();
		m_customAnimGroups.clear();
		m_pCurrentAnimGroup = NULL;
		m_pCurrentAnim = NULL;
		bool bResult = InitDataFromXML();
		CRY_ASSERT(bResult);
		if (!bResult)
		{
			GameWarning("CHUD_Hacking::Update: Failed loading data from xml");
		}

		// Ensure its safe even when doing this while hacking which shouldn't be doing
		m_dirty = eDF_None;
	}
#endif

	m_dirty = eDF_None;

	if (m_hackingState != eHUDHackingState_None && m_bVisible)
	{
		const float fHackingTimer = m_fHackingTimer + frameTime;

		switch (m_hackingState)
		{
		case eHUDHackingState_HackingInProgress:
			{
				if (!m_bHackingGame) // Timed based
				{
					const float fRatio = fHackingTimer * __fres(m_fHackingTime);
					int iPercent = int_round(fRatio * 100.0f);
					if (iPercent > 100)
					{
						iPercent = 100;
					}
					m_pScreenBasedObject->SetMember("HackingPercent", SFlashVarValue(iPercent));

					// Update hexagons
					CryFixedStringT<32> frameName("");
					CRY_ASSERT(m_pCurrentAnim != NULL);
					THUDHackingHexagons& hexagons = m_pCurrentAnim->m_hexagons;
					const size_t numHexagons = hexagons.size();
					for(size_t i=0; i<numHexagons; ++i)
					{
						SHUDHackingHex& hex = hexagons[i];
						if(!hex.m_bPlayed && fHackingTimer > hex.m_fTime)
						{
							const int iHexagonPos = hex.m_iPos;
							frameName.Format("anim%d", hex.m_iAnim);
							m_hexagons[iHexagonPos]->GotoAndPlay(frameName.c_str());
							hex.m_bPlayed = true;

							// Hexxagon 0 is left one, hexxagon 1 is right one
							if (iHexagonPos == 0)
							{
								CAudioSignalPlayer::JustPlay("HUD_Hacking_HexagonOpenLeft");
							}
							else
							{
								CAudioSignalPlayer::JustPlay("HUD_Hacking_HexagonOpenRight");
							}
						}
					}

					// Update videos
					THUDHackingVideos& videos = m_pCurrentAnim->m_videos;
					const size_t numVideos = videos.size();
					for(size_t i=0; i<numVideos; ++i)
					{
						SHUDHackingTextVid& item = videos[i];
						if(!item.m_bPlayed && fHackingTimer > item.m_fTime)
						{
							const int iID = item.m_iID;
							SetProgressVideo(iID);
							item.m_bPlayed = true;
						}
					}

					// Update text
					THUDHackingText& text = m_pCurrentAnim->m_text;
					const size_t numText = text.size();
					for(size_t i=0; i<numText; ++i)
					{
						SHUDHackingTextVid& item = text[i];
						if(!item.m_bPlayed && fHackingTimer > item.m_fTime)
						{
							const int iID = item.m_iID;
							SetProgressText(iID);
							item.m_bPlayed = true;
						}
					}

					// Update sound
					THUDHackingSound& sound = m_pCurrentAnim->m_sound;
					const size_t numSound = sound.size();
					for(size_t i=0; i<numSound; ++i)
					{
						SHUDHackingSound& item = sound[i];
						if(!item.m_bPlayed && fHackingTimer > item.m_fTime)
						{
							const char* szSoundName = item.m_soundName.c_str();
							if (szSoundName != NULL && szSoundName[0] != '\0')
							{
								CAudioSignalPlayer::JustPlay(szSoundName);
							}
							item.m_bPlayed = true;
						}
					}

					if(fHackingTimer>=m_fHackingTime)
					{
						SetHackingState(eHUDHackingState_HackSuccess);
					}
					else
					{
						m_fHackingTimer = fHackingTimer;
					}
				}
			}
			break;
		case eHUDHackingState_HackSuccess:
			{
				ResetHexagons();

				if (!m_bTextStartFromSuccessFailureTime)
				{
					if(fHackingTimer>=m_fTextStartFromSucessTime)
					{
						m_pRootObject->Invoke1("setHackingProgressText", SFlashVarValue("")); // Clear text
						SHUDEventWrapper::DisplayInfo(eInfo_Info, m_fTextSucessLength, "@hud_hacking_progress_success");
						m_bTextStartFromSuccessFailureTime = true;
					}
				}

				if (!m_bSoundStartFromSuccessFailureTime)
				{
					if(fHackingTimer>=m_fSoundStartFromSuccessTime)
					{
						CAudioSignalPlayer::JustPlay("HUD_Hacking_Success");
						m_bSoundStartFromSuccessFailureTime = true;
					}
				}

				if (!m_bPercentMatchedStartFromSucessTime)
				{
					if(fHackingTimer>=m_fPercentMatchedStartFromSucessTime)
					{
						m_pScreenBasedObject->SetMember("HackingPercent", SFlashVarValue("@hud_hacking_progress_matched"));
						m_bPercentMatchedStartFromSucessTime = true;
					}
				}

				if(fHackingTimer>=m_fHackingSuccessTime)
				{
					SetHackingState(eHUDHackingState_None);
				}
				else
				{
					m_fHackingTimer = fHackingTimer;
				}
			}
			break;
		case eHUDHackingState_HackFailure:
			{
				SetHackingBlur(false);
				ShowHackingElements(false);

				if (!m_bTextStartFromSuccessFailureTime)
				{
					if(fHackingTimer>=m_fTextStartFromFailureTime)
					{
						m_pRootObject->Invoke1("setHackingProgressText", SFlashVarValue("")); // Clear text
						SHUDEventWrapper::DisplayInfo(eInfo_Warning, m_fTextFailureLength, "@hud_hacking_progress_failure");
						m_bTextStartFromSuccessFailureTime = true;
					}
				}

				if (!m_bSoundStartFromSuccessFailureTime)
				{
					if(fHackingTimer>=m_fSoundStartFromFailureTime)
					{
						CAudioSignalPlayer::JustPlay("HUD_Hacking_Fail");
						m_bSoundStartFromSuccessFailureTime = true;
					}
				}

				if(fHackingTimer>=m_fHackingFailureTime)
				{
					SetHackingState(eHUDHackingState_None);
				}
				else
				{
					m_fHackingTimer = fHackingTimer;
				}
			}
			break;
		}
	}
}



void CHUD_Hacking::SetHackingState(const EHUDHackingState state)
{
	if (m_hackingState != state)
	{
		switch (state)
		{
		case eHUDHackingState_None:
			{
				StopHacking();
			}
			break;
		case eHUDHackingState_HackingInProgress:
			{
				if(m_hackingState == eHUDHackingState_None)
				{
					m_hackingState = eHUDHackingState_HackingInProgress;

					CAudioSignalPlayer::JustPlay("HUD_Hacking_Start");
					//m_hackingLoopSound.Play();

					SetHackingBlur(true);
					SetVisible(true);
					ShowHackingElements(true);
				}
			}
			break;
		case eHUDHackingState_HackSuccess:
			{
				//m_hackingLoopSound.Stop();
				m_fHackingTimer = 0.0f; // Reuse for next state
			}
			break;
		case eHUDHackingState_HackFailure:
			{
				ShowHackingElements(false);
				//m_hackingLoopSound.Stop();
				m_fHackingTimer = 0.0f; // Reuse for next state
			}
			break;
		}

		m_hackingState = state;
	}
}



void CHUD_Hacking::StopHacking()
{
	if(m_hackingState != eHUDHackingState_None)
	{
		SetHackingBlur(false);
		ShowHackingElements(false);
		SetVisible(false);

		m_hackingState = eHUDHackingState_None;
		m_fHackingTime = 0.0f;
		m_fHackingTimer = 0.0f;
		m_pCurrentAnimGroup = NULL;
		m_pCurrentAnim = NULL;
		m_bTextStartFromSuccessFailureTime = false;
		m_bPercentMatchedStartFromSucessTime = false;
		m_bSoundStartFromSuccessFailureTime = false;

		//m_hackingLoopSound.Stop();
	}
}



void CHUD_Hacking::StartHackingGame(const char* szMinigameName, const char* szDifficultyKey)
{
	if(!m_bHackingGame)
	{
		m_bHackingGame = true;
		SetHackingState(eHUDHackingState_HackingInProgress);
		m_pScreenBasedObject->SetMember("HackingPercent", SFlashVarValue(""));

		const CHackingManager* pHackingManager = g_pGame->GetHackingManager();
		CRY_ASSERT(pHackingManager != NULL);

		const CHackingManager::SHackingData* pHackingData = pHackingManager->GetEntityHackingData(m_entity);
		CRY_ASSERT(pHackingData);
		if (pHackingData)
		{
			CryFixedStringT<16> difficultyId;
			if (szDifficultyKey != NULL && szDifficultyKey[0] != '\0') // Custom difficulty key set from flownode
			{
				difficultyId = szDifficultyKey;
			}
			else
			{
				difficultyId.Format("%d", pHackingData->m_encryptionLevel); // Inside game loading, it will load a variation (i.e. 100_1 -ENCRYPTIONLEVEL_VARIATIONINDEX)
			}

			// Unload the 2d hud since don't need it
			CHUD* pHUD = g_pGame->GetHUD();
			pHUD->ActivateState("hacking");
			g_pGame->GetHUD()->UnloadOnDemand(CHUD::eHUDOnDemandLoadingParam_2DHud);

			CMinigame* pMinigame = CMinigameLoaderPopup::LoadMinigame(szMinigameName, difficultyId.c_str());
			if (pMinigame)
			{
				pMinigame->RegisterMinigameEventListener(this);

				// Want to always focus on hackable object
				CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
				if (pLocalActor)
				{
					pLocalActor->SetForceLookAtTargetId(pHackingManager->GetCurrentHackableEntity(), g_pGame->GetHUD()->GetCVars()->hud_HackingLookatInterpolationTime);
				}
			}
			else
			{
				GameWarning("CHUD_Hacking::StartHackingGame: Failed loading wave minigame");
				StopHackingGame(false);
			}
		}
		else
		{
			GameWarning("CHUD_Hacking::StartHackingGame: Failed getting hacking data to start minigame");
			StopHackingGame(false);
		}

		CAudioSignalPlayer::JustPlay("HUD_Hacking_Start");
		//m_hackingLoopSound.Play();
	}
}



void CHUD_Hacking::StopHackingGame(const bool success)
{
	if(m_bHackingGame)
	{
		m_bHackingGame = false;
		
		gEnv->pSystem->ResetFlashMeshCache();

		// Load back 2d hud
		CHUD* pHUD = g_pGame->GetHUD();
		pHUD->LoadOnDemand(CHUD::eHUDOnDemandLoadingParam_2DHud);
		pHUD->ActivateDefaultState();

		SHUDEvent gameHackingEvent(eHUDEvent_OnGameHacking);
		if (success)
		{
			SetHackingState(eHUDHackingState_HackSuccess);

			CAudioSignalPlayer::JustPlay("HUD_Hacking_Success");
			gameHackingEvent.AddData(SHUDEventData((int)eHGE_Won));
			gameHackingEvent.AddData(SHUDEventData((int)m_entity));
		}
		else
		{
			SetHackingState(eHUDHackingState_HackFailure);

			gameHackingEvent.AddData(SHUDEventData((int)eHGE_Lost));
			gameHackingEvent.AddData(SHUDEventData((int)m_entity));
		}

		CHUDEventDispatcher::CallEvent(gameHackingEvent);
	}
}



void CHUD_Hacking::ShowHackingElements(const bool bShow)
{
	if (bShow)
	{
		m_pCenterObject->GotoAndPlay("open");
		m_pCenterObject->SetMember("MoviePath", m_videoPath.c_str());
		m_pRootObject->Invoke0("openBrackets");
	}
	else
	{
		m_pCenterObject->GotoAndStop(1);
		m_pProgressVideoObject->Invoke0("Stop");
		ResetHexagons();
		ResetVideos();
		ResetText();
		ResetSound();
		m_pRootObject->Invoke0("closeBrackets");
	}
}



void CHUD_Hacking::ResetHexagons()
{
	if (m_pCurrentAnim)
	{
		THUDHackingHexagons& hexagons = m_pCurrentAnim->m_hexagons;
		const size_t numHexagons = hexagons.size();
		for(size_t i=0; i<numHexagons; ++i)
		{
			SHUDHackingHex& hex = hexagons[i];
			if(hex.m_bPlayed)
			{
				hex.m_bPlayed = false;
			}
		}
	}

	for(int i=0; i<NUM_HEXAGONS; ++i)
	{
		m_hexagons[i]->GotoAndStop(1);
	}
}



void CHUD_Hacking::ResetVideos()
{
	if (m_pCurrentAnim)
	{
		THUDHackingVideos& items = m_pCurrentAnim->m_videos;
		const size_t numItems = items.size();
		for(size_t i=0; i<numItems; ++i)
		{
			SHUDHackingTextVid& item = items[i];
			if(item.m_bPlayed)
			{
				item.m_bPlayed = false;
			}
		}
	}
}



void CHUD_Hacking::ResetText()
{
	if (m_pCurrentAnim)
	{
		THUDHackingText& items = m_pCurrentAnim->m_text;
		const size_t numItems = items.size();
		for(size_t i=0; i<numItems; ++i)
		{
			SHUDHackingTextVid& item = items[i];
			if(item.m_bPlayed)
			{
				item.m_bPlayed = false;
			}
		}
	}
}



void CHUD_Hacking::ResetSound()
{
	if (m_pCurrentAnim)
	{
		THUDHackingSound& items = m_pCurrentAnim->m_sound;
		const size_t numItems = items.size();
		for(size_t i=0; i<numItems; ++i)
		{
			SHUDHackingSound& item = items[i];
			if(item.m_bPlayed)
			{
				item.m_bPlayed = false;
			}
		}
	}
}



void CHUD_Hacking::SetHackingBlur(const bool bShow)
{
	/* Try without for now
	CSceneBlurGameEffect* pSceneBlurGameEffect = g_pGame->GetSceneBlurGameEffect();
	CRY_ASSERT(pSceneBlurGameEffect != NULL);
	pSceneBlurGameEffect->SetBlurAmountFromData(bShow, CSceneBlurGameEffect::eGameEffectUsage_Hacking);
	*/
}



bool CHUD_Hacking::InitDataFromXML()
{
	CryFixedStringT<64> path("libs/ui/hudhackingdata.xml");

	XmlNodeRef xml = GetISystem()->LoadXmlFromFile(path.c_str());
	if(xml)
	{
		CGameXmlParamReader xmlReader(xml);

		XmlNodeRef animationsNode = xmlReader.FindFilteredChild("Animations");
		if (animationsNode)
		{
			CGameXmlParamReader animationsReader(animationsNode);
			bool bResult = InitTimedAnimGroupsData(animationsReader.FindFilteredChild("TimedAnimationGroups"));
			if (!bResult)
			{
				GameWarning("CHUD_Hacking::InitDataFromXML: Failed loading TimedAnimationGroups");
				return false;
			}

			bResult = InitCustomAnimGroupsData(animationsReader.FindFilteredChild("CustomAnimationGroups"));
			if (!bResult)
			{
				GameWarning("CHUD_Hacking::InitDataFromXML: Failed loading CustomAnimationGroups");
				return false;
			}
		}
		else
		{
			GameWarning("CHUD_Hacking::InitDataFromXML: Missing tag: HexxagonAnimations");
			return false;
		}

		bool bResult = InitProgressData(xmlReader.FindFilteredChild("ProgressData"));
		if (!bResult)
		{
			GameWarning("CHUD_Hacking::InitDataFromXML: Failed loading ProgressData");
			return false;
		}

		return true;
	}
	else
	{
		GameWarning("CHUD_Hacking::InitDataFromXML: Failed loading: %s", path.c_str());
		return false;
	}

	return true;
}



bool CHUD_Hacking::InitTimedAnimGroupsData(const XmlNodeRef node)
{
	CRY_ASSERT(m_timedAnimGroups.size() == 0);

	CGameXmlParamReader reader(node);
	const int iFilteredChildCount = reader.GetFilteredChildCount();
	m_timedAnimGroups.reserve(iFilteredChildCount);
	const int iChildCount = reader.GetUnfilteredChildCount();
	for (int i = 0; i < iChildCount; ++i)
	{
		const XmlNodeRef animationGroupNode = reader.GetFilteredChildAt(i);
		IF_UNLIKELY(animationGroupNode == NULL)
		{
			continue;
		}

		float fTimeKey = -1.0f;
		bool bResult = animationGroupNode->getAttr("Time", fTimeKey);
		if (bResult && fTimeKey >= (-1.0f*FLT_EPSILON))
		{
			SHUDHackingAnimGroupTimed newAnimationGroup;
			newAnimationGroup.m_fTimeKey = fTimeKey;
			THUDHackingAnims& newAnimations = newAnimationGroup.m_animations;

			const int iNumAnimations = animationGroupNode->getChildCount();
			newAnimations.reserve(iNumAnimations);
			for (int j = 0; j < iNumAnimations; j++)
			{
				const XmlNodeRef animationNode = animationGroupNode->getChild(j);
				SHUDHackingAnim newAnimation;
				InitAnimData(animationNode, newAnimation);
				newAnimations.push_back(newAnimation);
			}

			m_timedAnimGroups.push_back(newAnimationGroup);
		}
		else
		{
			GameWarning("CHUD_Hacking::InitTimedAnimGroupsData: Time attribute must exist be be >= 0.0");
			return false;
		}
	}

	CRY_ASSERT(m_timedAnimGroups.size() > 0);
	if (m_timedAnimGroups.size() > 0)
	{
		return true;
	}
	else
	{
		GameWarning("CHUD_Hacking::InitTimedAnimGroupsData: Must have at least 1 timed group");
		return false;
	}
}



bool CHUD_Hacking::InitCustomAnimGroupsData(const XmlNodeRef node)
{
	CRY_ASSERT(m_customAnimGroups.size() == 0);

	CGameXmlParamReader reader(node);
	const int iChildCount = reader.GetUnfilteredChildCount();
	for (int i = 0; i < iChildCount; ++i)
	{
		const XmlNodeRef animationGroupNode = reader.GetFilteredChildAt(i);
		IF_UNLIKELY(animationGroupNode == NULL)
		{
			continue;
		}

		const char* szCustomGroupName = animationGroupNode->getAttr("Name");
		if (szCustomGroupName && szCustomGroupName[0])
		{
			SHUDHackingAnimGroup newAnimationGroup;
			THUDHackingAnims& newAnimations = newAnimationGroup.m_animations;

			const int iNumAnimations = animationGroupNode->getChildCount();
			newAnimations.reserve(iNumAnimations);
			for (int j = 0; j < iNumAnimations; j++)
			{
				const XmlNodeRef animationNode = animationGroupNode->getChild(j);
				SHUDHackingAnim newAnimation;
				InitAnimData(animationNode, newAnimation);
				newAnimations.push_back(newAnimation);
			}

			m_customAnimGroups.insert(THUDHackingCustomAnimGroups::value_type(szCustomGroupName, newAnimationGroup));
		}
		else
		{
			GameWarning("CHUD_Hacking::InitCustomAnimGroupsData: Must have Name attribute for group");
			return false;
		}
	}
	
	return true;
}



bool CHUD_Hacking::InitProgressData(const XmlNodeRef node)
{
	if (node)
	{
		CGameXmlParamReader reader(node);

		reader.ReadParamValue<float>("HackingSuccessTime", m_fHackingSuccessTime);
		reader.ReadParamValue<float>("TextSucessLength", m_fTextSucessLength);
		reader.ReadParamValue<float>("TextStartFromSucessTime", m_fTextStartFromSucessTime);
		reader.ReadParamValue<float>("PercentMatchedStartFromSucessTime", m_fPercentMatchedStartFromSucessTime);
		reader.ReadParamValue<float>("SoundStartFromSuccessTime", m_fSoundStartFromSuccessTime);

		reader.ReadParamValue<float>("HackingFailureTime", m_fHackingFailureTime);
		reader.ReadParamValue<float>("TextFailureLength", m_fTextFailureLength);
		reader.ReadParamValue<float>("TextStartFromFailureTime", m_fTextStartFromFailureTime);
		reader.ReadParamValue<float>("SoundStartFromFailureTime", m_fSoundStartFromFailureTime);

		return true;
	}

	return false;
}



void CHUD_Hacking::InitAnimData(const XmlNodeRef node, SHUDHackingAnim& animData)
{
	const int numChildren = node->getChildCount();
	animData.m_hexagons.reserve(numChildren);
	for(int i = 0; i < numChildren; ++i)
	{
		const XmlNodeRef animItemNode = node->getChild(i);
		const char* szItemType = animItemNode->getAttr("ItemType");
		if (szItemType != NULL)
		{
			if (strcmp(szItemType, "Video") == 0)
			{
				SHUDHackingTextVid item;
				animItemNode->getAttr("VideoId", item.m_iID);
				animItemNode->getAttr("Time", item.m_fTime);
				animData.m_videos.push_back(item);
			}
			else if (strcmp(szItemType, "Text") == 0)
			{
				SHUDHackingTextVid item;
				animItemNode->getAttr("TextId", item.m_iID);
				animItemNode->getAttr("Time", item.m_fTime);
				animData.m_text.push_back(item);
			}
			else if (strcmp(szItemType, "Sound") == 0)
			{
				SHUDHackingSound item;
				item.m_soundName = animItemNode->getAttr("SoundName");
				animItemNode->getAttr("Time", item.m_fTime);
				animData.m_sound.push_back(item);
			}
			else if (strcmp(szItemType, "Hexagon") == 0)
			{
				SHUDHackingHex hex;
				animItemNode->getAttr("Anim", hex.m_iAnim);
				animItemNode->getAttr("Pos", hex.m_iPos);
				animItemNode->getAttr("Time", hex.m_fTime);
				animData.m_hexagons.push_back(hex);
			}
		}
	}
}



void CHUD_Hacking::SetProgressVideo(const int iID)
{
	CHackingManager* pHackingManager = g_pGame->GetHackingManager();
	CRY_ASSERT(pHackingManager);
	if (pHackingManager->IsCurrentHackingTypeAlien())
	{
		m_tempFormatStr.Format("/Videos/HackingVideos/hackingwave_alien_%d.usm", iID);
	}
	else
	{
		m_tempFormatStr.Format("/Videos/HackingVideos/hackingwave_human_%d.usm", iID);
	}

	m_pProgressVideoObject->Invoke0("Stop");
	m_pProgressVideoObject->SetMember("MoviePath", SFlashVarValue(m_tempFormatStr.c_str()));
	m_pProgressVideoObject->Invoke0("Play");
}



void CHUD_Hacking::SetProgressText(const int iID)
{
	CHackingManager* pHackingManager = g_pGame->GetHackingManager();
	CRY_ASSERT(pHackingManager);
	if (pHackingManager->IsCurrentHackingTypeAlien())
	{
		m_tempFormatStr.Format("@hud_hacking_progress_alien_%d", iID);
	}
	else
	{
		m_tempFormatStr.Format("@hud_hacking_progress_human_%d", iID);
	}

	m_pRootObject->Invoke1("setHackingProgressText", SFlashVarValue(m_tempFormatStr.c_str()));
}



#if !defined(_RELEASE)
/*static*/ void CHUD_Hacking::ReloadXML(IConsoleCmdArgs *pArgs)
{
	m_dirty |= eDF_ReloadXML;
}
#endif

//////////////////////////////////////////////////////////////////////////
