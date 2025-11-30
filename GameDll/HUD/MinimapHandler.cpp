#include "StdAfx.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDDefines.h"
#include "HUD/MinimapHandler.h"
#include <ILevelSystem.h>
#include <GameXmlParamReader.h>

#include "FrontEnd/FlashFrontEnd.h"
#include "DLCManager.h"

//////////////////////////////////////////////////////////////////////////


#define MAP_ZOOM_THRESHOLD 0.001f


CMinimapHandler::CMinimapHandler()
: m_path("")
, m_start(0.0f, 0.0f)
, m_end(0.0f, 0.0f)
, m_scale(1.0f)
, m_mapScale(512.0f)
, m_menuMapZoom(1.0f)
, m_targetMenuMapZoom(1.0f)
, m_currentMenuMapZoom(1.0f)
, m_fakeRotation(0.0f)
, m_valid(false)
, m_gfx(false)
, m_hasLevels(false)
{
}



bool CMinimapHandler::LoadMap(const bool loadLevels)
{
	CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashFrontEnd().get();
	bool isDLCLevel = ( g_pGame->GetDLCManager()->GetRequiredDLCsForLevel(pFrontEnd->GetLevelName()) )!= 0 ? true : false;
	return LoadMap(pFrontEnd->GetLevelXMLData(), pFrontEnd->GetLevelPath(), loadLevels, isDLCLevel );
}



bool CMinimapHandler::LoadMap(const XmlNodeRef paramNode, const char* path, const bool loadLevels, const bool isDLCMap)
{
	if(!paramNode)
		return false;

	IEntity* pEntity = gEnv->pEntitySystem->FindEntityByName("ThisIsNorth");
	if(pEntity)
	{
		const Vec3&	dir  = pEntity->GetForwardDir();
		m_fakeRotation = atan2f( -dir.x, dir.y );
	}

	CGameXmlParamReader paramReader(paramNode);

	const XmlNodeRef node = paramReader.FindFilteredChild("Minimap");

	if(node)
	{
		const char* fileName = node->getAttr("Filename");
		if(fileName == NULL || fileName[0] == '\0')
		{
			m_valid = false;
			return false;
		}

		node->getAttr("startX", m_start.x);
		node->getAttr("startY", m_start.y);
		node->getAttr("endX", m_end.x);
		node->getAttr("endY", m_end.y);
		node->getAttr("scale", m_scale);
		node->getAttr("mapScale", m_mapScale);
		node->getAttr("menuMapZoom", m_menuMapZoom);
		m_targetMenuMapZoom = m_menuMapZoom;
		m_currentMenuMapZoom = 1.0f;

		m_valid = ((m_end.x-m_start.x)>0.0f) && ((m_end.y-m_start.y)>0.0f) && (m_scale>0.0f);

		if(loadLevels)
		{
			CGameXmlParamReader nodeReader(node);

			const int levelCount = min(nodeReader.GetFilteredChildCount(), k_mapLevels);
			const int numberOfChildren = nodeReader.GetUnfilteredChildCount();
			m_hasLevels = levelCount > 0;
			for(int levelIdx = 0, childIdx = 0; (levelIdx < levelCount) && (childIdx < numberOfChildren); childIdx++)
			{
				const XmlNodeRef level = nodeReader.GetFilteredChildAt(childIdx);
				if (level)
				{
					const bool loaded = m_levels[levelIdx].LoadLevel(level, path, isDLCMap);
					m_hasLevels = m_hasLevels && loaded;
					levelIdx++;
				}

			}
		}
		else
		{
			m_hasLevels = false;
		}

		if (strstr (fileName, ".gfx"))
		{
			if( isDLCMap )
			{
				m_path.Format("%s/%s", path, fileName);
			}
			else
			{
				m_path.Format("/%s/%s", path, fileName);
			}
			m_gfx = true;
		}
		else
		{
			SetPathAndPreloadTexture(m_texture, m_path, path, fileName, isDLCMap);
			m_gfx = false;
		}

#ifndef _RELEASE
		if(!m_valid)
		{
					HUDWarning("[Minimap] Invalid minimap");
		}
#endif
		return true;
	}
	
	return false;
}

void CMinimapHandler::SetPathAndPreloadTexture(_smart_ptr<ITexture> &texture, TMinimapPath &outPath, const char* inPath, const char* filename, const bool isDLCMap)
{
	if( isDLCMap )
	{
		outPath.Format("img://%s/%s", inPath, filename);
	}
	else
	{
		outPath.Format("img://textures/%s/%s", inPath, filename);
	}

	outPath.replace(".tif", ".dds");
	texture = gEnv->pRenderer->EF_LoadTexture(&outPath.c_str()[6], (FT_DONT_STREAM | FT_DONT_RESIZE | FT_NOMIPS));
	texture->Release(); // correct for default ref count of 1
}

const float CMinimapHandler::GetScale() const
{
#if ENABLE_HUD_EXTRA_DEBUG
	const float overrideScale = g_pGame->GetHUD()->GetCVars()->hud_minimapOverrideScale;
	if(overrideScale > 0.0f)
	{
		return overrideScale;
	}
#endif
	return m_scale;
}

const float CMinimapHandler::GetMapScale() const
{
#if ENABLE_HUD_EXTRA_DEBUG
	const float overrideScale = g_pGame->GetHUD()->GetCVars()->hud_radarOverrideMapScale;
	if(overrideScale > 0.0f)
	{
		return overrideScale;
	}
#endif

	return m_mapScale;
}

void CMinimapHandler::ConvertToRelativePosition(const Vec3& clientPos, Vec2& outPos) const
{
	if(!m_valid)
	{
		outPos.set(0.0f, 0.0f);
		return;
	}

	outPos.x = (clientPos.x - m_start.x) / (m_end.x - m_start.x);
	outPos.y = 1.0f - ((clientPos.y - m_start.y) / (m_end.y - m_start.y));
}

void CMinimapHandler::ConvertFromRelativePosition(const Vec2& inPos, Vec3& outPos) const
{
	if(!m_valid)
	{
		outPos.Set(0.0f, 0.0f, 0.0f);
		return;
	}

	CRY_ASSERT(inPos.x >= 0.0f && inPos.x <= 1.0f);
	CRY_ASSERT(inPos.y >= 0.0f && inPos.y <= 1.0f);

	outPos.x = m_start.x + ((m_end.x - m_start.x) * inPos.x);
	outPos.y = m_start.y + ((m_end.y - m_start.y) * (1.0f - inPos.y));
	outPos.z = 0.0f;
}

void CMinimapHandler::SetPositionAndScale(IFlashVariableObject* m_map, const Vec2& playerPos, const float mapObjectSize)
{
	float zoomLevel = m_currentMenuMapZoom;
	IF_UNLIKELY(m_targetMenuMapZoom != m_currentMenuMapZoom)
	{
		zoomLevel = m_targetMenuMapZoom * 0.15f + m_currentMenuMapZoom * 0.85f;
		if(abs(zoomLevel-m_targetMenuMapZoom) < MAP_ZOOM_THRESHOLD)
		{
			zoomLevel = m_targetMenuMapZoom;
		}
	}
	const float overallMapSize = mapObjectSize * zoomLevel;
	const Vec2 playerPosOnMap = playerPos * overallMapSize;
	Vec2 topLeft = playerPosOnMap - Vec2(mapObjectSize * 0.5f, mapObjectSize * 0.5f);
	SFlashDisplayInfo info;

	topLeft.x = clamp_tpl(topLeft.x, 0.0f, overallMapSize-mapObjectSize);
	topLeft.y = clamp_tpl(topLeft.y, 0.0f, overallMapSize-mapObjectSize);

	info.SetX(-topLeft.x);
	info.SetY(-topLeft.y);
	info.SetXScale(100.0f*zoomLevel);
	info.SetYScale(100.0f*zoomLevel);
	m_map->SetDisplayInfo(info);
	m_currentMenuMapZoom = zoomLevel;
}

void CMinimapHandler::ZoomTo(const float zoomLevel)
{
	if(zoomLevel<1.0f)
	{
		m_targetMenuMapZoom = m_menuMapZoom;
	}
	else
	{
		m_targetMenuMapZoom = zoomLevel;
	}
}

//////////////////////////////////////////////////////////////////////////

CMinimapHandler::SMinimapLevel::SMinimapLevel()
: m_path("")
, m_min(0.0f)
, m_max(0.0f)
, m_blend(0.0f)
, m_alpha(-1.0f)
, m_valid(false)
{
}

bool CMinimapHandler::SMinimapLevel::LoadLevel(const XmlNodeRef paramNode, const char* path, const bool isDLCMap)
{
	const char* fileName = paramNode->getAttr("Filename");
	if(fileName != NULL && fileName[0])
	{
		CMinimapHandler::SetPathAndPreloadTexture(m_texture, m_path, path, fileName, isDLCMap);
	}

	paramNode->getAttr("min", m_min);
	paramNode->getAttr("max", m_max);
	paramNode->getAttr("blend", m_blend);

	const bool valid = (m_blend != 0.0f) && (m_path.length() > 0);
	m_valid = valid;
	return valid;
}

void CMinimapHandler::SMinimapLevel::SetAlpha(const CHUDCVars* hudCVars, const float z, IFlashVariableObject* m_map)
{
	if(m_valid)
	{
		const float alpha = GetAlpha(z);

		if(fabsf(m_alpha - alpha) > hudCVars->hud_minimapLevelsAlphaToUpdate)
		{
			m_alpha = alpha;

			SFlashDisplayInfo info;
			info.SetAlpha(alpha * 100.0f);
			m_map->SetDisplayInfo(info);
		}
	}
}

const float CMinimapHandler::SMinimapLevel::GetAlpha(const float z) const
{
	if(z < m_min - m_blend)
	{
		return 0.0f;
	}
	else if(z < m_min) //&& z >= m_min - m_blend
	{
		return 1.0f - ((m_min - z)/m_blend);
	}
	else if(z < m_max) //&& z >= m_min
	{
		return 1.0f;
	}
	else if(z < m_max + m_blend) //&& z >= m_max
	{
		return 1.0f - ((z - m_max)/m_blend);
	}

	return 0.0f;
}