/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Helper function to determine which file should be the source
of GameSpy login credentials

-------------------------------------------------------------------------
History:
- 22/09/2010 : Created by Paul Mikell

*************************************************************************/

#include "StdAfx.h"
#include "Game.h"

#if USE_CRYLOBBY_GAMESPY

#include "CryWindows.h"

int CGame::GetGameSpyApplicationInstance()
{
	int			instance;
	string	suffix;

	for ( instance = 0; ; ++instance )
	{
		suffix.Format( "(%d)", instance );

		HANDLE instanceMutex = CreateMutex( NULL, TRUE, "GameSpyApplication" + suffix );
		// search for duplicates
		if ( GetLastError() != ERROR_ALREADY_EXISTS )
		{
			break;
		}
		else
		{
			CloseHandle( instanceMutex );
		}
	}

	return instance;
}

#endif
