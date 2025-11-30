#include "StdAfx.h"

#include "UITagNames.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUD.h"

#include "Player.h"
#include "Actor.h"
#include "ReplayActor.h"
#include "HUD/HUDCVars.h"
#include "HUD/ScreenLayoutManager.h"
#include <IVehicleSystem.h>

void GetTagNameAABBPosition( IEntity* pEntity, Vec3* pOut_WorldSpace )
{
	AABB entAABB;
	pEntity->GetWorldBounds(entAABB);
	pOut_WorldSpace->z = entAABB.max.z;
	pOut_WorldSpace->x = 0.5f * (entAABB.min.x + entAABB.max.x);
	pOut_WorldSpace->y = 0.5f * (entAABB.min.y + entAABB.max.y);
}

bool CheckActorIsInValidStateToShowTagName(IActor * pActor)
{
	return (pActor->GetSpectatorMode() == CActor::eASM_None) && (g_pGame->GetHUD()->GetCVars()->hud_tagnames_showOverCorpses || !pActor->IsDead());
}

bool GetTagNameDistanceWorld(Vec3* pOut_WorldSpace, float* pOut_Distance)
{
	float fDistance = ( (*pOut_WorldSpace)-gEnv->pSystem->GetViewCamera().GetPosition()).len();

	// Adjust distance when zoomed. Default fov is 60, so we use (1/(60*pi/180)=3/pi)
	fDistance *= 3.0f * gEnv->pRenderer->GetCamera().GetFov() / gf_PI;

	*pOut_Distance = fDistance;

	// Offset in Z
	CHUD* pHud = g_pGame->GetHUD();
	CHUDCVars* pCvars = pHud->GetCVars();

	float zOffset = 0.0f;

	const float fMinDistance = pCvars->hud_tagnames_zoffset_nearDist;

	if(fDistance < fMinDistance)
	{
		const float fMinOffset = pCvars->hud_tagnames_zoffset_nearOffset;
		zOffset = fMinOffset;
	}
	else 
	{
		const float fMidDistance = pCvars->hud_tagnames_zoffset_midDist;

		if(fDistance < fMidDistance)
		{
			const float fMinOffset = pCvars->hud_tagnames_zoffset_nearOffset;
			const float fMidOffset = pCvars->hud_tagnames_zoffset_midOffset;
			const float nearMidNormDist = (fDistance - fMinDistance) / (fMidDistance - fMinDistance);
			zOffset = fMinOffset + (fMidOffset-fMinOffset)*nearMidNormDist;
		}
		else 
		{
			const float fMaxDistance = pCvars->hud_tagnames_zoffset_farDist;

			if(fDistance < fMaxDistance)
			{
				const float fMidOffset = pCvars->hud_tagnames_zoffset_midOffset;
				const float fMaxOffset = pCvars->hud_tagnames_zoffset_farOffset;
				const float midFarNormDist = (fDistance - fMidDistance) / (fMaxDistance - fMidDistance);
				zOffset = fMidOffset + (fMaxOffset-fMidOffset)*midFarNormDist;
			}
			else
			{
				return false;
			}
		}
	}

	pOut_WorldSpace->z += zOffset;

	//DEBUG_TAGNAMES( "ZOffset: %f", zOffset );

	return true;
}

bool GetTagNamePositionWorld(IEntity* pEntity, Vec3* pOut_WorldSpace, float* pOut_Distance, CReplayActor* pReplayActor /*= NULL*/)
{ 
	assert(pEntity);

	bool bDead = false;
	IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
	if( pActor )
	{
		bDead = pActor->IsDead();
	}
	else if( pReplayActor )
	{
		bDead = (pReplayActor->m_flags & eRAF_Dead);
	}

	if( bDead )
	{
		GetTagNameAABBPosition(pEntity, pOut_WorldSpace);
	}
	else
	{
		Matrix34 matWorld;

		if( pActor )
		{
			CActor* pCActor = static_cast<CActor*>(pActor);
			const QuatT& headPos = pCActor->GetBoneTransform(BONE_HEAD);
			matWorld = pEntity->GetWorldTM() * Matrix34(headPos);
		}
		else if (pReplayActor)
		{
			const QuatT& headPos = pReplayActor->GetHeadPos();
			matWorld = pEntity->GetWorldTM() * Matrix34(headPos);
		}
		else
		{
			matWorld = pEntity->GetWorldTM();
		}

		*pOut_WorldSpace = matWorld.GetTranslation();

	}

	return GetTagNameDistanceWorld(pOut_WorldSpace, pOut_Distance);	
}

bool GetTagNamePositionWorldForVehicle(IVehicle* pVehicle, Vec3* pOut_WorldSpace, float* pOut_Distance)
{
	assert(pVehicle);

	IVehicleHelper* pHelper = pVehicle->GetHelper("tag_name_pos");
	if(pHelper)
	{
		Matrix34 mat;
		pHelper->GetWorldTM(mat);
		*pOut_WorldSpace = mat.GetTranslation();
	}
	else
	{
		GetTagNameAABBPosition(pVehicle->GetEntity(), pOut_WorldSpace);
	}

	return GetTagNameDistanceWorld(pOut_WorldSpace, pOut_Distance);	
}

bool GetTagNamePositionScreen(STagInfo::EEntityType entityType, const Vec3 &worldSpace, Vec3* pOut_ScreenSpace, float* pOut_Scale, const float fDistance)
{
	CHUD* pHud = g_pGame->GetHUD();
	if(pHud)
	{
		const ScreenLayoutManager* pScreenLayout = pHud->GetLayoutManager();
		Vec3 screenSpace(0.f,0.f,0.f);

		pScreenLayout->GetWorldPositionInScreenSpace( worldSpace, &screenSpace );

		//things outside the range and typically behind you
		if(fabsf(screenSpace.z) > 1.0f)
		{
			return false;
		}

		pOut_ScreenSpace->Set(screenSpace.x, screenSpace.y, screenSpace.z);

		float virtualWidth = pScreenLayout->GetVirtualWidth();
		float virtualHeight = pScreenLayout->GetVirtualHeight();

		if (screenSpace.x > 0.0f && screenSpace.y > 0.0f && screenSpace.x < virtualWidth && screenSpace.y < virtualHeight)
		{
			CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();

			float fScale = 0.0f;

			const float fMinDistance = pCvars->hud_tagnames_scale_nearDist;
			const float fMinScale = pCvars->hud_tagnames_scale_nearScale;

			if(fDistance < fMinDistance)
			{
				fScale = fMinScale;
			}
			else 
			{
				const float fMidDistance = pCvars->hud_tagnames_scale_midDist;
				const float fMidScale = pCvars->hud_tagnames_scale_midScale;

				if(fDistance < fMidDistance)
				{
					const float nearMidNormDist = (fDistance - fMinDistance) / (fMidDistance - fMinDistance);
					fScale = fMinScale + (fMidScale-fMinScale)*nearMidNormDist;
				}
				else 
				{
					const float fMaxDistance = entityType == STagInfo::eET_Vehicle ? pCvars->hud_tagnames_scale_vehicleFarDist : pCvars->hud_tagnames_scale_farDist;

					if(fDistance < fMaxDistance)
					{
						const float fMaxScale = pCvars->hud_tagnames_scale_farScale;
						const float midFarNormDist = (fDistance - fMidDistance) / (fMaxDistance - fMidDistance);
						fScale = fMidScale + (fMaxScale-fMidScale)*midFarNormDist;
					}
					else
					{
						return false;
					}
				}
			}

			*pOut_Scale = fScale;

			return true;
		}
	}

	return true;
}
