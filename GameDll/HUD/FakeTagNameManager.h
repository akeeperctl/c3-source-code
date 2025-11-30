////////////////////////////////////////////////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2002.
// -------------------------------------------------------------------------
//  File name:   FakeTagNameManager.h
//  Version:     v1.00
//  Created:     10/07/2012
//  Description: Lightweight class to allow Tag Name Point Entities to register via scriptbind on creation.
//							 When MP intro's start, this manager will assign each tag point a player Id (if possible)
//							 And trigger the HUD to display tag info for each. These are then removed at the end of the intro.
// -------------------------------------------------------------------------
//  History:
////////////////////////////////////////////////////////////////////////////

#ifndef __FAKE_TAG_NAME_MANAGER_
#define __FAKE_TAG_NAME_MANAGER_

#if _MSC_VER > 1000
#pragma once
#endif

class CFakeTagNameManager 
{
public:
	CFakeTagNameManager();
	~CFakeTagNameManager();

	void RegisterTagPointEntity(EntityId entityId);

	// Bind as many player names (+details) as we can to available tag points (if any)
	void BindRemotePlayersToTagPointEntities();
	void ClearRemotePlayerBindings(); 

private:

	typedef CryFixedArray<EntityId,MAX_PLAYER_LIMIT> TTagPointEntityList;
	TTagPointEntityList	m_registeredTagPointEntities;
};

#endif // __FAKE_TAG_NAME_MANAGER
