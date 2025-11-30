/************************************************************************/
/* New damage indicator UI element, Tim Furnish, 2009  									*/
/************************************************************************/

#include "StdAfx.h"
#include "UINewDamageIndicator.h"

#include "PerkDbgDisplay.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/UIElementManager.h"

#include "Graphics/2DRenderUtils.h"
#include "Utility/CryWatch.h"
#include "IWorldQuery.h"
#include "GameRules.h"

#include "Player.h"

#include <GameXmlParamReader.h>

//--------------------------------------------------------------------------------
CUINewDamageIndicator::CUINewDamageIndicator()
{
	m_numDamageSegmentsToDisplay = 0;
	m_drawNonDirectionalDamage = false;
	m_preventDirectionalDamage = false;
	m_maxNonDirectionalAlphaWhenTakingDirectionalDamage = 0.5f;
	m_filteredMaxAlpha = 0.f;

	CHUDEventDispatcher::AddHUDEventListener(this, "OnShowHitIndicator");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnShowHitIndicatorPlayerUpdated");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnShowHitIndicatorBothUpdated");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnBlind");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnEndBlind");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnSpawn");
}

//--------------------------------------------------------------------------------
CUINewDamageIndicator::~CUINewDamageIndicator()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
	ClearAllDamageIndicators();
}

//--------------------------------------------------------------------------------
void CUINewDamageIndicator::Initialize( const XmlNodeRef xmlElement, IHUDUIElement* parent )
{
	CUIElementManager * mgr = g_pGame->GetHUD()->GetElementManager();
	CUIElement::Initialize(xmlElement, parent);

	const char * textureName = xmlElement->getAttr("texture");
	assert (textureName);
	ITexture * texture = mgr->GetTexture(textureName);
	assert (texture);
	m_segmentTextureId = texture->GetTextureID();

	const char * nonDirTextureName = xmlElement->getAttr("nonDirectionalTexture");
	assert (nonDirTextureName);
	ITexture * nonDirTexture = mgr->GetTexture(nonDirTextureName);
	assert (nonDirTexture);
	m_nonDirectionalTextureId = nonDirTexture->GetTextureID();

	m_colour.Read(xmlElement);
	
	CGameXmlParamReader xmlElementRader(xmlElement);

	const int childCount = xmlElementRader.GetUnfilteredChildCount();
	CryFixedStringT<15> colorTagName("targeted_color");

	for(int i=0; i < childCount; ++i)
	{
		XmlNodeRef child = xmlElementRader.GetFilteredChildAt(i);

		if ((child != NULL) && (colorTagName.compare(child->getTag()) == 0))
		{
			m_colourNotDamage.Read(child);
		}
	}

#if IS_HUD_DEV
	CryLog ("[HUD] Creating new damage indicator... segmentTexture='%s' (ID=%d) nonDirectionalTexture='%s' (ID=%d)", textureName, m_segmentTextureId, nonDirTextureName, m_nonDirectionalTextureId);
#endif //IS_HUD_DEV
}

//--------------------------------------------------------------------------------
void CUINewDamageIndicator::ClearAllDamageIndicators( void )
{
	m_numDamageSegmentsToDisplay = 0;
	m_drawNonDirectionalDamage = false;
}

//--------------------------------------------------------------------------------
void CUINewDamageIndicator::Update(float frameTime)
{

	IActor * pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
	if (pClientActor)
	{
		Vec3 clientPos = pClientActor->GetEntity()->GetWorldPos();

		for (int i = 0; i < m_numDamageSegmentsToDisplay; ++ i)
		{
			if (m_segments[i].m_type == eDIST_PlayerUpdated)
			{
				Vec3 dir = clientPos - m_segments[i].m_originPos;
				if (dir.GetLengthSquared2D() > 0.01f)
				{
					m_segments[i].m_angleRadians = atan2_tpl(dir.x, dir.y);
				}
			}
			else if (m_segments[i].m_type == eDIST_BothUpdated)
			{
				IActor * pOriginActor = m_segments[i].m_originActor;
				if (!pOriginActor->IsPlayer() || !((CPlayer *)pOriginActor)->IsDead())
				{
					Vec3 dir = clientPos - pOriginActor->GetEntity()->GetWorldPos();
					if (dir.GetLengthSquared2D() > 0.01f)
					{
						m_segments[i].m_angleRadians = atan2_tpl(dir.x, dir.y);
					}
				}
				else
				{
					m_segments[i].m_alpha = 0.f; // the origin player is dead, so it will be deleted from the vector
				}
			}
		}
	}

	int i = 0;
	const float maxTimeOnScreen = g_pGame->GetHUD()->GetCVars()->hud_hitIndicators_timeOnScreen;
	float reduceAlpha = frameTime/maxTimeOnScreen;
	float newMaxAlpha = 0.f;

	while (i < m_numDamageSegmentsToDisplay)
	{
		SDamageIndicatorSegment * seg = m_segments + i;

		if (seg->m_drawn)
		{
			if (seg->m_alpha < reduceAlpha)
			{
				-- m_numDamageSegmentsToDisplay;

				if (m_numDamageSegmentsToDisplay != i)
				{
					memcpy (seg, m_segments + m_numDamageSegmentsToDisplay, sizeof(SDamageIndicatorSegment));
				}

				continue;
			}
			else
			{
				seg->m_alpha -= reduceAlpha;
			}
		}
		else
		{
			seg->m_drawn = true;
		}

		newMaxAlpha = max(seg->m_alpha, newMaxAlpha);
		++ i;
	}

	float changeAllowed = frameTime * 2.5f;
	m_filteredMaxAlpha = (float)__fsel (newMaxAlpha - m_filteredMaxAlpha - changeAllowed, m_filteredMaxAlpha + changeAllowed, newMaxAlpha);

	if (m_drawNonDirectionalDamage)
	{
		if (m_nonDirectionalDamageAlpha < reduceAlpha)
		{
			m_drawNonDirectionalDamage = false;
		}
		else
		{
			m_nonDirectionalDamageAlpha -= reduceAlpha;
		}
	}


	CUIElement::Update(frameTime);


	if( g_pGame->GetHUD()->GetCVars()->hud_hitIndicators_forceShow )
	{
		if (Random(0.f, 1.f) < 0.02f)
		{
			AddDirectionalDamage (Random(-3.14159f, 3.14159f));
		}
		else if (Random(0.f, 1.f) < 0.02f)
		{
			m_nonDirectionalDamageAlpha = 1.f;
			m_drawNonDirectionalDamage = true;
		}
	}
}

//--------------------------------------------------------------------------------
void CUINewDamageIndicator::AddDirectionalDamage(float angleRadians)
{
	// TODO: Overwrite closest/oldest if out of room in list?
	if (m_numDamageSegmentsToDisplay < kMaxSegments)
	{
		m_segments[m_numDamageSegmentsToDisplay].m_alpha = 1.f;
		m_segments[m_numDamageSegmentsToDisplay].m_angleRadians = angleRadians;
		m_segments[m_numDamageSegmentsToDisplay].m_drawn = false;
		m_segments[m_numDamageSegmentsToDisplay].m_type = eDIST_NotUpdated;
		++ m_numDamageSegmentsToDisplay;
	}
}

//--------------------------------------------------------------------------------
void CUINewDamageIndicator::AddDirectionalDamage(const Vec3 &origin)
{
	// TODO: Overwrite closest/oldest if out of room in list?
	if (m_numDamageSegmentsToDisplay < kMaxSegments)
	{
		IActor * pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
		if (pClientActor)
		{
			Vec3 dir = pClientActor->GetEntity()->GetWorldPos() - origin;

			if (dir.GetLengthSquared2D() > 0.01f)
			{
				m_segments[m_numDamageSegmentsToDisplay].m_originPos = origin;
				m_segments[m_numDamageSegmentsToDisplay].m_alpha = 1.f;
				m_segments[m_numDamageSegmentsToDisplay].m_angleRadians = atan2_tpl(dir.x, dir.y);
				m_segments[m_numDamageSegmentsToDisplay].m_drawn = false;
				m_segments[m_numDamageSegmentsToDisplay].m_type = eDIST_PlayerUpdated;
				++ m_numDamageSegmentsToDisplay;

				return;
			}
		}
	}
	m_nonDirectionalDamageAlpha = 1.f;
	m_drawNonDirectionalDamage = true;
}

//--------------------------------------------------------------------------------
void CUINewDamageIndicator::AddDirectionalDamage(int originEntityId)
{
	int i=0;
	bool notFound = true;
	IActor *pOriginActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(originEntityId);

	if (pOriginActor)
	{
		while (notFound && (i<m_numDamageSegmentsToDisplay))
		{
			if (m_segments[i].m_originActor != pOriginActor)
			{
				++i;
			}
			else
			{
				notFound = false;
			}
		}

		// TODO: Overwrite closest/oldest if out of room in list?
		if (i < kMaxSegments)
		{
			IActor * pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
			if (pClientActor)
			{
				if ((!pOriginActor->IsPlayer() || !((CPlayer *)pOriginActor)->IsDead()))
				{
				
					Vec3 dir = pClientActor->GetEntity()->GetWorldPos() - pOriginActor->GetEntity()->GetWorldPos();

					if (dir.GetLengthSquared2D() > 0.01f)
					{
						m_segments[i].m_originActor = pOriginActor;
						m_segments[i].m_alpha = 1.f;
						m_segments[i].m_angleRadians = atan2_tpl(dir.x, dir.y);
						m_segments[i].m_drawn = false;
						m_segments[i].m_type = eDIST_BothUpdated;

						if (i==m_numDamageSegmentsToDisplay)
						{
							++ m_numDamageSegmentsToDisplay;
						}

						return;
					}
				}
			}
		}
	}

	m_nonDirectionalDamageAlpha = 1.f;
	m_drawNonDirectionalDamage = true;
}

//--------------------------------------------------------------------------------
void CUINewDamageIndicator::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
		case eHUDEvent_OnShowHitIndicator:
		{
			Vec3 dir(event.GetData(0).GetFloat(), event.GetData(1).GetFloat(), event.GetData(2).GetFloat());
			dir.z = 0.f;

			if (m_preventDirectionalDamage || (dir.len2() < 0.05f))
			{
				m_nonDirectionalDamageAlpha = 1.f;
				m_drawNonDirectionalDamage = true;
			}
			else
			{
				AddDirectionalDamage (atan2_tpl(dir.x, dir.y));
			}

			break;
		}

		case eHUDEvent_OnShowHitIndicatorPlayerUpdated:
			{
				Vec3 origin(event.GetData(0).GetFloat(), event.GetData(1).GetFloat(), event.GetData(2).GetFloat());
				AddDirectionalDamage (origin);

				break;
			}

		case eHUDEvent_OnShowHitIndicatorBothUpdated:
			{
				AddDirectionalDamage (event.GetData(0).GetInt());

				break;
			}

		case eHUDEvent_OnBlind:
			m_preventDirectionalDamage = true;
			break;

		case eHUDEvent_OnEndBlind:
			m_preventDirectionalDamage = false;
			break;

		case eHUDEvent_OnSpawn:
			ClearAllDamageIndicators();
			break;

		default:
			CRY_ASSERT_MESSAGE(0,"UINewDamageIndicator received unrecognised event");
			break;
	}
}

//--------------------------------------------------------------------------------
void CUINewDamageIndicator::Draw(void) const
{
	TParent_CUINewDamageIndicator::Draw();

	if (m_numDamageSegmentsToDisplay || m_drawNonDirectionalDamage)
	{
		IActor * clientActor = g_pGame->GetIGameFramework()->GetClientActor();
		if (clientActor)
		{
			assert (clientActor->GetGameObject());
			assert (clientActor->GetGameObject()->GetWorldQuery());
			const Vec3 & eyeDir = clientActor->GetGameObject()->GetWorldQuery()->GetDir();
			const float playerRotationAngle = atan2_tpl(eyeDir.x, eyeDir.y);
			const float posX = GetPosX();
			const float posY = GetPosY();

			C2DRenderUtils* pRenderUtils = g_pGame->GetHUD()->Get2DRenderUtils();
			ScreenLayoutManager * layoutMgr = g_pGame->GetHUD()->GetLayoutManager();

			const float iconWidth = GetWidth();
			const float iconHeight = GetHeight();

			gEnv->pRenderer->SetState(GS_BLSRC_SRCALPHA | GS_BLDST_ONEMINUSSRCALPHA | GS_NODEPTHTEST);
			layoutMgr->SetState(eSLO_AdaptToSafeArea|eSLO_ScaleMethod_WithY);

			bool bNotDamageDrawn = false;
			float fNotDamageMaxAlpha = 0.f;

			for (int i = 0; i < m_numDamageSegmentsToDisplay; ++ i)
			{
				const float alpha = m_segments[i].m_alpha;
				ColorF color;

				if (m_segments[i].m_type != eDIST_BothUpdated)
				{
					color = m_colour;
				}
				else
				{
					color = m_colourNotDamage;
					bNotDamageDrawn = true;
					fNotDamageMaxAlpha = max(fNotDamageMaxAlpha, alpha);
				}


				pRenderUtils->DrawImageStereo( m_segmentTextureId,
				                         posX, posY,
				                         iconWidth, iconHeight, 
				                         RAD2DEG(m_segments[i].m_angleRadians - playerRotationAngle), 
				                         color * alpha,
																 0.0f,0.0f,1.0f,1.0f,
																 g_pGame->GetHUD()->GetCVars()->hud_hitIndicators_depth,
				                         UIDRAWHORIZONTAL_CENTER, UIDRAWVERTICAL_CENTER );
			}

			if (m_drawNonDirectionalDamage || bNotDamageDrawn)
			{
				float nonDirectionalAlpha = m_nonDirectionalDamageAlpha * (1.f - m_filteredMaxAlpha * (1.f - m_maxNonDirectionalAlphaWhenTakingDirectionalDamage));
				nonDirectionalAlpha = max(fNotDamageMaxAlpha, nonDirectionalAlpha);
				pRenderUtils->DrawImageStereo( m_nonDirectionalTextureId,
				                         posX, posY,
				                         iconWidth, iconHeight,
				                         0.f, 
				                         m_colour * nonDirectionalAlpha,
																 0.0f,0.0f,1.0f,1.0f,
																 g_pGame->GetHUD()->GetCVars()->hud_hitIndicators_depth,
				                         UIDRAWHORIZONTAL_CENTER, UIDRAWVERTICAL_CENTER );
			}

			pRenderUtils->Draw2dImageList();
		}
	}
}
