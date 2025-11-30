/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description: Default nano suit mode 
-------------------------------------------------------------------------
History:
- 14-04-2010: Created by Benito G.R.

*************************************************************************/

#ifndef _NANOMODE_DEFAULT_H_
#define _NANOMODE_DEFAULT_H_

#include "NanoSuitDefs.h"


class CNanoModeDefault: public INanoMode
{

public:

	CNanoModeDefault(CNanoSuit& nanoSuit);
	virtual ~CNanoModeDefault();

	//INanoMode
	virtual void Release();

	virtual void Reset();
	virtual void Activate(bool activate);
	virtual void Update(float frameTime);
	virtual void ProcessEvent(const SNanoSuitEvent& event);
	virtual ENanoSuitDisableState GetDesiredDisableState() const; 

	virtual void GetMemoryUsage(ICrySizer* s) const;

	virtual ENanoSuitMode GetType() const;
	//~INanoMode

private:

	CNanoSuit&	m_nanoSuit;
};

#endif //_NANOMODE_DEFAULT_H_