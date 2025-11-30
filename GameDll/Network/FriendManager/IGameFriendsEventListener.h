/*************************************************************************
	Crytek Source File.
	Copyright (C), Crytek Studios, 2011.
	-------------------------------------------------------------------------
	$Id$
	$DateTime$
	Description: 
		Interface for game friend manager events

	-------------------------------------------------------------------------
	History:
	- 17:11:2011  : Created by Ben Johnson

*************************************************************************/

#ifndef _IGAME_FRIENDS_EVENT_LISTENER_H_
#define _IGAME_FRIENDS_EVENT_LISTENER_H_

#if _MSC_VER > 1000
# pragma once
#endif

#include "Network/GameNetworkDefines.h"

class IGameFriendsEventListener
{
public:
	enum EFriendListenerEvent
	{
		eFLE_StartGettingFriendsList = 0,
		eFLE_FinishedGettingFriendsList,
	};

	virtual ~IGameFriendsEventListener() {}

	virtual void UpdatedFriendsList() = 0;
	virtual void UpdatedFriendsPlaygroupDetails() = 0;

	virtual void FriendEvent(EFriendListenerEvent frientEvent) = 0;

	virtual void StartSearching(const char *pSearchString) = 0;
	virtual void FinishedSearching() = 0;

};

#endif // _IGAME_FRIENDS_EVENT_LISTENER_H_
