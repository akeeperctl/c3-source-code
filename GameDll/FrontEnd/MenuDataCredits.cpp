#include "StdAfx.h"

#include "FrontEnd/MenuDataCredits.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"

#include "HUD/HUDUtils.h"

#include "IFlashPlayer.h"
#include "Utility/CryWatch.h"
#include "GameCVars.h"
#include "GameLocalizationManager.h"
#include "FrontEnd/ProfileOptions.h"

#define CREDITS_IMAGE_PATH "img://Textures/HUD/credit_portraits/%s.dds"
#define CREDITS_INVOKE_ADDCREDIT_PATH FRONTEND_SUBSCREEN_PATH "addCredit"
#define CREDITS_INVOKE_SETUP_PATH FRONTEND_SUBSCREEN_PATH "setupCredits"

#define CREDITS_MAX_CONTENT_CELLS 3
#define CREDITS_CELL_NAME 0
#define CREDITS_CELL_TITLE 1
#define CREDITS_CELL_IMAGE 2


//////////////////////////////////////////////////////////////////////////


CMenuCredits::CMenuCredits()
	: m_baseObject(NULL)
	, m_menuLine(NULL)
	, m_checkVideo(false)
{

}



CMenuCredits::~CMenuCredits()
{

}



void CMenuCredits::Announce(IFlashPlayer* pPlayer)
{
	g_pGame->GetGameLocalizationManager()->SetCredits(true);

	pPlayer->Advance(0.0f);	//force SubScreen to be loaded

	CryFixedStringT<128> assemble;

	SFlashVarValue args[CREDITS_MAX_CONTENT_CELLS] = {0, 0, 0};
	args[CREDITS_CELL_NAME] = 0;
	args[CREDITS_CELL_TITLE] = 0;
	args[CREDITS_CELL_IMAGE] = 0;

	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_baseObject);
	FE_FLASHVAROBJ_REG(pPlayer, "Root.ButtonAnim.MenuLine", m_menuLine);

	if(m_checkVideo)
		return;

	XmlNodeRef root(NULL);
	
	if(CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu())
	{
		root = pFrontEnd->GetCreditsXML();
	}

	if(!root)
	{
		root = GetISystem()->LoadXmlFromFile("libs/ui/config/credits.xml");
	}

	if(!root)
		return;

	XmlNodeRef nodeWorksheet = root->findChild( "Worksheet" );
	if (!nodeWorksheet)
		return;

	XmlNodeRef nodeTable = nodeWorksheet->findChild( "Table" );
	if (!nodeTable)
		return;

	bool headerDone = false;

	int rows = nodeTable->getChildCount();
	for (int row = 0; row < rows; row++)
	{
		XmlNodeRef nodeRow = nodeTable->getChild(row);
		if (!nodeRow->isTag("Row"))
			continue;
		
		if(!headerDone)
		{
			headerDone = true;
			continue;
		}

		const char* content[CREDITS_MAX_CONTENT_CELLS];
		content[CREDITS_CELL_NAME] = "";
		content[CREDITS_CELL_TITLE] = "";
		content[CREDITS_CELL_IMAGE] = "";

		int cells = min(nodeRow->getChildCount(), CREDITS_MAX_CONTENT_CELLS);
		for (int cell = 0; cell < cells; cell++)
		{
			XmlNodeRef nodeCell = nodeRow->getChild(cell);
			if (!nodeCell->isTag("Cell"))
				continue;

			int datas = nodeCell->getChildCount();
			for (int data = 0; data < datas; data++)
			{
				XmlNodeRef nodeData = nodeCell->getChild(data);
				if (!nodeData->isTag("Data"))
					continue;

				content[cell] = nodeData->getContent();
			}
		}

		args[CREDITS_CELL_NAME] = content[CREDITS_CELL_NAME];
		assemble.Format("@%s", content[CREDITS_CELL_TITLE]);
		args[CREDITS_CELL_TITLE] = CHUDUtils::LocalizeStringW(assemble.c_str());
		assemble.Format(CREDITS_IMAGE_PATH, content[CREDITS_CELL_IMAGE]);
		args[CREDITS_CELL_IMAGE] = assemble.c_str();

		pPlayer->Invoke(CREDITS_INVOKE_ADDCREDIT_PATH, args, CREDITS_MAX_CONTENT_CELLS);
	}

	if(CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu())
	{
		const bool loop = !pFrontEnd->IsGameActive();
		pPlayer->Invoke1(CREDITS_INVOKE_SETUP_PATH, SFlashVarValue(loop));
		m_menuLine->SetVisible(false);
	}
}



bool CMenuCredits::OnInputEvent(const SInputEvent &rInputEvent)
{
	IFlashPlayer* pFlashPlayer = g_pGame->GetFlashFrontEnd()->GetFlash();
	if(!pFlashPlayer)
		return false;

	if(rInputEvent.state == eIS_Pressed || rInputEvent.state == eIS_Released)
	{
		SFlashVarValue args[2] = {rInputEvent.keyName.c_str(), (rInputEvent.state == eIS_Pressed ? 1 : 0)};
		pFlashPlayer->Invoke("navigateShip", args, 2);

		if(m_baseObject->IsDisplayObject())
		{
			SFlashVarValue val(0.0);
			m_baseObject->GetMember("m_codeRunning", val);
			if(val.GetDouble() != 0)
			{
				return true;
			}
		}
	}
	return false;
}

void CMenuCredits::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_baseObject);
	m_menuLine->SetVisible(true);
	FE_FLASHOBJ_SAFERELEASE(m_menuLine);
	g_pGame->GetGameLocalizationManager()->SetCredits(false);

	CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
	if(pFrontEnd && !pFrontEnd->IsGameActive() && !m_checkVideo)
	{
		pFrontEnd->SetBackgroundObject(true);
		pFrontEnd->Execute(CFlashFrontEnd::eFECMD_play_sound, "FrontEnd_Music_EnterMenu");
	}
	if (gEnv->IsFMVPlaying())
		gEnv->pLog->Log("... re-enable scene rendering after playback of credits.");
	gEnv->SetFMVIsPlaying(false);

	CMenuObject::Close();
}



bool CMenuCredits::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if(szCommand!=NULL)
	{
		if(stricmp("credits_done", szCommand)==0)
		{
			CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
			if(pFrontEnd)
			{
				if(!pFrontEnd->IsGameActive())
				{
					string hashString("");
					hashString.Format("%d", CryStringUtils::CalculateHash("/Videos/SecretScene.usm"));
					string legalScreensDone = g_pGame->GetProfileOptions()->GetOptionValue("SkippableVideoHashs");

					size_t found = legalScreensDone.find(hashString);
					if(found!=string::npos)
					{
						pFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto_attract_mode, "credits");
						m_checkVideo = true;
					}
					else
					{
						pFrontEnd->ScreenBack();
					}
				}
				else
				{
					pFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto_attract_mode, "credits");
					m_checkVideo = true;
				}
			}
			return true;
		}
		else if(stricmp("remove_background", szCommand)==0)
		{
			CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
			if(pFrontEnd)
			{
				if(!pFrontEnd->IsGameActive())
				{
					pFrontEnd->SetBackgroundObject(false);
				}
				else
				{
					gEnv->pLog->Log("Disable scene rendering for playback of credits...");
					gEnv->SetFMVIsPlaying(true);
				}
			}

			return true;
		}
	}
	return false;
}



void CMenuCredits::Update(float frameTime)
{
	if(m_checkVideo)
	{
		CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
		if(pFrontEnd)
		{
			if(!pFrontEnd->GetVideo()->IsPlaying())
			{
				m_checkVideo = false;
				if(!pFrontEnd->IsGameActive())
				{
					pFrontEnd->ScreenBack();
				}
				else
				{
					pFrontEnd->Execute(CFlashFrontEnd::eFECMD_resume, "");
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
