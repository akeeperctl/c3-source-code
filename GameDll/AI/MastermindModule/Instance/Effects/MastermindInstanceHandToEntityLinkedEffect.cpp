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


#include "StdAfx.h"

#include "MastermindInstanceHandToEntityLinkedEffect.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MastermindInstanceHandToEntityLinkedEffect --
//
// ============================================================================
// ============================================================================
// ============================================================================


MastermindInstanceHandToEntityLinkedEffect::MastermindInstanceHandToEntityLinkedEffect() :
	m_EntityID((EntityId)0)
	, m_HandIndex(MastermindHandIndex_Invalid)
{
}


// ============================================================================
//	Set the entity ID that is linked to this effect.
//
//	In:		The entity ID or 0 if this effect is no longer linked.
//
void MastermindInstanceHandToEntityLinkedEffect::SetEntityID(const EntityId entityID)
{
	m_EntityID = entityID;
}


// ============================================================================
//	Reset the entity ID so that the linked effect is no longer 'in use.
//
void MastermindInstanceHandToEntityLinkedEffect::ResetEntityID()
{
	m_EntityID = (EntityId)0;
}


// ============================================================================
//	Set the Mastermind hand index to which this effect is linked.
//
//	In:		The Mastermind hand index or MastermindHandIndex_Invalid if not 
//          linked to a hand.
//
void MastermindInstanceHandToEntityLinkedEffect::SetHandIndex(MastermindHandIndex handIndex)
{
	m_HandIndex = handIndex;
}


} // namespace Mastermind