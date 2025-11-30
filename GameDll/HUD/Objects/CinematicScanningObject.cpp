#include "StdAfx.h"
#include "HUD/Objects/CinematicScanningObject.h"

#include "HUD/Objects/CinematicScanningAnimation.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUD.h"

#include "GameXmlParamReader.h"
#include "IFlashPlayer.h"

//////////////////////////////////////////////////////////////////////////

#define NUM_EDGEPOINTS 3

static Vec3 g_edgePoints[] =
{
	Vec3(-41.5f, -25.95f, 0.0f),
	Vec3(41.5f, -25.95f, 0.0f),
	Vec3(0.0f, 48.1f, 0.0f)
};




//////////////////////////////////////////////////////////////////////////


CCinematicScanningObject::CCinematicScanningObject()
	: m_name("")
	, m_centerText("")
	, m_screenPos(0.0f, 0.0f)
	, m_assetSize(1280.0f, 720.0f)
	, m_renderSize(1280.0f, 720.0f)
	, m_root(NULL)
	, m_tag(NULL)
	, m_center(NULL)
	, m_stretch(NULL)
	, m_source(0)
	, m_timeIntro(0.0f)
	, m_timer(0.0f)
	, m_xOffset(0.0f)
	, m_playing(false)
	, m_update2DPosition(false)
{

}



CCinematicScanningObject::~CCinematicScanningObject()
{
	ClearFlash();

	const size_t numAnims = m_animations.size();
	for(size_t i=0; i<numAnims; ++i)
	{
		CCinematicScanningAnimation* pAnimation = m_animations[i];
		SAFE_DELETE(pAnimation);
	}
	stl::free_container(m_animations);
}



bool CCinematicScanningObject::InitXML(const XmlNodeRef& objectNode)
{
	IF_UNLIKELY(stricmp(objectNode->getTag(), "ScanningObject"))
	{
		return false;
	}

	CGameXmlParamReader reader(objectNode);

	m_name = objectNode->getAttr("name");
	m_centerText = reader.ReadParamValue("centertext");

	const int childCount = reader.GetUnfilteredChildCount();
	m_animations.reserve(childCount);

	for (int i = 0; i < childCount; ++i)
	{
		const XmlNodeRef childRef = reader.GetFilteredChildAt(i);
		if(childRef)
		{
			const char* nodeName = childRef->getTag();
			CCinematicScanningAnimation* pAnimation = NULL;
			if(!stricmp("Text", nodeName))
			{
				pAnimation = static_cast<CCinematicScanningAnimation*>(new CCinematicScanningText());
			}
			else if(!stricmp("Video", nodeName))
			{
				pAnimation = static_cast<CCinematicScanningAnimation*>(new CCinematicScanningVideo());
			}
			else
			{
				pAnimation = new CCinematicScanningAnimation();
			}
			if(pAnimation->InitXML(childRef))
			{
				m_animations.push_back(pAnimation);
			}
			else
			{
				SAFE_DELETE(pAnimation);
			}
		}
	}

	return true;
}



void CCinematicScanningObject::InitFlash(IHUDAsset* pAsset)
{
	HUD_FLASHVAROBJ_REG(pAsset, "Design_Animation", m_root);
	HUD_FLASHVAROBJ_REG(pAsset, "Design_Animation.Center", m_center);

	HUD_FLASHVAROBJ_REG(pAsset, "Tagging_Item", m_tag);
	HUD_FLASHVAROBJ_REG(pAsset, "Tagging_Item.Stretch", m_stretch);

	const size_t numAnims = m_animations.size();
	for(size_t i=0; i<numAnims; ++i)
	{
		m_animations[i]->InitFlash(pAsset);
	}

	m_assetSize.x = (float)pAsset->GetWidth();
	m_assetSize.y = (float)pAsset->GetHeight();

	UpdateResolutionData();
}



void CCinematicScanningObject::ClearFlash()
{
	const size_t numAnims = m_animations.size();
	for(size_t i=0; i<numAnims; ++i)
	{
		m_animations[i]->ClearFlash();
	}

	HUD_FLASHOBJ_SAFERELEASE(m_root);
	HUD_FLASHOBJ_SAFERELEASE(m_center);
	HUD_FLASHOBJ_SAFERELEASE(m_tag);
	HUD_FLASHOBJ_SAFERELEASE(m_stretch);
}



void CCinematicScanningObject::Update(const float frameTime)
{
	if(!m_playing)
	{
		return;
	}

	if(m_update2DPosition)
	{
		if(m_root)
		{
			Vec2 convertedCoords((m_xOffset*0.5f) + (m_screenPos.x * 0.01f) * (m_assetSize.x-m_xOffset), (m_screenPos.y * 0.01f) * m_assetSize.y);

			SFlashDisplayInfo info;
			info.SetX(convertedCoords.x);
			info.SetY(convertedCoords.y);
			m_root->SetDisplayInfo(info);
		}

		m_update2DPosition = false;
	}

	const float timer = m_timer + frameTime;

	float lengthRatio = 1.0f;

	if(timer < m_timeIntro)
	{
		lengthRatio = timer * __fres(m_timeIntro);
	}
	else
	{
		bool enterAnimation = (m_timer<m_timeIntro) && (timer>m_timeIntro);
		IF_UNLIKELY(enterAnimation)
		{
			if(m_center)
			{
				m_center->GotoAndPlay("open");
			}
		}

		const size_t numAnims = m_animations.size();
		for(size_t i=0; i<numAnims; ++i)
		{
			m_animations[i]->Update(frameTime);
		}
	}

	if(m_source)
	{
		IEntity* pSource = gEnv->pEntitySystem->GetEntity(m_source);
		if(pSource && m_tag)
		{
			Vec3 entityPos = pSource->GetPos();

			IEntity* pParent = pSource->GetParent();
			while(pParent)
			{
				const Vec3& scale = pParent->GetScale();
				entityPos.x *= scale.x;
				entityPos.y *= scale.y;
				entityPos.z *= scale.z;
				entityPos = pParent->GetRotation() * entityPos;

				entityPos += pParent->GetPos();
				pParent = pParent->GetParent();
			}

			Vec3 newScreenPos;
			gEnv->pRenderer->ProjectToScreen(entityPos.x,entityPos.y,entityPos.z,&newScreenPos.x,&newScreenPos.y,&newScreenPos.z);
			newScreenPos.z = 0.0f;

			Vec2 convertedSourcePos((m_xOffset*0.5f) + (newScreenPos.x * 0.01f) * (m_assetSize.x-m_xOffset), (newScreenPos.y * 0.01f) * m_assetSize.y);


			Vec2 convertedDestinationPos((m_xOffset*0.5f) + (m_screenPos.x * 0.01f) * (m_assetSize.x-m_xOffset), (m_screenPos.y * 0.01f) * m_assetSize.y);

			float nearestDistanceSq = FLT_MAX;
			for(size_t i=0; i<NUM_EDGEPOINTS; ++i)
			{
				Vec2 testDestinationPos(g_edgePoints[i].x + (m_xOffset*0.5f) + (m_screenPos.x * 0.01f) * (m_assetSize.x-m_xOffset), g_edgePoints[i].y + (m_screenPos.y * 0.01f) * m_assetSize.y);
				const float distSq = (testDestinationPos - convertedSourcePos).GetLength2();
				if(distSq < nearestDistanceSq)
				{
					nearestDistanceSq = distSq;
					convertedDestinationPos = testDestinationPos;
				}
			}

			Vec2 dir = convertedDestinationPos - convertedSourcePos;

			const float rotation = atan2_tpl(dir.x, dir.y);
			const float distance = dir.GetLength();
			const float ratio = 1.0f;
			const float length = min(distance, distance*ratio);

			SFlashDisplayInfo info;
			info.SetX(convertedSourcePos.x);
			info.SetY(convertedSourcePos.y);
			info.SetRotation(RAD2DEG(-rotation));
			m_tag->SetDisplayInfo(info);

			info.Clear();
			info.SetYScale(length*lengthRatio);
			m_stretch->SetDisplayInfo(info);
		}
	}

	m_timer = timer;
}



void CCinematicScanningObject::Start(const EntityId source, const Vec2& screenPos, const float introTime)
{
	if(m_playing)
	{
		Stop();
	}

	m_playing = true;
	m_source = source;
	m_screenPos = screenPos;
	m_timeIntro = introTime;
	m_update2DPosition = true;

	if(m_tag)
	{
		m_tag->SetVisible(true);
	}
	if(m_root)
	{
		m_root->SetVisible(true);
	}
	if(m_center)
	{
		m_center->SetMember("CenterText", m_centerText.c_str());
	}
}



void CCinematicScanningObject::Stop()
{
	m_playing = false;
	m_timer = 0.0f;
	if(m_center)
	{
		m_center->GotoAndStop(1);
	}
	if(m_tag)
	{
		m_tag->SetVisible(false);
	}
	if(m_root)
	{
		m_root->SetVisible(false);
	}

	const size_t numAnims = m_animations.size();
	for(size_t i=0; i<numAnims; ++i)
	{
		m_animations[i]->ResetTimer();
	}
}



void CCinematicScanningObject::UpdateResolutionData()
{
	if(gEnv->pRenderer)
	{
		const float renderWidth = (float)gEnv->pRenderer->GetWidth();
		const float renderHeight = (float)gEnv->pRenderer->GetHeight();

		const float visibleAssetWidth = fabs(renderHeight)>FLT_EPSILON ? renderWidth * __fres(renderHeight) * m_assetSize.y : 0.0f;
		m_xOffset = m_assetSize.x - visibleAssetWidth;

		m_renderSize.x = renderWidth;
		m_renderSize.y = renderHeight;

		m_update2DPosition = true;
	}
}


//////////////////////////////////////////////////////////////////////////
