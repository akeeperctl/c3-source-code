/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
*************************************************************************/

#include "StdAfx.h"
#include "PlayerChallengeCard.h"
#include "ChallengeManager.h"
#include "Utility/CryWatch.h"
#include "ChallengeHelpers.h"
#include "GameRulesModules/IGameRulesStateModule.h"

#include "Network/Lobby/GameLobby.h"

#ifndef _RELEASE
#include "HUD/HUDUtils.h"
#endif //#ifndef _RELEASE

// defines
#define MAX_CHANCE_CHALLENGES 3
#define MAX_SOCIAL_CHALLENGES 3
#define MAX_LOBBY_CHALLENGES  1
#define MAX_SQUAD_CHALLENGES  1
#define MAX_SQUAD_CHALLENGE_COMPLETIONS  1
#define MAX_CHALLENGES_TOTAL (MAX_CHANCE_CHALLENGES + MAX_SOCIAL_CHALLENGES + MAX_LOBBY_CHALLENGES + MAX_SQUAD_CHALLENGES)

#define CONDITIONAL_LOGWATCH(log, watch, ...) \
{ \
	if (log) { CryLogAlways(__VA_ARGS__); } \
	if (watch) { CryWatch(__VA_ARGS__); } \
}

using namespace Challenge;
// CVar Reg
#ifndef _RELEASE
static int	g_challengeSystemLogChallengeReplaceInfo;
static int	g_challengeSystemWatchSelectedChallenges; 
static int	g_challengeSystemSelectNext; 
static int	g_challengeSystemSelectPrev; 
static int	g_challengeSystemResetSelected; 
static int	g_challengeSystemCompleteSelected; 
static int	g_challengeSystemFailSelected; 
static int	g_challengeSystemDumpChallengeCardInfo;
static int  g_challengeSystemReplaceSelected; 
static int  g_challengeSystemSelectNextType; 
static int  g_challengeSystemSelectPrevType; 
static int  g_challengeSystemSelectedType = eCT_Chance; 
#endif //#ifndef _RELEASE

#ifndef _RELEASE
#define CHALLENGE_DEBUG_REPLACE_INFO(...) \
{ \
	if (g_challengeSystemLogChallengeReplaceInfo) { CryLogAlways(__VA_ARGS__); } \
}
#else
#define CHALLENGE_DEBUG_REPLACE_INFO(...)
#endif //#ifndef _RELEASE

CPlayerChallengeCard::CPlayerChallengeCard( ):
m_pChallengeManager(NULL),
m_bChallengeLifeDecrementedThisMatch(false)
{
	// Dedicated servers dont care for chance + social challenge, but still need to relay lobby challenges to other players + late joiners
	if(!gEnv->IsDedicated())
	{
		m_chanceChallenges.m_array.reserve(MAX_CHANCE_CHALLENGES); 
		m_chanceChallenges.m_arrayOld.reserve(MAX_CHANCE_CHALLENGES); 
		m_chanceChallenges.m_type = eCT_Chance; 

		m_socialChallenges.m_array.reserve(MAX_SOCIAL_CHALLENGES);
		m_socialChallenges.m_arrayOld.reserve(MAX_SOCIAL_CHALLENGES); 
		m_socialChallenges.m_type = eCT_Social; 

		m_squadChallenges.m_array.reserve(MAX_SQUAD_CHALLENGES);
		m_socialChallenges.m_arrayOld.reserve(MAX_SQUAD_CHALLENGES); 
		m_squadChallenges.m_type = eCT_Squad; 
	}

	m_lobbyChallenges.m_array.reserve(MAX_LOBBY_CHALLENGES); 
	m_lobbyChallenges.m_arrayOld.reserve(MAX_LOBBY_CHALLENGES); 
	m_lobbyChallenges.m_type = eCT_Lobby; 

	m_storedChallenges.reserve(MAX_CHALLENGES_TOTAL);
}

CPlayerChallengeCard::~CPlayerChallengeCard()
{

}

void CPlayerChallengeCard::Init( CChallengeManager* pChallengeManager )
{
	CRY_ASSERT(pChallengeManager); 
	m_pChallengeManager = pChallengeManager; 

	// Check if we have enough challenges (if not... fill all slots to required capacity) 
	FillAllSlotsWithChallenges(m_chanceChallenges.m_array, Challenge::eCT_Chance); 
	FillAllSlotsWithChallenges(m_socialChallenges.m_array, Challenge::eCT_Social); 

	// We never default to a lobby challenge. We have NONE until we *JOIN* a game with a lobby challenge.. or start a game
	// and finish at least 1 match. - Need to therefore support NULL challenges!!
	// FillAllSlotsWithChallenges(m_lobbyChallenges.m_array, Challenge::eCT_Lobby); 
	for(int i = 0; i < MAX_LOBBY_CHALLENGES; ++i)
	{
		m_lobbyChallenges.m_array.push_back(NULL); 
	}

	// We never default to a Squad challenge.
	for(int i = 0; i < MAX_SQUAD_CHALLENGES; ++i)
	{
		m_squadChallenges.m_array.push_back(NULL); 
	}
}

void CPlayerChallengeCard::Update( const float dt )
{
	if(m_pChallengeManager)
	{
		bool bProcessChallenges = m_pChallengeManager->CanProgressChallenges(); 
		if(bProcessChallenges && !gEnv->IsDedicated())
		{
			// Allow EVERY challenge to update its lifetime, and *only if selected*, update its progress (all categories here for now)
			for(EType i = static_cast<EType>(0); i < eCT_Max; i = static_cast<EType>(i+1))
			{
				SSelectableArray* pArray = SelectArrayByType(i);
				UpdateChallengeArray(*pArray, dt);
				ProcessCompletedChallenges(*pArray); 
			}
		}

	#if !defined(_RELEASE)
		DebugUpdate(dt);
	#endif
	}
}


void CPlayerChallengeCard::ProcessCompletedChallenges(SSelectableArray& challengeContainer)
{
	// Only Check for completion of SELECTED challenge
	CChallenge* pCurrent  = challengeContainer.GetSelected(); 

	// If this challenge has *just* completed, and we haven't notified anybody, notify. Else if we have notified, we sit and wait till we are given the all clear to replace finished challenges. 
	if(pCurrent && pCurrent->IsComplete() && !pCurrent->HasFinishEventBeenProcessed())
	{
		// Find the index this challenge lives at, and complete
		ProcessCompletedChallenge(challengeContainer ,challengeContainer.m_selectedIndex);
	}
}

void CPlayerChallengeCard::ProcessCompletedChallenge(SSelectableArray& challengeContainer, const uint index)
{
	// Tell challenge manager that this challenge has been completed (it can worry about handing out rewards /  notification etc)
	if(!challengeContainer.m_array.empty())
	{
		CRY_ASSERT(index < challengeContainer.m_array.size()); 
		CRY_ASSERT(m_pChallengeManager);

		CChallenge* pChallenge = challengeContainer.m_array[index];
		if(pChallenge)
		{
			m_pChallengeManager->NotifyChallengeCompleted(pChallenge);
		}
	}
}

void CPlayerChallengeCard::UpgradeSquadChallengeToNextProgressionTier(CChallenge& challenge)
{
		CRY_ASSERT(m_pChallengeManager);
		m_pChallengeManager->UpgradeSquadChallengeToNextProgressionTier(challenge);
		challenge.ResetProgress(true); 
}

void CPlayerChallengeCard::ReplaceChallengeWithNew(SSelectableArray& challengeContainer, const uint index)
{
	if(!challengeContainer.m_array.empty())
	{
		CRY_ASSERT(index < challengeContainer.m_array.size()); 
		CRY_ASSERT(m_pChallengeManager);

		CChallenge* pNewChallenge = m_pChallengeManager->RequestChallenge(challengeContainer.m_type, &challengeContainer.m_array);

	#ifndef _RELEASE
		if(pNewChallenge)
		{
			CRY_ASSERT(pNewChallenge->GetType() == challengeContainer.m_type);
		}
	#endif //#ifndef _RELEASE
	
		challengeContainer.m_array[index] = pNewChallenge; 
		if(pNewChallenge)
		{
			pNewChallenge->ResetProgress(true); 
		}
	}

	if(challengeContainer.m_type == eCT_Squad)
	{
		m_pChallengeManager->OnNewSquadChallengeChosen(); 
	}
}

void CPlayerChallengeCard::UpdateChallengeArray(const SSelectableArray& challengeContainer, const float dt)
{
	TChallengeArray::const_iterator endIter   = challengeContainer.m_array.end(); 
	TChallengeArray::const_iterator beginIter = challengeContainer.m_array.begin(); 
	for(TChallengeArray::const_iterator iter  = beginIter; iter != endIter; ++iter)
	{
		CChallenge* pCurrent = *iter; 
		if(pCurrent)
		{
			// If not completed/failed, tick down the timer + update stats if selected
			if(!pCurrent->HasFinishEventBeenProcessed())
			{
				// Only the SELECTED challenge can earn progress
				const bool bIsSelected = (iter-beginIter == challengeContainer.m_selectedIndex);
				if(bIsSelected)
				{
					// Allow the challenge to poll stats etc
					pCurrent->UpdateProgress(); 

					// If this challenge is a squad challenge.. report any local progress to rest of squad
					if(pCurrent->GetType() == eCT_Squad)
					{
						uint8 localProgress = pCurrent->GetLocalProgressThisFrame(); 
						if(localProgress > 0)
						{
							m_pChallengeManager->NotifyClientMadeProgressInSquadChallenge(*pCurrent, localProgress);
						}
					}
				}
			}
		}
	}
}

//---------------------------------------
#ifndef _RELEASE 
void CPlayerChallengeCard::DebugUpdate(const float dt)
{
	//Dump out keybinds to screen as reminder (if necessary)
#if CHALLENGE_DEBUG
	if(g_challengeSystemWatchSelectedChallenges)
	{
		CryWatch("------- CHALLENGE DEBUG KEYS -------");
		CryWatch("np_4 - Select Previous Category");
		CryWatch("np_6 - Select Next Category");
		CryWatch("np_7 - Select Previous Challenge");
		CryWatch("np_9 - Select Next Challenge");
		CryWatch("np_8 - Reset Selected");
		CryWatch("np_1 - Fail Selected");
		CryWatch("np_2 - Replace Selected");
		CryWatch("np_3 - Complete Selected");
		CryWatch("------------------------------------");
		CryWatch("Selected Category - [%s]", s_challengeTypeNames[g_challengeSystemSelectedType]); 
	}
#endif //#ifdef CHALLENGE_DEBUG

	// Dump //
	if(g_challengeSystemDumpChallengeCardInfo)
	{
		for(EType i = static_cast<EType>(0); i < eCT_Max; i = static_cast<EType>(i+1))
		{
			SSelectableArray* pArray = SelectArrayByType(static_cast<EType>(i));
			DumpAllChallengeData(*pArray); 
		}
		g_challengeSystemDumpChallengeCardInfo = 0; 
	}

	// Cache commonly used array val
	SSelectableArray* pArray = SelectArrayByType(static_cast<EType>(g_challengeSystemSelectedType));

	// Watch //
	if(g_challengeSystemWatchSelectedChallenges)
	{
		DumpSelectedChallengeData(*pArray, false, true); 
	}

	// Selection //
	if(g_challengeSystemSelectNext)
	{
		SelectNext(static_cast<EType>(g_challengeSystemSelectedType));
		g_challengeSystemSelectNext = 0; 
	}
	if(g_challengeSystemSelectPrev)
	{
		SelectPrev(static_cast<EType>(g_challengeSystemSelectedType));
		g_challengeSystemSelectPrev = 0; 
	}


	// Force reset
	if(g_challengeSystemResetSelected)
	{
		CChallenge* pChallenge = GetSelectedChallenge(static_cast<EType>(g_challengeSystemSelectedType)); 
		if(pChallenge)
		{
			pChallenge->ResetProgress(true); 
		}
		g_challengeSystemResetSelected = 0; 
	}

	// Force complete / fail
	if(g_challengeSystemCompleteSelected) 
	{
		CChallenge* pChallenge = pArray->GetSelected();
		if(pChallenge)
		{
			pChallenge->ForceComplete();
			ProcessCompletedChallenge(*pArray, pArray->m_selectedIndex); 
		}
		g_challengeSystemCompleteSelected = 0; 
	}

	if(g_challengeSystemFailSelected)
	{
		CChallenge* pChallenge = pArray->GetSelected();
		if(pChallenge)
		{
			pChallenge->ForceFail();
		}
		g_challengeSystemFailSelected = 0; 
	}

	// replace the selected challenge with a new challenge
	if(g_challengeSystemReplaceSelected)
	{
		CChallenge* pSelected = pArray->GetSelected(); 
		if(static_cast<EType>(g_challengeSystemSelectedType) == eCT_Squad)
		{
			if(pSelected)
			{
				pSelected->ForceComplete();
			}
			ReplaceFinishedSquadChallengesWithNew();
		}
		else
		{
			if(pSelected)
			{
				pSelected->ForceFail();
			}
			ReplaceChallengeWithNew(*pArray, pArray->m_selectedIndex); 
		}

		g_challengeSystemReplaceSelected = 0; 
	}

	if(g_challengeSystemSelectNextType)
	{
		++g_challengeSystemSelectedType;
		if(g_challengeSystemSelectedType == eCT_Max)
		{
			g_challengeSystemSelectedType = eCT_Invalid + 1; 
		}
		g_challengeSystemSelectNextType = 0; 
	}
	if(g_challengeSystemSelectPrevType)
	{
		--g_challengeSystemSelectedType; 
		if(g_challengeSystemSelectedType == eCT_Invalid)
		{
			g_challengeSystemSelectedType = eCT_Max - 1; 
		}
		g_challengeSystemSelectPrevType = 0; 
	}
}
#endif //#ifndef _RELEASE

#ifndef _RELEASE
void CPlayerChallengeCard::DumpAllChallengeData(const SSelectableArray& challengeContainer, const bool bLog /*= true*/, const bool bWatch /*= false*/) const
{
	TChallengeArray::const_iterator endIter = challengeContainer.m_array.end(); 
	TChallengeArray::const_iterator beginIter = challengeContainer.m_array.begin(); 
	for(TChallengeArray::const_iterator iter = beginIter; iter != endIter; ++iter)
	{
		if(*iter)
		{
			CONDITIONAL_LOGWATCH( bLog , bWatch, " " );
			CONDITIONAL_LOGWATCH(bLog,bWatch,"------------[Challenge %d]-------------", static_cast<int>(iter - beginIter));

			const bool bIsSelected = (iter-beginIter == challengeContainer.m_selectedIndex);
			CONDITIONAL_LOGWATCH(bLog,bWatch,"[Selected - %s]", bIsSelected ? "TRUE" : "FALSE");
			CONDITIONAL_LOGWATCH(bLog,bWatch,"---------------------------------------");

			(*iter)->DumpInfo(bLog, bWatch); 
		}
		else
		{
			CONDITIONAL_LOGWATCH(bLog,bWatch,"--NULL CHALLENGE--");
		}
	}
}

#endif //#ifndef _RELEASE

#ifndef _RELEASE
void CPlayerChallengeCard::DumpSelectedChallengeData(const SSelectableArray& challengeContainer, const bool bLog /*= true*/, const bool bWatch /*= false*/) const
{
	TChallengeArray::const_iterator endIter = challengeContainer.m_array.end(); 
	TChallengeArray::const_iterator beginIter = challengeContainer.m_array.begin(); 
	for(TChallengeArray::const_iterator iter = beginIter; iter != endIter; ++iter)
	{
		
			const bool bIsSelected = (iter-beginIter == challengeContainer.m_selectedIndex);
			if(bIsSelected)
			{
				CONDITIONAL_LOGWATCH(bLog,bWatch," ");
				CONDITIONAL_LOGWATCH(bLog,bWatch,"---------------------------------------");
				CONDITIONAL_LOGWATCH(bLog,bWatch,"--------[Challenge < %d/%d >]---------", static_cast<int>(iter - beginIter)+1, static_cast<int>(challengeContainer.m_array.size()));
				const CChallenge* pChallenge = *iter; 
				if(pChallenge)
				{
					CONDITIONAL_LOGWATCH(bLog,bWatch,"[Selected - %s]", bIsSelected ? "TRUE" : "FALSE");
					(*iter)->DumpInfo(bLog, bWatch);
				}
				else
				{
					CONDITIONAL_LOGWATCH(bLog,bWatch,"--NO CHALLENGE ASSIGNED TO SLOT--");
				}
				CONDITIONAL_LOGWATCH(bLog,bWatch,"---------------------------------------");
			}
	}

	if(challengeContainer.m_array.empty())
	{
		CONDITIONAL_LOGWATCH(bLog,bWatch," ");
		CONDITIONAL_LOGWATCH(bLog,bWatch,"--NO CHALLENGES AVAILABLE--");
	}
}
#endif //#ifndef _RELEASE

void CPlayerChallengeCard::FillAllSlotsWithChallenges( TChallengeArray& challengeArray, const Challenge::EType challengeType )
{
	CRY_ASSERT(m_pChallengeManager); 
	const int numRequired   = challengeArray.capacity()-challengeArray.size(); 
	const int startingIndex = challengeArray.capacity() - numRequired; 
	for(int i = startingIndex; i < numRequired; ++i)
	{
		challengeArray.push_back(NULL);
		challengeArray[i] = m_pChallengeManager->RequestChallenge(challengeType, &SelectArrayByType(challengeType)->m_array);
		CRY_ASSERT(challengeArray[i]); 
	}
}

SSelectableArray* CPlayerChallengeCard::SelectArrayByType( const EType type)
{
	// Call the const version of this function, and change the return type to non const (avoid duplicating logic)
	return const_cast<SSelectableArray*>(static_cast<const CPlayerChallengeCard*>(this)->SelectArrayByType(type));
}

const SSelectableArray* CPlayerChallengeCard::SelectArrayByType( const EType type) const
{
	switch(type)
	{
	case eCT_Chance:
		return &m_chanceChallenges;
		break;
	case eCT_Social:
		return &m_socialChallenges;
		break;
	case eCT_Lobby:
		return &m_lobbyChallenges;
		break;
	case eCT_Squad:
		return &m_squadChallenges;
		break;
	default:
		CRY_ASSERT_MESSAGE(false, "CPlayerChallengeCard::SelectArrayByType < Error - challenge type unknown");
		return NULL;
		break; 
	}
}

void CPlayerChallengeCard::SelectNext( const EType type )
{
	SSelectableArray* pArray = SelectArrayByType(type);
	if(pArray)
	{
		++(pArray->m_selectedIndex);
		if(pArray->m_selectedIndex >= pArray->m_array.size())
		{
			pArray->m_selectedIndex = 0;
		}

		// Sanity check
#ifndef _RELEASE
		CRY_ASSERT(pArray->m_selectedIndex >= 0);
		CRY_ASSERT(pArray->m_selectedIndex <= pArray->m_array.size());
#endif //#ifndef _RELEASE

	}
}

void CPlayerChallengeCard::SelectPrev( const EType type )
{
	SSelectableArray* pArray = SelectArrayByType(type);
	if(pArray)
	{
		if(pArray->m_selectedIndex == 0)
		{
			pArray->m_selectedIndex = static_cast<int>(pArray->m_array.size()-1);
			if(pArray->m_selectedIndex < 0)
			{
				pArray->m_selectedIndex = 0; 
			}
		}
		else
		{
			--pArray->m_selectedIndex;
		}

		// Sanity check
#ifndef _RELEASE
		CRY_ASSERT(pArray->m_selectedIndex >= 0);
		CRY_ASSERT(pArray->m_selectedIndex <= pArray->m_array.size());
#endif //#ifndef _RELEASE

	}
}

void CPlayerChallengeCard::SelectIndex( const EType type, uint index )
{
	SSelectableArray* pArray = SelectArrayByType(type);
	if(pArray)
	{
		pArray->m_selectedIndex = index; 

		// Clamp 
		CLAMP(pArray->m_selectedIndex, 0, MAX(pArray->m_array.size()-1, 0));

		// Sanity check
#ifndef _RELEASE
		CRY_ASSERT(pArray->m_selectedIndex >= 0);
		CRY_ASSERT(pArray->m_selectedIndex <= pArray->m_array.size());
#endif //#ifndef _RELEASE

	}
}

void CPlayerChallengeCard::ResetAllChallengeProgress( SSelectableArray& challengeContainer )
{
	TChallengeArray::const_iterator endIter = challengeContainer.m_array.end(); 
	for(TChallengeArray::const_iterator iter = challengeContainer.m_array.begin(); iter != endIter; ++iter)
	{
		CChallenge* pChallenge = *iter; 
		if(pChallenge)
		{
			// Reset progress only NOT TIMERS
			pChallenge->ResetProgress(false); 
		}
	}
}

void CPlayerChallengeCard::ResetAllChallengeProgress(const bool bResetSquadChallenges)
{
	ResetAllChallengeProgress(m_chanceChallenges); 
	ResetAllChallengeProgress(m_lobbyChallenges); 
	ResetAllChallengeProgress(m_socialChallenges); 

	if(bResetSquadChallenges)
	{
		ResetAllChallengeProgress(m_squadChallenges); 
	}
}

void CPlayerChallengeCard::ReplaceAllFinishedChallengesWithNew()
{
	ReplaceFinishedChallengesWithNew(m_chanceChallenges); 
	ReplaceFinishedChallengesWithNew(m_lobbyChallenges); 
	ReplaceFinishedChallengesWithNew(m_socialChallenges); 
	ReplaceFinishedSquadChallengesWithNew(); 
}

void CPlayerChallengeCard::ReplaceFinishedChallengesWithNew( SSelectableArray& challengeContainer )
{
	CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ReplaceFinishedChallengesWithNew] - being called for <%s> container", CHUDUtils::LocalizeString(GetNameFromChallengeType(challengeContainer.m_type)));
	TChallengeArray::const_iterator endIter   = challengeContainer.m_array.end();
	TChallengeArray::const_iterator beginIter = challengeContainer.m_array.begin();
	for(TChallengeArray::const_iterator iter  = beginIter; iter != endIter; ++iter)
	{
		CChallenge* pChallenge = *iter; 
		if(pChallenge)
		{
			CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ReplaceFinishedChallengesWithNew] - challenge container contains challenge[ %s ] - Checking if complete/failed", CHUDUtils::LocalizeString(pChallenge->GetName().c_str()));
			if(pChallenge->IsComplete() || pChallenge->IsFailed())
			{
				CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ReplaceFinishedChallengesWithNew] - calling replace with new, as challenge[ %s ] WAS completed[%s] failed[%s]", CHUDUtils::LocalizeString(pChallenge->GetName().c_str()), pChallenge->IsComplete() ? "TRUE": "FALSE", pChallenge->IsFailed() ? "TRUE": "FALSE");
				ReplaceChallengeWithNew(challengeContainer, static_cast<const uint>(iter - beginIter));
			}
		}
		else
		{
			CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ReplaceFinishedChallengesWithNew] - challenge container of size[%d] contains NULL challenge at index[%d] - calling replace challenge with new", (int)challengeContainer.m_array.size(), (int)(iter - beginIter) );
			// Null challenge - i.e. we haven't been assigned one yet e.g. lobby challenge isnt assigned till have played one game. switch NULL in for new (no complete/fail checks to do) 
			CRY_ASSERT_MESSAGE(challengeContainer.m_type == eCT_Lobby, "CPlayerChallengeCard::ReplaceFinishedChallengesWithNew < error found NULL challenge in container, and it wasn't a lobby challenge"); // For now this should only happen with lobby challenges
			ReplaceChallengeWithNew(challengeContainer, static_cast<const uint>(iter - beginIter));
		}
		
	}
}

void CPlayerChallengeCard::ReplaceFinishedSquadChallengesWithNew()
{
	CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ReplaceFinishedSquadChallengesWithNew] - being called for <%s> container", CHUDUtils::LocalizeString(GetNameFromChallengeType(m_squadChallenges.m_type)));
	TChallengeArray::const_iterator endIter   = m_squadChallenges.m_array.end();
	TChallengeArray::const_iterator beginIter = m_squadChallenges.m_array.begin();
	for(TChallengeArray::const_iterator iter  = beginIter; iter != endIter; ++iter)
	{
		CChallenge* pChallenge = *iter; 
		if(pChallenge)
		{
			CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ReplaceFinishedSquadChallengesWithNew] - challenge container contains challenge[ %s ] - Checking if complete/failed", CHUDUtils::LocalizeString(pChallenge->GetName().c_str()));
			if(pChallenge->IsComplete() || pChallenge->IsFailed())
			{
				if(pChallenge->IsComplete() && (pChallenge->GetNumCompletions() < MAX_SQUAD_CHALLENGE_COMPLETIONS))
				{
					UpgradeSquadChallengeToNextProgressionTier(*pChallenge); 
					CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ReplaceFinishedSquadChallengesWithNew] - calling UPGRADE EXISTING SQUAD CHALLENGE, as challenge[ %s ] WAS completed[TRUE] but numCompletions less than max [%u/%u]", CHUDUtils::LocalizeString(pChallenge->GetName().c_str()), pChallenge->GetNumCompletions(), MAX_SQUAD_CHALLENGE_COMPLETIONS);
				}
				else
				{
					CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ReplaceFinishedSquadChallengesWithNew] - calling replace with new, as challenge[ %s ] WAS completed[%s] failed[%s]", CHUDUtils::LocalizeString(pChallenge->GetName().c_str()), pChallenge->IsComplete() ? "TRUE": "FALSE", pChallenge->IsFailed() ? "TRUE": "FALSE");
					ReplaceChallengeWithNew(m_squadChallenges, static_cast<const uint>(iter - beginIter));
				}
			}
		}
		else
		{
			CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ReplaceFinishedSquadChallengesWithNew] - challenge container of size[%d] contains NULL challenge at index[%d] - calling replace challenge with new", (int)m_squadChallenges.m_array.size(), (int)(iter - beginIter) );
			// Null challenge - i.e. we haven't been assigned one yet e.g. lobby challenge isnt assigned till have played one game. switch NULL in for new (no complete/fail checks to do) 
			ReplaceChallengeWithNew(m_squadChallenges, static_cast<const uint>(iter - beginIter));
		}

	}
}

CChallenge* CPlayerChallengeCard::GetSelectedChallenge( Challenge::EType challengeType ) const
{
	switch(challengeType)
	{
	case eCT_Chance:
		return m_chanceChallenges.GetSelected(); 
		break;
	case eCT_Social:
		return m_socialChallenges.GetSelected();
		break;
	case eCT_Lobby:
		return m_lobbyChallenges.GetSelected();
		break;
	case eCT_Squad:
		return m_lobbyChallenges.GetSelected();
		break;
	default:
		CRY_ASSERT_MESSAGE(false, "CPlayerChallengeCard::GetSelectedChallenge < Error - challenge type unknown");
		return NULL;
		break; 
	}
}

const SSelectableArray* CPlayerChallengeCard::GetChallengeArray(const Challenge::EType challengeType ) const
{
	return SelectArrayByType(challengeType);
}

CChallenge* SSelectableArray::GetSelected() const
{
	if(!m_array.empty())
	{
		CRY_ASSERT(m_selectedIndex >= 0);
		CRY_ASSERT(m_selectedIndex <= m_array.size());
		return m_array[m_selectedIndex];
	}
	return NULL;
}

#ifndef _RELEASE
void CPlayerChallengeCard::RegisterCVars() const
{
	REGISTER_CVAR(g_challengeSystemWatchSelectedChallenges, CHALLENGE_DEBUG, 0, "Adds selected challenge data to watch output (e.g selected challenges)");
	REGISTER_CVAR(g_challengeSystemLogChallengeReplaceInfo, CHALLENGE_DEBUG, 0, "Additional debug logging for challenge replace logic");
	REGISTER_CVAR(g_challengeSystemSelectNext, 0, 0, "debug func to test selecting next challenge");
	REGISTER_CVAR(g_challengeSystemSelectPrev, 0, 0, "debug func to test selecting prev challenge");
	REGISTER_CVAR(g_challengeSystemResetSelected, 0, 0, "Reset all progress on selected challenge");
	REGISTER_CVAR(g_challengeSystemCompleteSelected, 0, 0, "Force the selected challenge to be detected as completed");
	REGISTER_CVAR(g_challengeSystemFailSelected, 0, 0, "Force the selected challenge to be detected as failed");
	REGISTER_CVAR(g_challengeSystemReplaceSelected, 0, 0, "Force the selected challenge to be detected as failed and replaced immediately (no waiting till round end)");
	REGISTER_CVAR(g_challengeSystemDumpChallengeCardInfo, 0, 0, "Dumps all challenge card data to output (e.g selected challenges)");
	REGISTER_CVAR(g_challengeSystemSelectNextType, 0, 0, "debug func to test selecting next challenge category e.g. chance/lobby/social");
	REGISTER_CVAR(g_challengeSystemSelectPrevType, 0, 0, "debug func to test selecting prev challenge category");

	// Keybinds
#if CHALLENGE_DEBUG
	gEnv->pConsole->CreateKeyBind("np_7", "g_challengeSystemSelectPrev 1");
	gEnv->pConsole->CreateKeyBind("np_8", "g_challengeSystemResetSelected 1");
	gEnv->pConsole->CreateKeyBind("np_9", "g_challengeSystemSelectNext 1");
	gEnv->pConsole->CreateKeyBind("np_1", "g_challengeSystemFailSelected 1");
	gEnv->pConsole->CreateKeyBind("np_2",  "g_challengeSystemReplaceSelected 1");
	gEnv->pConsole->CreateKeyBind("np_3", "g_challengeSystemCompleteSelected 1");
	gEnv->pConsole->CreateKeyBind("np_4", "g_challengeSystemSelectPrevType 1");
	gEnv->pConsole->CreateKeyBind("np_6", "g_challengeSystemSelectNextType 1");
#endif //#ifdef CHALLENGE_DEBUG

}
#endif // #ifndef _RELEASE

#ifndef _RELEASE
void  CPlayerChallengeCard::UnregisterCVars() const
{
	gEnv->pConsole->UnregisterVariable("g_challengeSystemLogChallengeReplaceInfo"); 
	gEnv->pConsole->UnregisterVariable("g_challengeSystemWatchSelectedChallenges");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemSelectNext");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemSelectPrev");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemResetSelected");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemCompleteSelected");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemFailSelected");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemReplaceSelected");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemDumpChallengeCardInfo");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemSelectNextType");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemSelectPrevType");
}



#endif // #ifndef _RELEASE

void CPlayerChallengeCard::NotifyMatchCompleted()
{
	if(!m_bChallengeLifeDecrementedThisMatch)
	{
		CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[NotifyMatchCompleted] - Decrementing matches remaining for all challenges" );
		DecrementNumMatchesRemainingForAllOfType(eCT_Chance);
		DecrementNumMatchesRemainingForAllOfType(eCT_Social);
		DecrementNumMatchesRemainingForAllOfType(eCT_Lobby);
		DecrementNumMatchesRemainingForAllOfType(eCT_Squad);
		m_bChallengeLifeDecrementedThisMatch = true; 

		// Store challenges so we can refer to old completed & failed ones on the UI
		StoreCurrentChallenges();
	}
#ifndef _RELEASE
	else
	{
		CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[NotifyMatchCompleted] - Num matches already decremented this match.. skipping additional decrement" );
	}
#endif //#ifndef _RELEASE

	// At this point we need to tell the challenge manager certain challenges have been failed
	for(int i = 0; i < static_cast<int>(eCT_Max); ++i)
	{
		SSelectableArray* pSelectableArray = SelectArrayByType(static_cast<Challenge::EType>(i)); 
		if(pSelectableArray)
		{
			TChallengeArray::iterator endIter  =  pSelectableArray->m_array.end(); 
			for(TChallengeArray::iterator iter =  pSelectableArray->m_array.begin(); iter != endIter; ++iter)
			{
				CChallenge* pChallenge = *iter; 
				if(pChallenge && pChallenge->IsFailed())
				{
					m_pChallengeManager->NotifyChallengeFailed(pChallenge);
				}
			}
		}
	}
}

void CPlayerChallengeCard::StoreCurrentChallenges() 
{
	m_storedChallenges.clear();

	for(EType i = static_cast<EType>(0); i < eCT_Max; i = static_cast<EType>(i+1))
	{
		SSelectableArray* pSelectableArray = SelectArrayByType(i);

		// Clear last pointers
		pSelectableArray->m_arrayOld.clear();

		TChallengeArray::iterator endIter  =  pSelectableArray->m_array.end(); 
		for(TChallengeArray::iterator iter =  pSelectableArray->m_array.begin(); iter != endIter; ++iter)
		{
			CChallenge* pChallenge = *iter; 
			CChallenge* pStoredOldChallenge = NULL;
			if(pChallenge)
			{
				// Create duplicate of challenge to point to
				CChallenge newChallenge = CChallenge(*pChallenge);
				m_storedChallenges.push_back(newChallenge);
				pStoredOldChallenge = &(m_storedChallenges.back());
			}
			// Store pointer to duplicate previous challenge
			pSelectableArray->m_arrayOld.push_back(pStoredOldChallenge);
		}
	}
}

void CPlayerChallengeCard::DecrementNumMatchesRemainingForAllOfType(Challenge::EType challengeType) 
{
	SSelectableArray* pSelectableArray = SelectArrayByType(challengeType); 
	if(pSelectableArray)
	{
		TChallengeArray::iterator endIter  =  pSelectableArray->m_array.end(); 
		for(TChallengeArray::iterator iter =  pSelectableArray->m_array.begin(); iter != endIter; ++iter)
		{
			CChallenge* pChallenge = *iter; 
			
			// Check for NULL (can validly be NULL e.g. empty lobby challenge slot on first match)
			if(pChallenge && !pChallenge->IsComplete())
			{
				pChallenge->DecrementNumMatchesRemainingTillFailure(); 
			}
		}
	}
}

void CPlayerChallengeCard::ForceLobbyChallengeRefresh()
{
	ReplaceChallengeWithNew(m_lobbyChallenges, m_lobbyChallenges.m_selectedIndex); 
}

void CPlayerChallengeCard::NotifyNewMatchStarted()
{
	m_bChallengeLifeDecrementedThisMatch = false; 
}

CChallenge* CPlayerChallengeCard::RefreshSquadChallengeTargetAndXP()
{
	CChallenge* pReturnChallenge = NULL; 

	TChallengeArray::const_iterator endIter   = m_squadChallenges.m_array.end();
	TChallengeArray::const_iterator beginIter = m_squadChallenges.m_array.begin();
	for(TChallengeArray::const_iterator iter  = beginIter; iter != endIter; ++iter)
	{
		CChallenge* pChallenge = *iter; 
		if(pChallenge)
		{
			CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[RefreshSquadChallengeTargetAndXP] - challenge container contains challenge[ %s ] - refreshing details", CHUDUtils::LocalizeString(pChallenge->GetName().c_str()));
			m_pChallengeManager->RefreshSquadChallengeTargetAndXP(*pChallenge); 
		}
		else
		{
			CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[RefreshSquadChallengeTargetAndXP] - challenge container of size[%d] contains NULL challenge at index[%d] - calling replace challenge with new", (int)m_squadChallenges.m_array.size(), (int)(iter - beginIter) );
			// Null challenge - i.e. we haven't been assigned one yet e.g. lobby challenge isnt assigned till have played one game. switch NULL in for new (no complete/fail checks to do) 
			ReplaceChallengeWithNew(m_squadChallenges, static_cast<const uint>(iter - beginIter));
		}

		pReturnChallenge = *iter; 
	}

	return pReturnChallenge; 
}

void CPlayerChallengeCard::RemoveSquadChallenges()
{
	TChallengeArray::iterator endIter   = m_squadChallenges.m_array.end();
	TChallengeArray::iterator beginIter = m_squadChallenges.m_array.begin();
	for(TChallengeArray::iterator iter  = beginIter; iter != endIter; ++iter)
	{
		CChallenge* pChallenge = *iter; 
		if(pChallenge)
		{
			CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[RemoveSquadChallenges] - challenge container contains challenge[ %s ] - removing", CHUDUtils::LocalizeString(pChallenge->GetName().c_str()));
			pChallenge->ForceFail(); 
			(*iter) = NULL; 
		}
	}
}

void CPlayerChallengeCard::ForceSetSquadChallenge( CChallenge* pChallenge )
{
	*m_squadChallenges.m_array.begin() = pChallenge;
	CHALLENGE_DEBUG_REPLACE_INFO("CPlayerChallengeCard[ForceSetSquadChallenge] - challenge container now contains challenge[ %s ]", CHUDUtils::LocalizeString(pChallenge->GetName().c_str()));
}

CChallenge* CPlayerChallengeCard::GetActiveSquadChallenge()
{
	return const_cast<CChallenge*>( static_cast<const CPlayerChallengeCard*>(this)->GetActiveSquadChallenge() );
}

const CChallenge* CPlayerChallengeCard::GetActiveSquadChallenge() const
{
	TChallengeArray::const_iterator endIter   = m_squadChallenges.m_array.end();
	TChallengeArray::const_iterator beginIter = m_squadChallenges.m_array.begin();
	for(TChallengeArray::const_iterator iter  = beginIter; iter != endIter; ++iter)
	{
		const CChallenge* pChallenge = *iter; 
		return pChallenge; 	
	}

	return NULL; 
}

void CPlayerChallengeCard::SetCategoryEnabled( const Challenge::EType challengeType, bool bEnabled )
{
	SSelectableArray* pSelectableArray = SelectArrayByType(challengeType); 
	if(pSelectableArray)
	{
		TChallengeArray::iterator endIter  =  pSelectableArray->m_array.end(); 
		for(TChallengeArray::iterator iter =  pSelectableArray->m_array.begin(); iter != endIter; ++iter)
		{
			CChallenge* pChallenge = *iter; 

			if(pChallenge)
			{
				pChallenge->SetEnabled(bEnabled);
			}
		}
	}
}

#undef CONDITIONAL_LOGWATCH
