#ifndef __HUD_ENERGYANDSUITMODE_H__
#define __HUD_ENERGYANDSUITMODE_H__

#include "HUD/Objects/HUDObject.h"
#include "NanoSuitDefs.h"
#include "HUD/HUDTypes.h"


//////////////////////////////////////////////////////////////////////////


struct IFlashPlayer;


//////////////////////////////////////////////////////////////////////////


class CHUD_EnergyAndSuitMode : public CHUDObject
{
public:

	enum DirtyFlags
	{
		eDF_None										= 0<<0,
		eDF_Energy									= BIT(0),
		eDF_SuitMode								= BIT(1),
		eDF_Health									= BIT(2),
		eDF_EnergyCritical					= BIT(3),
		eDF_HealthCritical					= BIT(4),
		eDF_Overcharge							= BIT(7),
		eDF_All											= 0xFFFF
	};

	enum EEnergyCriticalState
	{
		eEnergy_Normal		= 1,
		eEnergy_Critical	= 2,
		eEnergy_Failing		= 3,
	};

	CHUD_EnergyAndSuitMode();
	virtual ~CHUD_EnergyAndSuitMode();

	virtual void Update(float frameTime);
	virtual void Init();
	virtual void PreDelete();
	virtual void OnSubAssetLoaded();

	virtual void OnHUDEvent( const SHUDEvent& event );
	virtual void StateActivated(const bool active);

private:

	struct SEnergyBarAssets
	{
		SEnergyBarAssets() : m_objectEnergy(NULL),
			m_objectEnergyBarNormal(NULL),
			m_objectEnergyBarRed(NULL),
			m_objectEnergyBarFlashing(NULL),
			m_bValid(false)
		{ }

		void InitFlash(IHUDAsset* pAsset, const char* pRootPath);
		void ReleaseFlash();

		IFlashVariableObject*		m_objectEnergy;
		IFlashVariableObject*		m_objectEnergyBarNormal;
		IFlashVariableObject*		m_objectEnergyBarRed;
		IFlashVariableObject*		m_objectEnergyBarFlashing;

		bool						m_bValid;
	};

	struct SEnergyBar
	{
		SEnergyBar() : m_energy(-1),
			m_energyCritical(eEnergy_Normal),
			m_dirty(CHUD_EnergyAndSuitMode::eDF_None)
		{ }
	
		int							m_energy;
		EEnergyCriticalState		m_energyCritical;
		uint16						m_dirty;
	};

	struct SHudStyleEnergyAndSuitModeItems
	{
		SHudStyleEnergyAndSuitModeItems()
			: m_background(NULL)
			, m_bgSuit(NULL)
			, m_nanovisionBar(NULL)
			, m_nanovisionEnergy(0)
		{
			for(int i=0; i<eNanoSuitMode_Last; ++i)
			{
				m_objectSuitModes[i] = NULL;
			}
		}

		SEnergyBarAssets m_energyBarAssets[eNEB_NumEnergyBars];

		IFlashVariableObject*	m_objectSuitModes[eNanoSuitMode_Last];
		IFlashVariableObject*	m_background;
		IFlashVariableObject*	m_bgSuit;
		IFlashVariableObject* m_nanovisionBar;

		uint m_nanovisionEnergy;
	};

	typedef std::vector<SHudStyleEnergyAndSuitModeItems> THUDStyleEnergyAndSuitModeItems;

	int GetNumEnergyBars() const;

	void SetEnergy			(float energy, ENanoSuitEnergyBar energyBar);
	void SetOvercharge	(float overcharge, const float duration);
	void SetHealth			(float health);
	void SetSuitMode		(const ENanoSuitMode mode);

	void RefreshSuitRelatedObjectVisibilities();
	bool ShouldUpdateSoldierHealth ();

	bool IsModeWithHealthBar( CGameRules * pGameRules );

	void InitHUDStyleItems(const char* szRootStyleElementName, SHudStyleEnergyAndSuitModeItems& hudStyleItems, IHUDAsset* pAsset);
	void SetHUDStyle(const EHUDStyle hudStyle);

	SEnergyBar												m_energyBars[eNEB_NumEnergyBars];
	THUDStyleEnergyAndSuitModeItems		m_hudStyleItems;
	SHudStyleEnergyAndSuitModeItems*	m_pCurrentHUDStyleItems;

	IHUDAsset*							m_pAsset;
	IFlashVariableObject*		m_objectRoot;
	IFlashVariableObject*		m_ammoRoot;
	
	float										m_overChargeTimeRemaining;
	float										m_overChargeDuration;
	float										m_criticalMsgShowTimer;

	EHUDStyle								m_hudStyle;
	int											m_health;
	ENanoSuitMode						m_suitMode;
	ENanoSuitMode						m_lastSuitMode;

	int											m_overcharge;

	uint16									m_dirty;

	bool										m_healthCritical;
	bool										m_sprinting;
	bool										m_visible;

};


//////////////////////////////////////////////////////////////////////////

#endif

