#ifndef __HUD_VISOR_H__
#define __HUD_VISOR_H__

#include "Audio/AudioSignalPlayer.h"
#include "HUD/Objects/HUDObject.h"
#include "NanoSuitDefs.h"
#include "HUD/HUDTypes.h"

//////////////////////////////////////////////////////////////////////////

class CHUDMissionObjective;

//////////////////////////////////////////////////////////////////////////


class CHUD_Visor : public CHUDObject
{
	typedef CHUDObject inherited;

public:

	CHUD_Visor();
	virtual ~CHUD_Visor();

	enum DirtyFlags
	{
		eDF_None										= 0<<0,
		eDF_SliderText							= BIT(1),
		eDF_SuitMode								= BIT(2),
		eDF_AIAwareness							= BIT(3),
		eDF_Range										= BIT(4),
		eDF_Speed										= BIT(5),
		eDF_Pitch										= BIT(6),
		eDF_All											= 0xFFFF
	};

	enum VisorUpgrade
	{
		eVisorUpgrade_None = 0,
		eVisorUpgrade_SensorPackage,
		eVisorUpgrade_Count
	};

	//CHUDObject
	virtual void Init();
	virtual void PreDelete();
	virtual void Update	(float frameTime);
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

private:

	typedef std::vector<EntityId> TObjectiveVector;

	void								OnZoom(int targetStep, int numSteps);
	bool								CanStartScanning();
	void								StartScanning(const float time);
	void								EndScanning(bool bTerminate = false);
	void								StopScanning();
	void								SetScanResult(const bool bSucceed);
	void								UpdateScanningProgress(const float frameTime);
	void								PlayScanningFailedFeedback();

	bool								CanStartTagging();
	void								StartTagging(const float time);
	void								EndTagging(bool bTerminate = false);
	void								UpdateTaggingProgress(const float frameTime);

	void								CenterEntityChanged(EntityId entity);

	void								SetSuitMode(int suitModeIdent, const char* suitMode);
	void								SetVisorEnabled(bool enabled);
	void								ShowVignette(bool bShow);
	void								SetAIAwareness(int level);
	void								OnRangeFinderChanged(const int range);

	void								SetNextVVVTarget(const uint32 nextStep);
	void								SetVVVTarget(const EntityId target);
	void								ClearVVVTargets();

	void								ObjectiveChanged(const CHUDMissionObjective* pObjective);

	void								UpdateSpeed();

	void								SetDelayScanResult(const bool bEnable);
	void								SetFailedDelayedRescan(const bool bEnable);

	CryFixedWStringT<64>		m_newObjectiveText;
	CryFixedStringT<64>			m_suitMode;

	TObjectiveVector				m_activePrimaryVVVObjectives;
	TObjectiveVector				m_activeSecondaryVVVObjectives;

	CAudioSignalPlayer			m_scanningSound;
	CAudioSignalPlayer			m_scanDoneSound;
	CAudioSignalPlayer			m_scanFailedSound;

	CAudioSignalPlayer			m_visorZoomIn[eVisorUpgrade_Count];
	CAudioSignalPlayer			m_visorZoomOut[eVisorUpgrade_Count];

	IFlashVariableObject*		m_objectScanning;
	IFlashVariableObject*		m_objectArrowTop;
	IFlashVariableObject*		m_objectInfinity;
	IFlashVariableObject*		m_object2DVisor;
	IFlashVariableObject*		m_objectStealthBar;
	IFlashVariableObject*		m_leftBracket;
	IFlashVariableObject*		m_rightBracket;

	float										m_zoomTarget;
	float										m_zoomPos;
	float										m_scanTime;
	float										m_scanTimeLeft;
	float										m_fFailedRescanTimer; // Only use if center entity not changed on an external fail
	float										m_fTaggingTime;
	float										m_fTaggingTimeLeft;
	float										m_currentZoom;
	float										m_visorDepth;
	float										m_pitch;

	EntityId								m_currentCenterEntity;
	EntityId								m_currentScanEntity;
	EntityId								m_currentTaggingEntity;
	EntityId								m_currentVVVTarget;

	int											m_range;
	int											m_speed;
	int											m_aiAwareness;
	uint32									m_currentVVVStep;

	ENanoSuitMode						m_suitModeIdent;
	EHUDStyle								m_hudStyle;

	uint16									m_dirty;

	bool										m_visorEnabled;

	bool										m_bTagging;
	bool										m_bScanning;
	bool										m_bUseFailedRescan; // If scan is failed externally, starts a timer before rescanning if center entity hasn't changed
	bool										m_bDelayScanResult; // After OnScanningComplete is fired, can't rely on external failure or succeess received immediately after event due to flow nodes needing frame for update to activate ports
	bool										m_VVVVisorEnabled;
};


//////////////////////////////////////////////////////////////////////////

#endif

