#ifndef __HUDMINIMAP_H__
#define __HUDMINIMAP_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/MinimapHandler.h"
#include "HUD/HUDMissionObjectiveSystem.h"

//////////////////////////////////////////////////////////////////////////


class CHUD_Minimap : public CHUDObject
{

public:

	enum DirtyFlags
	{
		eDF_None				= 0,
		eDF_Rotation		= BIT(0),
		eDF_Objectives	= BIT(1),
		EDF_All				= 0xFFFF
	};

	CHUD_Minimap();
	virtual ~CHUD_Minimap();

	virtual void		Init();
	virtual void		PreDelete();
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		Update(float frameTime);

private:

	void UpdateLevels(const CHUDCVars* hudCVars, const float z);

	void CalculateAndSet(const Vec2& relClientPos, float rotation, float scale);
	void SetRotation(const float rotation);

	void ObjectiveChanged(const CHUDMissionObjective* pObjective, const bool isSilent);

	CryFixedArray<const CHUDMissionObjective*, 64> m_objectives;

	CMinimapHandler					m_minimap;

	Vec2										m_position;
	Vec2										m_offset;

	float										m_rotation;
	float										m_clientPosZ;

	IFlashVariableObject*		m_rootObject;
	IFlashVariableObject*		m_mapObject;
	IFlashVariableObject*		m_map;

	IFlashVariableObject*		m_mapLevel[CMinimapHandler::k_mapLevels];

	uint16									m_dirty;
};


//////////////////////////////////////////////////////////////////////////

#endif //__HUDMINIMAP_H__

