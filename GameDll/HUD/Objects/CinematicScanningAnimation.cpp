#include "StdAfx.h"
#include "HUD/Objects/CinematicScanningAnimation.h"

#include "HUD/IHUDAsset.h"
#include "HUD/HUD.h"

#include "HUD/HUDUtils.h"

#include "GameXmlParamReader.h"
#include "IFlashPlayer.h"

//////////////////////////////////////////////////////////////////////////


CCinematicScanningAnimation::CCinematicScanningAnimation()
	: m_file("")
	, m_player(NULL)
	, m_timeStart(0.0f)
	, m_timeEnd(10.0f)
	, m_timer(0.0f)
	, m_pos(0)
{
}



CCinematicScanningAnimation::~CCinematicScanningAnimation()
{
}



bool CCinematicScanningAnimation::InitXML(const XmlNodeRef& animNode)
{
	CGameXmlParamReader reader(animNode);
	reader.ReadParamValue("position", m_pos);
	reader.ReadParamValue("start", m_timeStart);
	reader.ReadParamValue("stop", m_timeEnd);
	m_file = reader.ReadParamValue("file");

	return true;
}



void CCinematicScanningAnimation::InitFlash(IHUDAsset* pAsset)
{
	CryFixedStringT<32> hexagon;
	hexagon.Format("Design_Animation.Hexagon%d", m_pos);
	HUD_FLASHVAROBJ_REG(pAsset, hexagon.c_str(), m_player);
}



void CCinematicScanningAnimation::ClearFlash()
{
	Stop();
	HUD_FLASHOBJ_SAFERELEASE(m_player);
}



void CCinematicScanningAnimation::ResetTimer()
{
	Stop();
	m_timer = 0.0f;
}



void CCinematicScanningAnimation::Update(const float frameTime)
{
	const float timer = m_timer + frameTime;

	const bool enterStartAnimation = (m_timer<=m_timeStart) && (timer>m_timeStart);
	const bool stopAnimation = (m_timer<=m_timeEnd) && (timer>m_timeEnd);

	IF_UNLIKELY(enterStartAnimation)
	{
		Start();
	}
	IF_UNLIKELY(stopAnimation)
	{
		Stop();
	}

	m_timer = timer;
}



void CCinematicScanningAnimation::Start()
{
	if(m_player)
	{
		m_player->SetVisible(true);
		m_player->Invoke1("startContent", m_file.c_str());
	}
}



void CCinematicScanningAnimation::Stop()
{
	if(m_player)
	{
		m_player->SetVisible(false);
		m_player->Invoke0("stopContent");
	}
}


//////////////////////////////////////////////////////////////////////////


CCinematicScanningText::CCinematicScanningText()
: m_pTextArray(NULL)
, m_sourceText("")
{
}



CCinematicScanningText::~CCinematicScanningText()
{
}



bool CCinematicScanningText::InitXML(const XmlNodeRef& animNode)
{
	bool success = CCinematicScanningAnimation::InitXML(animNode);
	if(success)
	{
		CGameXmlParamReader reader(animNode);
		m_sourceText = reader.ReadParamValue("text");
	}
	return success;
}



void CCinematicScanningText::InitFlash(IHUDAsset* pAsset)
{
	CCinematicScanningAnimation::InitFlash(pAsset);
	CryFixedStringT<32> textarray;
	textarray.Format("Design_Animation.Hexagon%d.m_textData", m_pos);
	HUD_FLASHVAROBJ_REG(pAsset, textarray.c_str(), m_pTextArray);
}



void CCinematicScanningText::ClearFlash()
{
	CCinematicScanningAnimation::ClearFlash();
	HUD_FLASHOBJ_SAFERELEASE(m_pTextArray);
}



void CCinematicScanningText::Start()
{
	CCinematicScanningAnimation::Start();
	CryFixedWStringT<512> translatedText = CHUDUtils::LocalizeStringW(m_sourceText.c_str());

	IF_UNLIKELY(translatedText.empty())
	{
		return;
	}

	m_pTextArray->ClearElements();

	const size_t splitSize = 1;

	const wchar_t* split = L"\n";
	size_t separatorPos = 0;
	bool go = true;

	CryFixedWStringT<64> tmp;

	while(go)
	{
		size_t start = separatorPos;

		separatorPos = translatedText.find(split, start);

		if(separatorPos == CryFixedWStringT<512>::npos)
		{
			separatorPos = translatedText.length();
		}

		if(separatorPos > start)
		{
			tmp = translatedText.substr(start, separatorPos - start).c_str();
			m_pTextArray->PushBack(SFlashVarValue(tmp.c_str()));
			separatorPos += splitSize;
		}
		else
		{
			go = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////


CCinematicScanningVideo::CCinematicScanningVideo()
	: m_sourcePath("")
{
}



CCinematicScanningVideo::~CCinematicScanningVideo()
{
}



bool CCinematicScanningVideo::InitXML(const XmlNodeRef& animNode)
{
	bool success = CCinematicScanningAnimation::InitXML(animNode);
	if(success)
	{
		CGameXmlParamReader reader(animNode);
		m_sourcePath = reader.ReadParamValue("video");
	}
	return success;
}



void CCinematicScanningVideo::Start()
{
	m_player->SetMember("AssetPath", m_sourcePath.c_str());
	CCinematicScanningAnimation::Start();
}


//////////////////////////////////////////////////////////////////////////
