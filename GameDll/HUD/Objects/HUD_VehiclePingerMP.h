#ifndef ___HUD_VEHICLEPINGERMP___
#define ___HUD_VEHICLEPINGERMP___

#include "HUD/Objects/HUDObject.h"
#include "HUD/ControllerButtons.h"

#include <IVehicleSystem.h>

class CVehiclePingerPulse;

#define INTERACTION_PROMPT_MAX_TIME 5.f

class CHUD_VehiclePingerMP : public CHUDObject, public IEntityEventListener
{
	DECLARE_TYPE(CHUD_VehiclePingerMP, CHUDObject);

	enum EInteractionPromptShown
	{
		eIPS_None,
		eIPS_Pulse,
		eIPS_Hurricane,
		eIPS_Plasma,
		eIPS_Max = eIPS_Plasma
	};

public :

	enum DirtyFlags
	{
		eDF_None						= 0,
		eDF_Health					= BIT(0),
		eDF_Hurricane				= BIT(1),
		eDF_HurricaneFiring	= BIT(2),
		eDF_Plasma					= BIT(3),
		eDF_PlasmaFiring		= BIT(4),
		eDF_Pulse						= BIT(5),
		eDF_PulseFiring			= BIT(6),
		eDF_All							= 0xFF
	};

	CHUD_VehiclePingerMP();
	virtual ~CHUD_VehiclePingerMP();

	virtual void Init( void );

	void ChangeControlScheme(EControlScheme controlScheme);

	virtual void PreDelete( void );

	virtual void Update( float frameTime );

	virtual void OnHUDEvent( const SHUDEvent& event );
	virtual void StateActivated(const bool active);

	// IEntityEventListener
	virtual void OnEntityEvent( IEntity *pEntity,SEntityEvent &event );
	// ~IEntityEventListener

private:

	void UpdateVehicleStats();
	void UpdateHurricaneStats(float frameTime);
	void UpdatePlasmaStats();
	void UpdatePulseStats();

	void NextInteractionPrompt ();
	void HideInteractionPrompt();
	void SetPadButtons();

	typedef std::vector<EntityId> PingerIdList;
	PingerIdList m_pingerIds;

	CControllerButtons		m_button1;
	CControllerButtons		m_button2;
	CControllerButtons		m_button3;

	IFlashVariableObject*	m_root;
	IFlashVariableObject*	m_healthDisplay;
	IFlashVariableObject*	m_hurricaneHeatDisplay;
	IFlashVariableObject*	m_plasmaRechargeDisplay;
	IFlashVariableObject*	m_pulseRechargeDisplay;
	IFlashVariableObject*	m_hurricaneIcon;
	IFlashVariableObject*	m_plasmaIcon;
	IFlashVariableObject*	m_pulseIcon;

	int										m_health;
	float									m_hurricaneHeat;
	float									m_plasmaRecharge;
	float									m_pulseRecharge;
	float									m_hurricaneIconPulseTimer;
	float									m_interactionPromptTime;

	EntityId							m_vehicleId;
	EntityId							m_hurricaneId;
	EntityId							m_plasmaId;
	CVehiclePingerPulse*  m_pPulse;

	uint8									m_dirty;
	EControlScheme				m_controlScheme;

	EInteractionPromptShown	m_interactionPromptShown;

	bool									m_hurricaneIsFiring;
	bool									m_bVisible;
};

#endif // ___HUD_VEHICLEPINGERMP___