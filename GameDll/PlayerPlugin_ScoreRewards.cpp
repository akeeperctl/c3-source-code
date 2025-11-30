#include "StdAfx.h"
#include "PlayerPlugin_ScoreRewards.h"
#include "Player.h"
#include "PerkDbgDisplay.h"
#include "Utility/DesignerWarning.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUD.h"
#include "PlayerPluginEventDistributor.h"
#include "DLCManager.h"
#include "Network/Lobby/GameLobby.h"

CScoreRewardTable * CScoreRewardTable::s_instance = NULL;

//--------------------------------------------------------------------------------------------
// CScoreRewardTable: singleton class containing list of scores and rewards
//--------------------------------------------------------------------------------------------

#define SCORE_REWARDS_FILENAME "Scripts/PerkInfo/ScoreRewards.xml"
#define SCORE_REWARDS_FILENAME_EPD "Scripts/PerkInfo/EPDScoreRewards.xml"
#define SCORE_REWARDS_FILENAME_MPREVEAL "Scripts/PerkInfo/MPRevealScoreRewards.xml"
#define SCORE_REWARDS_FILENAME_DEMO "Scripts/PerkInfo/DemoScoreRewards.xml"

#define GUNSHIP_PERK_NAME "AlienGunship"

CScoreRewardTable::CScoreRewardTable() :
	ILoadingMessageProvider(& m_messageProviderListNode)
{
	assert(s_instance == NULL);
	s_instance = this;

	memset (m_entries, 0, sizeof(m_entries));
	for ( int idx = 0; idx < k_maxEntries; idx++ )
	{
		m_entries[idx].m_givePerk = ePerk_Null;
	}

  m_previousPerkActivate = -1;
	m_bGunshipAvailable = false;
}

CScoreRewardTable::~CScoreRewardTable()
{
	assert(s_instance == this);
	s_instance = NULL;
}

void CScoreRewardTable::Init()
{
	const char * currentLevel = g_pGame->GetIGameFramework()->GetLevelName();
	GetScoreRewardTable(currentLevel, m_entries, k_maxEntries, &m_bGunshipAvailable);
}

/*static */
const int CScoreRewardTable::GetScoreRewardTable(const char* pLevelName, SScoreRewardTableEntry *pEntries, const int maxCount, bool* pGunshipAvailable)
{
	memset (pEntries, 0, sizeof(pEntries[0])*maxCount);
	for ( int idx = 0; idx < maxCount; idx++ )
	{
		pEntries[idx].m_givePerk = ePerk_Null;
	}

	if (!pLevelName)
		return 0; 

	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	const char* pCurrentGameModeName = NULL; 
	if(pGameLobby)
	{
		pCurrentGameModeName = pGameLobby->GetCurrentGameModeName();
	}

	const char* xmlFilename = SCORE_REWARDS_FILENAME;
	
	switch(g_pGameCVars->g_EPD)
	{
	case 1:
		xmlFilename = SCORE_REWARDS_FILENAME_MPREVEAL;
		break;
	case 2:
		xmlFilename = SCORE_REWARDS_FILENAME_EPD;
		break;
	case 3:
		xmlFilename = SCORE_REWARDS_FILENAME_DEMO;
		break;
	default:
		break;
	}

	CDLCManager* pDLCManager = g_pGame->GetDLCManager();

	if( pDLCManager->GetRequiredDLCsForLevel( pLevelName ) != 0 )
	{
		const char* dlcRewardsFilename = pDLCManager->ScoreRewardsFilename( pLevelName );

		if( dlcRewardsFilename != NULL )
		{
			xmlFilename = dlcRewardsFilename;
#if defined(DEDICATED_SERVER)
			CryLogAlways("->>>> DLC REQUIRED, PRESENT, ALL OKAY, FILENAME '%s'", xmlFilename);
#endif
		}
		else
		{
#if defined(DEDICATED_SERVER)
			CryLogAlways("->>>> DLC REQUIRED, NOT PRESENT");
#endif
		}
	}
	else
	{
#if defined(DEDICATED_SERVER)
		CryLogAlways("->>>> NO DLC REQUIRED");
#endif
	}	

  int idxReward = 0;
	XmlNodeRef  theXML = GetISystem()->LoadXmlFromFile(xmlFilename);

	if(theXML)
	{
		int  numXmlChildren = theXML->getChildCount();

    string perk1;
    string perk2;
    string perk3;
		string perk4;

		for (int i = 0; i < numXmlChildren; ++ i)
		{
			XmlNodeRef xmlChild = theXML->getChild(i);

      if(0 == stricmp(xmlChild->getTag(), "Level"))
      {
        const char * levelname = xmlChild->getAttr("name");
        if (0 == stricmp(pLevelName,levelname))
        {
          perk1 = xmlChild->getAttr("perk1");
          perk2 = xmlChild->getAttr("perk2");
          perk3 = xmlChild->getAttr("perk3");
					perk4 = xmlChild->getAttr("perk4");
          DesignerWarning(!perk1.empty() && !perk2.empty() && !perk3.empty() && !perk4.empty(), "Some of the support bonus perks are missing for the level in %s",xmlFilename);
        
					if( pGunshipAvailable )
					{
						bool hasGunship = false;
						xmlChild->getAttr( "gunshipInLevel", hasGunship );
						*pGunshipAvailable = hasGunship;
					}
				}
      }
   
			if(0 == stricmp(xmlChild->getTag(), "Reward") && !perk1.empty() && !perk2.empty() && !perk3.empty() && !perk4.empty())
			{
        const char * perkName = xmlChild->getAttr("givePerk");

				const char* pProhibitedGameMode = xmlChild->getAttr("prohibitedGameMode"); 
				if(pProhibitedGameMode)
				{
					if(stricmp(pProhibitedGameMode, pCurrentGameModeName) == 0)
					{
						continue;
					}
				}

        if (idxReward<maxCount && (0==stricmp(perkName,perk1.c_str()) || 0==stricmp(perkName,perk2.c_str()) || 0==stricmp(perkName,perk3.c_str()) || 0==stricmp(perkName,perk4.c_str())) )
        {
				  xmlChild->getAttr("dogtags", pEntries[idxReward].m_dogtagsNeeded);
				
#ifndef _RELEASE
				  int lastScoreRead = idxReward ? pEntries[idxReward - 1].m_dogtagsNeeded : 0;
				  DesignerWarning (pEntries[idxReward].m_dogtagsNeeded > lastScoreRead, string().Format("Error in XML file! While reading score rewards entry number %d (\"%s\"), dogtags should have been greater than %d but it was %d. Please list the rewards in ascending order!", i, perkName, lastScoreRead, pEntries[idxReward].m_dogtagsNeeded));
#endif

				  pEntries[idxReward].m_givePerk = CPerkManager::GetInstance()->FindPerkNumberByName(perkName);
				  DesignerWarning (pEntries[idxReward].m_givePerk != ePerk_Null, string().Format("Error in XML file! While reading score rewards entry number %d, givePerk=\"%s\" is not the name of a perk.", i, perkName));

				  CryLog ("Added score reward table entry #%d: %d dogtags gives perk '%s' %d", idxReward, pEntries[idxReward].m_dogtagsNeeded, perkName, pEntries[idxReward].m_givePerk);
          idxReward++;
        }
			}
		}
	}
	else
	{
		DesignerWarning(false, "Unable to load/parse %s", xmlFilename);
	}

	return idxReward;
}

#ifdef SERVER_CHECKS
void CScoreRewardTable::GetDogtagsForScoreReward(EPerks perk, int &dogtags) const
{
	for(int i = 0; i < k_maxEntries; i++)
	{
		if(m_entries[i].m_givePerk == perk)
		{
			dogtags = m_entries[i].m_dogtagsNeeded;
			return;
		}
	}

	dogtags = 0;
	return;
}
#endif

void CScoreRewardTable::CheckPassedThreshold(CPlayer * player, const int totalDogtagsCollected)
{
  assert(player);
	assert(totalDogtagsCollected>=0);

  if (g_pGameCVars->g_allowTeamPerks)
	{
		//We may already be entered in team perks with a higher index than one that we wish
		//	to activate with this dogtag pick up. We need to check this and avoid activating
		//	a second team perk.
		int highestEnteredPerk = -1;
		for( int i = (k_maxEntries-1); i >= 0; i-- )
		{
			if(m_entries[i].rewarded && m_entries[i].used == false && player->IsPerkActive(m_entries[i].m_givePerk))
			{
				highestEnteredPerk = i;
				break;
			}
		}

		int nextToAward = -1;
	  for( int i = (k_maxEntries-1); i >= 0; i-- )
		{
			int nDogTagsNeeded = DogtagsNeeded(player, i);
      if(totalDogtagsCollected >= nDogTagsNeeded && m_entries[i].m_givePerk != ePerk_Null)	//have enough dogtags
		  {
				const bool isActive = player->IsPerkActive(m_entries[i].m_givePerk);
				
        if ( m_entries[i].rewarded == false && !isActive && m_entries[i].used == false ) //ensure just the highest most perk is active
        {
          CAudioSignalPlayer::JustPlay("TeamPerk_Awarded");
					
					//Ensure that we don't enter a perk if there is already another perk with a higher index that has been entered
					if(i > highestEnteredPerk)
					{
						player->SetPerkActive(m_entries[i].m_givePerk,true); 
						highestEnteredPerk = i;
					}

          SHUDEventWrapper::OnDogtagCollected(m_entries[i].m_givePerk, totalDogtagsCollected, nDogTagsNeeded);
          m_entries[i].rewarded = true;
        }
				else if ( highestEnteredPerk > i )
				{
					//Make sure we're not stopping a perk that is currently running
					if(CBasePerk * pPerkInstance = player->GetPerkInstance(m_entries[i].m_givePerk))
					{
						if(pPerkInstance->IsRunning())
						{
							continue;
						}
					}

					player->SetPerkActive(m_entries[i].m_givePerk,false);
				}
		  }

			//Keep track of what the _lowest_ unawarded perk is. This will be the next to unlock
			if(m_entries[i].rewarded == false)
			{
				nextToAward = i;
			}
    }

    if ((nextToAward < k_maxEntries) && (nextToAward >= 0) && (m_entries[nextToAward].m_givePerk != ePerk_Null))
    {
      SHUDEventWrapper::OnDogtagCollected(m_entries[nextToAward].m_givePerk, totalDogtagsCollected, DogtagsNeeded(player, nextToAward));
    }
	}
}

void CScoreRewardTable::UpdateActivatedPerkStack(CPlayer * player, EPerks perkId, const int dogtagCount)
{
	int idx = (k_maxEntries - 1);

  for ( ; idx >= 0; idx-- )
  {
    if ( m_entries[idx].m_givePerk == perkId)
    {
      if ( dogtagCount < DogtagsNeeded(player, idx) ) //ie the player has respawned just set this perk back to default 
      {
        m_entries[idx].rewarded = false;
        m_entries[idx].used = false;
      }
      else
      {
        m_entries[idx].used = true;
      }

      break;
    }
  }

	//This ensures that we don't just check the previous perk in the list for validity, but all perks in the list
	for( ; idx >= 0; idx-- )
	{
		if ( m_entries[idx].rewarded && !m_entries[idx].used )
		{
			m_previousPerkActivate = idx;
			break;
		}
	}
}

void CScoreRewardTable::ActivatePreviousPerk(CPlayer * player)
{
  if ( m_previousPerkActivate >=0 && m_previousPerkActivate < k_maxEntries )
  {
    int dts = DogtagsNeeded(player, m_previousPerkActivate);
    EPerks perk = m_entries[m_previousPerkActivate].m_givePerk;
    player->SetPerkActive(perk,true);
    SHUDEventWrapper::OnPerkIconChanged(perk, true);
    SHUDEventWrapper::OnDogtagCollected(perk, dts, dts);
    m_previousPerkActivate = -1;
  }
  else
  {
    SHUDEventWrapper::OnPerkIconChanged(ePerk_Null, false);
  }
}

void CScoreRewardTable::ResetUsedPerks()
{
  for ( int idx = (k_maxEntries - 1); idx >= 0; idx-- )
  {
    if ( m_entries[idx].used == true )
    {
      m_entries[idx].rewarded = false;
      m_entries[idx].used = false;
    }
  }
}

int CScoreRewardTable::GetNumMessagesProvided() const
{
	return k_maxEntries;
}

string CScoreRewardTable::GetMessageNum(int n) const
{
	assert (n >= 0 && n < k_maxEntries);

	const SPerkData * data = CPerkManager::GetInstance()->GetPerkData(m_entries[n].m_givePerk);
	return string().Format("Score %d dogtags to unlock the $3%s$o reward!", m_entries[n].m_dogtagsNeeded, data->GetShowOnScreenName().c_str());
}

const int CScoreRewardTable::DogtagsNeeded(CPlayer* pPlayer, const int rewardIndex) const
{
	CRY_ASSERT(rewardIndex >=0 && rewardIndex < k_maxEntries);
	int dogtagsNeeded = m_entries[rewardIndex].m_dogtagsNeeded;
	if(pPlayer && pPlayer->IsPerkActive(ePerk_Dogtag))
	{
		CBasePerk* pDogtagInstance = pPlayer->GetPerkInstance(ePerk_Dogtag);
		if(pDogtagInstance->IsTier(CBasePerk::eTierTwo))
		{
			dogtagsNeeded--;
		}
	}

	return dogtagsNeeded;
}

const bool CScoreRewardTable::DbgActivateSupportBonus(CPlayer * player, EPerks perkId)
{
  for ( int idx = 0; idx < k_maxEntries; idx++ )
  {
    if ( m_entries[idx].m_givePerk == perkId )
    {
      CAudioSignalPlayer::JustPlay("TeamPerk_Awarded");
      player->SetPerkActive(perkId,true); 
      SHUDEventWrapper::OnDogtagCollected(perkId, 1, 1);
      m_entries[idx].rewarded = true;
      m_entries[idx].used = false;
      return true;
    }
  }
  return false;
}


const bool CScoreRewardTable::ShouldPrecache(const char* teamPerkName) const
{
	CPerkManager * pPerkInstance = CPerkManager::GetInstance();
	
	for ( int idx = 0; idx < k_maxEntries; idx++ )
	{
		if(m_entries[idx].m_givePerk != ePerk_Null)
		{
			const SPerkData * pPerkData = pPerkInstance->GetPerkData(m_entries[idx].m_givePerk);
			if (pPerkData)
			{
				if(strcmpi(pPerkData->GetIDName(), teamPerkName) == 0)
				{
					return true;
				}
			}
		}
	}

	if( m_bGunshipAvailable && strcmpi(teamPerkName, GUNSHIP_PERK_NAME ) == 0 )
	{
		return true;
	}

	return false;
}

//--------------------------------------------------------------------------------------------
// CPlayerPlugin_ScoreReward: class keeping track of the current score of a single player
//--------------------------------------------------------------------------------------------

CPlayerPlugin_ScoreRewards::CPlayerPlugin_ScoreRewards()
{
	m_currentDogtagsCollected = 0;
  m_dogtagCountChanged = false;
  m_activatedPerkChanged = false;
}


void CPlayerPlugin_ScoreRewards::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CPlayerPlugin::Enter(pEventDist);

	pEventDist->RegisterEvents(this, EPE_Spawn, EPE_DogtagPickedUp, EPE_TeamPerkActivated);
}

void CPlayerPlugin_ScoreRewards::Update(float dt)
{
	PlayerPluginWatch ("Collected DTs= %d", m_currentDogtagsCollected);
  if ( m_dogtagCountChanged )
  {
	  CScoreRewardTable::GetInstance()->CheckPassedThreshold(m_ownerPlayer, m_currentDogtagsCollected);
    m_dogtagCountChanged = false;
  }
  if ( m_activatedPerkChanged )
  {
    CScoreRewardTable::GetInstance()->ActivatePreviousPerk(m_ownerPlayer);
    m_activatedPerkChanged = false;
  }
}

void CPlayerPlugin_ScoreRewards::HandleEvent(EPlayerPlugInEvent theEvent, void * data)
{
	CPlayerPlugin::HandleEvent(theEvent, data);

	switch (theEvent)
	{
		case EPE_Spawn:
    {
      CScoreRewardTable::GetInstance()->ResetUsedPerks();
		  m_currentDogtagsCollected = 0;
      m_dogtagCountChanged = true;
    }
		break;

		case EPE_DogtagPickedUp:
		{
			m_currentDogtagsCollected++;
      m_dogtagCountChanged = true;
		}
		break;

		case EPE_TeamPerkActivated:
		{
			STeamPerkActivated *pTeamPerkActivated = (STeamPerkActivated*)data;
			EPerks perkId = pTeamPerkActivated->m_perkId;
			CRY_ASSERT(perkId > ePerk_Null && perkId < ePerk_Last);
      CScoreRewardTable::GetInstance()->UpdateActivatedPerkStack(m_ownerPlayer,perkId,m_currentDogtagsCollected);
      m_activatedPerkChanged = true;
    }
		break;
	}
}

const bool CPlayerPlugin_ScoreRewards::HaveActivatableTeamPerk() const
{
	return 	m_ownerPlayer->IsPerkActive(ePerk_MicrowaveBeam) ||
		m_ownerPlayer->IsPerkActive(ePerk_AlienGunship) ||
		m_ownerPlayer->GetPerkData<bool>(EPD_ActivatableTeamPerk);	//covers Radar, CounterRadar and Suit Boost
}

const bool CPlayerPlugin_ScoreRewards::DbgActivateSupportBonus(EPerks perkId) const
{
  return CScoreRewardTable::GetInstance()->DbgActivateSupportBonus(m_ownerPlayer,perkId);
}
