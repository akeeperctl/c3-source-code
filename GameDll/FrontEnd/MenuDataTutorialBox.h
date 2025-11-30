#ifndef __MENU_DATA_TUTORIAL_BOX_H___
#define __MENU_DATA_TUTORIAL_BOX_H___
#pragma once

#include "FrontEnd/MenuData.h"
struct IFlashVariableObject;

class CMenuDataTutorialBox: public CMenuObject
{
public:
	CMenuDataTutorialBox(const XmlNodeRef tutorialNode);
	virtual ~CMenuDataTutorialBox(void);

	virtual void Close();
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Update(float frameTime);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);

private:
	void ReadFromXml(const XmlNodeRef tutorialNode);

private:
	IFlashVariableObject* m_object;
	typedef std::map<uint32, unsigned int> TTutorials;

	TTutorials m_tutorials;
};
#endif