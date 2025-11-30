#ifndef __MENUDATAMANUAL_H__
#define __MENUDATAMANUAL_H__

#include "FrontEnd/MenuData.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////


class CMenuDigitalManual: public CMenuObject
{
public:

	CMenuDigitalManual();
	virtual ~CMenuDigitalManual();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();

private:

	size_t m_numPages;
};


//////////////////////////////////////////////////////////////////////////

#endif //__MENUDATAMANUAL_H__
