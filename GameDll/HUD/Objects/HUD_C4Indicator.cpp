#include "StdAfx.h"
#include "HUD_C4Indicator.h"

#include "HUD/IHUDAsset.h"
#include "HUD/HUDDefines.h"
#include "HUD/ScreenLayoutManager.h"
#include "PlayerVisTable.h"
#include "HUD_Tagnames_TagInfo.h"

/////////////////////////////////////////////////////////////////
SIndicatorEntity::SIndicatorEntity() : m_pIconLoader(0), m_pIcons(0), m_pObject(0), m_pTextCont(0), m_Visible(false), m_EntityId(0)
{

}

void SIndicatorEntity::Init( IHUDAsset* pAsset, const int index )
{
	CryFixedStringT<32> rootPath;
	rootPath.Format( "_root.c4_%d", index );
	HUD_FLASHVAROBJ_REG(pAsset, rootPath.c_str(), m_pObject);
	m_pObject->GotoAndStop(1); //(0 == white, 1 == blue, 2 == red)
	pAsset->GetFlashPlayer()->Advance(0.f);
	m_pObject->SetVisible(false);

	//Setup icon
	CryFixedStringT<32> indicatorPath;
	indicatorPath.Format( "%s.C4.Icon", rootPath.c_str() );
	CryFixedStringT<32> iconPath;
	iconPath.Format( "%s.WeaponIcon", indicatorPath.c_str() );
	HUD_FLASHVAROBJ_REG( pAsset, indicatorPath.c_str(), m_pIconLoader );
	HUD_FLASHVAROBJ_REG(pAsset, iconPath.c_str(), m_pIcons );
	const char* threatClassName = "C4Explosive";
	m_pIconLoader->SetMember( "WeaponIconClass", threatClassName );
	m_pIconLoader->SetMember( "UseBattleBoardVariant", 1 );
	m_pIcons->Invoke0( "Update" );

	//Hide the text
	CryFixedStringT<32> textContPath;
	textContPath.Format( "%s.TextCont", rootPath.c_str() );
	HUD_FLASHVAROBJ_REG(pAsset, textContPath.c_str(), m_pTextCont );
	m_pTextCont->SetVisible(false);

	Clear();
}

void SIndicatorEntity::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE( m_pObject );
	HUD_FLASHOBJ_SAFERELEASE( m_pIconLoader );
	HUD_FLASHOBJ_SAFERELEASE( m_pIcons );
	HUD_FLASHOBJ_SAFERELEASE( m_pTextCont );
}

void SIndicatorEntity::AdjustInY(const float invRtAspectRatio, Vec3& inout_pos ) const
{
	// Modify Y
	const float totalWidthOfFlashStage = HUDTN_ORIGWIDTH; 
	const float totalHeightOfFlashStage = totalWidthOfFlashStage * invRtAspectRatio;

	const float curflashStageDeltaY = totalHeightOfFlashStage-HUDTN_ORIGHEIGHT;
	const float positionalOffsetForDisplayInfo = curflashStageDeltaY*0.5f;

	inout_pos.x *= HUDTN_ORIGWIDTH;
	inout_pos.y *= totalHeightOfFlashStage;
	inout_pos.y -= positionalOffsetForDisplayInfo;
}

void SIndicatorEntity::AdjustInX(const float renderTargetWidth, const float renderTargetHeight, Vec3& inout_pos ) const
{
	const float rtAspectRatio = renderTargetWidth*__fres(renderTargetHeight);

	// Modify X
	const float totalHeightOfFlashStage = HUDTN_ORIGHEIGHT; 
	const float totalWidthOfFlashStage = totalHeightOfFlashStage * rtAspectRatio;

	const float curflashStageDeltaX = totalWidthOfFlashStage-HUDTN_ORIGWIDTH;
	const float positionalOffsetForDisplayInfo = curflashStageDeltaX*0.5f;

	inout_pos.x *= totalWidthOfFlashStage;
	inout_pos.x -= positionalOffsetForDisplayInfo;
	inout_pos.y *= HUDTN_ORIGHEIGHT;
}

bool SIndicatorEntity::Update()
{
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_EntityId);
	if(pEntity)
	{
		const Vec3 currentPos = pEntity->GetWorldPos() + m_Offset;

		const ScreenLayoutManager* pScreenLayout = g_pGame->GetHUD()->GetLayoutManager();
		Vec3 screenSpace;
		pScreenLayout->GetWorldPositionInScreenSpace( currentPos, &screenSpace );
		bool onScreen = fabsf(screenSpace.z) <= 1.0f;

		SFlashDisplayInfo infoText;
		m_pIconLoader->SetDisplayInfo(infoText);

		if(onScreen)
		{
			CPlayerVisTable::SVisibilityParams targetQueryParams(m_EntityId);
			targetQueryParams.queryParams = eVQP_IgnoreGlass;
			onScreen = g_pGame->GetPlayerVisTable()->CanLocalPlayerSee(targetQueryParams, 5);
		}

		if(onScreen)
		{
			//Borrowed from the name tag positioning - convert to flash space
			screenSpace.x *= pScreenLayout->GetInvVirtualWidth();
			screenSpace.y *= pScreenLayout->GetInvVirtualHeight();

			const float rtH = static_cast<float>( gEnv->pRenderer->GetHeight() );
			const float rtW = static_cast<float>( gEnv->pRenderer->GetWidth() );
			
			AdjustInX(rtW, rtH, screenSpace);
			//~Borrowed from the name tag positioning - convert to flash space

			if(!m_Visible)
			{
				m_Visible = true;
				m_displayInfo.SetVisible(true);

				m_pObject->SetVisible(true);
			}
			m_displayInfo.SetPosition(screenSpace.x, screenSpace.y, screenSpace.z);
			m_pObject->SetDisplayInfo(m_displayInfo);

		}
		else if(m_Visible)
		{
			m_Visible = false;
			m_pObject->SetVisible(false);
		}

		return true;
	}

	return false;
}

void SIndicatorEntity::Clear()
{
	m_Visible = false;
	m_EntityId = 0;
	m_Offset.zero();
	m_pObject->SetVisible(false);
}

void SIndicatorEntity::SetDangerous( bool dangerous )
{
	if(dangerous)
	{
		m_pObject->GotoAndStop(2);
	}
	else
	{
		m_pObject->GotoAndStop(1);
	}
}


/////////////////////////////////////////////////////////////////
CHUD_C4Indicator::CHUD_C4Indicator() : m_pAsset(0)
{

}

void CHUD_C4Indicator::Init( void )
{
	m_pAsset = GetAsset( "c4icon" );
	for(int i = 0; i < HUD_MAX_INDICATORS; ++i)
	{
		m_indicators[i].Init(m_pAsset, i);
	}
}

void CHUD_C4Indicator::PreDelete( void )
{
	for(int i = 0; i < HUD_MAX_INDICATORS; ++i)
	{
		m_indicators[i].PreDelete();
	}
}

void CHUD_C4Indicator::Draw( void )
{
	for(int i = 0; i < HUD_MAX_INDICATORS; ++i)
	{
		SIndicatorEntity& indicator = m_indicators[i];
		if(indicator.m_EntityId)
		{
			const bool entityValid = indicator.Update();

			if(!entityValid)
			{
				indicator.Clear();
			}
		}
	}

	m_pAsset->Draw();
}

void CHUD_C4Indicator::OnHUDEvent( const SHUDEvent& event )
{
	if(event.eventType == eHUDEvent_OnC4Spawned)
	{
		const EntityId c4Id = event.GetData(0).GetInt();
		const bool isDangerous = event.GetData(1).GetBool();

		for(int i = 0; i < HUD_MAX_INDICATORS; ++i)
		{
			if(!m_indicators[i].m_EntityId)
			{
				m_indicators[i].m_EntityId = c4Id;
				m_indicators[i].m_Offset.z = 0.5f;
				m_indicators[i].SetDangerous(isDangerous);
				break;
			}
		}
	}
	else if(event.eventType == eHUDEvent_RemoveC4Icon)
	{
		const EntityId c4Id = event.GetData(0).GetInt();

		for(int i = 0; i < HUD_MAX_INDICATORS; ++i)
		{
			if(m_indicators[i].m_EntityId == c4Id)
			{
				m_indicators[i].Clear();
				break;
			}
		}
	}
}
