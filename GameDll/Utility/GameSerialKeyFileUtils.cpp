#include "StdAfx.h"
#include "Utility/GameSerialKeyFileUtils.h"

/////////////////////////////////////////////////////////

#if defined(WIN32) || defined(WIN64)
#define __IEntity_INTERFACE_DEFINED__		// HAX to resolve IEntity redefinition
#include <shlobj.h>											// For SHGetFolderPath to get path for SolidShield serial
#endif

/////////////////////////////////////////////////////////

#if USE_CRYLOBBY_GAMESPY

string GameSerialKeyFileUtils::GetSerialFromFile()
{
	char szAppData[_MAX_PATH];
	if(SUCCEEDED(SHGetFolderPath(NULL, CSIDL_COMMON_APPDATA, NULL, 0, szAppData)))
	{
		string ssSerialPath(szAppData);
		ssSerialPath += FE_SOLID_SHIELD_SERIAL_PATH;

		FILE * serialFile = gEnv->pCryPak->FOpen(ssSerialPath.c_str(),"rt");
		if (serialFile)
		{
			char ssSerialData[FE_SOLID_SHIELD_MAX_LENGTH+1]; // Plus null term
			memset(ssSerialData, 0, sizeof(ssSerialData));

			gEnv->pCryPak->FRead(ssSerialData, sizeof(ssSerialData), serialFile);
			gEnv->pCryPak->FClose(serialFile);
			ssSerialData[sizeof(ssSerialData)-1]=0;

			return ssSerialData;
		}
		else
		{
			CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Failed to read serial file from %s", ssSerialPath.c_str());
		}
	}
	else
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Failed to get serial app path");
	}

	return "";
}

bool GameSerialKeyFileUtils::CheckAndFixSerialDashes(CryFixedStringT<FE_SOLID_SHIELD_MAX_LENGTH> &serialUpper)
{
	if (serialUpper.empty())
		return false;

	if (serialUpper.find('-') != string::npos)
		return false;

	const int numDashes = 4;
	const int blockSize = 4;

	if (serialUpper.size() > FE_SOLID_SHIELD_MAX_LENGTH - numDashes)
	{
		serialUpper.erase(FE_SOLID_SHIELD_MAX_LENGTH - numDashes, numDashes);
	}

	int currentBlockPos = blockSize;
	int addedDashes = 0;
	while(currentBlockPos < serialUpper.size())
	{
		serialUpper.insert(currentBlockPos, '-');
		++addedDashes;

		currentBlockPos += blockSize + 1; // plus dash
	}

	return (addedDashes==4);
}

bool GameSerialKeyFileUtils::VerifySerialSyntax(const char* serial)
{
	if (serial == NULL)
		return false;

	size_t serialLen = strlen(serial);
	if( serialLen != FE_SOLID_SHIELD_MAX_LENGTH )	// XXXX-XXXX-XXXX-XXXX-XXXX
		return false;

	if( (serial[4] != '-') || (serial[9] != '-') || (serial[14] != '-') || (serial[19] != '-'))	// Has the dashes
		return false;

	size_t pos = strspn( serial, FE_SOLID_SHEILD_VALID_CHARACTERS );
	if ( pos < serialLen ) // Contain invalid characters
	{
		return false;
	}

	return true;
}
#endif

