#ifndef __MENUDATA_MP_NETWORK_DEBUG_H__
#define __MENUDATA_MP_NETWORK_DEBUG_H__

#include "FrontEnd/MenuData.h"
#include "DebugUtility/DebugDataCollectionHub.h"

//////////////////////////////////////////////////////////////////////////

class CMenuMPNetworkDebug : public CMenuObject
{
private:

public:
	CMenuMPNetworkDebug();
	virtual ~CMenuMPNetworkDebug(){}

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void Update(float frameTime);
	// ~CMenuObject

	static bool IsActive(){return m_bActive;}

private:
	void SetText(const CDebugDataCollectionHub::TTextBuffer &buffer);

private:

	IFlashVariableObject *	m_pText;
	static bool m_bActive; 
};

#endif // ~__MENUDATA_MP_NETWORK_DEBUG_H__
