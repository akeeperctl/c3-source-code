#ifndef __MENUDATA_H__
#define __MENUDATA_H__

#include "FrontEnd/PadButtonsDisplay.h"
#include "FrontEnd/FlashFrontEndTypes.h"
#include "FrontEnd/FrontEndParser.h"
#include "FrontEnd/FrontEndVideo.h"
#include "Network/GameNetworkDefines.h"
#include "Network/FriendManager/GameFriendDefines.h"
#include "FrontEnd/Multiplayer/PersistantStatsDebugScreenDefines.h"


//////////////////////////////////////////////////////////////////////////
enum EMenuScreenClassType // Allow safe casting
{
	eMSCT_Screen = 0,
	eMSCT_AssetScreen = 1,
	eMSCT_ImageGallery = 2,
};

enum EFlashFrontEndScreens
{
	eFFES_unknown,         /* screen with no name defined in code */
	eFFES_auto_first,      /* first screen in the menu data */
	eFFES_restore_stack,   /* restores a previous stored stack */
	eFFES_main,
	eFFES_tosscreen,
	eFFES_saveicon,
	eFFES_map,
	eFFES_splashscreen,
	eFFES_game_select,
	eFFES_options,
	eFFES_credits,
	eFFES_attachments,
	eFFES_perks,
	eFFES_profile_login,
	eFFES_play_online,
	eFFES_play_lan,
	eFFES_create_game,
	eFFES_lobby_browser,
	eFFES_reputation,
	eFFES_game_lobby,
	eFFES_invalid,
	eFFES_leaderboards,
	eFFES_equipment_select,
	eFFES_equipment_selectOLD,
	eFFES_equipment_customize,
	eFFES_equipment_customiseC3,
	eFFES_scoreboard,
	eFFES_endgame_breakdown,
#if PERSISTANTS_STATS_DEBUG_SCREEN
	eFFES_endgame_debugstats,
#endif //#if PERSISTANTS_STATS_DEBUG_SCREEN
	eFFES_infiction_weaponcustomize,
	eFFES_imagegallery,
	eFFES_vehiclekeys,
	eFFES_musicscore,
	eFFES_videos,
	eFFES_flashbacks,
	eFFES_emailconversation,
	eFFES_dogtags,
	eFFES_matchsettings,
	eFFES_matchsettings_options,
	eFFES_matchsettings_change_gametype,
	eFFES_matchsettings_change_map,
	eFFES_choose_playlist,
	eFFES_choose_variant,
	eFFES_choose_team,
	eFFES_my_crysis,
	eFFES_mycrysis_tosscreen,
	eFFES_mycrysis_tosscreen_console,
	eFFES_mycrysis_signup,
	eFFES_options_stereo,
	eFFES_graphicoptions,
	eFFES_advgraphicoptions,
	eFFES_assessment_categories,
	eFFES_choose_rank,
	eFFES_choose_gametype,
	eFFES_overscanBorders_initial,
	eFFES_overscanBorders_setup,
	eFFES_blaze_wait,
	eFFES_blaze_login,
	eFFES_blaze_console_login,
	eFFES_blaze_console_create,
	eFFES_blaze_console_password,
	eFFES_blaze_console_forgot_password,
	eFFES_player_profile,
	eFFES_player_profile_local,
	eFFES_pii_optin
};

enum EFlashMenuScreenFlags
{
	eFMSF_None = 0,
	eFMSF_RememberHighlight						= BIT(1),			/* Store the previously highlighted menu option and when going back to that page highlight it. */
	eFMSF_KeepInStack									= BIT(2),			/* Keeps the screen in the menu stack to go back to. */
	eFMSF_AllowTabSwitchingNext				= BIT(3),			/* Allows forward screen switching by pressing the shoulder buttons */
	eFMSF_AllowTabSwitchingPrevious		= BIT(4),			/* Allows backward screen switching by pressing the shoulder buttons */
	eFMSF_ShowLine										= BIT(5),			/* Show the vertical alignment line */
	eFMSF_ReturnImmediately						= BIT(6),			/* Immediately returns to the previous screen after announcing the screen, mainly used for videos */
	eFMSF_NoIngameBackground					= BIT(7),			/* Don't show darkened background behind this menu in game */
	eFMSF_NoProfileDisplay						= BIT(8),			/* Don't show profile name on the screen */
	eFMSF_DimBackground								= BIT(9),			/* Dim the New York Feed */
};

enum EFlashMenuButtonCheckFlags
{
	eFMBCF_None = 0,
	eFMBCF_isLobbyServer								= BIT(1),			/* Is the lobby host. */
	eFMBCF_isPublicOnlineGame						= BIT(2),			/* Is the current lobby game online and public. */
	eFMBCF_isOnline											= BIT(3),			/* Is the current lobby service online. */
	eFMBCF_hasPlaylist									= BIT(4),			/* Has a online playlist set. */
	eFMBCF_canSwitchTeam								= BIT(5),			/* Game allows switching team. */
	eFMBCF_isSquadLeader								= BIT(6),			/* If is the squad leader. If not in a squad, this isn't checked */
	eFMBCF_hasPreviousResults						= BIT(7),			/* Has previous game results available to show */
	eFMBCF_canReincarnate								= BIT(8),			/* Is at a rank where you can reincarnate */
	eFMBCF_mycrysisIsSkippable					= BIT(9),			/* Is allowed to skip the mycrysis signup screen */
	eFMBCF_spectatingEnabled						= BIT(10),		/* Is spectating enabled in the game */
	eFMBCF_isSpectating									= BIT(11),		/* Is the player currently spectating */
	eFMBCF_isPostGame										= BIT(12),		/* Is in the postgame screens (after the main game is over) */
	eFMBCF_isHunterMode									= BIT(13),		/* Is playing Hunter mode */
};

#define FLASHMENUBUTTON_NEW_DISPLAY_FLAGS_ALL 0xFFFFFFFF
enum EFlashMenuButtonNewFlags
{
	eFMBNF_None = 0,
	eFMBNF_LoadoutToken							= BIT(1),
	eFMBNF_WeaponToken							= BIT(2),
	eFMBNF_Weapon										= BIT(3),
	eFMBNF_SecondaryWeapon					= BIT(4),
	eFMBNF_ExplosiveWeapon					= BIT(5),
	eFMBNF_WeaponAttachmentToken		= BIT(6),
	eFMBNF_SecondaryWeaponAttachmentToken = BIT(7),
	eFMBNF_AttachmentToken					= BIT(8),
	eFMBNF_PerkToken								= BIT(9),
	eFMBNF_WeaponPerk								= BIT(10),
	eFMBNF_ArmorPerkToken						= BIT(11),
	eFMBNF_ArmorPerk								= BIT(12),
	eFMBNF_StealthPerkToken					= BIT(13),
	eFMBNF_StealthPerk							= BIT(14),
	eFMBNF_DogtagToken							= BIT(15),
	eFMBNF_Dogtag										= BIT(16),
	eFMBNF_CustomLoadout						= BIT(17),
	eFMBNF_SkillAssesment						= BIT(18),
};

#define DEFAULT_MENUSCREEN_FLAGS_SP (eFMSF_RememberHighlight|eFMSF_KeepInStack|eFMSF_ShowLine|eFMSF_DimBackground)
#define DEFAULT_MENUSCREEN_FLAGS_MP (eFMSF_RememberHighlight|eFMSF_KeepInStack|eFMSF_ShowLine|eFMSF_DimBackground|eFMSF_NoProfileDisplay)

// Forward declares
struct IFlashPlayer;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////

class CMenuObject
{
public:
	CMenuObject();
	virtual ~CMenuObject();
	virtual void Initialize(const XmlNodeRef paramNode); // TODO: Change return type to bool and refactor all classes
	virtual CMenuObject* InitializeChild(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Update(float frameTime) {}
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	virtual void OnCommand(const char* command, const char* param); // This is deprecated, all new code should use HandleCommand as this function will eventually be deleted
	virtual void Close();
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);

protected:
	typedef std::vector<CMenuObject*> TObjects;
	TObjects m_objects;
};

//////////////////////////////////////////////////////////////////////////

class CMenuButton: public CMenuObject
{
public:
	struct SAction
	{
		CryFixedStringT<32> m_action;
		CryFixedStringT<64> m_param;
	};
	typedef std::vector<CMenuButton::SAction> TActions;

	CMenuButton();
	virtual ~CMenuButton();

	virtual void Initialize(const XmlNodeRef paramNode);

	virtual void Announce(IFlashPlayer* pPlayer);

	void DisabledBySquadFlags(bool &bDisabledNotLeader,  bool &bDisabledLeader, CryFixedStringT<64> &tooltipToShow);

	virtual void AnnounceButtonActions(IFlashPlayer* pPlayer);

	virtual bool ShouldAnnounce();
	void HandleCheckFlags(const XmlNodeRef paramNode, const char* flagName, EFlashMenuButtonCheckFlags flagValue);

	void SetDisabled(const bool disabled) { m_disabled = disabled; }
	ILINE bool IsDisabled() const { return m_disabled; }

	void InitializeFromValues(const char *pCaption, const char *pToolTip, TActions &actions);

	void SetCaption(const char* szText) { m_caption = szText; }
	const char* GetCaption() const { return m_caption.c_str(); }
	void SetTooltip(const char* szText) { m_tooltip = szText; }
	const char* GetTooltip() const { return m_tooltip.c_str(); }

	TActions& GetActions() { return m_actions; }

protected:
#if !defined(XENON) || !defined (PS3)
	bool Disabled3D ();
#endif

	TActions            m_actions;

	CryFixedStringT<64> m_caption;
	CryFixedStringT<64> m_tooltip;

	CryFixedStringT<32> m_highlightAction;
	CryFixedStringT<32> m_highlightParam;

	uint32							m_checkTrueFlags;
	uint32							m_checkFalseFlags;

	bool								m_disabled;
	bool								m_disabledByXML;
#if !defined(XENON) || !defined (PS3)
	bool								m_disableIf3D;
#endif
};

//////////////////////////////////////////////////////////////////////////

class CMenuReplayMenuButton: public CMenuButton
{
public:

	CMenuReplayMenuButton();
	virtual ~CMenuReplayMenuButton();

	virtual void Announce(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CMenuS3DMenuButton: public CMenuButton
{
public:

	CMenuS3DMenuButton();
	virtual ~CMenuS3DMenuButton();

	virtual void Announce(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CResumeCampaignButton: public CMenuButton
{
public:

	CResumeCampaignButton();
	virtual ~CResumeCampaignButton();

	virtual void Announce(IFlashPlayer* pPlayer);

private:

};

//////////////////////////////////////////////////////////////////////////

class CSaveGameButton: public CMenuButton
{
public:

	CSaveGameButton();
	virtual ~CSaveGameButton();

	virtual void Announce(IFlashPlayer* pPlayer);

private:

};

//////////////////////////////////////////////////////////////////////////

class CLoadGameButton: public CMenuButton
{
public:

	CLoadGameButton();
	virtual ~CLoadGameButton();

	virtual void Announce(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CStorageButton: public CMenuButton
{
public:

	virtual void Announce(IFlashPlayer* pPlayer);

private:

};


//////////////////////////////////////////////////////////////////////////
//MenuButton that displayed the 'newly unlocked' icon if appropriate
class CMenuButtonNewDisplay: public CMenuButton
{
public:

	CMenuButtonNewDisplay();
	virtual ~CMenuButtonNewDisplay();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

private:

	void InitializeFlag(const XmlNodeRef paramNode, const char* flagName, uint32 flagValue);
	bool CheckDisplayNew();

	uint32 m_newFlags;
};

//////////////////////////////////////////////////////////////////////////

class CMenuSlider: public CMenuObject
{
public:

	CMenuSlider();
	virtual ~CMenuSlider();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

private:

	CryFixedStringT<64> m_caption;
	CryFixedStringT<64> m_tooltip;
	CryFixedStringT<32> m_action;
	float								m_min;
	float								m_max;
	float								m_step;
	bool								m_zeroBased;
	bool								m_disabled;
};

//////////////////////////////////////////////////////////////////////////

class CMenuSwitch: public CMenuObject
{
public:

	CMenuSwitch();
	virtual ~CMenuSwitch();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

	virtual const char * GetCaptionName() { return m_caption.c_str(); }
	virtual const char * GetOptionString(int intValue, float floatValue, const char *pStringValue);

	virtual bool IsProfileOptionName(const char *pOptionName);
	virtual const char *GetDefaultOptionCaption() {  return (m_defaultOptionCaption.empty() ? NULL : m_defaultOptionCaption.c_str()); }

protected:

	struct SOptionAction
	{
		CryFixedStringT<64> m_action;
		CryFixedStringT<64> m_value;
	};
	typedef std::vector<CMenuSwitch::SOptionAction> TOptionalActions;

	struct SOption
	{
		CryFixedStringT<64> m_caption;
		CryFixedStringT<64> m_value;
		CryFixedStringT<16> m_key;

		int m_type;
		int m_floatPrecision;

		TOptionalActions m_optionalActions;
	};
	typedef std::vector<CMenuSwitch::SOption> TOptions;

	virtual void AnnounceOption(IFlashPlayer* pPlayer, const SOption& option);
	void AnnounceSwitch(IFlashPlayer* pPlayer);
	const SOption* GetOptionByValue(const char* szValue) const;
	const SOption* GetOptionByKey(const char* szKey) const;
	bool GetAndAnnounceOptionByValue(IFlashPlayer* pPlayer, const char* szValue);
	bool GetAndAnnounceOptionByKey(IFlashPlayer* pPlayer, const char* szKey);

	CryFixedStringT<64> m_defaultOptionCaption;
	CryFixedStringT<64> m_caption;
	CryFixedStringT<64> m_tooltip;
	CryFixedStringT<32> m_action;
	TOptions						m_options;
	bool								m_disabled;

private:
	void SetOptionValue(const XmlNodeRef optionNode, CryFixedStringT<64>& option, int& type, int& precision)const;
	void AddAllSubOptionActionsToOption(const XmlNodeRef optionNode, CMenuSwitch::SOption& option)const;
	void LocalizeWithParam(const XmlNodeRef optionNode, CMenuSwitch::SOption& option)const;
};

//////////////////////////////////////////////////////////////////////////

class CMenuStereoOptionsSwitch: public CMenuSwitch
{
public:

	CMenuStereoOptionsSwitch();
	virtual ~CMenuStereoOptionsSwitch();

	virtual void Announce(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CMenuSysSpecSwitch: public CMenuSwitch
{
public:

	CMenuSysSpecSwitch();
	virtual ~CMenuSysSpecSwitch();

	virtual void Announce(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CMenuDropdownBox: public CMenuSwitch
{
public:

	CMenuDropdownBox();
	virtual ~CMenuDropdownBox();

	virtual void Announce(IFlashPlayer* pPlayer);

protected:
	virtual void AnnounceOption(IFlashPlayer* pPlayer, const SOption& option);
	void AnnounceDropDownBox(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CMSAASelector: public CMenuDropdownBox
{
public:

	CMSAASelector();
	virtual ~CMSAASelector();

	virtual void Announce(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CMenuLanguageSelection: public CMenuObject
{
public:

	CMenuLanguageSelection();
	virtual ~CMenuLanguageSelection();

	virtual void Announce(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////
//Almost the same as CMenuSwitch, but has an auto option
class CMenuResolutionSwitch: public CMenuSwitch
{
public:

	CMenuResolutionSwitch();
	virtual ~CMenuResolutionSwitch();

	virtual void Initialize(const XmlNodeRef paramNode);
};


//////////////////////////////////////////////////////////////////////////

class CQuitButton: public CMenuButton
{
public:

	CQuitButton();
	virtual ~CQuitButton();

	virtual void Announce(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CBackButton: public CMenuObject
{
public:

	CBackButton();
	virtual ~CBackButton();

	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
};

//////////////////////////////////////////////////////////////////////////

class CApplyButton: public CMenuObject
{
public:

	CApplyButton();
	virtual ~CApplyButton();

	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
};

//////////////////////////////////////////////////////////////////////////

class CApplyNoCmdButton: public CMenuObject
{
public:

	CApplyNoCmdButton();
	virtual ~CApplyNoCmdButton();

	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
};

//////////////////////////////////////////////////////////////////////////

class CDefaultButton: public CMenuObject
{
public:

	CDefaultButton();
	virtual ~CDefaultButton();

	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
};

//////////////////////////////////////////////////////////////////////////

class CMenuE3Switch: public CMenuSwitch
{
public:

	CMenuE3Switch();
	virtual ~CMenuE3Switch();

	virtual void Announce(IFlashPlayer* pPlayer);

};

//////////////////////////////////////////////////////////////////////////

class CMenuNavigationInput: public CMenuObject
{
public:

	CMenuNavigationInput();
	virtual ~CMenuNavigationInput();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

private:

	CryFixedStringT<32> m_navigation;
	CryFixedStringT<32> m_action;
	CryFixedStringT<32> m_param;
};


//////////////////////////////////////////////////////////////////////////

class CMenuVideo: public CMenuObject
{
public:

	CMenuVideo();
	virtual ~CMenuVideo();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

protected:

	CryFixedStringT<128>	m_path;
	CryFixedStringT<128>	m_overlay;
	int										m_skippable;
	uint16								m_flags;

};

//////////////////////////////////////////////////////////////////////////

class CMenuCampaignIntroVideo: public CMenuVideo, public IFrontEndVideoListener
{
public:

	CMenuCampaignIntroVideo();
	virtual ~CMenuCampaignIntroVideo();

	// CMenuVideo
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	// ~CMenuVideo

	// IFrontEndVideoListener
	virtual void OnVideoFinished(const bool finishedCorrectly);
	// ~IFrontEndVideoListener
};

//////////////////////////////////////////////////////////////////////////

class CMenuSubScreen: public CMenuObject
{
public:

	CMenuSubScreen();
	virtual ~CMenuSubScreen();
	
	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

#ifndef _RELEASE
	virtual void Update(float frameTime);
#endif
	//~CMenuObject

private:

	CryFixedStringT<128> m_path;
};

//////////////////////////////////////////////////////////////////////////

class CMenuScreen : public CMenuObject
{
public:

	CMenuScreen();
	virtual ~CMenuScreen();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode); // Note: This function may get called several times to add in additional DLC content
	virtual CMenuObject* InitializeChild(const XmlNodeRef paramNode);
	virtual void Update(float frameTime);
	virtual void Close();
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
	//~CMenuObject

	EMenuScreenClassType GetScreenClassType() const { return m_screenClassType; }
	void SetScreenClassType(const EMenuScreenClassType screenClassType) { m_screenClassType = screenClassType; }

	virtual void AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons = true);

	const char* GetName() const { return m_name.c_str(); }
	EFlashFrontEndScreens GetScreenType() const { return m_screen; }

	const int GetCurrentHighlight() const { return m_currentHighlight; }
	virtual void SetCurrentHighlight(int highlight) { if (m_flags&eFMSF_RememberHighlight) { m_currentHighlight = highlight; } }
	bool ShouldKeepInStack() const { return ((m_flags&eFMSF_KeepInStack)!=0); }
	bool ShouldDisplayProfile() const { return ((m_flags&eFMSF_NoProfileDisplay)==0); }
	bool AllowTabSwitching(bool forward) const { return forward ? ((m_flags&eFMSF_AllowTabSwitchingNext)!=0) : ((m_flags&eFMSF_AllowTabSwitchingPrevious)!=0); }
	bool SetPadButtonDisplay(const char* szName);

	ILINE bool IsFlagSet(const EFlashMenuScreenFlags flag) const { return ((m_flags&flag)!=0); }

	static bool ShouldInitialize(const XmlNodeRef paramNode);
	static const char * GetScreenNameByType(EFlashFrontEndScreens screen);
	static EFlashFrontEndScreens GetScreenTypeByName(const char * name);
	static CMenuObject* CreateCommonMenuObject(const char* childName);

protected:

	void ReadFlag(const XmlNodeRef paramNode, const char* name, EFlashMenuScreenFlags flag);

	enum EButtonAlignment
	{
		eBA_center,	// place buttons centered on m_buttonsYPos
		eBA_below,	// place buttons below m_buttonsYPos
		eBA_above,	// place buttons above m_buttonsYPos
	};

	CPadButtonsDisplay::SPadButtonSet m_padButtons;

	EFlashFrontEndScreens m_screen;
	CryFixedStringT<32> m_name;
	CryFixedStringT<32> m_title;
	CryFixedStringT<32> m_returnTo;

	EButtonAlignment m_buttonAlignment;

	int m_currentHighlight;
	int m_buttonsXPos;
	int m_buttonsYPos;
	int m_maxButtons;
	int m_buttonsChange;
	int m_audioIndex;

	EMenuScreenClassType	m_screenClassType;

	uint16 m_flags;
};

//////////////////////////////////////////////////////////////////////////

class CMenuSubButtonGroup : public CMenuObject
{
public:

	CMenuSubButtonGroup();
	virtual ~CMenuSubButtonGroup();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual CMenuObject* InitializeChild(const XmlNodeRef pParamNode);
	//~CMenuObject

	void OpenGroup(IFlashPlayer *pFlashPlayer, bool doHighlight);
	void CloseGroup(IFlashPlayer *pFlashPlayer, bool goingForwards);

	CMenuButton::SAction m_openAction;
	CMenuButton::SAction m_closeAction;

	CryFixedStringT<32> m_name;
	int m_currentSelect;
	bool m_default;
};

//////////////////////////////////////////////////////////////////////////

class CMenuButtonGroup : public CMenuObject
{
public:

	CMenuButtonGroup();
	virtual ~CMenuButtonGroup();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Update(float frameTime) {}
	virtual void Close();
	virtual void OnCommand(const char* command, const char* param);
	virtual void Announce(IFlashPlayer* pPlayer);
	//~CMenuObject

protected:
	typedef std::vector<int> TSubGroupStack;
	typedef std::vector<CMenuSubButtonGroup*> TSubMenuObjects;

	TSubMenuObjects m_subMenuObjects;
	TSubGroupStack m_stack;
};

//////////////////////////////////////////////////////////////////////////

class CMenuData
{
public:

	CMenuData() : m_dataLoaded(false), m_screenType(FrontEndParser::eFST_Invalid) {}
	virtual ~CMenuData() {}

	int NumScreens() const
	{
		return m_screens.size();
	}

	void AddScreen(CMenuScreen* pScreen)
	{
		m_screens.push_back(pScreen);
	}

	CMenuScreen* GetScreen(const int num) const
	{
		const bool bValidIndex = (num >= 0 && num < (int)m_screens.size());
		return bValidIndex ? m_screens[num] : NULL;
	}

	const int GetScreen(const char* name) const
	{
		int length = m_screens.size();
		for(int i=0; i<length; ++i)
		{
			if(!stricmp(m_screens[i]->GetName(), name))
			{
				return i;
			}
		}
		CRY_ASSERT_TRACE(length == 0, ("Failed to find screen %s from list of %d", name, length));
		return -1;
	}

	void ReserveScreens(int num)
	{
		m_screens.reserve(num);
	}

	void Clear()
	{
		int length = m_screens.size();
		for(int i=0; i<length; ++i)
		{
			delete m_screens[i];
		}

		stl::free_container(m_screens);
		m_path = "";
		m_screenType = FrontEndParser::eFST_Invalid;
		m_dataLoaded = false;
	}

	const char* GetPath() const
	{
		return m_path.c_str();
	}

	void SetPath(const char* path)
	{
		m_path = path;
		m_dataLoaded = true;
	}

	FrontEndParser::EFlashScreenType GetScreenType() const
	{
		return m_screenType;
	}

	void SetScreenType(FrontEndParser::EFlashScreenType screenType)
	{
		m_screenType = screenType;
	}

	bool IsDataLoaded() const
	{
		return m_dataLoaded;
	}

private:

	typedef std::vector<CMenuScreen*> TScreens;
	TScreens m_screens;
	CryFixedStringT<64> m_path;
	FrontEndParser::EFlashScreenType m_screenType;
	bool m_dataLoaded;
};

//////////////////////////////////////////////////////////////////////////

class CMenuExpandableSubButton: public CMenuButton
{
public:

	CMenuExpandableSubButton();
	virtual ~CMenuExpandableSubButton();

	void AnnounceExpandable(const char* parentCaption, IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CMenuExpandableButton: public CMenuObject
{
public:

	CMenuExpandableButton();
	virtual ~CMenuExpandableButton();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

protected:

	typedef std::vector<CMenuExpandableSubButton*> TSubButtons;

	TSubButtons         m_subButtons;

	CryFixedStringT<64> m_caption;
	CryFixedStringT<64> m_tooltip;

	int		m_posX;
	int		m_posY;
	int		m_height;

	bool	m_disabled;
};

//////////////////////////////////////////////////////////////////////////

class CMenuTextField: public CMenuObject
{
public:
	struct SAction
	{
		CryFixedStringT<32> m_action;
		CryFixedStringT<32> m_param;
	};
	typedef std::vector<CMenuTextField::SAction> TActions;

	CMenuTextField();
	virtual ~CMenuTextField();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

	void SetDisabled(const bool disabled) { m_disabled = disabled; }

protected:
	virtual const bool IsCmdForThisInstance(const char* command, char outCmdBuffer[], const uint32 bufferSize);
	virtual void UpdateText(IFlashPlayer* pPlayer) { }
	virtual void UpdateTextEntry(const char* entry);
	virtual const char *GetAddFieldMethod();

protected:
	CryFixedStringT<32> m_action;
	CryFixedStringT<32> m_param;
	CryFixedStringT<64> m_caption;
	CryFixedWStringT<64> m_captionLocalizedW;
	CryFixedWStringT<64> m_tooltip;
	wstring							m_defaultEntry;
	wstring							m_title;
	
	CryFixedStringT<32> m_highlightAction;
	CryFixedStringT<32> m_highlightParam;
	CryFixedStringT<32> m_restrictCharacters;

	float								m_fieldWidth;
	int									m_inputLength;
	unsigned int				m_keyboardFlags;

	bool								m_disabled;
};

//////////////////////////////////////////////////////////////////////////

class CMenuTextField_MyCrysisEmail : public CMenuTextField
{
private:
	typedef CryFixedStringT<64> TFixedString64;
	typedef CryFixedStringT<32> TFixedString32;

public:

	CMenuTextField_MyCrysisEmail();
	virtual ~CMenuTextField_MyCrysisEmail();

	// CMenuObject
	virtual void		Initialize(const XmlNodeRef paramNode);
	virtual void		OnCommand(const char* command, const char* param);
	virtual void		Announce(IFlashPlayer* pPlayer);
	// ~CMenuObject

protected:
	virtual void UpdateText(IFlashPlayer* pPlayer);

private:
	TFixedString64 m_email;
	TFixedString32 m_option;
};

//////////////////////////////////////////////////////////////////////////

class CMenuTextField_MyCrysisPassword : public CMenuTextField
{
private:
	typedef CryFixedStringT<64> TFixedString64;
	typedef CryFixedStringT<32> TFixedString32;

public:

	CMenuTextField_MyCrysisPassword();
	virtual ~CMenuTextField_MyCrysisPassword();

	// CMenuObject
	virtual void		Initialize(const XmlNodeRef paramNode);
	virtual void		OnCommand(const char* command, const char* param);
	virtual void		Announce(IFlashPlayer* pPlayer);
	// ~CMenuObject

protected:
	virtual void UpdateText(IFlashPlayer* pPlayer);
	virtual const char *GetAddFieldMethod();

private:
	TFixedString64 m_password;
	TFixedString32 m_option;
};

//////////////////////////////////////////////////////////////////////////

class CMenuTextField_ClanTag : public CMenuTextField
{
	public:

		CMenuTextField_ClanTag();
		virtual ~CMenuTextField_ClanTag();

		// CMenuObject
		virtual void		OnCommand(const char* command, const char* param);
		// ~CMenuObject

protected:
	virtual void UpdateText(IFlashPlayer* pPlayer);
private:
#if USE_PC_PROFANITY_FILTER
	static void CheckProfanityCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg );
	void				OnProfanityCheckComplete( ECryLobbyError error, const char* pString, bool isProfanity );

	CryLobbyTaskID	m_checkProfanityTask;
#endif
};

//////////////////////////////////////////////////////////////////////////

class CMenuOperativeStats : public CMenuScreen
{
public:

	CMenuOperativeStats();
	virtual ~CMenuOperativeStats();

	// CMenuScreen
	virtual void Announce(IFlashPlayer* pPlayer);
	//~CMenuScreen
};

//////////////////////////////////////////////////////////////////////////

class CPlayInfo;

class CMenuStoryStats : public CMenuScreen
{

private:

	typedef std::vector<CPlayInfo*> TPlayInfoVec;

public:

	CMenuStoryStats();
	virtual ~CMenuStoryStats();

	// CMenuScreen
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void Update(float frameTime);
	virtual void OnCommand(const char* command, const char* param);
	//~CMenuScreen
private:

	TPlayInfoVec					m_playInfos;
};

//////////////////////////////////////////////////////////////////////////

class CMenuApplyScreen : public CMenuScreen
{
public:

	CMenuApplyScreen();
	virtual ~CMenuApplyScreen();

	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
};

//////////////////////////////////////////////////////////////////////////

class CMenuSimplePauseScreen : public CMenuScreen
{
public:

	CMenuSimplePauseScreen();
	virtual ~CMenuSimplePauseScreen();

	virtual void AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons = true);
	virtual void Close();
	virtual void Update(float frameTime);

	bool m_showButtonHints;
};

//////////////////////////////////////////////////////////////////////////
// Generic drop down object. Implementation version required to be functional (because the settings of current value and using of selected option requires a specific implementations. See CMenuServerlistFilterDropDown ).

class CMenuDropDown: public CMenuObject
{
private:
	typedef CMenuObject inherited;

public:
	CMenuDropDown();
	virtual ~CMenuDropDown();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Close();
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

protected:

	virtual void AnnounceDropDown();
	virtual void AnnounceDropDownOptions();
	virtual void AnnounceDropDownCurrentValue() { }
	virtual void SelectedOption(const char* option) { }

	struct SOption
	{
		CryFixedStringT<64> m_caption;
		CryFixedStringT<64> m_value;
	};
	typedef std::vector<SOption> TOptions;

	TOptions m_options;

	CryFixedStringT<64> m_path;
	CryFixedStringT<64> m_caption;
	CryFixedStringT<32> m_dropDownId;

	bool m_announced;

	IFlashVariableObject* m_object;
};

//////////////////////////////////////////////////////////////////////////

class CMenuChangeDifficultyButton: public CMenuButton
{
public:

	CMenuChangeDifficultyButton()
	: m_difficulty("")
	{
	}
	virtual ~CMenuChangeDifficultyButton() {};

	// CMenuButton
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Initialize(const XmlNodeRef paramNode);
	// CMenuButton

	const char* GetDifficulty() { return m_difficulty.c_str(); }
	EDifficulty GetDifficultyFromStr(const char* szDifficulty);

private:
	CryFixedStringT<16> m_difficulty;
};

class CMenuChangeDifficultyScreen : public CMenuScreen, IGameWarningsListener
{
public:

	CMenuChangeDifficultyScreen()
	: m_difficultyChangeTo(eDifficulty_Easy)
	{}
	virtual ~CMenuChangeDifficultyScreen() {};

	// CMenuScreen
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual CMenuObject* InitializeChild(const XmlNodeRef paramNode);
	virtual void OnCommand(const char* command, const char* param);
	//~CMenuScreen

	// IGameWarningsListener
	virtual bool OnWarningReturn( THUDWarningId id, const char* pReturnValue );
	virtual void OnWarningRemoved( THUDWarningId id ) {};
	// ~IGameWarningsListener

	void ChangeLevelDifficulty(const EDifficulty difficulty);
	void HighlightCurrent();

private:
	EDifficulty m_difficultyChangeTo;
};

//////////////////////////////////////////////////////////////////////////

class CMenuInitialScreen : public CMenuApplyScreen
{
public:

	CMenuInitialScreen() {}
	virtual ~CMenuInitialScreen() {}

	// CMenuApplyScreen
	virtual void AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons = true);
	virtual void OnCommand(const char* command, const char* param);
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	//~CMenuApplyScreen

	void SetGotoAfterConfirmScreen(const char* screenName) { m_gotoAfterConfirmScreen = screenName; }

	static bool IsScreenAlreadyShown(const char* pAttributeName);

protected:

	virtual void ConfirmSettings() = 0;
	virtual const char* GetAttributeName() const = 0;

	CryFixedStringT<32> m_gotoAfterConfirmScreen;
};

//////////////////////////////////////////////////////////////////////////

class CMenuButtonStartGame : public CMenuButton
{
public:
	CMenuButtonStartGame() {};
	virtual ~CMenuButtonStartGame() {};

	virtual void Announce(IFlashPlayer* pPlayer);

private:

};


#endif /* ~__MENUDATA_H__*/

