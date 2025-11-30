#ifndef ___HUD_C4INDICATOR___
#define ___HUD_C4INDICATOR___

#include "HUDObject.h"

#define HUD_MAX_INDICATORS 4

struct SIndicatorEntity
{
	SIndicatorEntity();

	void Init(IHUDAsset* pAsset, const int index);
	void PreDelete();
	bool Update();
	void Clear();

	void AdjustInY(const float invRtAspectRatio, Vec3& inout_pos ) const;
	void AdjustInX(const float renderTargetWidth, const float renderTargetHeight, Vec3& inout_pos ) const;

	void SetDangerous(bool dangerous);

	EntityId m_EntityId;
	Vec3 m_Offset;
	IFlashVariableObject* m_pObject;
	IFlashVariableObject* m_pIconLoader;
	IFlashVariableObject* m_pIcons;
	IFlashVariableObject* m_pTextCont;
	SFlashDisplayInfo     m_displayInfo;
	bool m_Visible;
};

class CHUD_C4Indicator : public CHUDObject
{
public :
	CHUD_C4Indicator();

	void Init( void );
	virtual void PreDelete();
	virtual void Draw();
	void OnHUDEvent(const SHUDEvent& event);
	virtual void Update( float frameTime ) {};
	void UpdateFlash() {};

private :
	IHUDAsset* m_pAsset;
	SIndicatorEntity m_indicators[HUD_MAX_INDICATORS];
};

#endif // ___HUD_C4INDICATOR___