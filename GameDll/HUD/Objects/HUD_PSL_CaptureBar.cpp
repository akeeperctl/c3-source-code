#include "StdAfx.h"
#include "HUD_PSL_CaptureBar.h"
#include "HUD/IHUDAsset.h"
#include "Utility/CryWatch.h"
#include "GameCVars.h"

// matched to EHUDPowerStruggleCaptureBarType
const char *CHUD_PSL_CaptureBarImpl::m_flashPaths[] =
{
	"FriendlyCaptureNeutral",
	"EnemyCaptureNeutral",
	"FriendlyCaptureEnemy",
	"EnemyCaptureFriendly",
};

CHUD_PSL_CaptureBarImpl::CHUD_PSL_CaptureBarImpl() : 
	m_pAsset(NULL),
	m_voRootClip(NULL),
	m_currentBarType(eHPSCBT_None),
	m_chargeAmount(0.f),
	m_contention(false),
	m_newBarType(eHPSCBT_None),
	m_newChargeAmount(0.f),
	m_newContention(false),
	m_lastChargeBarFrameSet(0),
	m_visible(true)
{
	
}

CHUD_PSL_CaptureBarImpl::~CHUD_PSL_CaptureBarImpl()
{

}

void CHUD_PSL_CaptureBarImpl::SBarTypeData::Init(IHUDAsset *inAsset, const char *inFlashPath)
{
	CryFixedStringT<64> flashPath;
	HUD_FLASHVAROBJ_REG(inAsset, inFlashPath, m_voBarRootClip);
	
	flashPath.Format("%s.%s", inFlashPath, "BarFill1");
	HUD_FLASHVAROBJ_REG(inAsset, flashPath.c_str(), m_voBar1);

	flashPath.Format("%s.%s", inFlashPath, "BarFill2");
	HUD_FLASHVAROBJ_REG(inAsset, flashPath.c_str(), m_voBar2);

	flashPath.Format("%s.%s", inFlashPath, "TopText.Text");
	HUD_FLASHVAROBJ_REG(inAsset, flashPath.c_str(), m_voText);
}

void CHUD_PSL_CaptureBarImpl::SBarTypeData::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_voBarRootClip);
	HUD_FLASHOBJ_SAFERELEASE(m_voBar1);
	HUD_FLASHOBJ_SAFERELEASE(m_voBar2);
	HUD_FLASHOBJ_SAFERELEASE(m_voText);
}

void CHUD_PSL_CaptureBarImpl::Init(IHUDAsset *inAsset, const char *inRootFlashPath)
{
	m_pAsset = inAsset;

	HUD_FLASHVAROBJ_REG( inAsset, inRootFlashPath, m_voRootClip );

	for (int i=eHPSCBT_FriendlyCaptureFromNeutral; i<eHPSCBT_NumTypes; i++)
	{
		SBarTypeData barTypeData;
		m_barTypeDataArray.push_back(barTypeData); // has to push onto cryfixed array before reg-ing flash objects or we cannot trace it being freed properly
		SBarTypeData &back = m_barTypeDataArray.back();

		CryFixedStringT<64> flashPath;
		flashPath.Format("%s.%s", inRootFlashPath, m_flashPaths[i]);
		m_voRootClip->GotoAndStop(i+1);
		back.Init(inAsset, flashPath.c_str());
	}

	SetRootVisible(false);
}


void CHUD_PSL_CaptureBarImpl::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_voRootClip);

	for (int i=eHPSCBT_FriendlyCaptureFromNeutral; i<eHPSCBT_NumTypes; i++)
	{
		SBarTypeData &barData = m_barTypeDataArray[i];
		barData.PreDelete();
	}
}

void CHUD_PSL_CaptureBarImpl::UpdateCaptureBar(EHUDPowerStruggleCaptureBarType inType, float inChargeAmount, bool inContention, const char *inString)
{
	CRY_ASSERT(inChargeAmount >= 0.f);
	CRY_ASSERT(inChargeAmount <= 1.f);
	inChargeAmount = clamp_tpl(inChargeAmount, 0.f, 1.f);
	int frameNum = static_cast<int>(inChargeAmount * 100);

	if (inType == eHPSCBT_None)
	{
		// just hide entire asset/clips
		SetRootVisible(false);
	}
	else 
	{
		bool forceUpdate=false;

		if (inType != m_currentBarType) // changing type
		{
			if (m_currentBarType == eHPSCBT_None)
			{
				// was hidden, now needs to show
				SetRootVisible(true);
				forceUpdate=true;		// ensure everything is set as we're showing the capture bar anew this frame
			}
			else
			{
				// hide current charge bar (may not be neccessary as we're changing away on frames)
				//SBarTypeData &currentData = m_barTypeDataArray[m_currentBarType];
				//currentData->m_voBarRootClip->SetVisible(false);
			}


			CRY_ASSERT(inType >= eHPSCBT_FriendlyCaptureFromNeutral);
			CRY_ASSERT(inType < eHPSCBT_NumTypes);

			// Change root clip to new frame
			m_voRootClip->GotoAndStop(inType+1);
			m_currentStr = "-Invalid-";
			
			// do we perhaps need an advance after this? to ensure we're on the right frame for all subsequent adjustments?
			m_pAsset->Update(0.f);
		}

		// update bar amount
		SBarTypeData &newData = m_barTypeDataArray[inType];
		if (frameNum != m_lastChargeBarFrameSet || forceUpdate)
		{
			CryLog("CHUD_PSL_CaptureBarImpl::UpdateCaptureBar() updating bar progress to %d", frameNum);
			newData.m_voBarRootClip->GotoAndStop(frameNum);
		}

		// update contention
		if (inContention != m_contention || forceUpdate)
		{
			CryLog("CHUD_PSL_CaptureBarImpl::UpdateCaptureBar() updating contention to %d", inContention);
			if (inContention)
			{
				newData.m_voBar1->GotoAndPlay("Flashing");
				newData.m_voBar2->GotoAndPlay("Flashing");
			}
			else
			{
				newData.m_voBar1->GotoAndPlay("On");
				newData.m_voBar2->GotoAndPlay("On");
			}
		}

		// update string
		if (m_currentStr.compare(inString) != 0 || forceUpdate)
		{
			CryLog("CHUD_PSL_CaptureBarImpl::UpdateCaptureBar() updating text to %s", inString);
			newData.m_voText->SetText(inString);
		}
	}

	m_currentBarType = inType;
	m_chargeAmount = inChargeAmount;
	m_contention = inContention;
	m_currentStr = inString;
	m_lastChargeBarFrameSet = frameNum;
}

void CHUD_PSL_CaptureBarImpl::Update(float frameTime)
{
	//CryWatch("barType=%d (%s); chargeAmount=%.2f; contention=%d; rootvisible=%d", m_currentBarType, m_currentBarType > eHPSCBT_None ? m_flashPaths[m_currentBarType] : "invalid", m_chargeAmount, m_contention, m_visible);

	if (m_currentBarType != m_newBarType ||
		  m_chargeAmount != m_newChargeAmount || 
			m_contention != m_newContention ||
			m_currentStr.compare(m_newStr) != 0)
	{
		UpdateCaptureBar(m_newBarType, m_newChargeAmount, m_newContention, m_newStr.c_str());
	}

#if CRY_WATCH_ENABLED
	if (g_pGameCVars->g_PS_debug)
	{
		int frame1 = -1;
		int frame2 = -1;

		if (m_currentBarType > eHPSCBT_None)
		{
			SBarTypeData &barData = m_barTypeDataArray[m_currentBarType];
			SFlashVarValue flashVarValue1 = SFlashVarValue::CreateUndefined();
			SFlashVarValue flashVarValue2 = SFlashVarValue::CreateUndefined();

			barData.m_voBar1->GetMember("_currentFrame", flashVarValue1);
			barData.m_voBar2->GetMember("_currentFrame", flashVarValue2);

			frame1 = static_cast<int>(flashVarValue1.GetDouble());
			frame2 = static_cast<int>(flashVarValue2.GetDouble());
		}

		CryWatch("Bar: Type=%d; amount=%.2f; contention=%d; str=%s; asset=%s: barframes %d & %d", m_currentBarType, m_chargeAmount, m_contention, m_currentStr.c_str(), m_pAsset->GetName(), frame1, frame2);
	}
#endif // CRY_WATCH_ENABLED
}

void CHUD_PSL_CaptureBarImpl::ManageCaptureBar(EHUDPowerStruggleCaptureBarType inType, float inChargeAmount, bool inContention, const char *inStr)
{
	m_newBarType = inType;
	m_newChargeAmount = inChargeAmount;
	m_newContention = inContention;
	m_newStr = inStr;
}

void CHUD_PSL_CaptureBarImpl::SetRootVisible(bool inVis)
{
	if (inVis != m_visible)
	{
		m_visible = inVis;
	}
}

CHUD_PSL_CaptureBar::CHUD_PSL_CaptureBar() :
	m_pAsset(NULL),
	m_visible(true),
	m_visibleSet(true)
{
}
	
CHUD_PSL_CaptureBar::~CHUD_PSL_CaptureBar()
{

}

void CHUD_PSL_CaptureBar::Init()
{
	const char *assetPath="HUD_PSLCaptureBarCGF";
	const char *rootFlashPath="HUD_PSLCaptureBar";
	m_pAsset = GetAsset(assetPath);
	CRY_ASSERT(m_pAsset);

	m_impl.Init(m_pAsset, rootFlashPath);
}

void CHUD_PSL_CaptureBar::PreDelete()
{
	m_impl.PreDelete();
}

void CHUD_PSL_CaptureBar::Update(float frameTime)
{
	m_impl.Update(frameTime);

	// m_impl may have updated its visibility. Reflect that in our cached m_visible and overal visibility of the hud asset now
	bool implVisible=m_impl.GetRootVisible();
	if (m_visible != implVisible)
	{
		m_visible=implVisible;
		SetVisible(implVisible);
	}
}

void CHUD_PSL_CaptureBar::SetVisible(const bool show)
{
	bool isVisible = show && m_visible;

	if (isVisible != m_visibleSet)
	{
		// overall visibility
		inherited::SetVisible(isVisible);
		m_visibleSet = isVisible;

#if 0
		if (m_pAsset)
		{
			m_pAsset->SetVisible(isVisible);
		}
		if (m_voRootClip)
		{
			m_voRootClip->SetVisible(isVisible);
		}
#endif
	}
}

void CHUD_PSL_CaptureBar::OnHUDEvent( const SHUDEvent& event )
{
	switch(event.eventType)
	{
		case eHUDEvent_OnPowerStruggle_ManageCaptureBar:
		{
			const EHUDPowerStruggleCaptureBarType requestedType = static_cast<EHUDPowerStruggleCaptureBarType>(event.GetData(0).GetInt());
			const float chargeAmount = event.GetData(1).GetFloat();
			const bool contention = event.GetData(2).GetBool();
			const char *str = static_cast<const char *>(event.GetData(3).GetPtr());

			m_impl.ManageCaptureBar(requestedType, chargeAmount, contention, str);
			break;
		}
	}
}
