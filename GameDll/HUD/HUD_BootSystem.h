#ifndef __HUD_BOOTSYSTEM_H__
#define __HUD_BOOTSYSTEM_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUDTypes.h"
#include "Audio/AudioSignalPlayer.h"

//////////////////////////////////////////////////////////////////////////


enum EBootableSystemAction
{
	eBootAction_NormalState = 0,
	eBootAction_Boot,
	eBootAction_Destroy,
	eBootAction_Malfunction,
	eBootAction_Logoff,
	eBootAction_Hidden,
	eBootAction_All
};


//////////////////////////////////////////////////////////////////////////


class CHUD_BootSystem : public CHUDObject
{

public:

	struct SBootableSystem
	{
		SBootableSystem()
			: m_original(NULL)
			, m_boot(NULL)
			, m_destroy(NULL)
			, m_malfunction(NULL)
			, m_timeBoot(2.0f)
			, m_timeDestroy(2.0f)
			, m_animating(eBootAction_NormalState)
		{

		}

		IFlashVariableObject* m_original;
		IFlashVariableObject* m_boot;
		IFlashVariableObject* m_destroy;
		IFlashVariableObject* m_malfunction;
		float									m_timeDestroy;
		float									m_timeBoot;
		EBootableSystemAction	m_animating;
		CryFixedStringT<32>		m_name;
	};

	CHUD_BootSystem();
	virtual ~CHUD_BootSystem();

	virtual void Update (float frameTime);
	virtual void Init();
	virtual void PreDelete();
	virtual void OnSubAssetLoaded();

	virtual void OnHUDEvent(const SHUDEvent& event);
	void BootAll(const EBootableSystemAction action, const char* szSpecificName);

private:

	void AddBootableSystem(IHUDAsset* pAsset, const char* name, const char* original, const char* boot, const char* malfunction, const float timeBoot, const char* destroy, const float timeDestroy);

	void BootAll(const EBootableSystemAction action);
	void BootSpecific(const char* systemName, const EBootableSystemAction action);
	void Boot(SBootableSystem* system, const EBootableSystemAction action);
	void RefreshBootStates();
	void SetAmmoArea(const bool bUseAlienHudVersion, const bool bHidden = false);

	typedef std::vector<SBootableSystem> TBootableSystems;
	TBootableSystems			m_systems;
	
	CAudioSignalPlayer		m_scannedDistortion;
	float									m_animationTimer;
	float									m_fHitByEMPTimer;
	float									m_fScannedExternallyTimer;
	float									m_fCurrentRandomInterference;
	float									m_fTargetRandomInterference;
	EHUDStyle							m_hudStyle;
	bool									m_bHitByEMP;
	bool									m_bScannedExternally;
};

#endif

