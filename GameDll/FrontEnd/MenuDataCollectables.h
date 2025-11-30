#ifndef __MENUDATACOLLECTABLES_H__
#define __MENUDATACOLLECTABLES_H__

#include "FrontEnd/MenuData.h"
#include "PersistantStats.h"
#include "FrontEnd/MinigameFramework/MinigameFrameworkTypes.h"

struct IFlashPlayer;

//////////////////////////////////////////////////////////////////////////

class CMenuAssetButton: public CMenuButton
{
public:

	CMenuAssetButton();
	virtual ~CMenuAssetButton();

	// CMenuButton
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Initialize(const XmlNodeRef paramNode); // TODO: Change return type to bool and refactor all classes
	// CMenuButton

	const char* GetAssetID() const { return m_assetID.c_str(); }
	void SetAssetID(const char* szAssetID) { m_assetID = szAssetID; }
	const char* GetImage() const { return m_image.c_str(); }
	void SetImage(const char* szImage) { m_image = szImage; }
	const char* GetAudio() const { return m_audio.c_str(); }
	void SetAudio(const char* szAudio) { m_audio = szAudio; }
	const char* GetVideo() const { return m_video.c_str(); }
	void SetVideo(const char* szVideo) { m_video = szVideo; }
	const char* GetDesc() const { return m_desc.c_str(); }
	void SetDesc(const char* szDesc) { m_desc = szDesc; }
	bool IsLocked() const { return m_bLocked; }
	void SetLocked(bool bLocked) { m_bLocked = bLocked; }
	bool IsNewUnlocked() const { return m_bNewUnlocked; }
	void SetNewUnlocked(bool bNewUnlocked) { m_bNewUnlocked = bNewUnlocked; }
	EMapPersistantStats GetMapAssetType() const { return m_mapAssetType; }

private:
	CryFixedStringT<64> m_assetID;
	CryFixedStringT<64> m_image;
	CryFixedStringT<64> m_audio;
	CryFixedStringT<64> m_video;
	CryFixedStringT<64> m_desc;
	EMapPersistantStats	m_mapAssetType;
	bool								m_bHasMapAssetType;
	bool								m_bLocked;
	bool								m_bNewUnlocked;
};

//////////////////////////////////////////////////////////////////////////

class CMenuAssetScreen : public CMenuScreen
{
public:

	CMenuAssetScreen();
	virtual ~CMenuAssetScreen();

	// CMenuScreen
	virtual void AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons = true);
	virtual void Close();
	virtual void Initialize(const XmlNodeRef paramNode); // TODO: Change return type to bool and refactor all classes
	virtual CMenuObject* InitializeChild(const XmlNodeRef paramNode);
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	virtual void Update(float frameTime);
	virtual void OnCommand(const char* command, const char* param);
	virtual void SetCurrentHighlight(int highlight);
	//~CMenuScreen

	virtual void UpdateAssetData();
	bool HasNewUnlocked() const { return m_bHasNewUnlocked; }
	void SetHasNewUnlocked(bool bHasNewUnlocked) { m_bHasNewUnlocked = bHasNewUnlocked; }
	int GetNumUnlockedAssets() const;
	int GetNumTotalAssets() const;
	CMenuAssetButton* GetAssetButton(int iIndex) const;
	CMenuAssetButton* FindAssetButtonByAssetID(const char* szName) const;
	EMapPersistantStats GetMapAssetType() const { return m_mapAssetType; }
	
	static EMapPersistantStats GetMapAssetTypeFromStr(const char* szMapAssetType);
	static CMenuAssetScreen* GetAssetScreen(const char* szName);

protected:
	void UpdateAudio();
	void UpdateZoomed();

	typedef std::vector<CMenuAssetButton*> AssetButtons;

	CryFixedStringT<64> m_currentAudioTheme;
	CryFixedStringT<64> m_currentAudioMood;
	CryFixedStringT<16> m_unlockedPadButtonDisplay;
	AssetButtons				m_assetButtons;
	EMapPersistantStats	m_mapAssetType;
	bool								m_bUsesMapAsset;
	bool								m_bHasNewUnlocked;
	bool								m_bUpdateAudioVisuals; // Used to update time bar each frame
	bool								m_bDisableImageZoom;
	bool								m_bMusicSwitched;
	bool								m_bMusicPausedForMovie;
	bool								m_bZoomed;
	bool								m_bForceUpdateAssetData;
};

//////////////////////////////////////////////////////////////////////////

class CMenuImageGalleryButton: public CMenuAssetButton
{
public:
	CMenuImageGalleryButton();
	virtual ~CMenuImageGalleryButton();

	// CMenuAssetButton
	virtual void Initialize(const XmlNodeRef paramNode); // TODO: Change return type to bool and refactor all classes
	// CMenuAssetButton

	const char* GetOrigCaption() const { return m_origCaption.c_str(); }
	const char* GetOrigTooltip() const { return m_origTooltip.c_str(); }
	const char* GetOrigImage() const { return m_origImage.c_str(); }

private:
	CryFixedStringT<64> m_origCaption;
	CryFixedStringT<64> m_origTooltip;
	CryFixedStringT<64> m_origImage;
};

//////////////////////////////////////////////////////////////////////////

class CMenuImageGalleryScreen : public CMenuAssetScreen
{
public:

	CMenuImageGalleryScreen() : CMenuAssetScreen()
	{
		SetScreenClassType(eMSCT_ImageGallery); 
	}
	virtual ~CMenuImageGalleryScreen() {};

	// CMenuAssetButton
	virtual CMenuObject* InitializeChild(const XmlNodeRef paramNode);
	// CMenuAssetButton

	void SetReplaceText(const char* szText);

private:
	typedef std::vector<CMenuImageGalleryButton*> ImageGalleryButtons;

	ImageGalleryButtons m_imageGalleryButtons;
};

//////////////////////////////////////////////////////////////////////////

class CMenuAssetUnlockButton: public CMenuAssetButton
{
public:

	CMenuAssetUnlockButton();
	virtual ~CMenuAssetUnlockButton();

	// CMenuAssetButton
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Initialize(const XmlNodeRef paramNode); // TODO: Change return type to bool and refactor all classes
	// CMenuAssetButton
};

//////////////////////////////////////////////////////////////////////////

class CMenuAssetUnlockScreen : public CMenuAssetScreen, public IMinigameEventListener
{
public:

	CMenuAssetUnlockScreen()
	: CMenuAssetScreen()
	, m_unlockDifficulty("")
	{
		SetScreenClassType(eMSCT_AssetScreen); 
	}
	virtual ~CMenuAssetUnlockScreen() {};

	// CMenuAssetScreen
	virtual void OnCommand(const char* command, const char* param);
	// CMenuAssetScreen

	// IMinigameEventListener
	virtual void OnMinigameEvent(const EMinigameEvent event);
	// ~IMinigameEventListener

private:
	CryFixedStringT<16> m_unlockDifficulty;
};

//////////////////////////////////////////////////////////////////////////

class CMenuMainScreen : public CMenuAssetScreen
{
public:
	CMenuMainScreen() {};
	virtual ~CMenuMainScreen() {};

	virtual void AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons = true);
	virtual void SetCurrentHighlight(int highlight) {}

};

//////////////////////////////////////////////////////////////////////////

class CMenuExtrasScreen : public CMenuAssetScreen
{
public:
	CMenuExtrasScreen()
	: CMenuAssetScreen()
	, m_fKCodeActive(0.0f)
	, m_bKCodeActive(false)
	{}
	virtual ~CMenuExtrasScreen() {};

	// CMenuAssetScreen
	virtual void AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons = true);
	virtual void UpdateAssetData();
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	virtual void SetCurrentHighlight(int highlight) {}
	virtual void Update(float frameTime);
	//~CMenuAssetScreen

	bool IsAnalogInput(const SInputEvent &rInputEvent);

private:
	float m_fKCodeActive;
	bool m_bKCodeActive;
};

//////////////////////////////////////////////////////////////////////////

class CMenuCollectablesScreen : public CMenuAssetScreen
{
public:
	CMenuCollectablesScreen() {}
	virtual ~CMenuCollectablesScreen() {};

	// CMenuAssetScreen
	virtual void UpdateAssetData();
	//~CMenuAssetScreen
};

//////////////////////////////////////////////////////////////////////////

class CMenuReplayMissionButton: public CMenuAssetButton
{
public:

	CMenuReplayMissionButton();
	virtual ~CMenuReplayMissionButton();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

protected:

	virtual bool IsValid();

	CryFixedStringT<32> m_restrict;

};

//////////////////////////////////////////////////////////////////////////

class CMenuTutorialButton: public CMenuReplayMissionButton
{
public:

	CMenuTutorialButton();
	virtual ~CMenuTutorialButton();

protected:

	virtual bool IsValid();

};

//////////////////////////////////////////////////////////////////////////

#endif
