#ifndef __FRONTENDPARSER_H__
#define __FRONTENDPARSER_H__

// Forward declares
class CMenuData;
class CMenuScreen;

//////////////////////////////////////////////////////////////////////////


namespace FrontEndParser
{
	enum EFlashScreenType
	{
		eFST_Invalid,
		eFST_FrontEnd,
		eFST_Ingame,
		eFST_Other,
	};

	void Read(CMenuData& outData, const char* filePath, EFlashScreenType screenType);
	void Read(CMenuData& outData, const int menu, const bool gameRunning, EFlashScreenType screenType);
	const char* AssembleCurrentPath(const int menu, const bool gameRunning);
}


//////////////////////////////////////////////////////////////////////////

#endif
