#ifndef __GAME_SERIAL_KEY_FILE_UTILS_H__
#define __GAME_SERIAL_KEY_FILE_UTILS_H__

//-----------------------------------------

#define FE_SOLID_SHIELD_SERIAL_PATH "\\SolidShield\\361F0237BE7E5793B9BDFEC1657C6962\\Serial.txt"
#define FE_SOLID_SHIELD_MAX_LENGTH 24 // 4*5 + 4 dashes
#define FE_SOLID_SHEILD_INPUT_RESTRICT "A-Za-z0-9\\-" // Flash input restrict
#define FE_SOLID_SHEILD_VALID_CHARACTERS "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-" // Uppercase only - code before checking should convert lower to upper

//-----------------------------------------

namespace GameSerialKeyFileUtils 
{
#if USE_CRYLOBBY_GAMESPY

	string GetSerialFromFile();	// Gets the serial key from the SolidShield serial file, if found
	bool CheckAndFixSerialDashes(CryFixedStringT<FE_SOLID_SHIELD_MAX_LENGTH> &serialUpper);
	bool VerifySerialSyntax(const char* serial);

#endif
}



#endif // __GAME_SERIAL_KEY_FILE_UTILS_H__