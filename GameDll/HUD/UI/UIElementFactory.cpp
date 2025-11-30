
#include "StdAfx.h"

#include "HUD/UI/UIElementFactory.h"

#include "HUD/HUDDefines.h"
#include "HUD/HUD.h"

#include "HUD/UI/UIObjectives.h" // TODO: Remove
#include "HUD/UI/UINewDamageIndicator.h"

//----------------------------------------------------------------------------
EUISubElementType ElementFactory::GetElementType(const char *tagName)
{
	if(!stricmp(tagName, "MissionObjectives"))
		return eSET_MISSIONOBJECTIVES;
	else if(!stricmp(tagName, "NewDamageIndicator"))
		return eSET_NEWDAMAGEINDICATOR;
	else if(!stricmp(tagName, "Position") || !stricmp(tagName, "Size") || !stricmp(tagName, "targeted_color"))
		return eSET_IGNOREME;

	return eSET_UNKOWN;

}

//----------------------------------------------------------------------------
IHUDUIElement* ElementFactory::GetClassInstance(const char* className)
{
	EUISubElementType eType = GetElementType(className);

#if IS_HUD_DEV
	if( eType == eSET_UNKOWN )
	{
		HUDWarning( "[HUD] Unknown UI element: class=\"%s\" type=%d", className, eType);
	}
#endif //IS_HUD_DEV

	switch(eType)
	{
	case eSET_NEWDAMAGEINDICATOR:
		return new CUINewDamageIndicator();

	case eSET_MISSIONOBJECTIVES:
		return new CUIMissionObjectives();

	case eSET_IGNOREME :
		return NULL;

	default :
		HUDWarning(  "[HUD_Impl] Completely unknown UIElement type '%s'.", className );
		return NULL;
	}
}