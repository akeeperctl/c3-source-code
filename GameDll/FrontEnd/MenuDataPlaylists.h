#ifndef __MENUDATA_PLAYLISTS_H__
#define __MENUDATA_PLAYLISTS_H__

#include "FrontEnd/MenuData.h"
#include "GameRulesTypes.h"
#include "PlaylistManager.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////
// Adds buttons for available playlists

class CMenuMPPlaylists: public CMenuObject
{
public:

	CMenuMPPlaylists();
	virtual ~CMenuMPPlaylists();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

private:
	void GetAvailableVariants( const SPlaylist* pList, int &numAvailableVariants, int &availableVariantId );

	CryFixedStringT<16> m_nextScreen;
	CryFixedStringT<16> m_nextScreenIfNoVariantChoices;
};


//////////////////////////////////////////////////////////////////////////
// Adds buttons for available variants based on a playlist

class CMenuMPVariantList: public CMenuObject
{
public:

	CMenuMPVariantList();
	virtual ~CMenuMPVariantList();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

private:

	CryFixedStringT<16> m_nextScreen;
};

//////////////////////////////////////////////////////////////////////////
// Adds buttons for available rank types

class CMenuMPRankList : public CMenuObject
{
public:
	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

private:
	CryFixedStringT<16> m_nextScreen;
	CryFixedStringT<64> m_rankedImgPath;
	CryFixedStringT<64> m_unrankedImgPath;
};

//////////////////////////////////////////////////////////////////////////
// Adds options for game modes

class CMenuMPGameModeButton : public CMenuObject
{
public:
	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

private:
	CryFixedStringT<16> m_nextScreen;
	CryFixedStringT<32> m_rulesString;
	CryFixedStringT<32> m_descString;
	CryFixedStringT<64> m_imagePath;
};

//////////////////////////////////////////////////////////////////////////
// Button for gamemodes (private games)

class CMenuMPPrivateMatchGamemodeList : public CMenuObject
{
public:
	CMenuMPPrivateMatchGamemodeList() {}
	virtual ~CMenuMPPrivateMatchGamemodeList() {}

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	// ~CMenuObject
};

//////////////////////////////////////////////////////////////////////////
// Adds buttons for available variants for the current gamemode (private games only)
class CMenuMPPrivateMatchVariantList : public CMenuObject
{
public:
	CMenuMPPrivateMatchVariantList() {}
	virtual ~CMenuMPPrivateMatchVariantList() {}

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	// ~CMenuObject
};

//////////////////////////////////////////////////////////////////////////
// Adds buttons for available maps for the current gamemode (private games)

class CMenuMPLevelList : public CMenuObject
{
public:
	struct SLevelButtonInfo
	{
		SLevelButtonInfo(const char* displayName, const char* infoName, const int dlc);
		static bool Compare ( SLevelButtonInfo elem1, SLevelButtonInfo elem2 );
		string m_displayName;
		const char* m_infoName;
		int m_dlc;
	};

	typedef std::vector<SLevelButtonInfo> TLevelButtonInfo;

	static int GetLevelIndex(const char *pLevelName);
	static void GetSortedLevelList(TLevelButtonInfo &outLevels);

public:
	CMenuMPLevelList();
	virtual ~CMenuMPLevelList();

	virtual void Announce(IFlashPlayer* pPlayer);

};


//////////////////////////////////////////////////////////////////////////
// Game mode switch option (PC quick match)

class CMenuSwitchGameMode: public CMenuSwitch
{
private:
	typedef CMenuSwitch inherited;

public:
	virtual ~CMenuSwitchGameMode();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);

private:
	CryFixedStringT<32> m_descString;
	CryFixedStringT<64> m_imagePath;
	EGameMode m_censusGameMode;

	typedef CryFixedArray<CMenuSwitchGameMode*, 16> TSwitchGamemodesArray;
	static TSwitchGamemodesArray s_gamemodeSwitchesArray;
};


//////////////////////////////////////////////////////////////////////////

#endif /* __MENUDATA_PLAYLISTS_H__ */
