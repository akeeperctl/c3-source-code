#include "StdAfx.h"
#include "HUD_Video3D.h"
#include "HUD/IHUDAsset.h"

//////////////////////////////////////////////////////////////////////////

IMPLEMENT_TYPE(CHUD_Video3D);


CHUD_Video3D::CHUD_Video3D()
: m_root(NULL)
, m_videoPath("")
, m_dirty(eDF_None)
{
}



CHUD_Video3D::~CHUD_Video3D()
{
}



void CHUD_Video3D::Init()
{
	IHUDAsset* pAsset = GetAsset("video");
	HUD_FLASHVAROBJ_REG( pAsset, "VideoLoader", m_root);
	SetVisible(false);
}



void CHUD_Video3D::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_root);
}



void CHUD_Video3D::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnShowVideoOnHUD:
		{
			const bool startPlay = event.GetData(1).GetBool();
			if(startPlay)
			{
				const char* videoPath = static_cast<const char*>(event.GetData(0).GetPtr());
				m_videoPath = videoPath;
				m_dirty |= eDF_Start;
			}
			else
			{
				m_videoPath.clear();
				m_dirty |= eDF_Stop;
			}
		}
		break;
	}
}



void CHUD_Video3D::OnFSCommand(const char* command, const char* param)
{
	if(!stricmp(command, "HUDVideoFinished") && !m_videoPath.compareNoCase(param))
	{
		Clear();
	}
}



void CHUD_Video3D::StateActivated(const bool active)
{
	SetVisible(active && !m_videoPath.empty());
}



void CHUD_Video3D::Update(float frameTime)
{
	if((m_dirty&eDF_Start)!=0)
	{
		m_root->SetMember("MoviePath", m_videoPath.c_str());
		m_root->Invoke0("Play");
		SetVisible(true);
	}

	if((m_dirty&eDF_Stop)!=0)
	{
		m_root->Invoke0("Stop");
		Clear();
	}

	m_dirty = eDF_None;
}



void CHUD_Video3D::Clear()
{
	m_videoPath.clear();
	SetVisible(false);
}

//////////////////////////////////////////////////////////////////////////