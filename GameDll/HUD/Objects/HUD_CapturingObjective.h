#ifndef ___HUD_CAPTURINGOBJECTIVE___
#define ___HUD_CAPTURINGOBJECTIVE___

#include "HUD/Objects/HUDObject.h"

//------------------------------------------------------

#include "HUD/HUDDefines.h"
#include <CryFixedArray.h>
#include "Audio/AudioTypes.h"

#include "Audio/AudioSignalPlayer.h"

//------------------------------------------------------

class CHUD_CapturingObjective : public CHUDObject
{
public:

	CHUD_CapturingObjective();
	virtual ~CHUD_CapturingObjective();

	// IHUDObject
	virtual void Update(float frameTime);
	virtual void Draw(void);
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Init(void);
	virtual void PreDelete(void);
	virtual void SetVisible(const bool show);
	// ~IHUDObject

private:

	void SetWarning( const bool contended, const bool unstable );
	void SetVisibleState( const bool visible );

private :

	CAudioSignalPlayer    m_audioPlayerUnstable;

	IHUDAsset*            m_pAsset;
	IFlashVariableObject* m_flashRoot;
	IFlashVariableObject* m_voNoContend;
	IFlashVariableObject* m_voContended;
	IFlashVariableObject* m_voUnstable;

	float m_timeUntilExplodingEnds;
	float m_frameIncrement;
	int   m_curFrame;

	TAudioSignalID m_audioContended;
	TAudioSignalID m_audioCaptured;

	bool m_owned;
	bool m_contention;
	bool m_exploding;

	bool m_animatingIn;
	bool m_animatingOut;
	bool m_animationInNeeded;
	bool m_animationOutNeeded;
};

#endif // ___HUD_CAPTURINGOBJECTIVE___
