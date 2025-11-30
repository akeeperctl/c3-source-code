#include "StdAfx.h"
#include "HUD_SupportBonus.h"

#include "HUD/HUDDefines.h"
#include "HUD/HUDCVars.h"
#include "HUD/Containers/MessageData.h"
#include "HUD/Containers/MessageDisplayManager.h"

#include "HUD/MessageTypes/MessageFlash_DogTagCollected.h"

#include "HUD/HUDEventWrapper.h"

#include "Player.h"

//----------------------------------------------------------------------------------------------

#if ENABLE_HUD_EXTRA_DEBUG
#include "Utility/CryWatch.h"
#define SUPPORTBONUSDEBUG(...) { HUD_CRYDEBUGWATCH(hud_sb_debug, "SPTBONUS", __VA_ARGS__ ); }
#else // ENABLE_HUD_EXTRA_DEBUG
#define SUPPORTBONUSDEBUG(...) {}
#endif // ENABLE_HUD_EXTRA_DEBUG

//----------------------------------------------------------------------------------------------

CHUD_SupportBonus::CHUD_SupportBonus()
: m_pAsset(NULL)
, m_supportBonusId(ePerk_Null)
{
	//...
	REGISTER_COMMAND("hud_fakedogtagcollected", CHUD_SupportBonus::CmdFakeDogTagCollected, VF_CHEAT, "Enable/disable fake radar data" );
	REGISTER_COMMAND("hud_fakebonusawarded", CHUD_SupportBonus::CmdFakeBonusAwarded, VF_CHEAT, "Enable/disable fake radar data" );
	REGISTER_COMMAND("hud_fakebonusused", CHUD_SupportBonus::CmdFakeBonusUsed, VF_CHEAT, "Enable/disable fake radar data" );

}

CHUD_SupportBonus::~CHUD_SupportBonus()
{
	//...
	IConsole* pConsole = gEnv->pConsole;
	if(pConsole)
	{
		pConsole->RemoveCommand("hud_fakedogtagcollected");
		pConsole->RemoveCommand("hud_fakebonusawarded");
		pConsole->RemoveCommand("hud_fakebonusused");
	}
}

void CHUD_SupportBonus::Init()
{
	IHUDAsset* pSupportBonus = GetAsset("SupportBonus");
	m_pAsset = pSupportBonus;
	const char* rootPath = "PerkIconsTeam";

	string displayItemPath("");
	displayItemPath.Format("%s.Perk2",rootPath);
	m_top.Init( pSupportBonus, displayItemPath.c_str() );

	displayItemPath.Format("%s.Perk1",rootPath);
	m_bot.Init( pSupportBonus, displayItemPath.c_str() );
}

void CHUD_SupportBonus::PreDelete()
{
	m_top.PreDelete();
	m_bot.PreDelete();
}

void CHUD_SupportBonus::Update(float frameTime)
{
	// always update as may be playing outro(s)
	const bool bottomPartRenderingSomething = m_bot.Update(frameTime);
	const bool topPartRenderingSomething = m_top.Update(frameTime); // may be playing outro.

	const size_t numberOfDogTags = m_dts.size();
	if(numberOfDogTags>0)
	{
		SetVisible(true);
		SDogtagCollectedInfo& data = m_dts.front();

    if( m_supportBonusId!=ePerk_Null )
		{
			if( (data.perkId==m_supportBonusId) && (data.numcollected == data.target) )
			{
			  m_bot.SetDataDogTag(data.perkId, data.numcollected, data.target, true);	
      }
      else
      {
        m_top.SetDataDogTag(data.perkId, data.numcollected, data.target, false);
      }
		}
    else
    {
      m_bot.SetDataDogTag(data.perkId, data.numcollected, data.target, false);
    }
    m_dts.pop();
	}
  else if(!(topPartRenderingSomething || bottomPartRenderingSomething) )
	{
		SetVisible(false);
	}
}

void CHUD_SupportBonus::Draw()
{
	//...
}

void CHUD_SupportBonus::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnDogTagCollected:
		{
			const EPerks awardTargetPerkId =  static_cast<EPerks>(event.GetData(0).GetInt());
			const int numberCollected = event.GetData(1).GetInt();
			const int numberLeftToCollect = event.GetData(2).GetInt();
			assert(numberCollected<=numberLeftToCollect);
			NewDogTagCollected(awardTargetPerkId, numberCollected, numberLeftToCollect);
		}
		break;
	case eHUDEvent_OnPerkIconChanged:
		{
			const EPerks perkId = static_cast<EPerks>(event.GetData(0).GetInt());
			const bool active = event.GetData(1).GetBool();

      if ( perkId != ePerk_Null )
      {
			  CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
			  if( pClientPlayer )
			  {
				  const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(perkId);

				  if( pPerkData != NULL && !pPerkData->IsDefault() )
				  {
					  if( pPerkData->m_validity != ePerkValid_Rewards )
					  {
						  return;
					  }

					  if(active)
					  {
						  TeamPerkAwarded(perkId);
					  }
      	  }
			  }
      }
      else
      {
        TeamPerkUsed(perkId);
      }
		}		
		break;
	}
}

void CHUD_SupportBonus::SetVisible( const bool show )
{
	CHUDObject::SetVisible(show);
	
	m_top.SetVisible(show);
	m_bot.SetVisible(show);
}

void CHUD_SupportBonus::NewDogTagCollected(const EPerks perkTarget, const int numberCollected, const int numberToCollect)
{
	SDogtagCollectedInfo newInfo;
	newInfo.perkId = perkTarget;
	newInfo.numcollected = numberCollected;
	newInfo.target = numberToCollect;
	m_dts.push(newInfo);
}

void CHUD_SupportBonus::TeamPerkAwarded(const EPerks perkTarget)
{
	m_supportBonusId = perkTarget;
}

void CHUD_SupportBonus::TeamPerkUsed(const EPerks perkTarget)
{
	m_bot.SetShoulShowPerk(false,perkTarget);
	m_supportBonusId = perkTarget;
  SetVisible(false);
	return;
}

void CHUD_SupportBonus::CmdFakeDogTagCollected( IConsoleCmdArgs *pArgs )
{
	static int num = 0;
	static int maxcol = 2;
	num++;
	if(num>maxcol)
	{
		num = 0;
	}
	SHUDEventWrapper::OnDogtagCollected(ePerk_TeamSuitBoost, num, maxcol);
}

void CHUD_SupportBonus::CmdFakeBonusAwarded( IConsoleCmdArgs *pArgs )
{
	SHUDEventWrapper::OnDogtagCollected(ePerk_TeamSuitBoost, 2, 2);
	SHUDEventWrapper::OnPerkIconChanged(ePerk_TeamSuitBoost, true);
}

void CHUD_SupportBonus::CmdFakeBonusUsed( IConsoleCmdArgs *pArgs )
{
	CmdFakeDogTagCollected( pArgs );
	CmdFakeDogTagCollected( pArgs );
	SHUDEventWrapper::OnPerkIconChanged(ePerk_TeamSuitBoost, false);
}