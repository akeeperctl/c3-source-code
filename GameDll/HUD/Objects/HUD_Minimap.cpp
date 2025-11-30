#include "StdAfx.h"
#include "HUD/Objects/HUD_Minimap.h"

#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "Utility/CryWatch.h"

#if defined ORBIS || defined __ANDROID__
const int CMinimapHandler::k_mapLevels;
#endif

CHUD_Minimap::CHUD_Minimap()
: m_rootObject(NULL)
, m_mapObject(NULL)
, m_map(NULL)
, m_position(0.0f, 0.0f)
, m_offset(117.5f, -73.95f)
, m_rotation(0.0f)
, m_clientPosZ(0.0f)
{
	memset(m_mapLevel, 0, sizeof(m_mapLevel));
}



CHUD_Minimap::~CHUD_Minimap()
{
}



void CHUD_Minimap::Init()
{
	IHUDAsset* pAsset = GetAsset("minimap");
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Radar", m_rootObject);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Radar.MapExternal", m_mapObject);
	if(gEnv->bMultiplayer)
	{
		string tmpPath;
		for(int i = 0; i < CMinimapHandler::k_mapLevels; i++)
		{
			tmpPath.Format("Root_Radar.MapExternal.Map%d", i + 1);
			HUD_FLASHVAROBJ_REG(pAsset, tmpPath.c_str(), m_mapLevel[i]);
		}
	}

	IFlashVariableObject* player = NULL;
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Radar.Player", player);
	SFlashDisplayInfo info;
	player->GetDisplayInfo(info);
	m_offset.x = info.GetX();
	m_offset.y = info.GetY();
	HUD_FLASHOBJ_SAFERELEASE(player);
}



void CHUD_Minimap::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_rootObject);
	HUD_FLASHOBJ_SAFERELEASE(m_mapObject);
	HUD_FLASHOBJ_SAFERELEASE(m_map);
	if(gEnv->bMultiplayer)
	{
		for(int i = 0; i < CMinimapHandler::k_mapLevels; i++)
		{
			HUD_FLASHOBJ_SAFERELEASE(m_mapLevel[i]);
		}
	}
	m_objectives.clear();
}



void CHUD_Minimap::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_RadarRotation:
		{
			SetRotation(event.GetData(0).GetFloat());
		}
		break;
	case eHUDEvent_LoadMinimap:
		{
			if(m_minimap.LoadMap(true))
			{
				if(m_minimap.HasLevels())
				{
					string tmp;
					for(int i = 0; i < CMinimapHandler::k_mapLevels; i++)
					{
						const CMinimapHandler::SMinimapLevel& level = m_minimap.GetLevel(i);
						if(level.m_valid)
						{
							m_mapLevel[i]->SetVisible(true);
							tmp.Format("loadMinimap%d", i + 1);
							m_rootObject->Invoke1(tmp.c_str(), level.m_path.c_str());
						}
						else
						{
							m_mapLevel[i]->SetVisible(false);
						}
					}
				}
				else
				{
					m_rootObject->Invoke1("loadMinimap", m_minimap.GetPath());
					//hide layers 1 and 2 as setting the alpha for the radar can make the visible (which happens when you're flash-banged
					for(int i = 1; i < CMinimapHandler::k_mapLevels; i++)
					{
						if(m_mapLevel[i])
						{
							m_mapLevel[i]->SetVisible(false);
						}
					}
				}

				if(IMaterial* pMaterial = gEnv->p3DEngine->GetMaterialManager()->FindMaterial("objects/hud/hud.mtl"))
				{
					if(IFlashPlayer* pPlayer = CHUDUtils::GetFlashPlayerFromMaterialIncludingSubMaterials(pMaterial, true))
					{
						//force the minimap loading
						pPlayer->Advance(0.0f);

						pPlayer->Release();
					}
				}
				HUD_FLASHVAROBJ_REG(GetAsset("minimap"), "Root_Radar.MapExternal.Map", m_map);
			}
		}
		break;
	case eHUDEvent_OnUpdateMinimap:
		{
			IFlashVariableObject* player = NULL;
			HUD_FLASHVAROBJ_REG(GetAsset("minimap"), "Root_Radar.Player", player);
			SFlashDisplayInfo info;
			player->GetDisplayInfo(info);
			m_offset.x = info.GetX();
			m_offset.y = info.GetY();
			HUD_FLASHOBJ_SAFERELEASE(player);
			m_dirty |= EDF_All;
		}
		break;
	case eHUDEvent_OnObjectiveChanged:
		{
			ObjectiveChanged(static_cast<const CHUDMissionObjective*>(event.GetData(0).GetPtr()), event.GetData(1).GetBool());
		}
		break;
	}
}



void CHUD_Minimap::Update(float frameTime)
{
	if(!m_minimap.IsValid())
		return;

	const Vec3& clientPos = CHUDUtils::GetClientPos();
	Vec2 relClientPos;

	m_minimap.ConvertToRelativePosition(clientPos, relClientPos);

	if(	fabs(m_position.x-relClientPos.x) >= FLT_EPSILON ||
			fabs(m_position.y-relClientPos.y) >= FLT_EPSILON ||
			(m_dirty & eDF_Rotation))
	{
		m_position = relClientPos;
		CalculateAndSet(relClientPos, m_rotation, m_minimap.GetScale());
	}

	if(m_dirty & eDF_Objectives && m_map)
	{
		CryFixedStringT<64> tmp("");
		const size_t num = m_objectives.size();
		for(size_t i=0; i<num; ++i)
		{
			const CHUDMissionObjective* pObjective = m_objectives[i];
			const bool isActivated = pObjective->GetStatus()==CHUDMissionObjective::ACTIVATED;
			tmp = pObjective->GetID();
			const size_t sep = tmp.rfind('.');
			const char* id = tmp.substr( (sep!=CryFixedStringT<64>::npos) ? sep+1 : 0, tmp.length() );
			SFlashVarValue args[2] = { id, isActivated };
			m_map->Invoke("setMissionObjective", args, 2);
		}
		m_objectives.clear();
	}

	m_dirty = eDF_None;

	if(m_minimap.HasLevels())
	{
		const CHUDCVars* hudCVars = g_pGame->GetHUD()->GetCVars();
		if(hudCVars->hud_minimapLevelsEnable)
		{
			UpdateLevels(hudCVars, clientPos.z);
		}
	}
}

void CHUD_Minimap::UpdateLevels(const CHUDCVars* hudCVars, const float z)
{
#ifndef _RELEASE
	if(hudCVars->hud_minimapLevelsDebug)
	{
		for(int i = 0; i < CMinimapHandler::k_mapLevels; i++)
		{
			CMinimapHandler::SMinimapLevel& level = m_minimap.GetLevel(i);
			if(level.m_valid)
			{
				CryWatch("%s", level.m_path.c_str());
				CryWatch("\t%2f. - %.2f (%.2f)", level.m_min, level.m_max, level.m_blend);
				CryWatch("\tAlpha %.2f", level.GetAlpha(z));
			}
		}
	}
#endif

	if(fabsf(m_clientPosZ - z) > hudCVars->hud_minimapLevelsZToUpdate)
	{
		m_clientPosZ = z;
		for(int i = 0; i < CMinimapHandler::k_mapLevels; i++)
		{
			CMinimapHandler::SMinimapLevel& level = m_minimap.GetLevel(i);
			level.SetAlpha(hudCVars, z, m_mapLevel[i]);
		}
	}
}


void CHUD_Minimap::CalculateAndSet(const Vec2& relClientPos, float rotation, float scale)
{
	const float shiftX = relClientPos.x * 512.0f * scale;
	const float shiftY = relClientPos.y * 512.0f * scale;

	SFlashDisplayInfo info;

	rotation = rotation;
	info.SetRotation(rotation);

	rotation = DEG2RAD(rotation);

	float x = (shiftX * cosf(rotation)) - (shiftY * sinf(rotation));
	float y = (shiftY * cosf(rotation)) + (shiftX * sinf(rotation));

	info.SetX(-x+m_offset.x);
	info.SetY(-y+m_offset.y);

	info.SetXScale(scale * 100.0f);
	info.SetYScale(scale * 100.0f);

	m_mapObject->SetDisplayInfo(info);
}



void CHUD_Minimap::SetRotation(const float rotation)
{
	if(fabs(m_rotation - rotation) >= FLT_EPSILON)
	{
		m_rotation = rotation;
		m_dirty |= eDF_Rotation;
	}
}



void CHUD_Minimap::ObjectiveChanged(const CHUDMissionObjective* pObjective, const bool isSilent)
{
	if(!pObjective)
		return;

	stl::push_back_unique(m_objectives, pObjective);
	m_dirty |= eDF_Objectives;
}



//////////////////////////////////////////////////////////////////////////