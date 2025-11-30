#include "StdAfx.h"
#include "BasePerk.h"
#include "MessageFlash_DogTagCollected.h"
#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "HUD/Containers/MessageData.h"

#include "FrontEnd/FlashFrontEnd.h"

#include "Player.h"
#include <IFlashPlayer.h>

#define DTPI_INTRO_FRAME (1)
#define DTPI_OUTRO_DONE_FRAME (92)
#define DTPI_BONUS_INTRO_FRAME (92)
#define DTPI_BONUS_LOOP_FRAME (152)
#define DTPI_BONUS_OUTRO_START_FRAME (158)
#define DTPI_BONUS_OUTRO_END_FRAME (269)

//----------------------------------------------------------------------------------------------

#if ENABLE_HUD_EXTRA_DEBUG
#include "Utility/CryWatch.h"
#define DOGTAGCOLLECTEDDEBUG(...) { HUD_CRYDEBUGWATCH(hud_sb_debug, "DT", __VA_ARGS__ ); }
#else // ENABLE_HUD_EXTRA_DEBUG
#define DOGTAGCOLLECTEDDEBUG(...) {}
#endif // ENABLE_HUD_EXTRA_DEBUG

//----------------------------------------------------------------------------------------------

SMessageFlash_DogtagCollected::SMessageFlash_DogtagCollected() 
: m_controllerButtons()
, m_pData(NULL)
, m_pRoot(NULL)
, m_pNumDogtagsCollectedText(NULL)
, m_pNumDogtagsTargetText(NULL)
, m_pAwardedPerkName(NULL)
, m_pAwardedPerkIcon(NULL)
//, m_pAwardedPerkIconBg(NULL)
, m_pAwardedPerkControllerButton(NULL)
, m_pAwardedPerkPcButton(NULL)

, m_state(eNone)
, m_awardedPerk(ePerk_Null)
, m_curControlScheme(eControlScheme_NotSpecified)
, m_curFrame(0)
, m_numCollected(0)
, m_numLeftToCollect(0)
, m_frameAdvanceRemainder(0.0f)
, m_showingAward(false)
, m_visible(-1)
{
	//...
}

SMessageFlash_DogtagCollected::~SMessageFlash_DogtagCollected()
{
	//...
}

void SMessageFlash_DogtagCollected::Init(IHUDAsset* pAsset, const char* root)
{
	/*
	Perk1.launchperk
	Perk1.pcinputholder
	Perk1.Perk
	Perk1.SubTitle.Text
	Perk1.Title.Text
	currentNumberOFTags
	targetNumberOfDogTags
	*/

	string tmpPath("");

	// TODO implement new reduced dog tag
	//m_dogTagFlashObject.InitWithPath(pAsset->GetFlashPlayer(), tmpPath.Format("%s.DogtagHolder.content.", root).c_str(), true);

	HUD_FLASHVAROBJ_REG( pAsset, tmpPath.Format("%s", root).c_str(), m_pRoot);
	HUD_FLASHVAROBJ_REG( pAsset, tmpPath.Format("%s.currentNumberOFTags.Text", root).c_str(), m_pNumDogtagsCollectedText);
	HUD_FLASHVAROBJ_REG( pAsset, tmpPath.Format("%s.targetNumberOfDogTags.Text", root).c_str(), m_pNumDogtagsTargetText);
	HUD_FLASHVAROBJ_REG( pAsset, tmpPath.Format("%s.Title.Text", root).c_str(), m_pAwardedPerkName);
	HUD_FLASHVAROBJ_REG( pAsset, tmpPath.Format("%s.Perk", root).c_str(), m_pAwardedPerkIcon );
	//HUD_FLASHVAROBJ_REG( pAsset, tmpPath.Format("%s.Perk2", root).c_str(), m_pAwardedPerkIconBg );
	HUD_FLASHVAROBJ_REG( pAsset, tmpPath.Format("%s.pcinputholder.pcinput", root).c_str(), m_pAwardedPerkPcButton );
	HUD_FLASHVAROBJ_REG( pAsset, tmpPath.Format("%s.launchperk", root).c_str(), m_pAwardedPerkControllerButton );

	m_controllerButtons.SetAsset(pAsset, tmpPath.Format("%s.launchperk", root).c_str());

	SetButtonAndKeyboardInput();

#if 0
	if(doGoto)
	{
		IFlashVariableObject* tmp = NULL;
		HUD_FLASHVAROBJ_REG( pAsset, tmpPath.Format("%s.DogtagHolder", root).c_str(), tmp);
		//tmp->GotoAndStop(19);
		//pAsset->Update(0.0f);
		HUD_FLASHOBJ_SAFERELEASE(tmp);
	}
#endif
	// ... TODO 

	m_pAwardedPerkControllerButton->SetVisible(false);
	m_pAwardedPerkPcButton->SetVisible(false);
	m_pRoot->SetVisible(m_visible!=false);
}

void SMessageFlash_DogtagCollected::PreDelete()
{
	m_pData = NULL;
	HUD_FLASHOBJ_SAFERELEASE(m_pRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_pNumDogtagsCollectedText);
	HUD_FLASHOBJ_SAFERELEASE(m_pNumDogtagsTargetText);
	HUD_FLASHOBJ_SAFERELEASE(m_pAwardedPerkName);
	HUD_FLASHOBJ_SAFERELEASE(m_pAwardedPerkIcon);
	//HUD_FLASHOBJ_SAFERELEASE(m_pAwardedPerkIconBg);
	HUD_FLASHOBJ_SAFERELEASE(m_pAwardedPerkControllerButton);
	HUD_FLASHOBJ_SAFERELEASE(m_pAwardedPerkPcButton);
	m_controllerButtons.ClearAsset();
}

#if 0
void SMessageFlash_DogtagCollected::SetData(const IMessageData* pMessageData)
{
	SHUDMessageGenericData* messageData = (SHUDMessageGenericData*)pMessageData;

	m_pData = messageData;

	SetDataDogTag( messageData->m_perk, messageData->m_numDogTagsCollected, messageData->m_numDogTagsLeftToCollect );
}
#endif // 0

const int SMessageFlash_DogtagCollected::GetFrame(float frameTime)
{
	static const int kFlashFrameRate = 30;
	static const float kFlashFrameDuration = 1.0f / kFlashFrameRate;

	const float frameAdvanceRemainderWas = m_frameAdvanceRemainder;
	const float timeToIncrementAnim = m_frameAdvanceRemainder + frameTime;
	const int framesToIncrementAnim = static_cast<int>(floor(timeToIncrementAnim * kFlashFrameRate)); // == timeToIncrementAnim / kFlashFrameDuration;
	const float frameIncrementDuration = framesToIncrementAnim * kFlashFrameDuration;
	m_frameAdvanceRemainder = timeToIncrementAnim - frameIncrementDuration;

	int curFrame = m_curFrame;
	if (framesToIncrementAnim > 0)
	{
		curFrame += framesToIncrementAnim;
	}

	return curFrame;
}

const bool SMessageFlash_DogtagCollected::Update(float frameTime)
{
	UpdateInputIcons();

	int curFrame = GetFrame(frameTime);

	if(curFrame!=m_curFrame)
	{
		switch(m_state)
		{
		case eNone :
			curFrame = 1;
			break;
		case eLower_PlayingDogtag:
			if(curFrame<DTPI_OUTRO_DONE_FRAME)
			{
				m_pRoot->GotoAndStop(curFrame);
			}
			else
			{
				if(m_showingAward)
				{
					m_state = eLower_LoopingBonus;
				}
				else
				{
					curFrame=1;
					m_pRoot->GotoAndStop(curFrame);
					m_pRoot->SetVisible(false);
					m_state=eNone;
				}
			}
			break;
		case eLower_PlayingBonusDogtag :
			assert(curFrame>=DTPI_BONUS_INTRO_FRAME);
			m_curControlScheme = eControlScheme_NotSpecified;
			if(curFrame<DTPI_BONUS_LOOP_FRAME)
			{
				m_pRoot->GotoAndStop(curFrame);
			}
			else
			{
				if(m_showingAward)
				{
					m_state = eLower_LoopingBonus;
				}
				else
				{
					curFrame=1;
					m_state=eNone;
				}
			}
			break;
		case eLower_LoopingBonus :
			if(m_showingAward)
			{
				if(curFrame<DTPI_BONUS_OUTRO_START_FRAME)
				{
					m_pRoot->GotoAndStop(curFrame);
				}
				else
				{
					curFrame = DTPI_BONUS_LOOP_FRAME;
				}
			}
			else
			{
				m_state = eLower_PlayingBonusOutro;
			}
			break;
		case eLower_PlayingBonusOutro :
			if(curFrame<DTPI_BONUS_OUTRO_END_FRAME)
			{
				m_pRoot->GotoAndStop(curFrame);
			}
			else
			{
				curFrame=1;
				m_state=eNone;
				m_pRoot->GotoAndStop(curFrame);
				m_pRoot->SetVisible(false);
			}
		}

		m_curFrame = curFrame;
	}

	const bool retIsShowing = (m_state!=eNone);

	SetVisible(retIsShowing);

	DOGTAGCOLLECTEDDEBUG( "state=%d, frame=%4d, showing=%d", m_state, m_curFrame, retIsShowing);
	return retIsShowing;
}

void SMessageFlash_DogtagCollected::SetVisible(const bool show)
{
	m_visible=show;
	if(m_pRoot)
	{
		m_pRoot->SetVisible(show);
	}
}

void SMessageFlash_DogtagCollected::SetDataDogTagInternal( const EPerks awardTargetPerkId, const int numDogTagsCollected, const int numDogTagsLeftToCollect, const bool isAwarded )
{
	SetShoulShowPerk(isAwarded, awardTargetPerkId);
	SetVisible(true);

	m_numCollected = numDogTagsCollected;
	m_numLeftToCollect = numDogTagsLeftToCollect;

	string tmp;
	tmp.Format("%d", numDogTagsCollected);
	m_pNumDogtagsCollectedText->SetText(tmp.c_str());

	tmp.Format("%d", numDogTagsLeftToCollect);
	m_pNumDogtagsTargetText->SetText(tmp.c_str());

	CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if( pLocalActor != NULL && pLocalActor->IsPlayer() )
	{
		CPlayer* pLocalPlayer = static_cast<CPlayer*>(pLocalActor);

		const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(awardTargetPerkId);

		CBasePerk* pPerk = pLocalPlayer->GetPerkInstance(awardTargetPerkId);
		if( pPerk != NULL && pPerkData != NULL )
		{
			const char* perkIdName = pPerkData->GetIDName();
			const string perkDisplayName = pPerkData->GetShowOnScreenName();
			const int tier = pPerk->GetTier();

			m_pRoot->SetMember( "PerkName", perkIdName );	// sets the icon to use via frame label
			m_pRoot->SetMember( "PerkTier", tier );			// sets the layer to use
			m_pAwardedPerkIcon->Invoke0("Update");
			//m_pAwardedPerkIconBg->Invoke0("Update");
			m_pAwardedPerkName->SetText(perkDisplayName.c_str());
		}
	}
};

void SMessageFlash_DogtagCollected::SetDataDogTag( const EPerks awardTargetPerkId, const int numDogTagsCollected, const int numDogTagsLeftToCollect, const bool isAwarded )
{
	SetDataDogTagInternal(awardTargetPerkId,numDogTagsCollected,numDogTagsLeftToCollect,isAwarded );

	if(!isAwarded)
	{
		m_curFrame = DTPI_INTRO_FRAME;
		m_state = eLower_PlayingDogtag;
	}
	else
	{
		m_curFrame = DTPI_BONUS_INTRO_FRAME;
		m_state = eLower_PlayingBonusDogtag;
	}
}

void SMessageFlash_DogtagCollected::CopyData(const SMessageFlash_DogtagCollected *inFrom)
{
	if(inFrom)
	{
		m_pData = inFrom->m_pData;
	}
}

void SMessageFlash_DogtagCollected::UpdateInputIcons()
{
	if(m_state == eLower_PlayingBonusDogtag || m_state == eLower_LoopingBonus )
	{
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		assert(pFlashFrontEnd);
		if (pFlashFrontEnd)
		{
			const EControlScheme curControlScheme = pFlashFrontEnd->GetCurControlScheme();

			if (curControlScheme != m_curControlScheme)
			{ 
				const bool wasPC= (m_curControlScheme==eControlScheme_Keyboard || 
					m_curControlScheme==eControlScheme_KeyboardMouse);
				const bool isPC = (curControlScheme==eControlScheme_Keyboard || 
					curControlScheme==eControlScheme_KeyboardMouse);
				const bool doIt = ( (wasPC != isPC) || (m_curControlScheme == eControlScheme_NotSpecified) );

				m_curControlScheme = curControlScheme;

				SetButtonAndKeyboardInput();

				if (doIt)
				{
					switch(curControlScheme)
					{
					case eControlScheme_PS3Controller:
					case eControlScheme_XBoxController:
						assert(m_pAwardedPerkControllerButton);
						m_pAwardedPerkControllerButton->SetVisible(true);
						m_pAwardedPerkPcButton->SetVisible(false);
						m_controllerButtons.SetActionButton("teamPerk", "player_mp");
						break;
					default:
						m_pAwardedPerkControllerButton->SetVisible(false);
						m_pAwardedPerkPcButton->SetVisible(true);
						break;
					}
				}
			}
		}
	}
}

void SMessageFlash_DogtagCollected::SetButtonAndKeyboardInput()
{
	m_controllerButtons.SetActionButton("teamPerk", "player_mp");

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	string inputName("");
	const SActionInput* pInputData = pFlashFrontEnd->GetInputDataFromAction("teamPerk", "player_mp", eControlScheme_KeyboardMouse);
	if (pInputData != NULL)
	{
		inputName = pInputData->input.c_str();
	}
	inputName.MakeUpper();
	m_pAwardedPerkPcButton->SetText(inputName.c_str());
}

