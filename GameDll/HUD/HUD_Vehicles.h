#ifndef ___HUD_VEHICLES___
#define ___HUD_VEHICLES___

#include "HUD/Objects/HUDObject.h"

#include <IVehicleSystem.h>

// TODO : Move listeners in to HUD Translator if needed else where.
class CHUD_Vehicles : public CHUDObject
                           , IVehicleUsageEventListener
													 , IVehicleEventListener
{
public :

	enum DirtyFlags
	{
		eDF_None	= 0,
		eDF_Speed = BIT(0),
		eDF_Health = BIT(1),
		eDF_ComponentDamage = BIT(2),
		eDF_All = 0xFFFF
	};

	typedef	CryFixedStringT<32> TComponentName;
	typedef std::map<TComponentName, int> TComponentDamages;

	 CHUD_Vehicles();
	virtual ~CHUD_Vehicles();

	virtual void Init( void );
	virtual void PreDelete( void );

	virtual void Update( float frameTime );
	virtual void Draw( void );

	virtual void OnHUDEvent( const SHUDEvent& event );

	//IVehicleUsageEventListener
	virtual void OnStartUse( const EntityId playerId, IVehicle* pVehicle );
	virtual void OnEndUse( const EntityId playerId, IVehicle* pVehicle );
	//~IVehicleUsageEventListener

	//IVehicleEventListener
	virtual void OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params);
	//~IVehicleEventListener

private :

	void UpdateVehicleStats();
	void UpdateDamages(IVehicle* pVehicle);

	TComponentDamages		m_components;

	IHUDAsset*					m_vehicleHUD;
	IFlashVariableObject*	m_root;
	IFlashVariableObject*	m_object;

	EntityId						m_vehicleId;
	EntityId						m_localActorId;

	int									m_forceShow;

	float								m_maxspeed;
	int									m_relspeed;
	int									m_health;

	uint16							m_dirty;
};

#endif // ___HUD_VEHICLES___