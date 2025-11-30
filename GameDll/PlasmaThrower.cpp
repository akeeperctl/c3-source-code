#include "StdAfx.h"
#include "PlasmaThrower.h"
#include "Actor.h"



void CPlasmaThrower::Drop(float impulseScale, bool selectNext, bool byDeath)
{
	BaseClass::Drop(impulseScale, selectNext, byDeath);

	DrawSlot(eIGS_ThirdPerson, true);
}



void CPlasmaThrower::Select(bool select)
{
	BaseClass::Select(select);

	if (select)
	{
		CActor* ownerActor = GetOwnerActor();

		if (ownerActor)
		{
			const bool ownerIsAI = !ownerActor->IsPlayer();

			if (ownerIsAI)
				DrawSlot(eIGS_ThirdPerson, false);
		}
	}
}
