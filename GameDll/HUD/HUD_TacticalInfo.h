//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2001.
// -------------------------------------------------------------------------
//  File Name        : HUD_TacticalInfo.h
//  Author           : Jan Neugebauer
//  Description      : Shows information about the targetted item on screen
//  Notice           : at the moment, it's positioned on the right middle side of the screen
//
///////////////////////////////////////////////////////////////////////////////
#ifndef __HUD_TACTICALINFO_H__
#define __HUD_TACTICALINFO_H__

#include "HUD/Objects/HUDObject.h"

#include "NanoSuitDefs.h"
#include "Audio/AudioSignalPlayer.h"
#include "HUD/HUDTypes.h"

//////////////////////////////////////////////////////////////////////////
// Forward declarations

class CWeapon;

//////////////////////////////////////////////////////////////////////////

class CHUD_TacticalInfo : public CHUDObject
{

public:

	enum DirtyFlags
	{
		eDF_None						= 0<<0,
		eDF_Info						= BIT(0),
		eDF_Health					= BIT(1),
		eDF_Alertness				= BIT(2),
		eDF_Hide						= BIT(3), 
		eDF_All							= 0xFFFF
	};

	CHUD_TacticalInfo();
	virtual ~CHUD_TacticalInfo();

	virtual void Init();
	virtual void PreDelete();
	virtual void Update	(float frameTime);
	virtual void StateActivated(const bool active);

	virtual void OnHUDEvent( const SHUDEvent& event );

private:
	class CDisplayInfoData
	{
	public:
		CDisplayInfoData() 
			: m_primary(L"")
			, m_secondary(L"")
			, m_tertiary(L"")
			, m_primaryOrig("")
			, m_secondaryOrig("")
			, m_tertiaryOrig("")
			, m_health(100)
			, m_alertness(0)

			, m_fTimer(0.0f)
			, m_fElapsedShouldShowTime(0.f)
			, m_fElapsedFadeOutTime(0.f)
			, m_fElapsedFadeInTime(0.f)

			, m_fShowDelayTime(0.0f)
			, m_fFadeOutTime(0.0f)
			, m_fFadeInTime(0.0f)
			, m_fAlpha(100.0f)

			, m_dirty(CHUD_TacticalInfo::eDF_All)
			, m_bActive(false)
			, m_bTimerRunning(false)

			,	m_bInShowDelay(false)
			,	m_bFadeingIn(false)
			,	m_bFadeingOut(false)
			, m_bForceHide(false)
		{
		}

		void Update(float frameTime)
		{
			if(m_bTimerRunning)
			{
				m_fTimer -= frameTime;

				if (m_fTimer <= 0.0f)
				{
					m_bTimerRunning = false;
					Clear(false);
				}
			}
		}

		bool IsActive()
		{
			return m_bActive;
		}

		void Clear(bool bForceClear);

		void SetTacticalInfo(const char* primary, 
												 const char* secondary, 
												 const char* tertiary,
												 const float fDuration = -1.0f,
												 const float fShowDelay = 0.0f,
												 const float fFadeInTime = 0.0f,
												 const float fFadeOutTime = 0.0f,
												 const bool bForceHide = false);
		void SetTacticalHealth(const int health);
		void SetTacticalAlertness(const int alertness);

		CryFixedWStringT<128>		m_secondary;
		CryFixedWStringT<128>		m_tertiary;
		CryFixedWStringT<128>		m_primary;

		CryFixedStringT<64>			m_secondaryOrig;
		CryFixedStringT<64>			m_tertiaryOrig;
		CryFixedStringT<64>			m_primaryOrig;

		int											m_health;
		int											m_alertness;

		float										m_fTimer;
		float										m_fElapsedShouldShowTime;
		float										m_fElapsedFadeOutTime;
		float										m_fElapsedFadeInTime;

		float										m_fShowDelayTime;
		float										m_fFadeOutTime;
		float										m_fFadeInTime;
		float										m_fAlpha;

		uint16									m_dirty;

		bool										m_bInShowDelay;
		bool										m_bFadeingIn;
		bool										m_bFadeingOut;

		bool										m_bActive;
		bool										m_bTimerRunning;
		bool										m_bForceHide;
	};

	enum ETacInfoDataShowType
	{
		eTacInfoDataShowType_NormalData = 0,
		eTacInfoDataShowType_OverrideData,
		eTacInfoDataShowType_UsableData,
		eTacInfoDataShowType_NonPersistentData,
		eTacInfoDataShowType_NumTypes,
	};

	void SetSuitMode(const ENanoSuitMode mode);

	bool UpdateFading(CDisplayInfoData& showData, const float fFrameTime);
	void UpdateAlpha(CDisplayInfoData* pShowData);
	void UpdateActiveData();

	void Show(const bool show);
	void Clear(bool bForceClear);
	void Clear(CDisplayInfoData* pShowData, bool bForceClear);
	const CWeapon* GetWeapon( const EntityId entityID ) const;

	CryFixedArray<CDisplayInfoData, eTacInfoDataShowType_NumTypes> m_showData;
	CDisplayInfoData*			m_pActiveData;

	IFlashVariableObject*	m_object;

	IFlashVariableObject*	m_objectPrimary;
	IFlashVariableObject*	m_objectSecondary;
	IFlashVariableObject*	m_objectTertiary;
	IFlashVariableObject*	m_objectHealth;

	EntityId							m_centerEntityScannable;
	EHUDStyle							m_hudStyle;
	ENanoSuitMode					m_suitMode;
	bool									m_bShowing;
	bool									m_bWeaponSwitchInProgress; // To distinguish between firemode switch and weapon switch
	bool									m_bVisorEnabled;
	uint16								m_Flags;
};


//////////////////////////////////////////////////////////////////////////

#endif

