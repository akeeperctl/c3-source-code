//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2001.
// -------------------------------------------------------------------------
//  File Name        : HUD_Crosshair.h
//  Author           : Jan Neugebauer
//  Description      : Logic to update the crosshair
//  Notice           : /
//
///////////////////////////////////////////////////////////////////////////////
#ifndef __HUD_CROSSHAIR_H__
#define __HUD_CROSSHAIR_H__

#include "HUD/Objects/HUDObject.h"

#include "HUD/HUDDefines.h"
#include "HUD/HUDTypes.h"
#include "IFlashPlayer.h"
#include "Weapon.h"


//////////////////////////////////////////////////////////////////////////


class CHUD_Crosshair : public CHUDObject
{
public:

	static const int k_numberCrosshairs = eHCH_END_DONOTUSE;

	enum DirtyFlags
	{
		eDF_None             = 0<<0,
		eDF_Spread           = BIT(0),
		eDF_Opacity          = BIT(1),
		eDF_Crosshair        = BIT(2),
		eDF_Target           = BIT(3),
		eDF_HitIndicatorInit = BIT(5),
		eDF_SetDisplayInfo   = BIT(6), // Should only be set by update
		eDF_Visibility       = BIT(7),
		eDF_Depth            = BIT(8),
		eDF_Raycast          = BIT(9),
		eDF_HitIndicatorHide = BIT(10),
		eDF_HitIndicatorType = BIT(11),
		eDF_All              = 0xFFFF ^ (eDF_HitIndicatorInit|eDF_Raycast)
	};

	enum ECrosshairVisibility
	{
		eCV_CrosshairHide=0,
		eCV_CrosshairShow,
	};

	enum EHideCrosshairReason
	{
		eHCR_None									= 0,
		eHCR_SinglePlayerVehicle	= BIT(0),
		eHCR_UsingLedge						= BIT(1),
		eHCR_Reloading						= BIT(2),
		eHCR_SuitMenuOpened				= BIT(3),
		eHCR_Dead									= BIT(4),
		eHCR_Weapon								= BIT(5),

		eHCR_All									= 0xFF
	};

	enum TargetType
	{
		eTT_None    = 1,
		eTT_Enemy   = 2,
		eTT_Friend  = 3
	};

	struct SWeaponCrosshairStats
	{
		SWeaponCrosshairStats()
		{
			Reset();
		}

		void Reset()
		{
			fading = false;
			visible = true;
			blinking = false;
			fadefrom = 1.0f;
			fadeto = 1.0f;
			fadetime = 0.0f;
			fadetimer = 0.0f;
			fadedelay = 0.0f;
			fadedelaytimer = 0.0f;
			opacity = 1.0f;
		}

		bool fading;
		bool visible;
		bool blinking;
		float fadefrom;
		float fadeto;
		float fadetime;
		float fadetimer;
		float fadedelay;
		float fadedelaytimer;
		float opacity;
	};

public :

	CHUD_Crosshair();
	virtual ~CHUD_Crosshair();

	//CHUDObject
	virtual void Update(float frameTime);
	virtual void Draw( void );
	virtual void Init( void );
	virtual void OnHUDEvent( const SHUDEvent& event );
	virtual void PreDelete( void );
	virtual void SetVisible( const bool show );
	virtual void LoadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset);
	//~CHUDObject

	static TargetType  GetLookAtType(EntityId target);

	void OnRayCastResult(const QueuedRayID& rayID, const RayCastResult& result);

#if ENABLE_HUD_EXTRA_DEBUG
	static void CmdTestCantShoot(IConsoleCmdArgs *pArgs);
#endif // ENABLE_HUD_EXTRA_DEBUG

private:

	void  Reset( void );
	void  UpdateHitState(const float frameTime);
	void  UpdateWeaponEnvironment(const float frameTime);
	void  UpdateCrosshair	(float frameTime);
	void  UpdateCrosshairBlinking(float frameTime);
	void  SetCrosshairBlinking(const float fTotalBlinkTime, 
														 const float startBlinkOutRate, 
														 const float endBlinkOutRate,
														 const float startBlinkInRate, 
														 const float endBlinkInRate);
	void EndCrosshairBlinking();
	void  FadeCrosshair(float to, float time, float delay, EFadeCrosshairFlags eFadeReason);
	void  SetWeapon(IWeapon* pWeapon, const int currentFireMode, const bool bForceCrosshairUpdate = false, const ECrosshairTypes forcedCrosshairType = eHCH_None);
	float GetScaledSpread(float base);
	void  SetLookAtTarget(EntityId target);
	void  OnHitTarget(const EGameRulesTargetType targetType, const EHUDEventHitType hitType);
	void	OnCrosshairModeChanged(const CWeapon::EWeaponCrosshair mode);

	static TargetType GetTargetTypeFromTeam(EntityId clientId, EntityId targetId);

	// Fading
	void UpdateCrosshairFading(const float frameTime);
	void UpdateFadeDelay(const float frameTime);
	void UpdateEnemyHit(const float frameTime);

private:
	ILINE bool CanShowCrosshair ( ) const { return m_hideReasons==eHCR_None; }
	ILINE void UpdateCrosshairVisibilityBecause(EHideCrosshairReason reason, ECrosshairVisibility vis)
	{
		const uint8 oldReasons = m_hideReasons;
		m_hideReasons |= (1-vis)*reason;
		m_hideReasons &= ~(vis*reason);
		m_dirty |= (!oldReasons!=!m_hideReasons)*eDF_Visibility;
	}

private :


	SFlashDisplayInfo      m_crosshairDI[k_numberCrosshairs];
	IFlashVariableObject*  m_crosshairObj[k_numberCrosshairs];
	SWeaponCrosshairStats  m_crosshairstats; 
	SFlashDisplayInfo      m_rootDI;

	float                  m_hitIndicatorTime[eHUDEventHT_numTypes];

	IFlashVariableObject*  m_rootObj;
	IFlashVariableObject*  m_hitObj;// only have one hit obj - [k_numberCrosshairs];
	IFlashVariableObject*  m_friendlyFireObj;
	IFlashVariableObject*  m_nanobow;

	EFadeCrosshairFlags		 m_fadeReasons;
	float                  m_spread;
	float                  m_opacity;
	float                  m_targetHitTimerLength;
	float                  m_targetHitTime;
	float                  m_targetHitTimeMultiplier;
	float									 m_fBlinkTimer;
	float									 m_fTotalBlinkDuration;
	float									 m_fStartBlinkOutRate;
	float									 m_fEndBlinkOutRate;
	float									 m_fStartBlinkInRate;
	float									 m_fEndBlinkInRate;
	float									 m_fLastBlinkTime;
	int                    m_hitIndicatorShouldFadeOut;
	float                  m_cantShoot_t;
	float                  m_cantShoot_fmult;
	ECrosshairTypes        m_crosshair;
	TargetType             m_targetType;
	EntityId               m_enemyToLockOnTo;
	EntityId               m_weaponEntity;
	float                  m_timeLockedOnEnemy;
	float                  m_crosshairDepth;
	float                  m_crosshairTargetDepth;
	float									 m_previousBowCharge;

	uint32                 m_queuedRayID;

#if ENABLE_HUD_EXTRA_DEBUG
	float                m_weaponSpread; // none smoothed spread value, m_spread's target.
#endif

	uint16                m_dirty;

	uint8									m_hideReasons;
	bool									m_forcedOff;
	bool									m_bCurrentlyBlinkedOut;
	bool									m_bGrenadeThrowInProgress;
	bool									m_bAlreadyShownGrenadeExplodeWarning;
	bool									m_bShowingNeutralVehicleHit;
	bool									m_bShowingShieldHit;
};


//////////////////////////////////////////////////////////////////////////

#endif

