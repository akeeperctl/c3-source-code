#ifndef __FLASHFRONTENDTYPES_H__
#define __FLASHFRONTENDTYPES_H__

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;
class CControllerButtons;

enum EControlScheme
{
	eControlScheme_NotSpecified,
	eControlScheme_Keyboard, // Mouse is available but focus is on keyboard
	eControlScheme_KeyboardMouse,
	eControlScheme_XBoxController,
	eControlScheme_PS3Controller,
};

enum EFlashStatsGroupType
{
	eFSGT_Strings = 0,
	eFSGT_SPWeapons,
	eFSGT_Weapons,
	eFSGT_Gamemodes,
	eFSGT_Suitmodes,
	eFSGT_Messages,
	eFSGT_Blackboxes,
	eFSGT_Characters,
	eFSGT_WeaponDescriptions,
	eFSGT_Objects,
	eFSGT_Images,
	eFSGT_NumFlashStatsGroupTypes
};

enum EDatabaseContentType
{
	eDBCT_GroupCharacters = 0,
	eDBCT_GroupWeapons,
	eDBCT_GroupObjects,
	eDBCT_GroupAudio,
	eDBCT_GroupEmails,
	eDBCT_Group,
	eDBCT_Character,
	eDBCT_Weapon,
	eDBCT_Object,
	eDBCT_Audio,
	eDBCT_Image,
	eDBCT_Email,
	eDBCT_NumDatabaseContentTypes
};

#define eDBCT_NumDatabaseContentGroups 5


enum EFrontEndPreloadGroup
{
	eFrontEndPreloadGroup_Init = 0,
	eFrontEndPreloadGroup_PreGameOnly,
	eFrontEndPreloadGroup_GameModeSpecific,
	eFrontEndPreloadGroup_LevelLoadSpecific,
	eFrontEndPreloadGroup_LevelSpecific,
	eFrontEndPreloadGroup_Num,
};

enum EDatabaseEntryType
{
	eDBET_Character = 0,
	eDBET_Weapon,
	eDBET_Object,
	eDBET_Blackbox,
	eDBET_Message,
	eDBET_NumTypes
};

struct SInteractiveMsgFlashObjects
{
	SInteractiveMsgFlashObjects()
	: m_pObjectRoot(NULL)
	, m_pObjectRoot2DKeyboardMouse(NULL)
	, m_pObjectRoot2DKeyboardMouseText(NULL)
	, m_pObjectRoot2DConsoleController(NULL)
	, m_pObjectRoot2DConsoleControllerTextLeft(NULL)
	, m_pObjectRoot2DConsoleControllerTextRight(NULL)
	, m_pObjectRoot2DConsoleControllerTextMiddle(NULL)
	, m_pObjectRoot2DConsoleControllerButton(NULL)
	, m_pObjectRoot2DConsoleControllerButton2(NULL)
	, m_pButton(NULL)
	, m_pButton2(NULL)
	, m_iNumButtonsSet(0)
	, m_bButton1IsUseAction(false)
	, m_bButton2IsUseAction(false)
	{
	}

	~SInteractiveMsgFlashObjects()
	{
		Clear();
	}

	void Init(IFlashPlayer* pFlashPlayer, const char* szRootPath );
	ILINE bool IsInited() const { return m_bInited; }
	void Clear();

	IFlashVariableObject*		m_pObjectRoot;
	IFlashVariableObject*		m_pObjectRoot2DKeyboardMouse;
	IFlashVariableObject*		m_pObjectRoot2DKeyboardMouseText;
	IFlashVariableObject*		m_pObjectRoot2DConsoleController;
	IFlashVariableObject*		m_pObjectRoot2DConsoleControllerTextLeft;
	IFlashVariableObject*		m_pObjectRoot2DConsoleControllerTextRight;
	IFlashVariableObject*		m_pObjectRoot2DConsoleControllerTextMiddle;
	IFlashVariableObject*		m_pObjectRoot2DConsoleControllerButton;
	IFlashVariableObject*		m_pObjectRoot2DConsoleControllerButton2;

	CControllerButtons*			m_pButton;
	CControllerButtons*			m_pButton2;
	int											m_iNumButtonsSet;
	bool										m_bInited;
	bool										m_bButton1IsUseAction;
	bool										m_bButton2IsUseAction;
};

typedef CryFixedStringT<64>	TInteractiveMsgStr;
typedef CryFixedWStringT<256>	TInteractiveMsgLocalizedStr;

#define INTERACTIVEMSG_MAXSPECIALPARSEKEYS 5
#define INTERACTIVEMSG_CONTROLLERBUTTON_NUMPIXELSBETWEENTEXT 0.0f
#define INTERACTIVEMSG_CONTROLLERBUTTON_USEHOLD_NUMPIXELSBETWEENTEXT 2.f

#define INTERACTIVEMSG_INTEXTPARSEKEY_START L"[["
#define INTERACTIVEMSG_INTEXTPARSEKEY_STARTSIZE 2
#define INTERACTIVEMSG_INTEXTPARSEKEY_END L"]]"
#define INTERACTIVEMSG_INTEXTPARSEKEY_ENDSIZE 2
#define INTERACTIVEMSG_INTEXTPARSEKEY_ACTIONSEPERATOR L","
#define INTERACTIVEMSG_INTEXTPARSEKEY_ACTIONSEPERATORSIZE 1

#define INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_OLD_ACT1_INPUT1 L"[act]"
#define INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_OLD_SIZE 5
#define INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT1_INPUT1 L"[act1_input1]"
#define INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT2_INPUT1 L"[act2_input1]"
#define INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT1_INPUT2 L"[act1_input2]"
#define INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT2_INPUT2 L"[act2_input2]"
#define INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_SIZE 13

#define INTERACTIVEMSG_KEYBOARDKEYCOLORW L"#FF9900"

struct SInteractiveMsgSingleSpecialParseKeyData
{
	SInteractiveMsgSingleSpecialParseKeyData()
		: m_action("")
		, m_actionMap("")
		, m_iParseKeyFoundIndex(-1)
		, m_iParseKeyEndIndex(-1)
		, m_bIsSystematicParseKey(false)
	{
	}

	CryFixedStringT<32>		m_action;
	CryFixedStringT<32>		m_actionMap;
	int										m_iParseKeyFoundIndex;
	int										m_iParseKeyEndIndex;
	bool									m_bIsSystematicParseKey; // If using %1, this will be true, need this for backwards compatability
};

typedef CryFixedArray<SInteractiveMsgSingleSpecialParseKeyData, INTERACTIVEMSG_MAXSPECIALPARSEKEYS> TInteractiveMsgSingleSpecialParseKeyData;

struct SInteractiveMsgSpecialParseKeyData
{
	void SerializeData(TSerialize ser);
	void Clear() { m_data.clear(); }

	TInteractiveMsgSingleSpecialParseKeyData m_data;
};

struct IFrontEndControlSchemeListener
{
	virtual ~IFrontEndControlSchemeListener() {};
	virtual bool OnControlSchemeChanged(const EControlScheme controlScheme) = 0;
};

typedef CListenerSet<IFrontEndControlSchemeListener*> TFrontEndControlSchemeListeners;

//////////////////////////////////////////////////////////////////////////

#endif
