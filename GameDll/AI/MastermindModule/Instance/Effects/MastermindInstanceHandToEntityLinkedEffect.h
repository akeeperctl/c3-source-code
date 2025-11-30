// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance: Hand to Entity Effect.
// ====
// ==== Support class for the Mastermind Module Instance to render an effect
// ==== between a hand of the Mastermind and an other entity.
// ====
//


#pragma once

#if !defined(MastermindInstanceHandToEntityLinkedEffect_h)
#define MastermindInstanceHandToEntityLinkedEffect_h


#include "MastermindInstanceLinkedEffect.h"


namespace Mastermind
{


// An effect that will be displayed between the Mastermind and a resurrection 
// target.
class MastermindInstanceHandToEntityLinkedEffect : public MastermindInstanceLinkedEffect
{
public:

	MastermindInstanceHandToEntityLinkedEffect();	

	// Access functions:
	void                                   SetEntityID(EntityId entityID);
	void                                   ResetEntityID();
	EntityId                               GetEntityID() const { return m_EntityID; }
	bool                                   IsUsed() const { return (m_EntityID != (EntityId)0); }
	void                                   SetHandIndex(MastermindHandIndex handIndex);
	MastermindHandIndex                    GetHandIndex() const { return m_HandIndex; }


private:

	// The entity ID to which this effect is linked (or 0 if none).
	EntityId                               m_EntityID;

	// The Mastermind hand index to which this effect is linked 
	// (MastermindHandIndex_Invalid if none).
	MastermindHandIndex                    m_HandIndex;
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceHandToEntityLinkedEffect_h)