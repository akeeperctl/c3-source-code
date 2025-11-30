#ifndef ___HUD_VEHICLESC3___
#define ___HUD_VEHICLESC3___

#include "HUD/Objects/HUDObject.h"
#include "FrontEnd/FlashFrontEndTypes.h"

#include <IVehicleSystem.h>

// TODO : Move listeners in to HUD Translator if needed else where.
class CHUD_VehiclesC3 : public CHUDObject
{
	DECLARE_TYPE(CHUD_VehiclesC3, CHUDObject);
public :

	enum DirtyFlags
	{
		eDF_None			= 0,
		eDF_Speed			= BIT(0),
		eDF_Health		= BIT(1),
		eDF_Pitch			= BIT(2),
		eDF_Roll			= BIT(3),
		eDF_All				= 0xFFFF
	};

	 CHUD_VehiclesC3();
	virtual ~CHUD_VehiclesC3();

	virtual void Init( void );
	virtual void PreDelete( void );

	virtual void Update( float frameTime );
	virtual void Draw( void );

	virtual void OnHUDEvent( const SHUDEvent& event );

private :

	void UpdateVehicleStats();
	void OnControlSchemeChanged(const EControlScheme controlScheme);
	bool CanVehicleDrive();
	bool CanVehicleShoot();

	IHUDAsset*						SOFT(m_vehicleAsset);
	IFlashVariableObject*	SOFT(m_pitchDisplay);
	IFlashVariableObject*	SOFT(m_rollDisplay);
	IFlashVariableObject*	SOFT(m_speedDisplay);

	float									SOFT(m_pitch);
	float									SOFT(m_roll);
	float									SOFT(m_maxspeed);
	int										SOFT(m_relspeed);
	int										SOFT(m_health);

	EntityId							SOFT(m_vehicleId);
	EControlScheme				SOFT(m_curControlScheme);

	bool									m_showRollPitch;
	bool									m_hintDisplaying;

	uint8									SOFT(m_dirty);
};

#endif // ___HUD_VEHICLESC3___