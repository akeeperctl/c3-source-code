#ifndef __HUDWEAPONINFO_H__
#define __HUDWEAPONINFO_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUDTypes.h"

//////////////////////////////////////////////////////////////////////////
// Forward declarations

class CWeaponStats;
class CWeapon;

//////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////

class CHUD_WeaponInfo : public CHUDObject
{
public:
#if ENABLE_HUD_EXTRA_DEBUG
	friend class CHUDSpammer;
#endif // ENABLE_HUD_EXTRA_DEBUG

	CHUD_WeaponInfo();
	virtual ~CHUD_WeaponInfo();

	//CHUDObject
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		StateActivated(const bool active);
	//~CHUDObject

	void Show(const bool show);
	bool ShowWeaponStats(const EntityId toShowWeapon, 
											 const EntityId toCompareWithWeapon, 
											 const float fDuration = -1.0f,
											 const float fShowDelay = 0.0f,
											 const float fFadeInTime = 0.0f,
											 const float fFadeOutTime = 0.0f);
	void ClearWeaponStats(bool bForceClear);

private:
	class CWeaponStatsData
	{
	public:
		CWeaponStatsData() 
			: m_fTimer(0.0f)
			, m_fElapsedShouldShowTime(0.f)
			, m_fElapsedFadeOutTime(0.f)
			, m_fElapsedFadeInTime(0.f)

			, m_fShowDelayTime(0.0f)
			, m_fFadeOutTime(0.0f)
			, m_fFadeInTime(0.0f)
			, m_fAlpha(100.0f)
			, m_toShowWeapon(0)
			, m_toCompareWithWeapon(0)
			, m_toCompareWithWeaponFiremode(-1)

			,	m_bInShowDelay(false)
			,	m_bFadeingIn(false)
			,	m_bFadeingOut(false)

			, m_bDirty(false)
			, m_bActive(false)
			, m_bTimerRunning(false)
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
		const CWeapon* GetWeapon( const EntityId entityID ) const;
		const CWeaponStats* GetWeaponStats( const EntityId entityID ) const;
		bool ShowWeaponStats(const EntityId toShowWeapon, 
												 const EntityId toCompareWithWeapon, 
												 const float fDuration = -1.0f,
												 const float fShowDelay = 0.0f,
												 const float fFadeInTime = 0.0f,
												 const float fFadeOutTime = 0.0f);
		void SetToShowWeaponFiremode(const int fireMode) { m_toShowWeaponFiremode = fireMode; }
		void SetToCompareWithWeaponFiremode(const int fireMode) { m_toCompareWithWeaponFiremode = fireMode; }
		const CWeaponStats* GetWeaponStats(const EntityId entityID, const int fireMode ) const;

		float										m_fTimer;
		float										m_fElapsedShouldShowTime;
		float										m_fElapsedFadeOutTime;
		float										m_fElapsedFadeInTime;

		float										m_fShowDelayTime;
		float										m_fFadeOutTime;
		float										m_fFadeInTime;
		float										m_fAlpha;
		EntityId								m_toShowWeapon;
		int											m_toShowWeaponFiremode;
		EntityId								m_toCompareWithWeapon;
		int											m_toCompareWithWeaponFiremode;

		bool										m_bInShowDelay;
		bool										m_bFadeingIn;
		bool										m_bFadeingOut;

		bool										m_bDirty;
		bool										m_bActive;
		bool										m_bTimerRunning;
	};

	enum EWeaponDataShowType
	{
		eWeaponDataShowType_NonPersistentData = 0,
		eWeaponDataShowType_UsableData,
		eWeaponDataShowType_LookAtData,
		eWeaponDataShowType_NumTypes,
	};

	void ClearWeaponStats(CWeaponStatsData* pShowData, bool bForceClear);
	const CWeaponStats* GetWeaponStats(const EntityId entityID, const int fireMode) const;
	const CWeapon* GetWeapon( const EntityId entityID ) const;
	const CWeaponStats* GetWeaponStats( const EntityId entityID ) const;
	void UpdateWeaponStats();
	bool UpdateFading(CWeaponStatsData& showData, const float fFrameTime);
	void UpdateAlpha(CWeaponStatsData* pShowData);
	void UpdateActiveData();
	void UpdateVisible();

	typedef CryFixedArray<CWeaponStatsData, eWeaponDataShowType_NumTypes> TWeaponStatData;
	TWeaponStatData m_showData;
	CWeaponStatsData*				m_pActiveData;

	CWeaponStats*						m_pTempToShowStats;
	CWeaponStats*						m_pTempToCompareStats;

	IFlashVariableObject*		m_pObjectRoot;
	IFlashVariableObject*		m_pWeaponName;

	EHUDStyle								m_hudStyle;

	bool										m_bShowing;
	bool										m_bVisorActive; // Remember so can show weapon info when using visor
	bool										m_stateActive;
	bool										m_isBooting;

	bool										m_bWeaponSwitchInProgress; // To distinguish between firemode switch and weapon switch
	EntityId								m_currentEquippedWeapon;
	EntityId								m_centerEntityScannable;

};


//////////////////////////////////////////////////////////////////////////

#endif

