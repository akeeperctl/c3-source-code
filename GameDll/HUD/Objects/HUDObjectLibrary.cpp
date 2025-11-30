// AnimalLibrary.cpp
#include "StdAfx.h"

#include <TypeLibrary.h>
#include "HUD/IHUDObject.h"

#ifdef SOFTCODE
// Pull in the system and platform util functions
#include <platform_impl.h>
#endif

IMPLEMENT_TYPELIB(IHUDObject, "HUDObjects")
