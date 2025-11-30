#include "StdAfx.h"
#include "HUD/Objects/HUD_VTOL.h"

#include "HUD/IHUDAsset.h"
#include "HUD/HUDTypes.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDDefines.h"

IMPLEMENT_TYPE(CHUD_VTOL);


//////////////////////////////////////////////////////////////////////////


CHUD_VTOL::CHUD_VTOL()
: m_flashAsset(NULL)
, m_rollDisplay(NULL)
, m_pitchDisplay(NULL)
, m_highlightDisplay(NULL)
, m_lockedDisplay(NULL)
, m_speedDisplay(NULL)
, m_highlightEntity(0)
, m_pitch(0.0f)
, m_roll(0.0f)
, m_speed(0.0f)
, m_dirty(eDF_None)
, m_updateFlags(0)
{
	for(int i=0; i<MAX_VTOL_ICONS; ++i)
	{
		m_icons[i] = NULL;
	}

	m_targets.reserve(MAX_VTOL_ICONS);
	m_addEntities.reserve(MAX_VTOL_ICONS);
	m_removeEntities.reserve(MAX_VTOL_ICONS);
}



CHUD_VTOL::~CHUD_VTOL()
{
	m_flashAsset = NULL;
}



void CHUD_VTOL::Init()
{
	IHUDAsset* pAsset = GetAsset("vtol_hud");

	if(pAsset->IsLoaded())
	{
		m_flashAsset = pAsset;

		CryFixedStringT<32> temp;
		for(int i=0; i<MAX_VTOL_ICONS; ++i)
		{
			temp.Format("Icons.I%d", i);
			IFlashVariableObject* pIcon = NULL;
			HUD_FLASHVAROBJ_REG(pAsset, temp.c_str(), pIcon);
			m_icons[i] = pIcon;
			pIcon->SetVisible(false);
		}

		HUD_FLASHVAROBJ_REG(pAsset, "Root.Pitch", m_pitchDisplay);
		HUD_FLASHVAROBJ_REG(pAsset, "Root.Roll", m_rollDisplay);

		HUD_FLASHVAROBJ_REG(pAsset, "Icons.Highlight", m_highlightDisplay);
		m_highlightDisplay->SetVisible(false);

		HUD_FLASHVAROBJ_REG(pAsset, "Root.TargetLocked", m_lockedDisplay);
		m_lockedDisplay->SetVisible(false);

		HUD_FLASHVAROBJ_REG(pAsset, "Root.Speed", m_speedDisplay);
		m_speedDisplay->SetText("0");

		IFlashPlayer* pFlashPlayer = pAsset->GetFlashPlayer();
		if(pFlashPlayer)
		{
			pFlashPlayer->StereoEnforceFixedProjectionDepth(true);
			pFlashPlayer->StereoSetCustomMaxParallax(MAX_STEREO_PARALAX);
		}
	}

	UpdateResolutionData();
}



void CHUD_VTOL::PreDelete()
{
	for(int i=0; i<MAX_VTOL_ICONS; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_icons[i]);
	}
	HUD_FLASHOBJ_SAFERELEASE(m_pitchDisplay);
	HUD_FLASHOBJ_SAFERELEASE(m_rollDisplay);
	HUD_FLASHOBJ_SAFERELEASE(m_highlightDisplay);
	HUD_FLASHOBJ_SAFERELEASE(m_lockedDisplay);
	HUD_FLASHOBJ_SAFERELEASE(m_speedDisplay);

	m_flashAsset = NULL;
}



void CHUD_VTOL::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnResolutionChange:
		{
			UpdateResolutionData();
		}
		break;
		case eHUDEvent_CinematicVTOLUpdate:
		{
			UpdateValues((unsigned int)event.GetData(0).GetInt(), event.GetData(1).GetFloat(), event.GetData(2).GetFloat(), event.GetData(3).GetFloat(), (EntityId)event.GetData(4).GetInt(), (EntityId)event.GetData(5).GetInt(), (EntityId)event.GetData(6).GetInt(), (EntityId)event.GetData(7).GetInt());
		}
		break;
	}
}
 


void CHUD_VTOL::Update(float frameTime)
{
	if(!m_flashAsset)
	{
		return;
	}

	if(m_updateFlags != 0)
	{
		SFlashDisplayInfo info;
		if((m_updateFlags&eVTOLFlag_Pitch) != 0)
		{
			info.SetY(m_pitch);
			m_pitchDisplay->SetDisplayInfo(info);
		}

		if((m_updateFlags&eVTOLFlag_Roll) != 0)
		{
			info.Clear();
			info.SetRotation(m_roll);
			m_rollDisplay->SetDisplayInfo(info);
		}

		if((m_updateFlags&eVTOLFlag_Speed) != 0)
		{
			CryFixedStringT<8> speed;
			speed.Format("%2.0f", m_speed);
			m_speedDisplay->SetText(speed.c_str());
		}

		if((m_updateFlags&eVTOLFlag_AddIcon) != 0)
		{
			TTargetEntities::const_iterator it = m_addEntities.begin();
			TTargetEntities::const_iterator end = m_addEntities.end();
			for(; it!=end; ++it)
			{
				stl::push_back_unique(m_targets, *it);
			}
		}

		if((m_updateFlags&eVTOLFlag_RemoveIcon) != 0)
		{
			TTargetEntities::const_iterator it = m_removeEntities.begin();
			TTargetEntities::const_iterator end = m_removeEntities.end();
			for(; it!=end; ++it)
			{
				stl::find_and_erase(m_targets, *it);
			}
		}

		if((m_updateFlags&eVTOLFlag_HighlightIcon) != 0 || (m_updateFlags&eVTOLFlag_RemoveHighlightIcon) != 0)
		{
			const bool highlightVisible = m_highlightEntity!=0;
			m_highlightDisplay->SetVisible(highlightVisible);
			m_lockedDisplay->SetVisible(highlightVisible);
			if(highlightVisible)
			{
				m_highlightDisplay->GotoAndPlay(2);
			}
			else
			{
				m_highlightDisplay->GotoAndStop(1);
			}
		}

		m_updateFlags = 0;
	}


	int runIcon = 0;

	TTargetEntities::iterator it = m_targets.begin();
	TTargetEntities::iterator end = m_targets.end();
	for(; it!=end; ++it)
	{
		const EntityId entityId = (*it);
		if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId))
		{
			AddIcon(pEntity, runIcon, m_highlightEntity==entityId);
		}
	}

	for(int i=runIcon; i<MAX_VTOL_ICONS; ++i)
	{
		m_icons[i]->SetVisible(false);
	}

	if(m_flashAsset)
	{
		m_flashAsset->Update(frameTime);
	}

	m_dirty = eDF_None;
}



void CHUD_VTOL::Draw()
{
	if(m_flashAsset)
	{
		m_flashAsset->Draw();
	}
}



void CHUD_VTOL::StateActivated(const bool active)
{
	if(active)
	{
		IHUDAsset* pAsset = GetAsset("vtol_hud");
		if (pAsset && !pAsset->IsLoaded())
		{
			pAsset->LoadOnDemand();
			Init();
		}
	}
	else
	{
		IHUDAsset* pAsset = GetAsset("vtol_hud");
		if (pAsset && pAsset->IsLoaded() && pAsset->IsLoadableOnDemand())
		{
			PreDelete();
			pAsset->UnloadOnDemand();
		}
	}
}



void CHUD_VTOL::UpdateResolutionData()
{
	if(gEnv->pRenderer)
	{
		IHUDAsset* pAsset = GetAsset("vtol_hud");
		if(pAsset)
		{
			const float assetWidth = (float)pAsset->GetWidth();
			const float assetHeight = (float)pAsset->GetHeight();
			const float renderWidth = (float)gEnv->pRenderer->GetWidth();
			const float renderHeight = (float)gEnv->pRenderer->GetHeight();

			const float visibleAssetWidth = fabs(renderHeight)>FLT_EPSILON ? renderWidth * __fres(renderHeight) * assetHeight : 0.0f;
			m_xOffset = assetWidth - visibleAssetWidth;

			m_assetSize.x = assetWidth;
			m_assetSize.y = assetHeight;
			m_renderSize.x = renderWidth;
			m_renderSize.y = renderHeight;
		}
	}
}



void CHUD_VTOL::UpdateValues(	const unsigned int flags
														, const float pitch
														, const float roll
														, const float speed
														, const EntityId addTarget
														, const EntityId removeTarget
														, const EntityId highlightTarget
														, const EntityId removeHighlightTarget)
{
	if((flags&eVTOLFlag_Pitch) != 0)
	{
		m_pitch = pitch;
	}

	if((flags&eVTOLFlag_Roll) != 0)
	{
		m_roll = roll;
	}

	if((flags&eVTOLFlag_Speed) != 0)
	{
		m_speed = speed;
	}

	if((flags&eVTOLFlag_AddIcon) != 0)
	{
		stl::find_and_erase(m_removeEntities, addTarget);
		stl::push_back_unique(m_addEntities, addTarget);
	}

	if((flags&eVTOLFlag_RemoveIcon) != 0)
	{
		stl::find_and_erase(m_addEntities, removeTarget);
		stl::push_back_unique(m_removeEntities, removeTarget);
	}

	if((flags&eVTOLFlag_HighlightIcon) != 0)
	{
		m_highlightEntity = highlightTarget;
		m_dirty |= eDF_Highlight;
	}

	if((flags&eVTOLFlag_RemoveHighlightIcon) != 0)
	{
		if(m_highlightEntity == removeHighlightTarget)
		{
			m_highlightEntity = 0;
		}
		m_dirty |= eDF_Highlight;
	}

	m_updateFlags |= flags;
}



void CHUD_VTOL::AddIcon(IEntity* pEntity, int& inOutRunIcon, const bool isHighlightTarget)
{
	assert(pEntity);

	Vec3 entityPos = pEntity->GetPos();
	
	IEntity* pParent = pEntity->GetParent();
	while(pParent)
	{
		entityPos += pParent->GetPos();
		pParent = pParent->GetParent();
	}
	Vec3 newScreenPos;
	gEnv->pRenderer->ProjectToScreen(entityPos.x,entityPos.y,entityPos.z,&newScreenPos.x,&newScreenPos.y,&newScreenPos.z);
	newScreenPos.z = 0.0f;

	const bool isInFront = CHUDUtils::IsInFront(entityPos);

	Vec2 convertedCoords(((newScreenPos.x-50.0f) * 0.01f) * (m_assetSize.x-m_xOffset), ((newScreenPos.y-50.0f) * 0.01f) * m_assetSize.y);

	const bool wasClamped =	CHUDUtils::ClampToScreen(newScreenPos, isInFront);

	if(inOutRunIcon<MAX_VTOL_ICONS)
	{
		SFlashDisplayInfo info;

		info.SetX(convertedCoords.x);
		info.SetY(convertedCoords.y);

		const Vec2 center(50.0f, 50.0f);
		float rot = atan2_tpl(convertedCoords.x, convertedCoords.y);

		if(wasClamped)
		{
			info.SetRotation(180.0f + RAD2DEG(-rot));
		}
		else
		{
			info.SetRotation(0);
		}

		IFlashVariableObject* pIcon = isHighlightTarget ? m_highlightDisplay : m_icons[inOutRunIcon];
		if(pIcon)
		{
			pIcon->SetVisible(true);
			pIcon->SetDisplayInfo(info);
		}

		SFlashDisplayInfo rangeInfo;
		rangeInfo.SetRotation(-(180.0f + RAD2DEG(-rot)));

		if(!isHighlightTarget)
		{
			++inOutRunIcon;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
