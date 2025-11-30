#ifndef __HUD_2D_ALLINONECONTROLLER__
#define __HUD_2D_ALLINONECONTROLLER__

#include "HUD/Objects/HUDObject.h"

struct IHUDAsset;

class CHUD_AllInOne2DController : public CHUDObject
{

public :

	enum EDPadDirections
	{
		eInvalid,
		eBottom,
		eRight,
		eTop,
		eLeft,
	};

	enum EDirtyFlags
	{
		eDF_NONE = 0,
		eDF_Visible = BIT(1),
		eDF_FadeOut = BIT(2),
		eDF_PadData = BIT(3)
	};

private :

	struct SDefferedPadSetData
	{
	public :
		SDefferedPadSetData()
		{
			Clear();
		}

		~SDefferedPadSetData()
		{
			Clear();
		}

		const bool HaveData()
		{
			return ((direction!=eInvalid)/* entity can be zero && (currentItem!=0)*/);
		}

		void Clear()
		{
			direction = eInvalid;
			currentItem = 0;
		}

		void Set( const EDPadDirections _direction, const EntityId _currentItem )
		{
			direction = _direction;
			currentItem = _currentItem;
		}
	
	public :

		EDPadDirections direction;
		EntityId currentItem;
	};

public :

	CHUD_AllInOne2DController();
	virtual ~CHUD_AllInOne2DController();

private :

	// CHUDObject
	virtual void		Init();
	virtual void    PreDelete();
	virtual void		Update(float frameTime);
	virtual void		Draw();
	virtual void		OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

	void DefferFillDPadButtons(const EDPadDirections direction, const EntityId currentItem);
	void FillDPadButtons(const EDPadDirections direction, const EntityId currentItem);
	void Navigate(const EDPadDirections direction);
	void SetDPad();

private :

	SDefferedPadSetData m_defferedPadData;
	IHUDAsset* m_p2DAllInOneAsset;
	IHUDAsset* m_p2DAllInOneAssetMP;
	IFlashVariableObject* m_pDPadRoot;
	IFlashVariableObject* m_pRoot;

	IEntityClass* m_pJAWClass;

	float m_fElapsedDisplayTime;
	float m_prevZeroParallaxPlaneDist;
	int m_nCurrentFireMode;
	unsigned int m_dirtyFlags;

	bool m_bIsPCControls;
	bool m_bIsDoubleTapExplosiveSelect;
};

#endif // __HUD_2D_ALLINONECONTROLLER__