#ifndef __HUD_OBJECTIVEDISPLAY_H__
#define __HUD_OBJECTIVEDISPLAY_H__

#include "HUD/Objects/HUDObject.h"
#include "Audio/AudioSignalPlayer.h"

#include <CryFixedArray.h>

class CHUDMissionObjective;

//////////////////////////////////////////////////////////////////////////

#define MAX_OBJECTIVE_ROWS 1
#define MAX_NUMBER_OF_QUEUED_OBJECTIVES 6

class CHUD_ObjectiveDisplay : public CHUDObject
{
#if ENABLE_HUD_EXTRA_DEBUG
	friend class CHUDSpammer;
#endif // ENABLE_HUD_EXTRA_DEBUG

public:

	class CTypeWriter
	{

	public:

		enum ETypeWriterState
		{
			eTWS_Typing,
			eTWS_Displaying,
			eTWS_Hidden
		};

		CTypeWriter();
		~CTypeWriter();

		void Start(const char* objective, const char* prefix, uint16* dirtyPtr, const float typingTime, const float displayingTime, const int objectiveStatus);
		void Update(const float frameTime);
		bool IsValid();

	public:

		CryFixedWStringT<256>	m_chunk;
		CryFixedWStringT<256>	m_final;
		int										m_objectiveStatus;

	private:
		
		CryFixedWStringT<128>	m_objective;
		CryFixedWStringT<128>	m_prefix;
		
		size_t								m_prevRatio;
		float									m_timer;
		float									m_typingTime;
		float									m_displayingTime;
		uint16*								m_dirtyPtr;

		uint8									m_state;

		CAudioSignalPlayer		m_typWriterSoundLoop;

	};

	enum DirtyFlags
	{
		eDF_None						= 0<<0,
		eDF_Objective				= BIT(0),
		eDF_Visible					= BIT(1),
		eDF_FadeOut					= BIT(2),
		eDF_New							= BIT(3),
		eDF_Show						= BIT(4),
		eDF_CenterText			= BIT(5),
		eDF_TypeWriterDone	= BIT(6),
		eDF_StartTypeWriter	= BIT(7),
		eDF_All							= 0xFFFF
	};

	CHUD_ObjectiveDisplay();
	virtual ~CHUD_ObjectiveDisplay();

	virtual void Update	(float frameTime);
	virtual void Init();
	virtual void PreDelete();
	virtual void StateActivated(const bool active);
	virtual void SetVisible(const bool visible);

	virtual void OnHUDEvent( const SHUDEvent& event );

private:

	void ObjectiveChanged(const CHUDMissionObjective* pObjective, const bool isSilent);
	void OnCenterEntityChanged(const EntityId entityId);
	void Show(const bool show);
	void OnHoverObjective();
	void RequestFadeOut();
	void ShowObjectivePermanent(bool bShow);
	void DirtyShow();

	const static int k_maxActiveObjectivesSupported = 8;

	CTypeWriter						m_typeWriters[MAX_NUMBER_OF_QUEUED_OBJECTIVES];

	typedef CryFixedStringT<64> ObjectiveID;
	typedef CryFixedArray<ObjectiveID, k_maxActiveObjectivesSupported> Objectives;
	Objectives						m_objectives;

	IFlashVariableObject*	m_objectiveTextFields[MAX_OBJECTIVE_ROWS];
	IFlashVariableObject*	m_objectiveIcons[MAX_OBJECTIVE_ROWS];

	IFlashVariableObject* m_rootObject;
	IFlashVariableObject* m_descriptionObject;

	CryFixedWStringT<256>	m_centerEntityText;

	float									m_fShowObjectiveTimeOut;
	float									m_fFadeTime;
	float									m_lastTimeTypeWriterUpdated;
	uint16								m_dirty;

	bool									m_show;
	bool									m_bFromObjectiveChanged;
	bool									m_bShowPermanent;

};


//////////////////////////////////////////////////////////////////////////

#endif

