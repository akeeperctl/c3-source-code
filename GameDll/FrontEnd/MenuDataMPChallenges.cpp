#include "StdAfx.h"

#include "FrontEnd/MenuDataMPChallenges.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "IFlashPlayer.h"
#include "IItemSystem.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"

#include "FrontEnd/Multiplayer/MPMenuHub.h"

// Challenges
#include "Challenges/ChallengeManager.h"
#include "Challenges/PlayerChallengeCard.h"
#include "Challenges/ChallengeEnums.h"
#include "Challenges/ChallengeRewards.h"
#include "Challenges/ChallengeHelpers.h"

//////////////////////////////////////////////////////////////////////////
using namespace Challenge; 

CMenuMPChallengeBar::CMenuMPChallengeBar()
	: m_pFlashPlayer(NULL)
	, m_pRoot(NULL)
	, m_pChallengesArr(NULL)
	, m_pMPMenu(NULL)
	, m_bSelectable(true)
	, m_bCompactVersion(false)
	, m_bShowProgress(false)
	, m_bShowLobbyNullTask(false)
	, m_bUseDarkBG(false)
	, m_bUpdateNextFrame(false)
{
}

CMenuMPChallengeBar::~CMenuMPChallengeBar()
{
}

void CMenuMPChallengeBar::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_pChallengeFlashPath = paramNode->getAttr("flashPath");
		m_pLoaderPath = paramNode->getAttr("loaderPath");

		int attr = 0;
		// Can be selected with mouse
		if (paramNode->getAttr("selectable", attr))
		{
			m_bSelectable = (attr != 0);
		}

		// Uses animated single row version
		if (paramNode->getAttr("compact", attr))
		{
			m_bCompactVersion = (attr != 0);
		}

		// Show the challenge progress
		if (paramNode->getAttr("showProgress", attr))
		{
			m_bShowProgress = (attr != 0);
		}

		// Show lobby null task
		if (paramNode->getAttr("alwaysShowLobbyTask", attr))
		{
			m_bShowLobbyNullTask = (attr != 0);
		}

		// Use alternate dark background - can't be selectable
		if (paramNode->getAttr("useDarkBG", attr))
		{
			m_bUseDarkBG = (attr != 0);
		}
	}
}

void CMenuMPChallengeBar::Announce(IFlashPlayer* pPlayer)
{
	pPlayer->Advance(0.f); // Advance to make sure subscreen has loaded

	string tempPath;
	tempPath.Format(FRONTEND_SUBSCREEN_PATH "%s", m_pLoaderPath.c_str());
	FE_FLASHVAROBJ_REG(pPlayer, tempPath.c_str(), m_pRoot);

	if (!m_pChallengeFlashPath.empty())
	{
		m_pRoot->Invoke1("loadMovie", SFlashVarValue(m_pChallengeFlashPath.c_str()));
		pPlayer->Advance(0.f); // Advance to make sure loader has loaded
	}

	tempPath.Format(FRONTEND_SUBSCREEN_PATH "%s.m_challengesArr", m_pLoaderPath.c_str());
	FE_FLASHVAROBJ_REG(pPlayer, tempPath.c_str(), m_pChallengesArr);

	if (!m_bSelectable)
	{
		// Anim version
		IFlashVariableObject *pPadButton = NULL;
		tempPath.Format(FRONTEND_SUBSCREEN_PATH "%s.ChallengesAnim.StartButton", m_pLoaderPath.c_str());
		FE_FLASHVAROBJ_REG(pPlayer, tempPath.c_str(), pPadButton);
		pPadButton->SetVisible(false);
		FE_FLASHOBJ_SAFERELEASE(pPadButton);

		// Rows version
		tempPath.Format(FRONTEND_SUBSCREEN_PATH "%s.ChallengesRows.StartButton", m_pLoaderPath.c_str());
		FE_FLASHVAROBJ_REG(pPlayer, tempPath.c_str(), pPadButton);
		pPadButton->SetVisible(false);
		FE_FLASHOBJ_SAFERELEASE(pPadButton);

		tempPath.Format(FRONTEND_SUBSCREEN_PATH "%s.ChallengesRows.Line", m_pLoaderPath.c_str());
		FE_FLASHVAROBJ_REG(pPlayer, tempPath.c_str(), pPadButton);
		pPadButton->SetVisible(false);
		FE_FLASHOBJ_SAFERELEASE(pPadButton);
	}

	// Whether the widget can be clicked to open the pop-up
	m_pRoot->SetMember("m_selectable", m_bSelectable);
	m_pRoot->SetMember("m_useDarkBG", m_bUseDarkBG);

	m_pFlashPlayer = pPlayer;

	m_bUpdateNextFrame = true; // Update next frame so lobby 'is private game' has a chance to be set

	m_pMPMenu = (g_pGame->GetFlashFrontEnd())? g_pGame->GetFlashFrontEnd()->GetMPMenu() : NULL;

	m_challengesBarPopulator.SetFlashObjects(pPlayer, m_pRoot, m_pChallengesArr);
}

void CMenuMPChallengeBar::Update(float frameTime)
{
	if (m_bUpdateNextFrame || (m_pMPMenu && m_pMPMenu->GetMustRefreshChallenges()))
	{
		m_bUpdateNextFrame = false;

		if (m_pMPMenu)
		{
			m_pMPMenu->SetMustRefreshChallenges(false);
		}

		m_challengesBarPopulator.UpdateChallengesBar(m_bCompactVersion, m_bShowLobbyNullTask, m_bShowProgress);
	}
}

void CMenuMPChallengeBar::Close()
{
	m_challengesBarPopulator.Clear();
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pChallengesArr);
}

bool CMenuMPChallengeBar::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if (!strcmp(szCommand, "mp_challenge_bar_refresh"))
	{
		m_challengesBarPopulator.UpdateChallengesBar(m_bCompactVersion, m_bShowLobbyNullTask, m_bShowProgress);
		return true;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////
