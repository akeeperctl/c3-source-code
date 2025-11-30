#include "StdAfx.h"
#include "HUD/HUD_RadarIcon.h"

#include "HUD/IHUDAsset.h"
#include "HUD/HUD_Radar.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "GameCVars.h"
//////////////////////////////////////////////////////////////////////////

#define RADAR_FLASH_OB_REG( bMenu, pFlashPlayer, path, flashObj )          \
{                                                                          \
	if( bMenu )                                                              \
	{                                                                        \
		FE_FLASHVAROBJ_REG(pFlashPlayer, path, flashObj);                      \
	}                                                                        \
	else                                                                     \
	{                                                                        \
		HUD_FLASHPLAYER_FLASHVAROBJ_REG(pFlashPlayer, path, flashObj);         \
	}                                                                        \
}

#define RADAR_FLASHOBJ_SAFERELEASE( bMenu, flashObj )                        \
	{                                                                          \
		if( bMenu )                                                              \
		{                                                                        \
			FE_FLASHOBJ_SAFERELEASE(flashObj);                                     \
		}                                                                        \
		else                                                                     \
		{                                                                        \
			HUD_FLASHOBJ_SAFERELEASE(flashObj);                                    \
		}                                                                        \
	}                                                                          


//////////////////////////////////////////////////////////////////////////


CHUD_RadarIcon::SFlashData::SFlashIcon::SFlashAlertness::SFlashAlertness()
: m_up(NULL)
, m_down(NULL)
, m_even(NULL)
#if ENABLE_HUD_EXTRA_DEBUG
, m_allocsId(eHRMT_INVALID)
#endif //ENABLE_HUD_EXTRA_DEBUG
{

}

void CHUD_RadarIcon::SFlashData::SFlashIcon::SFlashAlertness::Init(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath, const int index)
{
#if ENABLE_HUD_EXTRA_DEBUG
	assert(m_allocsId == eHRMT_INVALID);
	m_allocsId = isMenu ? eHRMT_MENU : eHRMT_HUD;
#endif //ENABLE_HUD_EXTRA_DEBUG

	RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons.Alertness.Up", pPath, index).c_str(), m_up);
	RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons.Alertness.Down", pPath, index).c_str(), m_down);
	RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons.Alertness.Ground", pPath, index).c_str(), m_even);
}



void CHUD_RadarIcon::SFlashData::SFlashIcon::SFlashAlertness::PreDelete(const bool isMenu)
{
#if ENABLE_HUD_EXTRA_DEBUG
	if(m_allocsId != eHRMT_INVALID) // allocs have not been made
	{
		EHRMT expectedAllocId = isMenu ? eHRMT_MENU : eHRMT_HUD;
		assert(m_allocsId==expectedAllocId);
		m_allocsId = eHRMT_INVALID;
	}
#endif //ENABLE_HUD_EXTRA_DEBUG

	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_up);
	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_down);
	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_even);
}

void CHUD_RadarIcon::SFlashData::SFlashIcon::SFlashAlertness::SetHeightIcon(const EHeightDisplay heightFlag)
{
	if(m_up)
	{
		m_up->SetVisible(heightFlag==eHD_Above);
	}

	if(m_down)
	{
		m_down->SetVisible(heightFlag==eHD_Below);
	}

	if(m_even)
	{
		m_even->SetVisible(heightFlag==eHD_Even);
	}
}

//////////////////////////////////////////////////////////////////////////


CHUD_RadarIcon::SFlashData::SFlashIcon::SFlashIcon()
: m_firing(NULL)
, m_alertnessObject(NULL)
{

}



void CHUD_RadarIcon::SFlashData::SFlashIcon::Init(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath, const int index)
{
	RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons.Firing", pPath, index).c_str(), m_firing);
	RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons.Alertness", pPath, index).c_str(), m_alertnessObject);

	for(int i=0; i<eAlertness_End; ++i)
	{
		m_alertnessObject->GotoAndStop(i+1);
		m_alertnessStates[i].Init(isMenu, pPlayer, pPath, index);
	}
}



void CHUD_RadarIcon::SFlashData::SFlashIcon::PreDelete(const bool isMenu)
{
	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_firing);
	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_alertnessObject);
	for(int i=0; i<eAlertness_End; ++i)
	{
		m_alertnessStates[i].PreDelete(isMenu);
	}
}

void CHUD_RadarIcon::SFlashData::OnSetHeightIcon( const EHeightDisplay heightFlag )
{
	if(m_hatBootGroup)
	{
		if(m_hat)
		{
			m_hat->SetVisible(heightFlag==eHD_Above);
		}
		if(m_boot)
		{
			m_boot->SetVisible(heightFlag==eHD_Below);
		}
	}
}

void CHUD_RadarIcon::SFlashData::UpdateHatBootGroupRot( float rotInDegrees )
{
	if(m_hatBootGroup)
	{
		SFlashDisplayInfo info;
		info.SetRotation(rotInDegrees);
		m_hatBootGroup->SetDisplayInfo(info);
	}
}

void CHUD_RadarIcon::SFlashData::InitHatsAndBoots(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath, const int index)
{
	if(gEnv->bMultiplayer && g_pGameCVars->g_mpHatsBootsOnRadar)
	{
		RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons.hat_boot", pPath, index).c_str(), m_hatBootGroup); 
		RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons.hat_boot.hat", pPath, index).c_str(), m_hat); 
		RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons.hat_boot.boot", pPath, index).c_str(), m_boot);

		// Off by default
		if(m_hat)
		{
			m_hat->SetVisible(false);
		}
		if(m_boot)
		{
			m_boot->SetVisible(false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////


CHUD_RadarIcon::SFlashData::SFlashData()
: m_object(NULL)
, m_icon(NULL)
, m_soundIcon(NULL)
, m_bVisible(false)
, m_bCurrentlyUtilized(false)
, m_hat(NULL)
, m_boot(NULL)
, m_hatBootGroup(NULL)
{

}



void CHUD_RadarIcon::SFlashData::Init(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath, const int index)
{
	RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d", pPath, index).c_str(), m_object);
	RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons", pPath, index).c_str(), m_icon);
	RADAR_FLASH_OB_REG(isMenu, pPlayer, string().Format("%s.Root_Radar.M%d.Icons.Sound_Icon", pPath, index).c_str(), m_soundIcon);

	m_icon->GotoAndStop(1);


	m_iconStates[eIcon_EnemyArrow].Init(isMenu, pPlayer, pPath, index);
	m_iconStates[eIcon_EnemyNoArrow].Init(isMenu, pPlayer, pPath, index);
	m_iconStates[eIcon_FriendlyArrow].Init(isMenu, pPlayer, pPath, index);

	if(gEnv->bMultiplayer)
	{
		m_iconStates[eIcon_FriendlySquadArrow].Init(isMenu, pPlayer, pPath, index);
	}

	InitHatsAndBoots(isMenu,pPlayer,pPath,index);

	SetIconVisible(false, true); // Need to reset everything so that flash is correct (MP code)
}



void CHUD_RadarIcon::SFlashData::PreDelete(const bool isMenu)
{
	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_object);
	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_icon);
	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_soundIcon);

	m_iconStates[eIcon_EnemyArrow].PreDelete(isMenu);
	m_iconStates[eIcon_EnemyNoArrow].PreDelete(isMenu);
	m_iconStates[eIcon_FriendlyArrow].PreDelete(isMenu);

	if(gEnv->bMultiplayer)
	{
		m_iconStates[eIcon_FriendlySquadArrow].PreDelete(isMenu);
	}

	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_hat);
	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_boot);
	RADAR_FLASHOBJ_SAFERELEASE(isMenu, m_hatBootGroup);
}



void CHUD_RadarIcon::SFlashData::SetIconVisible(const bool visible, const bool force)
{
	if((m_bVisible != visible || force) && m_object)
	{
		m_bVisible = visible;
		m_object->SetVisible(visible);
	}
}


//////////////////////////////////////////////////////////////////////////


CHUD_RadarIcon::CHUD_RadarIcon()
: m_noUpdatingPos(ZERO)
, m_offset(0.0f, 0.0f)
, m_entityId(0)
, m_objectiveType(EGRMO_Unknown)
, m_pFlashData(NULL)
, m_posX(0.0f)
, m_posY(0.0f)
, m_timeVisible(0.0f)
, m_permanent(false)
, m_initialTimeVisible(0.f)
, m_alpha(100.0f)
, m_rotation(0.0f)
, m_timeUntilPosUpdate(0.0f)
, m_alertnessValue(-1)
, m_icon(eIcon_None)
, m_tempIcon(eIcon_None)
, m_heightDisplay(eHD_Even)
, m_dataType(eRadarDataType_None)
, m_dirty(eDF_None)
, m_flags(eRF_None)
, m_bUsesEntity(true)
, m_bFriendlyToClient(false)
, m_bCurrentlyUtilized(false)
{
}



CHUD_RadarIcon::~CHUD_RadarIcon()
{
}



void CHUD_RadarIcon::Clear()
{
	m_dirty = eDF_None;
	m_flags = eRF_None;
	m_entityId = 0;
	m_noUpdatingPos.Set(0.0f, 0.0f, 0.0f);
	m_posX = 0;
	m_posY = 0;
	m_rotation = 0;
	m_alertnessValue = -1;
	m_timeVisible = 0.0f;
	m_permanent = false;
	m_alpha = 100.0f;
	m_icon = eIcon_None;
	m_tempIcon = eIcon_None;
	m_heightDisplay = eHD_Even;
	m_bUsesEntity = true;
	m_bFriendlyToClient = false;
	SetFlashData(NULL);
	SetCurrentlyUtilized(false);
}



bool CHUD_RadarIcon::SetFlashData(SFlashData* pFlashData)
{
	if (m_pFlashData == pFlashData)
		return false;

	if (m_pFlashData != NULL)
	{
		m_pFlashData->SetCurrentlyUtilized(false);
		m_pFlashData->SetIconVisible(false);
	}

	m_pFlashData = pFlashData;

	if (pFlashData != NULL)
	{
		if (pFlashData->IsCurrentlyUtilized())
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_RadarIcon::SetFlashData: Attempted to assign already utilized flash data");
			m_pFlashData = NULL;
			return false;
		}

		pFlashData->SetCurrentlyUtilized(true);
	}

	return true;
}

void CHUD_RadarIcon::Update()
{
	if (!m_pFlashData) // No visual data assigned
	{
		return;
	}
	 
	if(m_dirty==eDF_None)
	{
		return;
	}

	SFlashDisplayInfo info;

	if(m_dirty & eDF_PosX)
	{
		info.SetX(m_posX + m_offset.x);
	}

	if(m_dirty & eDF_PosY)
	{
		info.SetY(m_posY + m_offset.y);
	}

	if(info.IsAnyFlagSet())
	{
		if(m_pFlashData->m_object)
		{
			m_pFlashData->m_object->SetDisplayInfo(info);
		}
	}


	info.Clear();

	bool bNeedHatBootGroupRot = false;

	if(m_dirty & eDF_Rot)
	{
		info.SetRotation(m_rotation);
		bNeedHatBootGroupRot = true;
	}

  if(m_icon == eIcon_Objective && m_dirty & eDF_ResetObjRot)
  {
    info.SetRotation(0.f);
		bNeedHatBootGroupRot = true;
  }

	if(m_dirty & eDF_Alpha)
	{
		info.SetAlpha(m_alpha);
	}

	if(info.IsAnyFlagSet())
	{
		if(m_pFlashData->m_icon)
		{
			m_pFlashData->m_icon->SetDisplayInfo(info);
		}
	}

	EIcon icon = m_tempIcon==eIcon_None ? m_icon : m_tempIcon;

	SFlashData::SFlashIcon& iconObj = m_pFlashData->m_iconStates[icon];

	if(m_dirty & eDF_Icon)
	{
		if(m_pFlashData->m_icon)
		{
			m_pFlashData->m_icon->GotoAndStop(icon);
		}

		m_dirty |= eDF_Height | eDF_Alertness;
	}

	
	int alertness = (m_alertnessValue + 1);

	if(m_dirty & eDF_Alertness && (m_flags & eRF_HasAlertness))
	{
		if(iconObj.m_alertnessObject)
		{
			iconObj.m_alertnessObject->GotoAndStop(alertness + 1);
		}

		m_dirty |= eDF_Height;
	}

	SFlashData::SFlashIcon::SFlashAlertness& altertnessObj = iconObj.m_alertnessStates[alertness];

	if(m_dirty & eDF_Height)
	{
		altertnessObj.SetHeightIcon(m_heightDisplay);
		if(m_pFlashData)
		{
			m_pFlashData->OnSetHeightIcon(m_heightDisplay);
		}
	}

	if(m_dirty & eDF_Firing)
	{
		if(iconObj.m_firing)
		{
			iconObj.m_firing->GotoAndPlay(2);
		}
	}

	m_dirty = eDF_None;

	if(bNeedHatBootGroupRot && m_pFlashData)
	{
		// Counter rotation of icon so hats/boots upright (only occurs when base icon rotation being changed)
		m_pFlashData->UpdateHatBootGroupRot(360.0f - m_rotation); 
	}

}


//////////////////////////////////////////////////////////////////////////