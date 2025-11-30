#include "StdAfx.h"
#include "MenuScreenShowroom.h"

#include "FrontEnd/FrontEndDefines.h"
#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/ScreenLayoutManager.h"

#include "SPPerkDistribution.h"
#include "PersistantStats.h"
#include "PerkManager.h"
#include "IFlashPlayer.h"


static TKeyValuePair<EShowroomTriggers, const char*>
	gShowroomTriggers[] = {
		{eST_GameModeSP, "sp"},
		{eST_GameModeMP, "mp"},
		{eST_SuitModeVisor, "Visor"},
		{eST_SuitModeArmor, "Armor"},
		{eST_SuitModeStrength, "Strength"},
		{eST_SuitModeStealth, "Stealth"},
		{eST_SuitModeSpeed, "Speed"},
		{eST_SuitModeCore, "Core"},
};



CMenuScreenShowroom::CMenuScreenShowroom(void)
	: m_object(NULL)
{
}



CMenuScreenShowroom::~CMenuScreenShowroom(void)
{
}



void CMenuScreenShowroom::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_object);
}



void CMenuScreenShowroom::Announce(IFlashPlayer* pPlayer)
{
	CMenuObject::Announce(pPlayer);

	float flashWidth = (float)pPlayer->GetWidth();
	float flashHeight = (float)pPlayer->GetHeight();

	Vec2 safeAreaOffset = Vec2(0.0f, 0.0f);

	if(CHUD* pHUD = g_pGame->GetHUD())
	{
		if(ScreenLayoutManager* layoutMgr = pHUD->GetLayoutManager())
		{
			const Vec2 safeArea = layoutMgr->GetSafeAreaBorderScreenProportion(eHSAID_overscan);
			safeAreaOffset.x = safeArea.x * 2.0f * flashWidth;
			safeAreaOffset.y = safeArea.y * 2.0f * flashHeight;
		}
	}

	IFlashVariableObject* pTopLeft = NULL;
	IFlashVariableObject* pLeft = NULL;
	IFlashVariableObject* pBottomLeft = NULL;
	IFlashVariableObject* pTop = NULL;
	IFlashVariableObject* pRight = NULL;
	IFlashVariableObject* pBottom = NULL;

	float widescreenOffset_left = 0.0f;
	float widescreenOffset_right = 0.0f;

	FE_FLASHVAROBJ_REG(pPlayer, "RootTopLeft", pTopLeft);
	FE_FLASHVAROBJ_REG(pPlayer, "RootLeft", pLeft);
	FE_FLASHVAROBJ_REG(pPlayer, "RootBottomLeft", pBottomLeft);
	FE_FLASHVAROBJ_REG(pPlayer, "RootTop", pTop);
	FE_FLASHVAROBJ_REG(pPlayer, "RootRight", pRight);
	FE_FLASHVAROBJ_REG(pPlayer, "Root", pBottom);

	SFlashDisplayInfo info;

	info.SetX(safeAreaOffset.x);
	pTopLeft->SetDisplayInfo(info);
	pLeft->SetDisplayInfo(info);
	pBottomLeft->SetDisplayInfo(info);

	info.Clear();
	info.SetX(flashWidth-safeAreaOffset.x);
	pRight->SetDisplayInfo(info);

	info.Clear();
	info.SetY(safeAreaOffset.y);
	pTopLeft->SetDisplayInfo(info);
	pTop->SetDisplayInfo(info);

	info.Clear();
	info.SetY(flashHeight - safeAreaOffset.y);
	pBottomLeft->SetDisplayInfo(info);
	pBottom->SetDisplayInfo(info);

	FE_FLASHOBJ_SAFERELEASE(pTopLeft);
	FE_FLASHOBJ_SAFERELEASE(pLeft);
	FE_FLASHOBJ_SAFERELEASE(pBottomLeft);
	FE_FLASHOBJ_SAFERELEASE(pTop);
	FE_FLASHOBJ_SAFERELEASE(pRight);
	FE_FLASHOBJ_SAFERELEASE(pBottom);

	FE_FLASHVAROBJ_REG(pPlayer, "_root", m_object);

	SFlashVarValue subBtnData[6] = {0, 0, 0, 0, 0, 0};

	//SP
	CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance();
	if(pPerkDistribution)
	{
		CryFixedStringT<64> detailTag("");
		CryFixedWStringT<512> detailText(L"");

		CryFixedWStringT<64> assembleValue(L"");
		CryFixedWStringT<64> assembleThreshold(L"");

		wstring valueText(L"");
		wstring thresholdText(L"");
		CryFixedWStringT<16> values[4];
		
		const size_t moduleCount = pPerkDistribution->GetNumModules();
		for (size_t moduleIdx = 0; moduleIdx < moduleCount; ++moduleIdx)
		{
			const CSPPerkDistribution::SModuleDefinition* pModule = pPerkDistribution->GetModuleDefinition((uint32)moduleIdx);
			const CSPPerkDistribution::SModuleUsage* pModuleUsage = pPerkDistribution->GetModuleUsage((uint32)moduleIdx);
			CRY_ASSERT(pModule);

			subBtnData[0] = pModule->m_name.c_str();
			subBtnData[1] = false;
			subBtnData[2] = false;
			subBtnData[3] = pModule->m_class.c_str();
			subBtnData[4] = "sp";

			detailTag.Format("@perk_%scondition", pModule->m_name.c_str());

			CPersistantStats* pPersistantStats = g_pGame->GetPersistantStats();
			if(pPersistantStats)
			{
				CSPPerkDistribution::SModuleUsage::TStats stats = pModuleUsage->m_stats;

				const size_t numStats = stats.size();

				for (size_t statIdx = 0; statIdx < numStats; ++statIdx)
				{
					const CSPPerkDistribution::SModuleUsage::StatUsage& statUsage = stats[statIdx];

					uint16 statValue = 0;
					switch(statUsage.m_statType)
					{
					case CSPPerkDistribution::SModuleUsage::eStat_Int:
						{
							statValue = (uint32)pPersistantStats->GetStat((EIntPersistantStats)statUsage.m_stat);
						}
						break;

					case CSPPerkDistribution::SModuleUsage::eStat_DerivedInt:
						{
							statValue = (uint32)pPersistantStats->GetDerivedStat((EDerivedIntPersistantStats)statUsage.m_stat);
						}
						break;


					case CSPPerkDistribution::SModuleUsage::eStat_Map:
						{

							statValue = (uint32)pPersistantStats->GetStat(statUsage.m_mapStatName.c_str(), (EMapPersistantStats)statUsage.m_stat);
						}
						break;

					case CSPPerkDistribution::SModuleUsage::eStat_Float:
						{
							statValue = (uint32)pPersistantStats->GetStat((EFloatPersistantStats)statUsage.m_stat);
						}
						break;
					}

					const bool done = (statValue >= statUsage.m_statThreshold);

					CHUDUtils::LocalizeNumberW(valueText, done ? (int)statUsage.m_statThreshold : (int)statValue);
					CHUDUtils::LocalizeNumberW(thresholdText, (int)statUsage.m_statThreshold);

					assembleValue = done ? L"<font color=\"#FFDB0E\">" : L"<font color=\"#FFFFFF\">";
					assembleValue.append(valueText.c_str());

					assembleThreshold = thresholdText.c_str();
					assembleThreshold.append(L"</font>");

					values[statIdx*2] = assembleValue.c_str();
					values[statIdx*2+1] = assembleThreshold.c_str();
				}

				if(numStats==2)
				{
					detailText = CHUDUtils::LocalizeStringWWStr(detailTag.c_str(), values[0].c_str(), values[1].c_str(), values[2].c_str(), values[3].c_str());
				}
				else
				{
					detailText = CHUDUtils::LocalizeStringWWStr(detailTag.c_str(), values[0].c_str(), values[1].c_str());
				}
			}
			else
			{
				detailText = CHUDUtils::LocalizeStringW(detailTag.c_str());
			}

			subBtnData[5] = detailText.c_str();

			m_object->Invoke("addPerk", subBtnData, 6);
		}
	}

	m_object->SetMember("curGameMode", "sp");
	m_object->Invoke0("updateMenu");
}



void CMenuScreenShowroom::Update(float frameTime)
{
}



bool CMenuScreenShowroom::HandleCommand(const char* command, const char* param, void* pUserData)
{
	if(!stricmp("showroom_select", command))
	{
		SHUDEvent hudEvent(eHUDEvent_ShowCasePerkSwitch);
		const int trigger = KEY_BY_VALUE(param, gShowroomTriggers);
		hudEvent.AddData(SHUDEventData(trigger));
		CHUDEventDispatcher::CallEvent(hudEvent);
		return true;
	}

	return false;
}