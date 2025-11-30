/************************************************************************/
/* UI Tag Names
/************************************************************************/

#ifndef UI_TAG_NAMES_H
#define UI_TAG_NAMES_H

//////////////////////////////////////////////////////////////////////////

#include "HUD/HUDDefines.h"
#include "HUD/Objects/HUD_Tagnames_TagInfo.h"

class CReplayActor;

void GetTagNameAABBPosition(IEntity* pEntity, Vec3* pOut_WorldSpace);
bool CheckActorIsInValidStateToShowTagName(IActor * pActor);
bool GetTagNameDistanceWorld(Vec3* pOut_WorldSpace, float* pOut_Distance);
bool GetTagNamePositionWorld(IEntity* pEntity, Vec3* pOut_WorldSpace, float* pOut_Distance, CReplayActor* pReplayActor = NULL );
bool GetTagNamePositionScreen(STagInfo::EEntityType entityType, const Vec3 &worldSpace, Vec3* pOut_ScreenSpace, float* pOut_Scale, const float fDistance);
bool GetTagNamePositionWorldForVehicle(IVehicle* pVehicle, Vec3* pOut_WorldSpace, float* pOut_Distance);

#endif //~UI_TAG_NAMES_H