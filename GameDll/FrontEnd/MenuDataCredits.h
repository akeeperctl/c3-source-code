#ifndef __MENUDATACREDITS_H__
#define __MENUDATACREDITS_H__

#include "FrontEnd/MenuData.h"

//////////////////////////////////////////////////////////////////////////

#define CREDITS_MAX_SHOTS 8
#define CREDITS_MAX_ENEMIES 8

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;
class CItem;

//////////////////////////////////////////////////////////////////////////


class CMenuCredits: public CMenuObject
{
public:

	CMenuCredits();
	virtual ~CMenuCredits();

	virtual void Announce(IFlashPlayer* pPlayer);
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual void Close();
	virtual void Update(float frameTime);
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);

private:

	IFlashVariableObject* m_baseObject;
	IFlashVariableObject* m_menuLine;

	bool	m_checkVideo;
};


//////////////////////////////////////////////////////////////////////////

#endif //__MENUDATACREDITS_H__
