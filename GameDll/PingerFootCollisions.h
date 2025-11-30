////////////////////////////////////////////////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2011.
// -------------------------------------------------------------------------
//  File name:   PingerFootCollisions.h
//  Version:     v1.00
//  Created:     06/07/2011
// -------------------------------------------------------------------------
//  History: Refactored from PingerModule.h/cpp
//
//  The Pinger feet are not actual physical objects since this could cause
//  objects to get stuck in between the legs of him (cars, boxes, players)
//  The code looks for objects around his legs and only allows them to be
//  pushed outwards from the pinger, thus keeping things relaxed.
//
////////////////////////////////////////////////////////////////////////////

#pragma once

#ifndef __PINGER_FOOT_COLLISIONS_H__
#define __PINGER_FOOT_COLLISIONS_H__

struct IEntity;

class CPingerFootCollisions
{
public:
	CPingerFootCollisions();

	void CacheFootJointIDs(IEntity* pEntity);
	void CacheFootPositionsFromCurrentPose(IEntity* pEntity);
	void UpdateFootCollision(IEntity* pEntity);
	void SetFootRadius(float footRadius);

private:
	struct FootColliderData
	{
		FootColliderData() { memset(this, 0, sizeof(FootColliderData)); }

		Vec3 pos[3];
		int16 footJointIDs[3];
		bool jointsAreValid;
	};

	FootColliderData m_footColliderData;
	float m_footRadius;
};

#endif