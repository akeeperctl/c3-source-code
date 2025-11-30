/*************************************************************************
	Crytek Source File.
	Copyright (C), Crytek Studios, 2011.
	-------------------------------------------------------------------------
	$Id$
	$DateTime$
	Description: 
		Interface for recent players manager events

	-------------------------------------------------------------------------
	History:
	- 07:09:2012  : Created by Jim Bamford

*************************************************************************/

#ifndef __I_RECENTPLAYERSMGREVENTLISTENER_H__
#define __I_RECENTPLAYERSMGREVENTLISTENER_H__

#if _MSC_VER > 1000
# pragma once
#endif

#include "Network/GameNetworkDefines.h"

class IRecentPlayersMgrEventListener
{
public:
	virtual ~IRecentPlayersMgrEventListener() {}

	virtual void UpdatedRecentPlayers() = 0;
};

#endif // __I_RECENTPLAYERSMGREVENTLISTENER_H__ 
