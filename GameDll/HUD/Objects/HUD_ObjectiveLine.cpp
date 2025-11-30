#include "StdAfx.h"
#include "HUD_ObjectiveLine.h"

#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDTypes.h"

#include "Utility/CryWatch.h"

IMPLEMENT_TYPE(CHUD_ObjectiveLine);

//////////////////////////////////////////////////////////////////////////


void CHUD_ObjectiveLine::CLine::HardReset()
{
	m_isUsed = false;
	m_object = NULL;
	m_stretch = NULL;
	m_source = 0;
	m_destination = 0;
	m_maxTime = 1.0f;
	m_length = 0.0f;
}



void CHUD_ObjectiveLine::CLine::SoftReset()
{
	m_isUsed = false;
	m_source = 0;
	m_destination = 0;
	m_maxTime = 1.0f;
	m_length = 0.0f;
	m_object->SetVisible(false);
}



void CHUD_ObjectiveLine::CLine::Update(const float frameTime, const Vec2& assetSize, const Vec2& offset)
{
	const float time = min(m_curTime + frameTime, m_maxTime);

	IEntity* pSource = gEnv->pEntitySystem->GetEntity(m_source);
	IEntity* pDestination = gEnv->pEntitySystem->GetEntity(m_destination);

	if(pSource && pDestination)
	{
		Vec3 sourceWorldPos = pSource->GetPos();
		Vec3 destinationWorldPos = pDestination->GetPos();

		const bool sourceIsInFront = CHUDUtils::IsInFront(sourceWorldPos);
		const bool destinationIsInFront = CHUDUtils::IsInFront(destinationWorldPos);

		if(sourceIsInFront || destinationIsInFront)
		{
			if(!sourceIsInFront)
			{
				CHUDUtils::ClampToFront(sourceWorldPos, destinationWorldPos);
			}
			else if(!destinationIsInFront)
			{
				CHUDUtils::ClampToFront(destinationWorldPos, sourceWorldPos);
			}

			Vec3 screenPos;
			gEnv->pRenderer->ProjectToScreen(sourceWorldPos.x,sourceWorldPos.y, sourceWorldPos.z,&screenPos.x,&screenPos.y,&screenPos.z);
			Vec2 sourcePos(screenPos.x, screenPos.y);

			gEnv->pRenderer->ProjectToScreen(destinationWorldPos.x,destinationWorldPos.y,destinationWorldPos.z,&screenPos.x,&screenPos.y,&screenPos.z);
			Vec2 destinationPos(screenPos.x, screenPos.y);

			Vec2 convertedSourcePos((sourcePos.x*0.01f) * (assetSize.x-offset.x) + (offset.x*0.5f), (sourcePos.y*0.01f) * (assetSize.y-offset.y) + (offset.y*0.5f));
			Vec2 convertedDestinationPos((destinationPos.x * 0.01f) * (assetSize.x-offset.x) + (offset.x*0.5f), (destinationPos.y * 0.01f) * (assetSize.y-offset.y) + (offset.y*0.5f));

			Vec2 dir = convertedDestinationPos - convertedSourcePos;

			const float rotation = atan2_tpl(dir.x, dir.y);
			const float distance = dir.GetLength();
			const float ratio = (m_maxTime>FLT_EPSILON) ? time * __fres(m_maxTime) : 1.0f;
			const float length = min(distance, distance*ratio);



			SFlashDisplayInfo info;
			info.SetX(convertedSourcePos.x);
			info.SetY(convertedSourcePos.y);
			info.SetRotation(RAD2DEG(-rotation));
			m_object->SetDisplayInfo(info);

			info.Clear();
			info.SetYScale(length);
			m_stretch->SetDisplayInfo(info);
			m_object->SetVisible(true);

#ifndef _RELEASE
			CryWatch("Pos1: %f\t%f", convertedSourcePos.x, convertedSourcePos.y);
			CryWatch("Pos2: %f\t%f", convertedDestinationPos.x, convertedDestinationPos.y);
			CryWatch("Time: %f", time);
#endif
		}
		else
		{
			m_object->SetVisible(false);
		}
	}
	m_curTime = time;
}



void CHUD_ObjectiveLine::CLine::Set(const EntityId source, const EntityId destination, const float time)
{
	m_isUsed = true;
	m_source = source;
	m_destination = destination;
	m_maxTime = time;
	m_curTime = 0;
	m_length = 0.0f;
}



bool CHUD_ObjectiveLine::CLine::IsUsed() const
{
	return m_isUsed;
}



bool CHUD_ObjectiveLine::CLine::IsEqual(const EntityId source, const EntityId destination) const
{
	return m_source==source && m_destination==destination;
}


//////////////////////////////////////////////////////////////////////////


CHUD_ObjectiveLine::CHUD_ObjectiveLine()
	: m_assetSize(1280.0f, 720.0f)
	, m_offset(0.0f, 0.0f)
{
}



CHUD_ObjectiveLine::~CHUD_ObjectiveLine()
{
}



void CHUD_ObjectiveLine::Init() 
{
	IHUDAsset* pAsset = GetAsset("lines");
	CryFixedStringT<32> temp;
	for(int i=0; i<MAX_OBJECTIVE_LINES; ++i)
	{
		temp.Format("ObjectiveLines.Line%d", i);
		HUD_FLASHVAROBJ_REG(pAsset, temp.c_str(), m_lines[i].m_object);
		temp.Format("ObjectiveLines.Line%d.Stretch", i);
		HUD_FLASHVAROBJ_REG(pAsset, temp.c_str(), m_lines[i].m_stretch);
		m_lines[i].SoftReset();
	}
	UpdateResolutionData();
}



void CHUD_ObjectiveLine::PreDelete() 
{
	for(int i=0; i<MAX_OBJECTIVE_LINES; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_lines[i].m_object);
		HUD_FLASHOBJ_SAFERELEASE(m_lines[i].m_stretch);
	}
}



void CHUD_ObjectiveLine::Update(float frameTime)
{
	for(int i=0; i<MAX_OBJECTIVE_LINES; ++i)
	{
		if(m_lines[i].IsUsed())
		{
			m_lines[i].Update(frameTime, m_assetSize, m_offset);
		}
	}
}



void CHUD_ObjectiveLine::OnHUDEvent(const SHUDEvent& event) 
{
	bool added = false;

	switch( event.eventType )
	{
	case eHUDEvent_OnDrawLine:
		{
			const EObjectiveLineDrawMode lineDrawMode = (const EObjectiveLineDrawMode)event.GetData(0).GetInt();
			const float time = event.GetData(1).GetFloat();

			switch (lineDrawMode)
			{
			case eObjectiveLineDrawMode_EntityToEntity:
				{
					const EntityId sourceEntity = (EntityId)event.GetData(2).GetInt();
					const EntityId destinationEntity = (EntityId)event.GetData(3).GetInt();
					for(int i=0; i<MAX_OBJECTIVE_LINES; ++i)
					{
						if(!m_lines[i].IsUsed())
						{
							m_lines[i].Set(sourceEntity, destinationEntity, time);
							added = true;
							break;
						}
					}
				}
				break;
			case eObjectiveLineDrawMode_UIToEntity:
				{
					const Vec2* p2DUIPos = (const Vec2*)event.GetData(2).GetPtr();
					CRY_ASSERT(p2DUIPos != NULL);
					const EntityId destinationEntity = (EntityId)event.GetData(3).GetInt();
					//const float time = event.GetData(2).GetFloat();
					for(int i=0; i<MAX_OBJECTIVE_LINES; ++i)
					{
						if(!m_lines[i].IsUsed())
						{
							//m_lines[i].Set(sourceEntity, destinationEntity, time);
							added = true;
							break;
						}
					}
				}
				break;
			}

			if(!added)
			{
				CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_ObjectiveLine: no available line found, time to increase the maximum number of lines (currently %d)", MAX_OBJECTIVE_LINES);
			}
		}
		break;
	case eHUDEvent_OnRemoveLine:
		{
			const EntityId sourceEntity = (EntityId)event.GetData(0).GetInt();
			const EntityId destinationEntity = (EntityId)event.GetData(1).GetInt();
			for(int i=0; i<MAX_OBJECTIVE_LINES; ++i)
			{
				if(m_lines[i].IsUsed() && m_lines[i].IsEqual(sourceEntity, destinationEntity))
				{
					m_lines[i].SoftReset();
				}
			}
		}
		break;
	case eHUDEvent_OnRemoveAllLines:
		{
			for(int i=0; i<MAX_OBJECTIVE_LINES; ++i)
			{
				if(m_lines[i].IsUsed())
				{
					m_lines[i].SoftReset();
				}
			}
		}
		break;
	case eHUDEvent_OnResolutionChange:
		{
			UpdateResolutionData();
		}
		break;
	}
}



void CHUD_ObjectiveLine::UpdateResolutionData()
{
	if(gEnv->pRenderer)
	{
		IHUDAsset* pRadar = GetAsset("lines");
		if(pRadar)
		{
			const float assetWidth = (float)pRadar->GetWidth();
			const float assetHeight = (float)pRadar->GetHeight();
			const float renderWidth = (float)gEnv->pRenderer->GetWidth();
			const float renderHeight = (float)gEnv->pRenderer->GetHeight();

			const float visibleAssetWidth = fabs(renderHeight)>FLT_EPSILON ? renderWidth * __fres(renderHeight) * assetHeight : 0.0f;
			m_offset.x = assetWidth - visibleAssetWidth;
			m_offset.y = 0.0f;


			m_assetSize.x = assetWidth;
			m_assetSize.y = assetHeight;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
