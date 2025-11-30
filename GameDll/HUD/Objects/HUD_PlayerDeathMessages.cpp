#include "StdAfx.h"
#include "HUD_PlayerDeathMessages.h"

#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "FrontEnd/FlashFrontEnd.h"

CHUD_PlayerDeathMessages::CHUD_PlayerDeathMessages()
: m_pAsset(NULL)
, m_hintStr("")
{

}

CHUD_PlayerDeathMessages::~CHUD_PlayerDeathMessages()
{
	//...
}

void CHUD_PlayerDeathMessages::Init()
{
	assert(!gEnv->bMultiplayer);
	m_pAsset = GetAsset("asset");
}

void CHUD_PlayerDeathMessages::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnLocalPlayerDeath:
		{
			assert(!gEnv->bMultiplayer);
			assert(m_pAsset);
			if(m_pAsset)
			{
				CryFixedStringT<64> hintStr;
				
				CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
				CRY_ASSERT(pCvars != NULL);

				const int iNumMsgs = pCvars->hud_deathmsgs_number;

				int iRandomMsgNum = 0;
				if (iNumMsgs > 0)
				{
					iRandomMsgNum = rand() % iNumMsgs;
				}

				if (pCvars->hud_deathmsgs_enableperlevel)
				{
					CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
					CRY_ASSERT(pFlashFrontEnd != NULL);

					const char* levelName = pFlashFrontEnd->GetLevelName();

					if (levelName != NULL && levelName[0]!='\0')
					{
						const string& szLowerMapName = CryStringUtils::toLower(levelName);
						hintStr.Format("@ui_deathtext_%s_%02i", szLowerMapName.c_str(), iRandomMsgNum);				
					}
				}
				else
				{
					hintStr.Format("@ui_deathtext_%02i", iRandomMsgNum);
				}

#ifndef _RELEASE
				const char* szOverrideMsg = pCvars->hud_deathmsgs_overridemsg_sp->GetString();
				if (strlen(szOverrideMsg) > 0)
				{
					hintStr = szOverrideMsg;
				}
#endif
				m_pAsset->Invoke("showHintText", SFlashVarValue(hintStr.c_str()));
				m_hintStr = hintStr;
			}
		}
		break;
	case eHUDEvent_OnSpawn:
		{
			assert(!gEnv->bMultiplayer);
			assert(m_pAsset);
			if(m_pAsset)
			{
				m_pAsset->Invoke("clearHintText");
			}
			m_hintStr.clear();
		}
		break;
	case eHUDEvent_OnHUDReload :
		{
			const bool bFromDynamicLoad = event.GetData(1).GetBool();

			if (!bFromDynamicLoad)
			{
				if(m_pAsset)
				{
					m_pAsset->Invoke("clearHintText");
				}
				m_hintStr.clear();
			}
			else
			{
				if (!m_hintStr.empty())
				{
					if (m_pAsset)
					{
						m_pAsset->Invoke("showHintText", SFlashVarValue(m_hintStr.c_str()));
					}
				}
				else
				{
					if(m_pAsset)
					{
						m_pAsset->Invoke("clearHintText");
					}
				}
			}
		}
		break;
	}
}