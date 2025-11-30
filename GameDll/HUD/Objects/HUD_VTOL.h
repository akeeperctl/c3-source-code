#ifndef __HUD_VTOL_H__
#define __HUD_VTOL_H__

#include "HUD/Objects/HUDObject.h"

#define MAX_VTOL_ICONS 16

//-----------------------------------------------------------------------------------------------------

class CHUD_VTOL : public CHUDObject
{
	DECLARE_TYPE(CHUD_VTOL, CHUDObject);

private:

	typedef std::vector<EntityId> TTargetEntities;

public:

	enum DirtyFlags
	{
		eDF_None							= 0,
		eDF_Highlight					= BIT(0),
		eDF_All								= 0xFFFF
	};

	CHUD_VTOL();
	virtual ~CHUD_VTOL();

	virtual void Init();
	virtual void PreDelete();
	virtual void StateActivated(const bool active);

	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Update(float frameTime);
	virtual void Draw();

private:

	void UpdateResolutionData();
	void AddIcon(IEntity* pEntity, int& inOutRunIcon, const bool isHighlightTarget);

	void UpdateValues(const unsigned int flags, const float pitch, const float roll, const float speed, const EntityId addTarget, const EntityId removeTarget, const EntityId highlightTarget, const EntityId removeHighlightTarget);

	IFlashVariableObject* m_icons[MAX_VTOL_ICONS];
	SOFT_ARRAY(m_icons);

	TTargetEntities				SOFT(m_targets);
	TTargetEntities				SOFT(m_addEntities);
	TTargetEntities				SOFT(m_removeEntities);

	Vec2									SOFT(m_assetSize);
	Vec2									SOFT(m_renderSize);

	float									SOFT(m_xOffset);

	IFlashVariableObject* SOFT(m_rollDisplay);
	IFlashVariableObject* SOFT(m_pitchDisplay);
	IFlashVariableObject* SOFT(m_highlightDisplay);
	IFlashVariableObject* SOFT(m_lockedDisplay);
	IFlashVariableObject* SOFT(m_speedDisplay);

	float									SOFT(m_pitch);
	float									SOFT(m_roll);
	float									SOFT(m_speed);
	EntityId							SOFT(m_highlightEntity);

	uint16								SOFT(m_updateFlags);


	IHUDAsset*						SOFT(m_flashAsset);

	uint8									SOFT(m_dirty);


};

#endif

