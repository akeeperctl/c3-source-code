#ifndef ___HUD_THREATAWARENESS___
#define ___HUD_THREATAWARENESS___

#include "HUD/Objects/HUDObject.h"

enum EThreatAwarenessState
{
	eTAS_off,
	eTAS_intro,
	eTAS_idle,
	eTAS_outro
};

enum EThreatAwarenessMode
{
	eTAM_threatDetected,
	eTAM_targetStuck
};

class CHUD_ThreatAwareness : public CHUDObject
{
private:

public:

	CHUD_ThreatAwareness();
	virtual ~CHUD_ThreatAwareness();

	virtual void Init(void);
	virtual void Update(float frameTime);
	virtual void Draw();
	virtual void PreDelete(void);

	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void OnFSCommand(const char* command, const char* param);

private:
	IHUDAsset*								m_pAsset;
	IFlashVariableObject *		m_pFlashObjRoot;
	IFlashVariableObject *		m_pText;

	float											m_timeShown;

	EThreatAwarenessState			m_state;
	EThreatAwarenessMode			m_mode;

	uint8											m_enemiesTargeting;

	bool											m_bTargetStuck;
};


#endif // ___HUD_THREATAWARENESS___
