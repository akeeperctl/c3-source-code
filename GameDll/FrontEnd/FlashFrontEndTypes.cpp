#include "StdAfx.h"

#include "FlashFrontEndTypes.h"
#include "FrontEndDefines.h"
#include "HUD/ControllerButtons.h"

//////////////////////////////////////////////////////////////////////////

void SInteractiveMsgFlashObjects::Init(IFlashPlayer* pFlashPlayer, const char* szRootPath)
{	
	if (m_pButton)
	{
		m_pButton->ClearAsset();
		SAFE_DELETE(m_pButton);
	}

	if (m_pButton2)
	{
		m_pButton2->ClearAsset();
		SAFE_DELETE(m_pButton2);
	}

	m_pButton = new CControllerButtons();
	m_pButton2 = new CControllerButtons();
	
	const char* szActualRootPath;
	if (pFlashPlayer)
	{
		if (szRootPath == NULL || szRootPath[0] == '\0')
		{
			szActualRootPath = "_root";
		}
		else
		{
			szActualRootPath = szRootPath;
		}
		
		CryFixedStringT<64> formatStr;
		formatStr.Format("%s.Root_Interaction_Text", szActualRootPath);
		FE_FLASHVAROBJ_REG( pFlashPlayer, formatStr.c_str(), m_pObjectRoot);

		formatStr.Format("%s.Root_Interaction_Text.PC", szActualRootPath);
		FE_FLASHVAROBJ_REG( pFlashPlayer, formatStr.c_str(), m_pObjectRoot2DKeyboardMouse);

		formatStr.Format("%s.Root_Interaction_Text.PC.Text", szActualRootPath);
		FE_FLASHVAROBJ_REG( pFlashPlayer, formatStr.c_str(), m_pObjectRoot2DKeyboardMouseText);

		formatStr.Format("%s.Root_Interaction_Text.Consoles", szActualRootPath);
		FE_FLASHVAROBJ_REG( pFlashPlayer, formatStr.c_str(), m_pObjectRoot2DConsoleController);

		formatStr.Format("%s.Root_Interaction_Text.Consoles.TextLeft", szActualRootPath);
		FE_FLASHVAROBJ_REG( pFlashPlayer, formatStr.c_str(), m_pObjectRoot2DConsoleControllerTextLeft);

		formatStr.Format("%s.Root_Interaction_Text.Consoles.TextRight", szActualRootPath);
		FE_FLASHVAROBJ_REG( pFlashPlayer, formatStr.c_str(), m_pObjectRoot2DConsoleControllerTextRight);

		formatStr.Format("%s.Root_Interaction_Text.Consoles.TextMiddle", szActualRootPath);
		FE_FLASHVAROBJ_REG( pFlashPlayer, formatStr.c_str(), m_pObjectRoot2DConsoleControllerTextMiddle);

		formatStr.Format("%s.Root_Interaction_Text.Consoles.Button", szActualRootPath);
		FE_FLASHVAROBJ_REG( pFlashPlayer, formatStr.c_str(), m_pObjectRoot2DConsoleControllerButton);
		m_pButton->SetAsset(pFlashPlayer, formatStr.c_str());

		formatStr.Format("%s.Root_Interaction_Text.Consoles.Button2", szActualRootPath);
		FE_FLASHVAROBJ_REG( pFlashPlayer, formatStr.c_str(), m_pObjectRoot2DConsoleControllerButton2);
		m_pButton2->SetAsset(pFlashPlayer, formatStr.c_str());
	}
	else
	{
		m_pObjectRoot = FlashUtils::GetNullFlashVariableObject();
		m_pObjectRoot2DKeyboardMouse = FlashUtils::GetNullFlashVariableObject();
		m_pObjectRoot2DKeyboardMouseText = FlashUtils::GetNullFlashVariableObject();
		m_pObjectRoot2DConsoleController = FlashUtils::GetNullFlashVariableObject();
		m_pObjectRoot2DConsoleControllerTextLeft = FlashUtils::GetNullFlashVariableObject();
		m_pObjectRoot2DConsoleControllerTextRight = FlashUtils::GetNullFlashVariableObject();
		m_pObjectRoot2DConsoleControllerTextMiddle = FlashUtils::GetNullFlashVariableObject();
		m_pObjectRoot2DConsoleControllerButton = FlashUtils::GetNullFlashVariableObject();
		m_pObjectRoot2DConsoleControllerButton2 = FlashUtils::GetNullFlashVariableObject();
	}

	m_bInited = true;
}

void SInteractiveMsgFlashObjects::Clear()
{
	FE_FLASHOBJ_SAFERELEASE(m_pObjectRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pObjectRoot2DKeyboardMouse);
	FE_FLASHOBJ_SAFERELEASE(m_pObjectRoot2DKeyboardMouseText);
	FE_FLASHOBJ_SAFERELEASE(m_pObjectRoot2DConsoleController);
	FE_FLASHOBJ_SAFERELEASE(m_pObjectRoot2DConsoleControllerTextLeft);
	FE_FLASHOBJ_SAFERELEASE(m_pObjectRoot2DConsoleControllerTextRight);
	FE_FLASHOBJ_SAFERELEASE(m_pObjectRoot2DConsoleControllerTextMiddle);
	FE_FLASHOBJ_SAFERELEASE(m_pObjectRoot2DConsoleControllerButton);
	FE_FLASHOBJ_SAFERELEASE(m_pObjectRoot2DConsoleControllerButton2);

	if (m_pButton)
	{
		m_pButton->ClearAsset();
		SAFE_DELETE(m_pButton);
	}

	if (m_pButton2)
	{
		m_pButton2->ClearAsset();
		SAFE_DELETE(m_pButton2);
	}

	m_iNumButtonsSet = 0;
	m_bInited = false;
	m_bButton1IsUseAction = false;
	m_bButton2IsUseAction = false;
}

//////////////////////////////////////////////////////////////////////////

void SInteractiveMsgSpecialParseKeyData::SerializeData(TSerialize ser)
{
	if(ser.IsReading())
	{
		int iNumSpecialParseKeyData(0);
		ser.Value("iNumSpecialParseKeyData", iNumSpecialParseKeyData);
		iNumSpecialParseKeyData = MIN(iNumSpecialParseKeyData, INTERACTIVEMSG_MAXSPECIALPARSEKEYS);
		if (iNumSpecialParseKeyData > 0)
		{
			m_data.clear();
			CryFixedStringT<16> specialParseKeyDataName;
			for (int i = 0; i < iNumSpecialParseKeyData; i++)
			{
				specialParseKeyDataName.Format("specialParseKeyData_%d", i);

				ser.BeginGroup(specialParseKeyDataName);
				SInteractiveMsgSingleSpecialParseKeyData interactiveMsgSingleSpecialParseKeyData;
				ser.Value("m_action",interactiveMsgSingleSpecialParseKeyData.m_action);
				ser.Value("m_actionMap",interactiveMsgSingleSpecialParseKeyData.m_actionMap);
				ser.Value("m_iParseKeyFoundIndex",interactiveMsgSingleSpecialParseKeyData.m_iParseKeyFoundIndex);
				ser.Value("m_iParseKeyEndIndex",interactiveMsgSingleSpecialParseKeyData.m_iParseKeyEndIndex);
				ser.Value("m_bIsSystematicParseKey",interactiveMsgSingleSpecialParseKeyData.m_bIsSystematicParseKey);
				m_data.push_back(interactiveMsgSingleSpecialParseKeyData);
				ser.EndGroup();
			}
		}
	}
	else
	{
		int iNumSpecialParseKeyData = (int)m_data.size();
		ser.Value("iNumSpecialParseKeyData", iNumSpecialParseKeyData);
		CryFixedStringT<16> specialParseKeyDataName;
		for (int i = 0; i < iNumSpecialParseKeyData; i++)
		{
			SInteractiveMsgSingleSpecialParseKeyData& interactiveMsgSingleSpecialParseKeyData = m_data[i];
			specialParseKeyDataName.Format("specialParseKeyData_%d", i);

			ser.BeginGroup(specialParseKeyDataName);
			ser.Value("m_action",interactiveMsgSingleSpecialParseKeyData.m_action);
			ser.Value("m_actionMap",interactiveMsgSingleSpecialParseKeyData.m_actionMap);
			ser.Value("m_iParseKeyFoundIndex",interactiveMsgSingleSpecialParseKeyData.m_iParseKeyFoundIndex);
			ser.Value("m_iParseKeyEndIndex",interactiveMsgSingleSpecialParseKeyData.m_iParseKeyEndIndex);
			ser.Value("m_bIsSystematicParseKey",interactiveMsgSingleSpecialParseKeyData.m_bIsSystematicParseKey);
			ser.EndGroup();
		}
	}
}

//////////////////////////////////////////////////////////////////////////