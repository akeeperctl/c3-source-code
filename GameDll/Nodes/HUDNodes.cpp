#include "StdAfx.h"

#include "HUDNodes.h"

#include "HUD/HUDTypes.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUD_BootSystem.h"
#include "HUD/HUDSilhouettes.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUD_Interactive.h"
#include "HUD/HUD_CustomTextDisplay.h"
#include "HUD/HUDMissionObjectiveSystem.h"
#include "Graphics/2DRenderUtils.h"
#include "Utility/CryWatch.h"

#include "Game.h"
#include "GameCVars.h"
#include "GameActions.h"
#include "GameConstantCVars.h"
#include "Player.h"
#include "Weapon.h"
#include "Nodes/G2FlowBaseNode.h"
#include "TacticalManager.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/MenuDataTutorial.h"
#include "GameCache.h"
#include "HUD/HUDCVars.h"
#include "Flash/Flash.h"
#include "HUD/Objects/HUD_MouseWheel.h"
#include "HUD/HUDObjectManager.h"

#include <StringUtils.h>

class CFlowNode_HUDSilhouettes : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Activate = 0,
		EIP_Deactivate,
		EIP_Color,
	};

public:
	CFlowNode_HUDSilhouettes( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void  ( "Activate", _HELP("Trigger to activate. This sets a permanent silhouette (until removed), overwriting automated ones." )),
			InputPortConfig_Void  ( "Deactivate", _HELP("Trigger to deactivate" )),
			InputPortConfig<Vec3>  ( "Color", Vec3(1.0f,0.0f,0.0f), _HELP("Color"), 0, _UICONFIG("dt=clr")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.sDescription = _HELP("HUD Silhouette Shader");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if(eFE_Activate == event)
		{
			if(!pActInfo->pEntity)
				return;

			const bool activate = IsPortActive(pActInfo, EIP_Activate);
			const bool deactivate = IsPortActive(pActInfo, EIP_Deactivate);
			if (!activate && !deactivate)
				return;

			if (deactivate)
				g_pGame->GetHUD()->GetSilhouettes()->ResetFlowGraphSilhouette(pActInfo->pEntity->GetId());
				
			if (activate)
			{
				const Vec3& color = GetPortVec3(pActInfo, EIP_Color);
				g_pGame->GetHUD()->GetSilhouettes()->SetFlowGraphSilhouette(pActInfo->pEntity, color.x, color.y, color.z, 1.0f, -1.0f);
			}
		}
	}
};

CRY_FIXME(7, 7, 2009, "Remove this Flownode!")
class CFlowNode_HUDNightVision : public CFlowBaseNode<eNCT_Instanced>
{
	enum INPUTS
	{
		EIP_Activate = 0,
		EIP_Deactivate,
	};

	enum OUTPUTS
	{
		EOP_Activated = 0,
		EOP_Deactivated,
	};

public:
	CFlowNode_HUDNightVision( SActivationInfo * pActInfo )
	{
	}

	~CFlowNode_HUDNightVision()
	{
	}

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CFlowNode_HUDNightVision(pActInfo);
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "Activate",  _HELP("Activate NightVision"  )),
			InputPortConfig_Void( "Deactivate", _HELP("Deactivate NightVision" )),
			{0}
		};
		static const SOutputPortConfig out_ports[] = 
		{
			OutputPortConfig_Void ( "Activated",  _HELP("Triggered when NightVision is activated" )),
			OutputPortConfig_Void ( "Deactivated",  _HELP("Triggered when NightVision is deactivated" )),
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("HUD NightVision\rIf an entity is not provided, the local player will be used instead");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Initialize:
			{
				m_actInfo = *pActInfo;
			}
			break;
		}
	}

protected:
	virtual void OnNightVision(bool bEnabled)
	{
		ActivateOutput(&m_actInfo, bEnabled ? EOP_Activated : EOP_Deactivated, true);
	}

	SActivationInfo m_actInfo;
};

class CFlowNode_HUDObjectives : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_SetGoal = 0,
		EIP_Goal,
		EIP_SetMain,
		EIP_Main,
	};

public:
	CFlowNode_HUDObjectives( SActivationInfo * pActInfo )
	{
	}

	~CFlowNode_HUDObjectives()
	{
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void   ( "SetGoal", _HELP("Set Goal Objective" )),
			InputPortConfig<string> ("mission_Goal", _HELP("Goal Objective")),
			InputPortConfig_Void   ( "SetMain", _HELP("Set Main Objective"), _HELP("SetMainObjective") ),
			InputPortConfig<string> ("mission_Main", _HELP("Main Objective"), _HELP("MainObjective") ),
			{0}
		};
		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("HUD Objective support for Goal and MainObjective");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
	}
};

class CFlowNode_HUDInteractives : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Show = 0,
		EIP_Button,
		EIP_Text,
		EIP_Duration
	};

public:
	CFlowNode_HUDInteractives( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void  ( "Show", _HELP("Trigger to show the hint." )),
			InputPortConfig<string> ("Button", _HELP("Button that should be displayed with the hint."), 0, _UICONFIG("enum_string:X=X,Y=Y,A=A,B=B,RightBumper=Bumper,LeftBumper=Bumper,RightTrigger=Trigger,LeftTrigger=Trigger")),
			InputPortConfig<string> ("Text", _HELP("Text that should be shown as a hint.")),
			InputPortConfig<float> ("Duration", _HELP("Hint will be displayed for the specified time.")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.sDescription = _HELP("HUD interactive hint display");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if(eFE_Activate == event)
		{
			if(!IsPortActive(pActInfo, EIP_Show))
				return;

			const string& button = GetPortString(pActInfo, EIP_Button);
			const string& text = GetPortString(pActInfo, EIP_Text);
			const float& duration = GetPortFloat(pActInfo, EIP_Duration);

			//			g_pGame->GetHUD()->Interactivity()->SetInteraction(text.c_str(), button.c_str(), duration);
		}
	}
};


//////////////////////////////////////////////////////////////////////////
class CFlowNode_ShowPopupWarning : public CFlowBaseNode<eNCT_Instanced>, public IGameWarningsListener
{
	enum INPUTS
	{
		EIP_Show = 0,
		EIP_WarningId,
		EIP_HandleSelf
	};

	enum OUTPUTS
	{
		EOP_Result = 0,
	};

public:

	CFlowNode_ShowPopupWarning(SActivationInfo * pActInfo) { }

	void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Show", _HELP("Shows the warning popup.")),
			InputPortConfig<string>("WarningID", _HELP("Which warning should be triggered, see Libs/UI/Warnings.xml for IDs.")),
			InputPortConfig<bool>("HandleOutput", false, _HELP("This node will handle the returned value of the warning itself. If disabled, it will trigger the actual warning actions so use with care.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig<string>   ( "Result", _HELP("If HandleOutput is checked, this will give the popup return string.") ),
			{0}
		};



		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Shows warning popups.");
		config.SetCategory(EFLN_APPROVED);
	}


	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue)
	{
		if(id == m_warningId)
		{
			string temp(returnValue);
			ActivateOutput(&m_actInfo, EOP_Result, temp);
		}
		return true;
	}


	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if(!InputEntityIsLocalPlayer(pActInfo)) 
			return;

		switch(event)
		{
		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_Show))
				{
					const string& warningId = GetPortString(pActInfo, EIP_WarningId);
					const bool handleSelf = GetPortBool(pActInfo, EIP_HandleSelf);
					CWarningsManager* pWarningsManager = g_pGame->GetWarnings();
					CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
					if(pWarningsManager && pFrontEnd)
					{
						THUDWarningId id = pWarningsManager->GetWarningId(warningId.c_str());
						IGameWarningsListener* pFrontEndListener = pFrontEnd;
						IGameWarningsListener* pThisListener = this;
						pWarningsManager->AddWarning(id, handleSelf ? pThisListener : pFrontEndListener);
						
						m_warningId = id;
						m_actInfo = *pActInfo;
					}
				}
			}
			break;
		}
	}


	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_ShowPopupWarning(pActInfo);
	}


	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	THUDWarningId m_warningId;
	SActivationInfo m_actInfo;

};


//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDSetTacticalCustom : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Activate = 0,
		EIP_Deactivate,
	};

public:
	CFlowNode_HUDSetTacticalCustom( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void  ( "Activate", _HELP("Trigger to activate. This adds entity to custom tactical list (Pingable)" )),
			InputPortConfig_Void  ( "Deactivate", _HELP("Trigger to deactivate. This removes entity from custom tactical list (Pingable)" )),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.sDescription = _HELP("HUD Set Tactical Custom settings for entity");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if(eFE_Activate == event)
		{
			IEntity* pEntity = pActInfo->pEntity;
			if(!pEntity)
				return;

			const bool activate = IsPortActive(pActInfo, EIP_Activate);
			const bool deactivate = IsPortActive(pActInfo, EIP_Deactivate);
			if (!activate && !deactivate)
				return;

			if (activate)
			{
				g_pGame->GetTacticalManager()->AddEntity(pEntity->GetId(), CTacticalManager::eTacticalEntity_Custom);
			}

			if (deactivate)
			{
				g_pGame->GetTacticalManager()->RemoveEntity(pEntity->GetId(), CTacticalManager::eTacticalEntity_Custom);
			}
		}
	}
};


class CFlowNode_HUDHide : public CFlowBaseNode<eNCT_Instanced>
{
	enum INPUTS
	{
		EIP_Activate = 0,
		EIP_Deactivate,
	};

public:
	CFlowNode_HUDHide( SActivationInfo * pActInfo )
	: m_bHidingHud(false)
	{ }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void  ( "Activate", _HELP("Trigger to activate, this hides the hud" )),
			InputPortConfig_Void  ( "Deactivate", _HELP("Trigger to deactivate, this unhides the hud" )),
			{0}
		};

		config.pInputPorts = in_ports;
		config.sDescription = _HELP("HUD complete hide");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_HUDHide(pActInfo);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if(eFE_Activate == event)
		{
			const bool activate = IsPortActive(pActInfo, EIP_Activate);
			const bool deactivate = IsPortActive(pActInfo, EIP_Deactivate);
			if (!activate && !deactivate)
				return;

			CHUD* pHUD = g_pGame->GetHUD();
			if (pHUD)
			{
				CHUDCVars* pCvars = pHUD->GetCVars();
				const bool useBootSystem = (!gEnv->bMultiplayer) || (gEnv->bMultiplayer && pCvars->hud_boot_enableForMP);
				if(useBootSystem)
				{
					if (activate)
					{
						m_bHidingHud = true;
						pHUD->SetCustomHudHide(true);
					}

					if (deactivate)
					{
						m_bHidingHud = false;
						pHUD->SetCustomHudHide(false);
					}
				}
			}

		}
	}

	virtual void Serialize(SActivationInfo *pActInfo, TSerialize ser)
	{
		ser.Value("m_bHidingHud", m_bHidingHud);

		if (ser.IsReading())
		{
			CHUD* pHUD = g_pGame->GetHUD();
			if (pHUD)
			{
				pHUD->SetCustomHudHide(m_bHidingHud);
			}
		}
	}

private:
	bool m_bHidingHud;
};

class CFlowNode_HUDSetCustomText : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Show = 0,
		EIP_Hide,
		EIP_Message,
		EIP_SubstituteMessage,
		EIP_DisplayDuration,
		EIP_FadeInTime,
		EIP_FadeOutTime,
		EIP_TypeTime,
	};

	enum OUTPUTS
	{
		EOP_Done = 0
	};

public:
	CFlowNode_HUDSetCustomText( SActivationInfo * pActInfo )
	{
	}

	~CFlowNode_HUDSetCustomText()
	{
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void   ( "Show", _HELP("Show the message" )),
			InputPortConfig_Void   ( "Hide", _HELP("Hide the message" )),
			InputPortConfig<string>( "Msg", _HELP("Msg to show"), 0, _UICONFIG("dt=text")),
			InputPortConfig<string>( "SubstituteMsg", _HELP("Msg substituted inside htmltext using %1"), 0, _UICONFIG("dt=text")),
			InputPortConfig<float> ( "DisplayDuration", 1.0f, _HELP("How long msg just displays (Doesn't include fadein,fadeout,or typing time)")),
			InputPortConfig<float> ( "FadeInTime", CUSTOMTEXTDISPLAY_FADEINTIME, _HELP("Fade in time (s)")),
			InputPortConfig<float> ( "FadeOutTime", CUSTOMTEXTDISPLAY_FADEOUTTIME, _HELP("Fade out time (s)")),
			InputPortConfig<float> ( "TypeTime", CUSTOMTEXTDISPLAY_TYPETIME, _HELP("Typewriter time (s)")),
			{0}
		};
		static const SOutputPortConfig out_ports[] =
		{
			{0}
		};
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Show custom text messages on the HUD");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if (event != eFE_Activate)
			return;

		if (IsPortActive(pActInfo, EIP_Show))
		{
			const string& msg = GetPortString(pActInfo, EIP_Message);
			const string& substituteMsg = GetPortString(pActInfo, EIP_SubstituteMessage);
			const float displayDuration = GetPortFloat(pActInfo, EIP_DisplayDuration);
			const float fadeInTime = GetPortFloat(pActInfo, EIP_FadeInTime);
			const float fadeOutTime = GetPortFloat(pActInfo, EIP_FadeOutTime);
			const float typeTime = GetPortFloat(pActInfo, EIP_TypeTime);

			SHUDEvent customTextSetEvent(eHUDEvent_OnCustomTextSet);
			customTextSetEvent.AddData(SHUDEventData(true));
			customTextSetEvent.AddData(SHUDEventData(msg.c_str()));
			customTextSetEvent.AddData(SHUDEventData(substituteMsg.c_str()));
			customTextSetEvent.AddData(SHUDEventData(displayDuration));
			customTextSetEvent.AddData(SHUDEventData(fadeInTime));
			customTextSetEvent.AddData(SHUDEventData(fadeOutTime));
			customTextSetEvent.AddData(SHUDEventData(typeTime));

			CHUDEventDispatcher::CallEvent(customTextSetEvent);
		}
		else if (IsPortActive(pActInfo, EIP_Hide))
		{
			SHUDEvent customTextSetEvent(eHUDEvent_OnCustomTextSet);
			customTextSetEvent.AddData(SHUDEventData(false));
			CHUDEventDispatcher::CallEvent(customTextSetEvent);
		}
	}
};



REGISTER_FLOW_NODE("HUD:SilhouetteOutline",						 CFlowNode_HUDSilhouettes);
REGISTER_FLOW_NODE("HUD:NightVision",									 CFlowNode_HUDNightVision);
REGISTER_FLOW_NODE("HUD:Hide",												 CFlowNode_HUDHide);
REGISTER_FLOW_NODE("HUD:Objectives",				 CFlowNode_HUDObjectives);
REGISTER_FLOW_NODE("HUD:InteractiveHints",	 CFlowNode_HUDInteractives);
REGISTER_FLOW_NODE("HUD:SetTacticalCustom",	 CFlowNode_HUDSetTacticalCustom);
REGISTER_FLOW_NODE("HUD:SetCustomText",			 CFlowNode_HUDSetCustomText);




//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////
CHUDFader::CHUDFader() :	
m_currentColor(Col_Black),
m_targetColor(Col_Black), 
m_drawColor(Col_Black), 
m_pTexture(0), 
m_bActive(false), 
m_nChangeType(EHFCHT_Linear),
m_fDuration(0.0f), 
m_fCurTime(0.0f), 
m_iDirection(0), 
m_iTicket(0), 
m_fTopLeftX(0.0f), 
m_fTopLeftY(0.0f), 
m_fWidth(800.0f), 
m_fHeight(600.0f),
m_fRotation(0.0f),
m_fAlpha(1.0f),
m_iZLevel(0),
m_bIsFading(false),
m_bDrawBeforeHUD(false)
{
	m_pRenderer = gEnv->pRenderer;
	CRY_ASSERT (m_pRenderer != 0);
}

//////////////////////////////////////////////////////////////////////////
CHUDFader::~CHUDFader()
{
}

//////////////////////////////////////////////////////////////////////////
const char* CHUDFader::GetDebugName() const
{
	if (m_pTexture)
		return m_pTexture->GetName();
	return "<no texture>";
}

//////////////////////////////////////////////////////////////////////////
void CHUDFader::Stop()
{
	m_bActive = false;
}

//////////////////////////////////////////////////////////////////////////
void CHUDFader::Reset()
{
	m_iTicket = 0;
	m_bActive = false;
}

//////////////////////////////////////////////////////////////////////////
ColorF CHUDFader::GetCurrentColor() const
{
	float ratio = 1.0;
	if (m_fDuration != 0.0f)
	{
		ratio = m_fCurTime / m_fDuration;
		ratio = clamp_tpl(ratio, 0.0f, 1.0f);

		switch( m_nChangeType )
		{
		case EHFCHT_Square:
			ratio = ratio * ratio;	
			break;

		case EHFCHT_CubicSquare:
			ratio = ratio * ratio * ratio;
			break;

		case EHFCHT_SquareRoot:
			ratio = sqrt(ratio);
			break;

		case EHFCHT_Sin:
			ratio = sinf(ratio * gf_PI * 0.5f);
			break;
		}
	}
	ColorF col;
	col.lerpFloat(m_currentColor, m_targetColor, ratio);
	return col;
}

//////////////////////////////////////////////////////////////////////////
int CHUDFader::FadeIn(const ColorF& targetColor, float fDuration, bool bUseCurrentColor, int nChangeType)
{
	if (m_iTicket == 0 || bUseCurrentColor == false)
	{
		m_currentColor = targetColor;
		m_currentColor.a = 1.0f;
	}
	else
		m_currentColor = GetCurrentColor();
	m_targetColor = targetColor;
	m_targetColor.a = 0.0f;
	m_nChangeType = nChangeType;
	m_fDuration = max(fDuration,0.0f);
	m_fCurTime = 0.0f;
	m_iDirection = -1;
	m_bActive = true;
	m_bIsFading = true;
	return ++m_iTicket;
}

//////////////////////////////////////////////////////////////////////////
int CHUDFader::FadeOut(const ColorF& targetColor, float fDuration, const char* textureName, bool bUseCurrentColor, int nChangeType)
{
	SetTexture(textureName);
	if (m_iTicket == 0 || bUseCurrentColor == false)
	{
		m_currentColor = targetColor;
		m_currentColor.a = 0.0f;
	}
	else
		m_currentColor = GetCurrentColor();

	m_targetColor = targetColor;
	m_targetColor.a = 1.0f;
	m_nChangeType = nChangeType;
	m_fDuration = max(fDuration,0.0f);
	m_fCurTime = 0.0f;
	m_iDirection = 1;
	m_bActive = true;
	m_bIsFading = true;
	return ++m_iTicket;
}

//////////////////////////////////////////////////////////////////////////
void CHUDFader::Update(float fDeltaTime)
{
	if (m_bActive == false)
		return;

	if (m_fCurTime >= m_fDuration)
	{
		m_bIsFading = false;
		// when we're logically supposed to fade 'in' (meaning, to go away), do so
		if (m_iDirection < 0)
		{
			m_bActive = false;
			m_currentColor = m_targetColor;
		}
		m_currentColor = m_targetColor;
		m_iTicket = 0;
	}
	m_drawColor = GetCurrentColor();
	m_fCurTime+=fDeltaTime;
}

//////////////////////////////////////////////////////////////////////////
void CHUDFader::Draw()
{
	if (m_bActive == false || g_pGameCVars->hud_faderDebug==2)
		return;

	// Hack, only use black as fade color to avoid situations where screen fades to white and its hard to see menu
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		if (!pFlashFrontEnd->IsMenuLoaded())
		{
			m_pRenderer->Draw2dImage(m_fTopLeftX, m_fTopLeftY, m_fWidth, m_fHeight,
				m_pTexture ? m_pTexture->GetTextureID() : -1,
				0.0f,1.0f,1.0f,0.0f, // tex coords
				m_fRotation, // angle
				m_drawColor.r, m_drawColor.g, m_drawColor.b, m_drawColor.a * m_fAlpha, 0
				);
		}
		else
		{
			m_pRenderer->Draw2dImage(m_fTopLeftX, m_fTopLeftY, m_fWidth, m_fHeight,
				m_pTexture ? m_pTexture->GetTextureID() : -1,
				0.0f,1.0f,1.0f,0.0f, // tex coords
				m_fRotation, // angle
				0.0f, 0.0f, 0.0f, m_drawColor.a * m_fAlpha, 0
				);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUDFader::SetTexture(const char* textureName)
{
	if (m_pTexture && textureName)
	{
		const char* ptr = strstr(textureName,".tif");
		if (ptr)
		{
			// a.tif and a.dds is the same 
			if ( strncmp(textureName, m_pTexture->GetName(), ptr - textureName) == 0 )
				return;
		}
		else
		{
			if ( strcmp(textureName, m_pTexture->GetName()) == 0 )
				return;
		}
	}

	m_pTexture.reset();
	if (textureName == 0 || *textureName == 0)
		return;

	CHUDFaderObject* pFaderInstance = g_pGame->GetHUD()->GetFader();
	assert(pFaderInstance);
	m_pTexture = pFaderInstance->GetTexture(textureName);
	if (m_pTexture != 0)
	{
		m_pTexture->SetClamp(true);
	}
}

//////////////////////////////////////////////////////////////////////////

CHUDFaderObject::CHUDFaderObject() : IHUDEventListener() //: CHUDObject()
{
}

//////////////////////////////////////////////////////////////////////////
CHUDFaderObject::~CHUDFaderObject()
{
	UnRegister();
	DeleteFaders();
	stl::free_container(m_persistentTextures);
}

void CHUDFaderObject::DeleteFaders()
{
	std::list<CHUDFader*>::iterator it = m_listHUDFader.begin();
	std::list<CHUDFader*>::iterator itend = m_listHUDFader.end();
	for(; it != itend; ++it)
	{
		SAFE_DELETE(*it);
	}

	stl::free_container(m_listHUDFader);
}


//////////////////////////////////////////////////////////////////////////
CHUDFader* CHUDFaderObject::GetHUDFader(int iZLevel)
{
	CHUDFader* pHUDFader = NULL;
	std::list<CHUDFader*>::iterator it = m_listHUDFader.begin();
	std::list<CHUDFader*>::iterator itend = m_listHUDFader.end();
	for(; it != itend; ++it)
	{
		if(iZLevel == (*it)->GetZLevel())
		{
			pHUDFader = *it;
			break;
		}
		if(iZLevel < (*it)->GetZLevel())
		{
			pHUDFader = new CHUDFader;
			pHUDFader->SetZLevel(iZLevel);
			m_listHUDFader.insert(it,pHUDFader);
			break;
		}
	}

	if(pHUDFader == NULL)
	{
		pHUDFader = new CHUDFader;
		pHUDFader->SetZLevel(iZLevel);
		m_listHUDFader.push_back(pHUDFader);
	}

	return pHUDFader;
}


//////////////////////////////////////////////////////////////////////////
void CHUDFaderObject::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
		case eHUDEvent_OnHUDUnload:
		{
			const bool bFromSerialize = event.GetData(0).GetBool();
			Unload(bFromSerialize);
			break;
		}
		case eHUDEvent_OnHUDReload:
		{
			const bool bFromSerialize = event.GetData(0).GetBool();
			// OnHUDUnload is only not called when respawning, so ensure its called here
			if (bFromSerialize)
			{
				Unload(bFromSerialize);
			}
			break;
		}
		case eHUDEvent_OnPostHUDDraw:
		{
			PostHUDDraw();
			break;
		}
		case eHUDEvent_OnGameLoad:
		{
			Reset( false );
			break;
		}
		default:
		{
			Update( event.eventFloatData );
			break;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUDFaderObject::Update( float fDeltaTime )
{
	int nActive = 0;

	std::list<CHUDFader*>::iterator it = m_listHUDFader.begin();
	std::list<CHUDFader*>::iterator itend = m_listHUDFader.end();
	for(; it != itend; ++it)
	{
		(*it)->Update(fDeltaTime);
		if((*it)->IsDrawnBeforeHUD())
		{
			(*it)->Draw();
		}
	}

	if (g_pGameCVars->hud_faderDebug != 0)
	{
		for(it = m_listHUDFader.begin(); it != itend; ++it)
		{
			if ((*it)->IsActive())
				++nActive;
		}
		const float fX = 5.0f;
		float fY = 115.0f;
		float white[] = {1,1,1,1};
		gEnv->pRenderer->Draw2dLabel( fX, fY, 1.2f, white, false, "HUDFader Active: %d", nActive );
		fY+=12.0f;
		if (nActive > 0)
		{
			for(it = m_listHUDFader.begin(); it != itend; ++it)
			{
				if ((*it)->IsActive())
				{
					const ColorF colF = (*it)->GetCurrentColor();
					const ColorB colB (colF);
					gEnv->pRenderer->Draw2dLabel( fX, fY, 1.2f, white, false, " Fader : ColRGBA=%d,%d,%d,%d Texture='%s'", colB.r, colB.g, colB.b, colB.a, (*it)->GetDebugName());

				}
				fY+=10.0f;
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUDFaderObject::PostHUDDraw()
{
	g_pGame->GetHUD()->Get2DRenderUtils()->PreRender();

	std::list<CHUDFader*>::iterator it = m_listHUDFader.begin();
	std::list<CHUDFader*>::iterator itend = m_listHUDFader.end();
	for(; it != itend; ++it)
	{
		if((*it)->IsDrawnBeforeHUD() == false)
		{
			(*it)->Draw();
		}
	}

	g_pGame->GetHUD()->Get2DRenderUtils()->PostRender();
}

//////////////////////////////////////////////////////////////////////////
void CHUDFaderObject::OnHUDToBeDestroyed()
{
	UnRegister();
	Reset();
}

//////////////////////////////////////////////////////////////////////////
void CHUDFaderObject::Register()
{
	CHUDEventDispatcher::AddHUDEventListener(this, "OnUpdate");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnPostHUDDraw");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnHUDUnload");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnHUDReload");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnGameLoad");
}

//////////////////////////////////////////////////////////////////////////
void CHUDFaderObject::UnRegister()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);

}

//////////////////////////////////////////////////////////////////////////
void CHUDFaderObject::Unload(const bool bFromSerialize)
{
	Reset( !bFromSerialize );

	if( !bFromSerialize )
	{
		DeleteFaders();
		stl::free_container(m_cachedTextures);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUDFaderObject::Reset( bool bFreeCachedTextures )
{
	std::list<CHUDFader*>::iterator it = m_listHUDFader.begin();
	std::list<CHUDFader*>::iterator itend = m_listHUDFader.end();
	for(; it != itend; ++it)
	{
		(*it)->Reset();
	}

	if( bFreeCachedTextures )
	{
		stl::free_container(m_cachedTextures);
	}

	//TODO: should this delete fader objects?
}

CHUDFader::TTexturePtr CHUDFaderObject::GetTexture( const char *pTextureName )
{
	CryHashStringId nameHash(pTextureName);
	CHUDFader::TTexturePtr pTexture;
	
	if (FindTexture(nameHash,&pTexture))
	{
		return pTexture;
	}
	else
	{
		return LoadTexture(pTextureName);
	}
}

//////////////////////////////////////////////////////////////////////////
CHUDFader::TTexturePtr CHUDFaderObject::LoadTexture(const char* pTextureName)
{
	if (gEnv->pRenderer)
	{
		CHUDFader::TTexturePtr result(gEnv->pRenderer->EF_LoadTexture(pTextureName,FT_DONT_RESIZE|FT_DONT_STREAM|FT_STATE_CLAMP));

			// Textures have a ref count of 1 to begin with, but it's gone into a smart_ptr, so it has to be released.
		result->Release();
		return result;
	}
	else
	{
		return CHUDFader::TTexturePtr(NULL);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUDFaderObject::CacheTexture( const char *pTextureName, bool bPersistent )
{
	CryHashStringId nameHash(pTextureName);
	if (!FindTexture(nameHash, NULL))
	{
		CHUDFader::TTexturePtr pTexture = LoadTexture(pTextureName);

		// IF the texture doesn't exist we have to 'precache' it anyway or else we'll
		// still try and load it again at runtime.
#ifndef _RELEASE
		if( pTexture == NULL )
		{
			GameWarning("Failed to Load HUD fader texture at PreCache time '%s'", pTextureName);
		}
#endif

		if( g_pGame->GetIGameFramework()->GetLevelName()!=NULL && bPersistent )
		{
			GameWarning("Persistent flag used incorrectly for texture: %s. Texture must be loaded during init, this will cause mem corruption. Disabling...\n", pTextureName);
			bPersistent = false;
		}

		if(bPersistent)
		{
			m_persistentTextures.push_back(THashedNameTexturePair(nameHash, pTexture));
		}
		else
		{
			// Unfortunately we have to store the name used to register the texture as well since
			// the name of the texture may differ from what we request (i.e. .tif becomes .dds)
			m_cachedTextures.push_back(THashedNameTexturePair(nameHash, pTexture));
		}
	}
}

//////////////////////////////////////////////////////////////////////////
bool CHUDFaderObject::FindTexture( const CryHashStringId nameHash, CHUDFader::TTexturePtr* ppTexture )
{
	const unsigned int numCachedTextures = m_cachedTextures.size();
	for (unsigned int i = 0; i < numCachedTextures; ++ i)
	{
		THashedNameTexturePair &texPair = m_cachedTextures[i];
		if (nameHash == texPair.first)
		{
			if( ppTexture != NULL )
			{
				*ppTexture = texPair.second;
			}
			return true;
		}
	}

	const unsigned int numPersistentTextures = m_persistentTextures.size();
	for (unsigned int i = 0; i < numPersistentTextures; ++ i)
	{
		THashedNameTexturePair &texPair = m_persistentTextures[i];
		if (nameHash == texPair.first)
		{
			if( ppTexture != NULL )
			{
				*ppTexture = texPair.second;
			}
			return true;
		}
	}
	return false;
}

void CHUDFaderObject::GetMemoryUsage(ICrySizer *pSizer) const
{
	pSizer->AddObject(this, sizeof(*this));
}

bool CHUDFaderObject::HasFaderActive()const
{
	std::list<CHUDFader*>::const_iterator it = m_listHUDFader.begin();
	std::list<CHUDFader*>::const_iterator itend = m_listHUDFader.end();
	for (; it != itend; ++it)
	{
		if ((*it)->IsActive())
		{
			return true;
		}
	}
	return false;
}

//////////////////////////////////////////////////////////////////////////

class CFlowNode_ScreenFader : public CFlowBaseNode<eNCT_Instanced>
{
	CHUDFader* GetFader(SActivationInfo * pActInfo)
	{
		int group = GetPortInt(pActInfo, EIP_FadeGroup);
		group+=m_nFaderOffset;

		return g_pGame->GetHUD()->GetFader()->GetHUDFader(group);
	}

public:
	CFlowNode_ScreenFader( SActivationInfo * pActInfo ) : m_bPlaying(false), m_bNeedFaderStop(false), m_direction(0), m_ticket(0), m_postSerializeTrigger(0)
	{
	}

	~CFlowNode_ScreenFader()
	{
	}

	IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_ScreenFader(pActInfo);
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual void Serialize(SActivationInfo *pActInfo, TSerialize ser)
	{
		ser.Value("m_bPlaying", m_bPlaying);
		ser.Value("m_direction", m_direction);
		ser.Value("m_postSerializeTrigger", m_postSerializeTrigger);

		if (ser.IsReading())
		{
			// in case we were playing before the fader is stopped on load,
			// but still we need to activate outputs. this MUST NOT be done in serialize
			// but in ProcessEvent
			if (m_bPlaying)
			{
				pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, true);
				m_postSerializeTrigger = m_direction;
			}
			m_bPlaying = false;
			m_bNeedFaderStop = false;
			m_ticket = 0;
			m_direction = 0;
		}
	}

	void StopFader(SActivationInfo * pActInfo)
	{
		CHUDFader* pFader = GetFader(pActInfo);
		if (pFader)
			pFader->Stop();
		m_ticket = 0;
		m_bNeedFaderStop = false;
	}

	enum EInputPorts
	{
		EIP_FadeGroup = 0,
		EIP_FadeIn,
		EIP_FadeOut,
		EIP_ChangeType,
		EIP_UseCurrentColor,
		EIP_InTime,
		EIP_OutTime,
		EIP_Color,
		EIP_TextureName,
		EIP_TextureIsPersistent
	};

	enum EOutputPorts
	{
		EOP_FadedIn = 0,
		EOP_FadedOut,
		EOP_FadeColor
	};

	void StartFader(SActivationInfo * pActInfo)
	{
		CHUDFader* pFader = GetFader(pActInfo);
		if (pFader != 0)
		{
			pFader->SetPosition(0.0f,0.0f);
			pFader->SetDimension(800.0f,600.0f); // the HUDFader uses a 800x600 coordinate system
			pFader->SetRotation(0.0f);
			const int nChangeType = GetPortInt(pActInfo, EIP_ChangeType);
			const float fDuration = GetPortFloat(pActInfo, m_direction < 0 ? EIP_InTime : EIP_OutTime);
			ColorF col;
			const Vec3 fadeColor = GetPortVec3(pActInfo, EIP_Color);
			const bool bUseCurColor = GetPortBool(pActInfo, EIP_UseCurrentColor);
			col.r = fadeColor[0];
			col.g = fadeColor[1];
			col.b = fadeColor[2];
			col.a = m_direction < 0 ? 0.0f : 1.0f;
			if (m_direction < 0)
				m_ticket = pFader->FadeIn(col, fDuration, bUseCurColor, nChangeType);
			else
				m_ticket =pFader->FadeOut(col, fDuration, GetPortString(pActInfo, EIP_TextureName), bUseCurColor, nChangeType);
			m_bNeedFaderStop = true;
		}
	}

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig<int> ("FadeGroup", 0, _HELP("Fade Group [0-3]"), 0, _UICONFIG("enum_int:0=0,1=1,2=2,3=3")),
			InputPortConfig_Void("FadeIn", _HELP("Fade back from the specified color back to normal screen")),
			InputPortConfig_Void("FadeOut", _HELP("Fade the screen to the specified color")),
			InputPortConfig<int> ("ChangeType", EHFCHT_Linear, _HELP("Change Type"), 0, _UICONFIG("enum_int:Linear=0,Square=1,CubicSquare=2,SquareRoot=3,Sin=4")),
			InputPortConfig<bool> ("UseCurColor", true, _HELP("If checked, use the current color as Source color. Otherwise use [FadeColor] as Source color and Target color.")),
			InputPortConfig<float>("FadeInTime", 2.0f, _HELP("Duration of fade in")),
			InputPortConfig<float>("FadeOutTime", 2.0f, _HELP("Duration of fade out")),
			InputPortConfig<Vec3> ("color_FadeColor", _HELP("Target Color to fade to")),
			InputPortConfig<string> ("tex_TextureName", _HELP("Texture Name")),
			InputPortConfig<bool> ("TextureIsPersistent", false, _HELP("Texture is persistent, it will not be freed on level unload")),
			{0}
		};
		static const SOutputPortConfig outputs[] = {
			OutputPortConfig_Void("FadedIn", _HELP("FadedIn")),
			OutputPortConfig_Void("FadedOut", _HELP("FadedOut")),
			OutputPortConfig<Vec3> ("CurColor", _HELP("Current Faded Color")),
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("Controls Screen Fading.");
		config.SetCategory(EFLN_ADVANCED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Initialize:
			{
				if (pActInfo->pGraph->GetGraphEntity(0) == 0 && pActInfo->pGraph->GetGraphEntity(1) == 0)
					m_nFaderOffset = MFX_FADER_OFFSET;
				else
					m_nFaderOffset = GAME_FADER_OFFSET;

				if (m_bNeedFaderStop)
				{
					StopFader(pActInfo);
					m_bPlaying = false;
					m_bNeedFaderStop = false;
					m_ticket = 0;
				}

				pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, false);
			}
			break;
		case eFE_Activate:
			if (InputEntityIsLocalPlayer( pActInfo )) 
			{
				if (IsPortActive(pActInfo, EIP_FadeIn))
				{
					StopFader(pActInfo);
					pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, true);
					m_direction = -1;
					StartFader(pActInfo);
					m_bPlaying = true;
					m_bNeedFaderStop = true;
					m_postSerializeTrigger = 0;
				}
				if (IsPortActive(pActInfo, EIP_FadeOut))
				{
					StopFader(pActInfo);
					pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, true);
					m_direction = 1;
					StartFader(pActInfo);
					m_bPlaying = true;
					m_bNeedFaderStop = true;
					m_postSerializeTrigger = 0;
				}
			}
			break;
		case eFE_Update:
			if (InputEntityIsLocalPlayer( pActInfo )) 
			{
				if (m_postSerializeTrigger)
				{
					ActivateOutput(pActInfo, m_postSerializeTrigger < 0 ? EOP_FadedIn : EOP_FadedOut, true);
					m_postSerializeTrigger = 0;
					pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, false);
					return;
				}

				CHUDFader* pFader = GetFader(pActInfo);
				if (pFader == 0 || m_bPlaying == false)
				{
					pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, false);	
					m_bPlaying = false;
					m_ticket = 0;
					return;
				}

				const ColorF &col = pFader->GetCurrentColor();
				const Vec3 vCol (col.r,col.g,col.b);
				ActivateOutput(pActInfo, EOP_FadeColor, vCol);
				if (pFader->IsPlaying(m_ticket) == false)
				{
					if (m_direction < 0.0f)
					{
						ActivateOutput(pActInfo, EOP_FadedIn, true);
						pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, false);					
						m_bNeedFaderStop = false; 
					}
					else
					{
						ActivateOutput(pActInfo, EOP_FadedOut, true);
						pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, false);	
						m_bNeedFaderStop = true; // but needs a stop, if we're faded out (fader is still active then!)
					}
					m_bPlaying = false;
					m_ticket = 0;
				}
			}
			break;
		case eFE_PrecacheResources:
			{
				CHUDFader* pFader = GetFader(pActInfo);
				if( pFader ) 
					g_pGame->GetHUD()->GetFader()->CacheTexture( GetPortString(pActInfo, EIP_TextureName), GetPortBool(pActInfo, EIP_TextureIsPersistent) );
			}
			break;
		}
	}
protected:

	int				m_ticket;
	int				m_direction;
	int				m_nFaderOffset;
	int				m_postSerializeTrigger;
	bool			m_bPlaying;
	bool			m_bNeedFaderStop;
};



//////////////////////////////////////////////////////////////////////////

class CFlowNode_DrawSprite : public CFlowBaseNode<eNCT_Instanced>
{
	enum EInputPorts
	{
		eIN_FadeIn,
		eIN_FadeOut,
		eIN_InTime,
		eIN_DrawTime,
		eIN_OutTime,
		eIN_TextureName,
		eIN_TopLeftPosX,
		eIN_TopLeftPosY,
		eIN_Width,
		eIN_Height,
		eIN_Rotation,
		eIN_Alpha,
		eIN_ZLevel,
		eIn_DrawBeforeHUD,
		eIN_TextureIsPersistent
	};
	enum EOutputPorts
	{
		eOUT_FadedIn,
		eOUT_FadedOut,
	};
	enum EFade
	{
		eFADE_In,
		eFADE_Out,
	};

public:
	CFlowNode_DrawSprite( SActivationInfo * pActInfo ) : 
			m_direction(0), 
				m_fDrawTime(0.0f),
				m_bDrawTimerActive(false),
				m_fTimeLeft(0.0f),
				m_pHUDFader(NULL)
			{
			}

			~CFlowNode_DrawSprite()
			{
			}

			virtual void GetConfiguration(SFlowNodeConfig& config)
			{
				static const SInputPortConfig inputs[] = {
					InputPortConfig_Void("FadeIn", _HELP("Fade the sprite in")),
					InputPortConfig_Void("FadeOut", _HELP("Fade the sprite out")),
					InputPortConfig<float>("FadeInTime", 0.0f, _HELP("Duration of fade in")),
					InputPortConfig<float>("DrawTime", 0.0f, _HELP("Duration to draw, zero or negative number draws until fadeout is triggered")),
					InputPortConfig<float>("FadeOutTime", 0.0f, _HELP("Duration of fade out")),
					InputPortConfig<string>("tex_TextureName", _HELP("Texture Name")),
					InputPortConfig<float>("TopLeftPosX", 0.0f, _HELP("Top left corner of texture in 800x600 virtual coordinates")),
					InputPortConfig<float>("TopLeftPosY", 0.0f, _HELP("Top left corner of texture in 800x600 virtual coordinates")),
					InputPortConfig<float>("Width", 800.0f, _HELP("Width of texture in 800x600 virtual coordinates")),
					InputPortConfig<float>("Height", 600.0f, _HELP("Height of texture in 800x600 virtual coordinates")),
					InputPortConfig<float>("Rotation", 0.0f, _HELP("Clockwise rotation in degrees")),
					InputPortConfig<float>("Alpha", 1.0f, _HELP("Alpha of texture between 0.0 and 1.0")),
					InputPortConfig<int>("ZLevel", -10, _HELP("The sprites will ordered according to this value (it can be negative). The ones with the higher values will be drawn on top. ZLevels 0 to 3 are also used on the ScreenFader Node")),
					InputPortConfig<bool>("DrawBeforeHUD", false, _HELP("Toggle drawing sprite before HUD")),
					InputPortConfig<bool> ("TextureIsPersistent", false, _HELP("Texture is persistent, it will not be freed on level unload")),
					{0}
				};
				static const SOutputPortConfig outputs[] = {
					OutputPortConfig_Void("FadedIn", _HELP("FadedIn")),
					OutputPortConfig_Void("FadedOut", _HELP("FadedOut")),
					{0}
				};
				config.nFlags |= EFLN_TARGET_ENTITY;
				config.pInputPorts = inputs;
				config.pOutputPorts = outputs;
				config.sDescription = _HELP("Draws a sprite on the screen. Changes to the values will only take effect when the FadeIn/FadeOut ports are activated.");
				config.SetCategory(EFLN_APPROVED);
			}

			virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
			{
				switch (event)
				{
				case eFE_Initialize:
					{
						pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, false);
						m_pHUDFader = GetFader(pActInfo);
						CRY_ASSERT(m_pHUDFader != NULL);
						m_pHUDFader->Stop();
					}
					break;

				case eFE_Activate:
					{
						if (InputEntityIsLocalPlayer( pActInfo )) 
						{	
							if (IsPortActive(pActInfo, eIN_FadeIn))
							{
								pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, true);
								m_direction = eFADE_In;
								m_bDrawTimerActive = false;
								m_fDrawTime = GetPortFloat(pActInfo, eIN_DrawTime);
								StartFader(pActInfo);
							}
							if (IsPortActive(pActInfo, eIN_FadeOut))
							{
								pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, true);
								m_direction = eFADE_Out;
								m_bDrawTimerActive = false;
								StartFader(pActInfo);
							}
						}
					}
					break;

				case eFE_Update:
					{
						if(m_bDrawTimerActive)
						{
							float fFrameTime = gEnv->pTimer->GetFrameTime();
							m_fTimeLeft -= fFrameTime;
							if(m_fTimeLeft <= 0.0f)
							{
								// Starts fading out when the time is up.
								m_direction = eFADE_Out;
								StartFader(pActInfo);
								m_bDrawTimerActive = false;
							}
						}
						else
						{
							// Activate Output ports
							if(!m_pHUDFader->IsFading())
							{
								if(m_direction == eFADE_In)
								{
									// Start the timer if DrawTime is greater than zero.
									if(m_fDrawTime > 0.0f)
									{
										m_bDrawTimerActive = true;
										m_fTimeLeft = m_fDrawTime;
									}
									ActivateOutput(pActInfo, eOUT_FadedIn, true);
								}
								else
								{
									ActivateOutput(pActInfo, eOUT_FadedOut, true);
									pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, false);	
								}
							}
						}
					}
					break;

				case eFE_PrecacheResources:
					{
						const string& sTexName = GetPortString(pActInfo, eIN_TextureName);
						if (!sTexName.empty())
						{
							g_pGame->GetHUD()->GetFader()->CacheTexture(sTexName.c_str(), GetPortBool(pActInfo, eIN_TextureIsPersistent));
						}
					}
					break;

				default:
					CFlowBaseNodeInternal::ProcessEvent(event, pActInfo);
					break;
				}
			}

			CHUDFader* GetFader(SActivationInfo * pActInfo)
			{
				return g_pGame->GetHUD()->GetFader()->GetHUDFader(GetPortInt(pActInfo, eIN_ZLevel));
			}

			void StartFader(SActivationInfo * pActInfo)
			{
				// Stop the previous fader and start a new one
				m_pHUDFader->Stop();

				m_pHUDFader = GetFader(pActInfo);
				CRY_ASSERT(m_pHUDFader != NULL);

				m_pHUDFader->SetPosition(GetPortFloat(pActInfo, eIN_TopLeftPosX),GetPortFloat(pActInfo, eIN_TopLeftPosY));
				m_pHUDFader->SetDimension(GetPortFloat(pActInfo, eIN_Width),GetPortFloat(pActInfo, eIN_Height));
				m_pHUDFader->SetRotation(GetPortFloat(pActInfo, eIN_Rotation));
				m_pHUDFader->SetDrawBeforeHUD(GetPortBool(pActInfo, eIn_DrawBeforeHUD));
				m_pHUDFader->SetAlpha(GetPortFloat(pActInfo, eIN_Alpha));
				SetTexture(pActInfo);

				const float fDuration = GetPortFloat(pActInfo, m_direction == eFADE_In ? eIN_InTime : eIN_OutTime);
				ColorF color = Col_White;
				color.a = m_direction == eFADE_In ? 0.0f : 1.0f;

				// In HUDFader, FadeOut starts fading a texture into the screen, and FadeIn starts fading a texture out of the screen
				if (m_direction == eFADE_In)
					m_pHUDFader->FadeOut(color, fDuration, GetPortString(pActInfo, eIN_TextureName), true);
				else
					m_pHUDFader->FadeIn(color, fDuration, true);
			}

			void SetTexture( SActivationInfo *pActInfo )
			{
				const string& sTexName = GetPortString(pActInfo, eIN_TextureName);
				if (!sTexName.empty())
				{
					m_pHUDFader->SetTexture(sTexName);
				}
			}

			virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
			{
				return new CFlowNode_DrawSprite(pActInfo);
			}

			virtual void GetMemoryUsage(ICrySizer * s) const
			{
				s->Add(*this);
			}

protected:

	int			m_direction;
	float		m_fDrawTime;
	bool		m_bDrawTimerActive;
	float		m_fTimeLeft;
	CHUDFader*	m_pHUDFader;

};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDReboot : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_NormalState = 0,
		EIP_Boot,
		EIP_Destroy,
		EIP_Malfunction
	};

public:
	CFlowNode_HUDReboot( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("NormalState", _HELP("Restores the normal HUD state.")),
			InputPortConfig_Void("Boot", _HELP("Triggers a HUD boot.")),
			InputPortConfig_Void("Destroy", _HELP("Triggers a HUD destruction.")),
			InputPortConfig_Void("Malfunction", _HELP("Triggers a HUD malfunction endless loop.")),
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("Triggers HUD reboots and destructions.");
		config.SetCategory(EFLN_APPROVED);
	}

	void DoHudEvent(const EBootableSystemAction eBootState)
	{
		const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
		CRY_ASSERT(pCvars);

		const bool useBootSystem = (!gEnv->bMultiplayer) || (gEnv->bMultiplayer && pCvars->hud_boot_enableForMP);
		if(useBootSystem)
		{
			SHUDEvent hudEvent(eHUDEvent_HUDBoot);
			hudEvent.AddData(SHUDEventData(eBootState));
			CHUDEventDispatcher::CallEvent(hudEvent);
		}
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(InputEntityIsLocalPlayer( pActInfo ) && eFE_Activate == flowEvent)
		{
			if (IsPortActive(pActInfo, EIP_NormalState))
			{
				DoHudEvent(eBootAction_NormalState);
			}
			if (IsPortActive(pActInfo, EIP_Boot))
			{
				DoHudEvent(eBootAction_Boot);
			}
			if (IsPortActive(pActInfo, EIP_Destroy))
			{
				DoHudEvent(eBootAction_Destroy);
			}
			if (IsPortActive(pActInfo, EIP_Malfunction))
			{
				DoHudEvent(eBootAction_Malfunction);
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};



//////////////////////////////////////////////////////////////////////////
class CFlowNode_PlayVideo : public CFlowBaseNode<eNCT_Instanced>, public IFrontEndVideoListener
{
	enum INPUTS
	{
		EIP_Play = 0,
		EIP_Stop,
		EIP_Path,
		EIP_Skippable,
		EIP_KeepAspectRatio,
		EIP_CoverFullScreen,
		EIP_KeepBackgroundMusic,
		EIP_ShowBlackBackground,
	};

	enum OUTPUTS
	{
		EOP_Playing = 0,
		EOP_Finished,
		EOP_Skipped,
	};

public:

	CFlowNode_PlayVideo( SActivationInfo * pActInfo ) { }
	~CFlowNode_PlayVideo()
	{
		CFlashFrontEnd* pMenu = g_pGame->GetFlashMenu();
		if(pMenu)
		{
			pMenu->GetVideo()->RemoveListener(this);
		}
	}


	virtual void OnVideoFinished(const bool finishedCorrectly)
	{
		OnPostVideoStopped();
		ActivateOutput(&m_actInfo, finishedCorrectly ? EOP_Finished : EOP_Skipped, true);
	}

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CFlowNode_PlayVideo(pActInfo);
	}

	virtual void Serialize(SActivationInfo *pActInfo, TSerialize ser)
	{
		if (ser.IsReading())
		{
			m_actInfo = *pActInfo;
		}
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Play", _HELP("Starts the video playing.")),
			InputPortConfig_Void("Stop", _HELP("Stops the video playing.")),
			InputPortConfig<string>("Video", _HELP("Video file path.")),
			InputPortConfig<bool>("Skippable", false, _HELP("Is the video skippable.")),
			InputPortConfig<bool>("KeepAspectRatio", true, _HELP("Should the video aspect ratio be preserved.")),
			InputPortConfig<bool>("CoverFullScreen", true, _HELP("If keeping aspect ratio, should the video still cover the whole screen.")),
			InputPortConfig<bool>("KeepBackgroundMusic", true, _HELP("Should the background music continue playing.")),
			InputPortConfig<bool>("ShowBlackBackground", false, _HELP("Should a black background be shown behind the video. Not necessary when CoverFullScreen is true.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Playing", _HELP("Triggers when the video playing starts.")),
			OutputPortConfig_Void( "Finished", _HELP("Triggers when the video is finished.")),
			OutputPortConfig_Void( "Skipped", _HELP("Triggers when the video was skipped.")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Plays SFD video files.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch(event)
		{
		case eFE_Initialize:
			{
				m_actInfo = *pActInfo;
			}
			break;

		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_Play))
				{

					m_actInfo = *pActInfo;

					CFlashFrontEnd* menu = g_pGame->GetFlashMenu();
					if(menu)
					{
						const string& path = GetPortString(pActInfo, EIP_Path);

						uint16 flags = 0;

						if(GetPortBool(pActInfo, EIP_Skippable) == true)
						{
							flags |= eVideoFlag_Skippable;
						}

						if(GetPortBool(pActInfo, EIP_KeepAspectRatio) == true)
						{
							flags |= eVideoFlag_KeepAspectRatio;
						}

						if(GetPortBool(pActInfo, EIP_CoverFullScreen) == true)
						{
							flags |= eVideoFlag_CoverFullScreen;
						}

						if(GetPortBool(pActInfo, EIP_KeepBackgroundMusic) == true)
						{
							flags |= eVideoFlag_KeepBackgroundMusic;
						}

						if(GetPortBool(pActInfo, EIP_ShowBlackBackground) == true)
						{
							flags |= eVideoFlag_BlackBackground|eVideoFlag_DisableSceneRendering;
						}

						if (menu->IsWaitingForGameStartInput())
						{
							flags |= eVideoFlag_Queue;
						}

						menu->Clear();

						// Ensure 2d hud and mesh cache are reset to keep memory peak down
						if (!gEnv->bMultiplayer)
						{
							gEnv->pSystem->ResetFlashMeshCache();
							/* Disabled until bug fixed which causes hud to reaappear again after fullscreen video finishes (Initially hidden by boot animations)
							CHUD* pHUD = g_pGame->GetHUD();
							CRY_ASSERT(pHUD);
							if (pHUD && menu->IsGameActive())
							{
								//pHUD->UnloadOnDemand(CHUD::eHUDOnDemandLoadingParam_2DHud);
							}
							*/
						}

						CFrontEndVideo* video = menu->GetVideo();
						if (video->PlayVideo(path.c_str(), flags, this))
						{
							ActivateOutput(pActInfo, EOP_Playing, true);
						}
						else
						{
							ActivateOutput(pActInfo, EOP_Finished, true);
							OnPostVideoStopped();
						}
					}
				}
				else if(IsPortActive(pActInfo, EIP_Stop))
				{
					CFlashFrontEnd* menu = g_pGame->GetFlashMenu();
					if(menu)
					{
						menu->GetVideo()->StopCurrentVideo();
						OnPostVideoStopped();
					}
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void OnPostVideoStopped()
	{
		if (!gEnv->bMultiplayer)
		{
			CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
			CRY_ASSERT(pFlashFrontEnd);
			CHUD* pHUD = g_pGame->GetHUD();
			CRY_ASSERT(pHUD);
			if (pFlashFrontEnd && pHUD && pFlashFrontEnd->IsGameActive())
			{
				pHUD->LoadOnDemand(CHUD::eHUDOnDemandLoadingParam_2DHud);
			}
		}
	}

private:

	SActivationInfo	m_actInfo;
};


//////////////////////////////////////////////////////////////////////////
class CFlowNode_PlayHUDVideo : public CFlowBaseNode<eNCT_Instanced>
{
	enum INPUTS
	{
		EIP_Play = 0,
		EIP_Stop,
		EIP_Path
	};

	enum OUTPUTS
	{
		EOP_Playing = 0
	};

public:

	CFlowNode_PlayHUDVideo( SActivationInfo * pActInfo ) { }
	~CFlowNode_PlayHUDVideo()
	{
	}


	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CFlowNode_PlayVideo(pActInfo);
	}

	virtual void Serialize(SActivationInfo *pActInfo, TSerialize ser)
	{
		if (ser.IsReading())
		{
			m_actInfo = *pActInfo;
		}
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Play", _HELP("Starts the video playing.")),
			InputPortConfig_Void("Stop", _HELP("Stops the video playing.")),
			InputPortConfig<string>("Video", _HELP("Video file path.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Playing", _HELP("Triggers when the video playing starts.")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Plays video files directly on the HUD.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch(event)
		{
		case eFE_Initialize:
			{
				m_actInfo = *pActInfo;
			}
			break;

		case eFE_Activate:
			{

				const string& path = GetPortString(pActInfo, EIP_Path);

				if (IsPortActive(pActInfo, EIP_Play))
				{
					SHUDEvent videoEvent(eHUDEvent_OnShowVideoOnHUD);
					videoEvent.AddData(SHUDEventData(path));
					const bool shouldPlay = true;
					videoEvent.AddData(SHUDEventData(shouldPlay));
					CHUDEventDispatcher::CallEvent(videoEvent);
				}
				else if(IsPortActive(pActInfo, EIP_Stop))
				{
					SHUDEvent videoEvent(eHUDEvent_OnShowVideoOnHUD);
					videoEvent.AddData(SHUDEventData(path));
					const bool shouldPlay = false;
					videoEvent.AddData(SHUDEventData(shouldPlay));
					CHUDEventDispatcher::CallEvent(videoEvent);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

private:

	SActivationInfo	m_actInfo;
};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_PlayHUDSound : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Play = 0,
		EIP_SoundName,
	};

	enum OUTPUTS
	{
	};

public:

	CFlowNode_PlayHUDSound( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Play", _HELP("Plays specified sound")),
			InputPortConfig<string>("SoundName", _HELP("Name of sound (Refer to AudioSignals.xml)")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Plays hud sound");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		switch(flowEvent)
		{
		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_Play))
				{
					const char* szSoundName = GetPortString(pActInfo, EIP_SoundName);
					if (szSoundName != NULL && szSoundName[0] != '\0')
					{
						CAudioSignalPlayer::JustPlay(szSoundName);
					}
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_CinematicScanning : public CFlowBaseNode<eNCT_Instanced>
{
	enum INPUTS
	{
		EIP_Start = 0,
		EIP_Stop,
		EIP_Object,
		EIP_ScanningSource,
		EIP_IntroTime,
		EIP_ScreenPosX,
		EIP_ScreenPosY
	};

	enum OUTPUTS
	{
		EOP_Playing = 0,
		EOP_Stopped = 0
	};

public:

	CFlowNode_CinematicScanning( SActivationInfo * pActInfo ) { }
	~CFlowNode_CinematicScanning()
	{
	}

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CFlowNode_CinematicScanning(pActInfo);
	}

	virtual void Serialize(SActivationInfo *pActInfo, TSerialize ser)
	{
		if (ser.IsReading())
		{
			m_actInfo = *pActInfo;
		}
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Start", _HELP("Starts the scanning.")),
			InputPortConfig_Void("Stop", _HELP("Stops the scanning.")),
			InputPortConfig<string>("ScanningObject", _HELP("Which scanning object to use. Possible objects are defined in /libs/ui/config/scanning_objects.xml.")),
			InputPortConfig<EntityId>("ScanningSource", 0, _HELP("The entity to scan.")),
			InputPortConfig<float>("IntroTime", 1.0f, _HELP("Intro animation time.")),
			InputPortConfig<float>("ScreenPosX", 1.0f, _HELP("ScreenPosX [0..100]")),
			InputPortConfig<float>("ScreenPosY", 1.0f, _HELP("ScreenPosY [0..100]")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Started", _HELP("Triggers when the scanning starts.")),
			OutputPortConfig_Void( "Stopped", _HELP("Triggers when the scanning stopped.")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Plays scanning animations used in cinematics.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch(event)
		{
		case eFE_Initialize:
			{
				m_actInfo = *pActInfo;
			}
			break;

		case eFE_Activate:
			{
				bool doSomeThing = false;
				bool start = true;
				if (IsPortActive(pActInfo, EIP_Start))
				{
					start = true;
					doSomeThing = true;
				}
				else if(IsPortActive(pActInfo, EIP_Stop))
				{
					start = false;
					doSomeThing = true;
				}

				if(doSomeThing)
				{
					const string& objectName = GetPortString(pActInfo, EIP_Object);
					const EntityId source = GetPortEntityId(pActInfo, EIP_ScanningSource);
					const float time = GetPortFloat(pActInfo, EIP_IntroTime);
					const float x = GetPortFloat(pActInfo, EIP_ScreenPosX);
					const float y = GetPortFloat(pActInfo, EIP_ScreenPosY);

					SHUDEvent cinematicEvent(eHUDEvent_CinematicScanning);
					cinematicEvent.AddData(SHUDEventData(start));
					cinematicEvent.AddData(SHUDEventData((void*)objectName.c_str()));
					cinematicEvent.AddData(SHUDEventData((int)source));
					cinematicEvent.AddData(SHUDEventData(time));
					cinematicEvent.AddData(SHUDEventData(x));
					cinematicEvent.AddData(SHUDEventData(y));
					CHUDEventDispatcher::CallEvent(cinematicEvent);

					ActivateOutput(pActInfo, start ? EOP_Playing : EOP_Stopped, true);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

private:

	SActivationInfo	m_actInfo;
};


//////////////////////////////////////////////////////////////////////////
class CFlowNode_ButtonHints : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Show = 0,
		EIP_Hide,
		EIP_Message,
		EIP_Action,
		EIP_ActionMap,
		EIP_Time,
		EIP_UseHighestPriority
	};

	enum OUTPUTS
	{
		EOP_Showing = 0,
		EOP_Hidden
	};

public:

	CFlowNode_ButtonHints( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Show", _HELP("Shows the button hint.")),
			InputPortConfig_Void("Hide", _HELP("Hides the button hint.")),
			InputPortConfig<string>("Message", _HELP("Which message should be shown.")),
			InputPortConfig<string>("Action", _HELP("Which action should be shown.")),
			InputPortConfig<string>("ActionMap", _HELP("The according actionmap (see also: actionmaps.xml/defaultProfile.xml).")),
			InputPortConfig<float>("Time", _HELP("How long should the hint be shown.")),
			InputPortConfig<bool>("UseHighestPriority", _HELP("True to use highest priority message type to override all other types on the display")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Showing", _HELP("Triggers when the hint starts showing.")),
			OutputPortConfig_Void( "Hidden", _HELP("Triggers when the hint was hidden.")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Shows button hints.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(!InputEntityIsLocalPlayer( pActInfo )) 
			return;

		switch(flowEvent)
		{
		case eFE_Activate:
			{
				const bool useHighestPriority = GetPortBool(pActInfo, EIP_UseHighestPriority);

				if (IsPortActive(pActInfo, EIP_Show))
				{
					const string& message = GetPortString(pActInfo, EIP_Message);
					const string& action = GetPortString(pActInfo, EIP_Action);
					const string& actionmap = GetPortString(pActInfo, EIP_ActionMap);
					const float time = GetPortFloat(pActInfo, EIP_Time);

					if (!useHighestPriority)
					{
						SHUDEventWrapper::InteractionRequest(true, message.c_str(), action.c_str(), actionmap.c_str(), time, false, true);
					}
					else
					{
						SHUDEventWrapper::SetInteractionMsg(eHIMT_INTERACTION_HIGHESTPRIORITY, message.c_str(), time, true, action.c_str(), actionmap.c_str(), 0, 0, eInteraction_None, NULL, true);
					}
					
					ActivateOutput(pActInfo, EOP_Showing, true);
				}
				if (IsPortActive(pActInfo, EIP_Hide))
				{
					if (!useHighestPriority)
					{
						SHUDEventWrapper::InteractionRequest( false, NULL, NULL, NULL, -1.0f );
					}
					else
					{
						SHUDEventWrapper::ClearInteractionMsg(eHIMT_INTERACTION_HIGHESTPRIORITY);
					}

					ActivateOutput(pActInfo, EOP_Hidden, true);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_ToggleVisorMode : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Show = 0,
		EIP_Hide
	};

	enum OUTPUTS
	{
		EOP_Showing = 0,
		EOP_Hidden = 0,
	};

public:

	CFlowNode_ToggleVisorMode( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Show", _HELP("Shows the visor.")),
			InputPortConfig_Void("Hide", _HELP("Hides the visor.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Showing", _HELP("Triggers when the hint starts showing.")),
			OutputPortConfig_Void( "Hidden", _HELP("Triggers when the hint was hidden.")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Toggles visor mode.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(!InputEntityIsLocalPlayer( pActInfo )) 
			return;

		switch(flowEvent)
		{
		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_Show))
				{
					SHUDEvent event(eHUDEvent_OnVisorChanged);
					event.AddData(SHUDEventData(true));
					CHUDEventDispatcher::CallEvent(event);
					ActivateOutput(pActInfo, EOP_Showing, true);
				}
				if (IsPortActive(pActInfo, EIP_Hide))
				{
					SHUDEvent event(eHUDEvent_OnVisorChanged);
					event.AddData(SHUDEventData(false));
					CHUDEventDispatcher::CallEvent(event);
					ActivateOutput(pActInfo, EOP_Hidden, true);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_VisorCheck : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_CheckVisor = 0,
	};

	enum OUTPUTS
	{
		EOP_VisorOpen = 0,
	};

public:

	CFlowNode_VisorCheck( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("CheckVisor", _HELP("Activates visor check.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig<bool>( "VisorOpen", _HELP("True if visor is open.")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Checks whether the visor is open or not, and outputs a bool to VisorOpen.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		switch(flowEvent)
		{
		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_CheckVisor))
				{
					IActor* pPlayer = g_pGame->GetIGameFramework()->GetClientActor();
					if(pPlayer)
					{
						CPlayer* pActualPlayer = (CPlayer*)pPlayer;

					#if SUPPORT_NANOSUIT
						CNanoSuit* pNanoSuit = pActualPlayer->GetNanoSuit();
						if (pNanoSuit)
						{
							const bool bVisorOpen = pNanoSuit->GetGameParams().IsSuitFlagSet(eNanoSuitFlag_VisorOn);
							ActivateOutput(pActInfo, EOP_VisorOpen, bVisorOpen);
						}
					#endif
					}
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};

class CFlowNode_NanosuitShowroom : public CFlowBaseNode<eNCT_Instanced> , public IHUDEventListener
{
	enum INPUTS
	{
		EIP_Show,
		EIP_Hide,
	};

	enum OUTPUTS
	{
		EOP_Singleplayer,
		EOP_Multiplayer,
		EOP_Visor,
		EOP_Armor,
		EOP_Power,
		EOP_Stealth,
		EOP_Speed,
		EOP_Core,
	};

private:
	SActivationInfo m_actInfo;

public:
	CFlowNode_NanosuitShowroom( SActivationInfo * pActInfo ) { }
	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Show", _HELP("Show the showroom UI.")),
			InputPortConfig_Void("Hide", _HELP("Hide the showroom UI.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void("Singleplayer", _HELP("Outputs when singleplayer is selected")),
			OutputPortConfig_Void("Multiplayer", _HELP("Outputs when multiplayer is selected")),
			OutputPortConfig_Void("Visor", _HELP("Outputs when the visor (sp only) category is selected")),
			OutputPortConfig_Void("Armor", _HELP("Outputs when the armor category is selected")),
			OutputPortConfig_Void("Power", _HELP("Outputs when the power (sp only) category is selected")),
			OutputPortConfig_Void("Stealth", _HELP("Outputs when the stealth category is selected")),
			OutputPortConfig_Void("Speed", _HELP("Outputs when the speed (sp only) category is selected")),
			OutputPortConfig_Void("Core", _HELP("Outputs when the core (mp only) category is selected")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Showroom functionality flownode.");
		config.SetCategory(EFLN_APPROVED);
	}
	//////////////////////////////////////////////////////////////////////////
	void OnHUDEvent(const SHUDEvent& event)
	{
		const int trigger = event.GetData(0).GetInt();

		ActivateOutput(&m_actInfo, trigger, true);
	}
	//////////////////////////////////////////////////////////////////////////
	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if(event == eFE_Initialize)
		{
			m_actInfo = *pActInfo;
		}

		if(eFE_Activate == event)
		{
			CHUD* pHud = g_pGame->GetHUD();
			if (IsPortActive(pActInfo, EIP_Show) && pHud)
			{
				pHud->ActivateState("no_hud");
				g_pGame->GetFlashMenu()->ShowShowRoom();
				g_pGame->GetIGameFramework()->PauseGame(false, false);
				CHUDEventDispatcher::AddHUDEventListener(this, "ShowCasePerkSwitch");
			}
			else if (IsPortActive(pActInfo, EIP_Hide) && pHud)
			{
				pHud->ActivateState("sp_core_hud");
				CHUDEventDispatcher::RemoveHUDEventListener(this);
				g_pGame->GetFlashMenu()->HideShowRoom();
			}
		}
	}

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_NanosuitShowroom(pActInfo);
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////


#if defined(TUTORIAL_FLOWNODE_DEBUGGING)
uint32 CFlowNode_Tutorial::s_lastFrameID = 0;
#endif

void CFlowNode_Tutorial::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig in_ports[] = 
	{
		InputPortConfig<bool>("EnableDisable", _HELP("Enables/Disables a tutorial section in the menu.")),
		InputPortConfig<int>("Section", _HELP("Which section should be enabled.")),
		InputPortConfig<int>("SetCurrentSection", _HELP("Set section currently played.")),
		InputPortConfig<string>("SectionState", "Unfinished", _HELP("Section state"), "", _UICONFIG("enum_string:Disabled=Disabled,Finished=Finished,Unfinished=Unfinished")),
		InputPortConfig_Void("SetSectionState", _HELP("Sets section state set by SectionState")),
		InputPortConfig_Void("TriggerToCheck", _HELP("Triggers the ToCampaign or ToMenu output.")),

		{0}
	};

	static const SOutputPortConfig out_ports[] =
	{
		OutputPortConfig<int>("JumpToSection", _HELP("Outputs when the tutorial should jump to a specific section.")),
		OutputPortConfig_Void("ToCampaign", _HELP("Outputs when the tutorial was started from 'New Campaign'.")),
		OutputPortConfig_Void("ToMenu", _HELP("Outputs when the tutorial was started from the menu.")),
		{0}
	};

	config.pInputPorts = in_ports;
	config.pOutputPorts = out_ports;
	config.sDescription = _HELP("Tutorial menu handling flownode.");
	config.SetCategory(EFLN_APPROVED);
}

CFlowNode_Tutorial::CFlowNode_Tutorial( SActivationInfo* pActInfo )
{
	STutorialCompletionData& data = CMenuDataTutorial::GetCompletionData();
	for(int i=0; i<NUM_TUTORIAL_SECTIONS; ++i)
	{
		data.m_tutorialSections[i] = eTutorialSectionState_Disabled;
	}
	data.m_currentTutorialSection = 0;
	m_sectionToJumpTo = -1;
}


void CFlowNode_Tutorial::Serialize(SActivationInfo *, TSerialize ser)
{
	STutorialCompletionData& data = CMenuDataTutorial::GetCompletionData();
	CryFixedStringT<16> formatString("");
	for(int i=0; i<NUM_TUTORIAL_SECTIONS; ++i)
	{
		formatString.Format("section%d", i);
		ser.Value(formatString.c_str(), (int&)data.m_tutorialSections[i]);
	}

	if (ser.IsReading())
	{
		SHUDEvent event(eHUDEvent_OnTutorialEvent);
		event.AddData((int)eTutorialEventType_RefreshFromData);
		CHUDEventDispatcher::CallEvent(event);
	}
}


void CFlowNode_Tutorial::OnHUDEvent(const SHUDEvent& event)
{
	// Only handling jump here
	const ETutorialEventType eventType = (ETutorialEventType)event.GetData(0).GetInt();
	if (eventType != eTutorialEventType_Jump)
		return;

	m_sectionToJumpTo = event.GetData(1).GetInt();

	if(m_actInfo.pGraph)
	{
		m_actInfo.pGraph->SetRegularlyUpdated(m_actInfo.myID, true);
	}
#if defined(TUTORIAL_FLOWNODE_DEBUGGING)
	if(GetGameConstCVar(g_debugTutorialData) == 0)
	{
		if(m_actInfo.pGraph)
		{
			m_actInfo.pGraph->SetRegularlyUpdated(m_actInfo.myID, true);
		}
	}
#endif
}


void CFlowNode_Tutorial::ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
{
	if(event == eFE_Initialize)
	{
		CHUDEventDispatcher::AddHUDEventListener(this, "OnTutorialEvent");
		m_actInfo = *pActInfo;

#if defined(TUTORIAL_FLOWNODE_DEBUGGING)
		if(GetGameConstCVar(g_debugTutorialData) == 1)
		{
			if(m_actInfo.pGraph)
			{
				m_actInfo.pGraph->SetRegularlyUpdated(m_actInfo.myID, true);
			}
		}
#endif
	}

	if(eFE_Activate == event)
	{
		STutorialCompletionData& data = CMenuDataTutorial::GetCompletionData();

		const int section = GetPortInt(pActInfo, EIP_SectionID);

		if(IsPortActive(pActInfo, EIP_Enable))
		{
			const bool enabled = GetPortBool(pActInfo, EIP_Enable);
			if(section>=0 && section<NUM_TUTORIAL_SECTIONS)
			{
				if(enabled)
				{
					for(int i=0; i<=section; ++i)
					{
						ETutorialSectionState& state = data.m_tutorialSections[i];
						if (state == eTutorialSectionState_Disabled)
						{
							state = eTutorialSectionState_Unfinished;
						}
					}
				}
				else
				{
					for(int i=0; i<=section; ++i)
					{
						ETutorialSectionState& state = data.m_tutorialSections[i];
						state = eTutorialSectionState_Disabled;
					}
				}
			}
		}
		if(IsPortActive(pActInfo, EIP_SetSectionState))
		{
			ETutorialSectionState sectionState;
			const string& stateName = GetPortString(pActInfo, EIP_SectionState);
			if (strcmp(stateName, "Finished") == 0)
			{
				sectionState = eTutorialSectionState_Finished;
			}
			else if (strcmp(stateName, "Unfinished") == 0)
			{
				sectionState = eTutorialSectionState_Unfinished;
			}
			else
			{
				sectionState = eTutorialSectionState_Disabled;
			}

			if(section>=0 && section<NUM_TUTORIAL_SECTIONS)
			{
				data.m_tutorialSections[section] = sectionState;
			}
		}
		
		if(IsPortActive(pActInfo, EIP_Current))
		{
			const int currentTutorialSection = GetPortInt(pActInfo, EIP_Current);

			if (currentTutorialSection >= 0 && currentTutorialSection < NUM_TUTORIAL_SECTIONS)
			{
				data.m_currentTutorialSection = currentTutorialSection;
			}
		}

		if(IsPortActive(pActInfo, EIP_TriggerToCheck))
		{
			if(g_pGameCVars->g_goToCampaignAfterTutorial==1)
			{
				ActivateOutput(&m_actInfo, EOP_ToCampaign, true);
			}
			else
			{
				ActivateOutput(&m_actInfo, EOP_ToMenu, true);
			}
		}

		SHUDEvent tutorialEvent(eHUDEvent_OnTutorialEvent);
		tutorialEvent.AddData((int)eTutorialEventType_RefreshFromData);
		CHUDEventDispatcher::CallEvent(tutorialEvent);
	}

	if(eFE_Update == event)
	{
#if defined(TUTORIAL_FLOWNODE_DEBUGGING)
		if(GetGameConstCVar(g_debugTutorialData) == 0)
		{
#endif
			if(m_actInfo.pGraph)
			{
				m_actInfo.pGraph->SetRegularlyUpdated(m_actInfo.myID, false);
			}
#if defined(TUTORIAL_FLOWNODE_DEBUGGING)
		}
		else
		{
			const uint32 frameID = gEnv->pRenderer->GetFrameID(false);
			if(s_lastFrameID != frameID)
			{
				s_lastFrameID = frameID;
				STutorialCompletionData& data = CMenuDataTutorial::GetCompletionData();
				CryWatch("Currently in Section: %d", data.m_currentTutorialSection);
				CryWatch("---");
				for(int i=0; i<NUM_TUTORIAL_SECTIONS; ++i)
				{
					CryWatch("Section %d: %s", i, data.m_tutorialSections[i] ? "enabled" : "disabled");
				}
			}
		}
#endif
		if(m_sectionToJumpTo>=0)
		{
			ActivateOutput(&m_actInfo, EOP_JumpToSection, m_sectionToJumpTo);
		}
	}
}


void CFlowNode_Tutorial::GetMemoryUsage(ICrySizer * s) const
{
	s->Add(*this);
}


//////////////////////////////////////////////////////////////////////////
class CFlowNode_SuitMessage : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Show = 0,
		EIP_Message,
		EIP_MessageType,
		EIP_Time
	};

	enum OUTPUTS
	{
		EOP_Showing = 0,
	};

public:

	CFlowNode_SuitMessage( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Show", _HELP("Shows the button hint.")),
			InputPortConfig<string>("Message", _HELP("Which message should be shown.")),
			InputPortConfig<string>("MessageType", "Info", _HELP("What type of msg to show" ), "", _UICONFIG("enum_string:Info, Warning")),
			InputPortConfig<float>("Time", _HELP("How long should the hint be shown.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Showing", _HELP("Triggers when the hint starts showing.")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Shows suit messages.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if(!InputEntityIsLocalPlayer( pActInfo )) 
			return;

		switch(event)
		{
		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_Show))
				{
					const string& message = GetPortString(pActInfo, EIP_Message);
					const float& time = GetPortFloat(pActInfo, EIP_Time);

					const string& messageType = GetPortString(pActInfo, EIP_MessageType);
					EInfoSystem msgType;
					if (!messageType.empty() && (strcmp("Warning", messageType.c_str()) == 0))
					{
						msgType = eInfo_Warning;
					}
					else
					{
						msgType = eInfo_Info;
					}

					SHUDEventWrapper::DisplayInfo( msgType, time, message.c_str() );
					ActivateOutput(pActInfo, EOP_Showing, true);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_CinematicMomentHud : public CFlowBaseNode<eNCT_Singleton>
{
private:
  enum EInPorts
  {
    PORT_IN_PLAY = 0,
    PORT_IN_SEQUENCE,
    PORT_IN_STOP,
  };

public:
  CFlowNode_CinematicMomentHud( SActivationInfo * pActInfo )
	{
	}

  void GetConfiguration( SFlowNodeConfig& config )
  {
    // declare input ports
    static const SInputPortConfig in_ports[] = 
    {
      InputPortConfig_Void( "Play", _HELP("Starts to play a message." )),
      InputPortConfig<int>( "Spore_Sequence", 0, _HELP("Select a sequence to play"), 0, _UICONFIG("enum_int:Survive=0,Recover=1,Defend=2,Final=3,BootUp=4,Final2=5,CradleBoot=6,HackingSuit=7,GouldSuit=8,reservedDONOTUSE=9")),
      InputPortConfig_Void( "Stop", _HELP("Stops the current sequence")),
      {0}
    };
    config.nFlags &= ~EFLN_TARGET_ENTITY;
    config.sDescription = _HELP("Plays a cinematic hud element during a cinematic.");
    config.pInputPorts = in_ports;
    config.pOutputPorts = 0;
    config.SetCategory(EFLN_DEBUG);
  }

  void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
  {
    switch (event)
    {
		case eFE_Activate:
			ProcessEventActivate(pActInfo);
			break;
		case eFE_PrecacheResources:
			{
				const int sequence = GetPortInt(pActInfo, PORT_IN_SEQUENCE);
				SpawnCacheEntities(sequence);
			}
			break;
    default:
      break;
    }
  }

	//////////////////////////////////////////////////////////////////////////
	void SpawnCacheEntities( const int sequence )
	{
		g_pGame->GetGameCache().CacheGeometry("objects/hud/hud_bg_center.cgf");
		if(sequence == 4)
		{
			g_pGame->GetGameCache().CacheGeometry("objects/hud/hud_bootup.cgf");
		}
		else
		{
			g_pGame->GetGameCache().CacheGeometry("objects/hud/USM_Player800x512.cgf");
		}
	}

  //////////////////////////////////////////////////////////////////////////
  void ProcessEventActivate( SActivationInfo *activationInfo )
  {
    if ( InputEntityIsLocalPlayer( activationInfo ) )
    {
      if ( IsPortActive(activationInfo, PORT_IN_PLAY) ) {
        SHUDEvent evt(eHUDEvent_OnCinematicPlay);
        evt.AddData(SHUDEventData( GetPortInt(activationInfo, PORT_IN_SEQUENCE)) );
        CHUDEventDispatcher::CallEvent(evt);
      } else if ( IsPortActive(activationInfo, PORT_IN_STOP) ) {
        SHUDEvent evt(eHUDEvent_OnCinematicStop);
        evt.AddData(SHUDEventData( GetPortInt(activationInfo, PORT_IN_SEQUENCE)) );
        CHUDEventDispatcher::CallEvent(evt);
      }
    }
  }

  virtual void GetMemoryUsage(ICrySizer * s) const
  {
    s->Add(*this);
  }
};

//////////////////////////////////////////////////////////////////////////
// Switch hud states
class CFlowNode_SwitchHudState : public CFlowBaseNode<eNCT_Singleton>
{
	enum
	{
		INP_Switch = 0,
		INP_NewState,
	};

public:
	CFlowNode_SwitchHudState( SActivationInfo * pActInfo )
	{
	}

	void Serialize(SActivationInfo *, TSerialize ser)
	{

	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		// declare input ports
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void   ( "Switch", _HELP("Switch to a new state" )),
			InputPortConfig<string>( "StateName", _HELP("State to switch to" ), 0, _UICONFIG("enum_string:core_hud, sp_core_hud, no_hud, minimal_hud, turret_hud, satellite_hud, vtol_hud, sp_cutscene, tutorial")),
			{0}
		};
		// we set pointers in "config" here to specify which input and output ports the node contains
		config.sDescription = _HELP("Switches from one hud state to an other");
		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.SetCategory(EFLN_ADVANCED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Activate:
			if (IsPortActive(pActInfo, INP_Switch))
			{
				g_pGame->GetHUD()->ActivateState(GetPortString(pActInfo, INP_NewState).c_str());
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
// cinematic vtol hud control
class CFlowNode_CinematicVTOLHUD : public CFlowBaseNode<eNCT_Singleton>
{
	enum
	{
		INP_Trigger = 0,
		INP_Pitch,
		INP_Roll,
		INP_Speed,
		INP_AddIcon,
		INP_RemoveIcon,
		INP_HighlightIcon,
		INP_RemoveHighlightIcon,
	};

public:
	CFlowNode_CinematicVTOLHUD( SActivationInfo * pActInfo )
	{
	}

	void Serialize(SActivationInfo *, TSerialize ser)
	{

	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		// declare input ports
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Trigger", _HELP("Trigger the VTOL HUD change" )),
			InputPortConfig<float>("Pitch", 0.f, _HELP("Pitch value - Range: -90..90")),
			InputPortConfig<float>("Roll", 0.f, _HELP("Roll value - Range: 0 - 360")),
			InputPortConfig<float>("Speed", 0.f, _HELP("Speed value")),
			InputPortConfig<EntityId>("AddIcon", 0, _HELP("adds the specified entity as a target in VTOL cinematic HUD")),
			InputPortConfig<EntityId>("RemoveIcon", 0, _HELP("removes the specified entity as a target in VTOL cinematic HUD")),
			InputPortConfig<EntityId>("HighlightIcon", 0, _HELP("highlights the specified target in VTOL cinematic HUD")),
			InputPortConfig<EntityId>("RemoveHighlightIcon", 0, _HELP("removes the highlight from the specified target in VTOL cinematic HUD")),
			{0}
		};
		config.sDescription = _HELP("Controls the VTOL cinematic HUD values");
		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.SetCategory(EFLN_ADVANCED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Activate:
			{
				float pitch = 0.0f;
				float roll = 0.0f;
				float speed = 0.0f;
				
				int flags = 0;

				if (IsPortActive(pActInfo, INP_Pitch))
				{
					pitch = GetPortFloat(pActInfo, INP_Pitch);
					flags |= eVTOLFlag_Pitch;
				}

				if (IsPortActive(pActInfo, INP_Roll))
				{
					roll = GetPortFloat(pActInfo, INP_Roll);
					flags |= eVTOLFlag_Roll;
				}

				if (IsPortActive(pActInfo, INP_Speed))
				{
					speed = GetPortFloat(pActInfo, INP_Speed);
					flags |= eVTOLFlag_Speed;
				}

				EntityId addIcon = GetPortEntityId(pActInfo, INP_AddIcon);
				if(addIcon)
				{
					flags |= eVTOLFlag_AddIcon;
				}

				EntityId removeIcon = GetPortEntityId(pActInfo, INP_RemoveIcon);
				if(removeIcon)
				{
					flags |= eVTOLFlag_RemoveIcon;
				}

				EntityId highlightIcon = GetPortEntityId(pActInfo, INP_HighlightIcon);
				if(highlightIcon)
				{
					flags |= eVTOLFlag_HighlightIcon;
				}

				EntityId removeHighlightIcon = GetPortEntityId(pActInfo, INP_RemoveHighlightIcon);
				if(removeHighlightIcon)
				{
					flags |= eVTOLFlag_RemoveHighlightIcon;
				}


				SHUDEvent pitchRollEvent(eHUDEvent_CinematicVTOLUpdate);
				pitchRollEvent.AddData(SHUDEventData(flags));
				pitchRollEvent.AddData(SHUDEventData(pitch));
				pitchRollEvent.AddData(SHUDEventData(roll));
				pitchRollEvent.AddData(SHUDEventData(speed));
				pitchRollEvent.AddData(SHUDEventData((int)addIcon));
				pitchRollEvent.AddData(SHUDEventData((int)removeIcon));
				pitchRollEvent.AddData(SHUDEventData((int)highlightIcon));
				pitchRollEvent.AddData(SHUDEventData((int)removeHighlightIcon));
				CHUDEventDispatcher::CallEvent(pitchRollEvent);
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};


//////////////////////////////////////////////////////////////////////////
class CFlowNode_CinematicTurretHUD : public CFlowBaseNode<eNCT_Singleton>
{
	enum
	{
		INP_Trigger = 0,
		INP_State,
		INP_LockingTime,
		INP_ChargingTime,
		INP_FiringTime,
		INP_CooldownTime,
	};

public:
	CFlowNode_CinematicTurretHUD( SActivationInfo * pActInfo )
	{
	}

	void Serialize(SActivationInfo *, TSerialize ser)
	{

	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		// declare input ports
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Trigger", _HELP("Trigger the Turret HUD change." )),
			InputPortConfig<int>("State", 1, _HELP("Which state to show\n1 - moving to target\n2 - manual control\n3 - locking\n4 - ready to fire\n5 - charging\n6 - firing\n7 - cooldown")),
			InputPortConfig<float>("LockingTime", 0.0f, _HELP("How long is the locking time. [0.0 doesn't change the previous value]")),
			InputPortConfig<float>("ChargingTime", 0.0f, _HELP("How long is the charging time. [0.0 doesn't change the previous value]")),
			InputPortConfig<float>("FiringTime", 0.0f, _HELP("How long is the firing time. [0.0 doesn't change the previous value]")),
			InputPortConfig<float>("CooldownTime", 0.0f, _HELP("How long is the cooldown time. [0.0 doesn't change the previous value]")),
			{0}
		};
		config.sDescription = _HELP("Controls the cinematic turret HUD states.");
		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.SetCategory(EFLN_ADVANCED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, INP_Trigger))
				{
					const int state = GetPortInt(pActInfo, INP_State);
					const float lockingTime = GetPortFloat(pActInfo, INP_LockingTime);
					const float chargingTime = GetPortFloat(pActInfo, INP_ChargingTime);
					const float firingTime = GetPortFloat(pActInfo, INP_FiringTime);
					const float cooldownTime = GetPortFloat(pActInfo, INP_CooldownTime);
					SHUDEvent turretEvent(eHUDEvent_CinematicTurretUpdate);
					turretEvent.AddData(SHUDEventData(state));
					turretEvent.AddData(SHUDEventData(lockingTime));
					turretEvent.AddData(SHUDEventData(chargingTime));
					turretEvent.AddData(SHUDEventData(firingTime));
					turretEvent.AddData(SHUDEventData(cooldownTime));
					CHUDEventDispatcher::CallEvent(turretEvent);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDRebootSpecific : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Element = 0,
		EIP_NormalState,
		EIP_Boot,
		EIP_Destroy,
		EIP_Hidden
	};

public:
	CFlowNode_HUDRebootSpecific( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig<string>("Element", "Radar", _HELP("Which element would you like to reboot"), 0, _UICONFIG("enum_string:Radar, Ammo, AmmoNumbers, WeaponIcon, FiremodeIcon, BowIcon, GrenadeIcon, VisorIcon, Energybar, Stealthbar")),
			InputPortConfig_Void("NormalState", _HELP("Restores the normal HUD state.")),
			InputPortConfig_Void("Boot", _HELP("Triggers a HUD boot.")),
			InputPortConfig_Void("Destroy", _HELP("Triggers a HUD destruction.")),
			InputPortConfig_Void("Hidden", _HELP("Triggers the hidden state.")),
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("Triggers HUD reboots and destructions.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(InputEntityIsLocalPlayer( pActInfo ) && eFE_Activate == flowEvent)
		{
			if (IsPortActive(pActInfo, EIP_NormalState))
			{
				SHUDEventWrapper::OnBootAction(eBootAction_NormalState, GetPortString(pActInfo, EIP_Element).c_str());
			}
			if (IsPortActive(pActInfo, EIP_Boot))
			{
				SHUDEventWrapper::OnBootAction(eBootAction_Boot, GetPortString(pActInfo, EIP_Element).c_str());
			}
			if (IsPortActive(pActInfo, EIP_Destroy))
			{
				SHUDEventWrapper::OnBootAction(eBootAction_Destroy, GetPortString(pActInfo, EIP_Element).c_str());
			}
			if (IsPortActive(pActInfo, EIP_Hidden))
			{
				SHUDEventWrapper::OnBootAction(eBootAction_Hidden, GetPortString(pActInfo, EIP_Element).c_str());
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};
//////////////////////////////////////////////////////////////////////////
//externed from MenuDataTutorialBox.cpp -> this not to refactor the complete screen system
extern bool s_bTutorialDataSet;
extern const char* s_tutorialDataText;

class CFlowNode_HUDTutorialBox : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Show,
		EIP_Message,
	};

public:
	CFlowNode_HUDTutorialBox( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Show", _HELP("Shows the tutoialBox")),
			InputPortConfig<string>("Message", _HELP("Message you would like to send"), 0, _UICONFIG("enum_global:Tutorials")),
			{0}
		};
		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("Triggers the hud tutorial box.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(!InputEntityIsLocalPlayer( pActInfo ))
			return;

		switch (flowEvent)
		{
		case eFE_Initialize:
			{
				if(g_pGame)
				{
/*
					CFlash::Preload("libs/ui/tutorial_popup/tutorial_box.gfx");

					const string& path = GetPortString(pActInfo, EIP_Message);
					CryFixedStringT<128> tmp("");
					tmp.Format("/libs/ui/tutorial_popup/%s.gfx", path.c_str());
					tmp.MakeLower();
					CFlash::Preload(tmp.c_str());
*/
				}
			}
			break;
		case eFE_Activate:
			{
				CHUD* pHud = g_pGame->GetHUD();
				if (IsPortActive(pActInfo, EIP_Show))
				{
					CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
					if(pCvars != NULL && pCvars->hud_enable_tutorial_box)
					{
						g_pGame->GetFlashMenu()->Initialize(CFlashFrontEnd::eFlM_TutorialBox);
						s_tutorialDataText = GetPortString(pActInfo, EIP_Message);
						s_bTutorialDataSet = true;
					}
				}
			}
			break;
		}

			
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDFadeCrosshair : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Start= 0,
		EIP_To,
		EIP_Time,
		EIP_Delay,
	};

public:
	CFlowNode_HUDFadeCrosshair( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Start", _HELP("Start fading crosshair")),
			InputPortConfig<float>("To", 0.f,_HELP("End value - Range: 0 - 1")),
			InputPortConfig<float>("Time", 1.f,_HELP("Time it takes to fade to the To value")),
			InputPortConfig<float>("Delay", 0.f, _HELP("Delay for the fading")),
			{0}
		};
		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("Fade in and out of the crosshair");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(eFE_Activate == flowEvent)
		{
			if(IsPortActive(pActInfo, EIP_Start))
			{
				SHUDEvent hudEvent(eHUDEvent_FadeCrosshair);
				hudEvent.AddData(GetPortFloat(pActInfo, EIP_To));
				hudEvent.AddData(GetPortFloat(pActInfo, EIP_Time));
				hudEvent.AddData(GetPortFloat(pActInfo, EIP_Delay));
				hudEvent.AddData(eFadeCrosshair_Flowgraph);

				CHUDEventDispatcher::CallEvent(hudEvent);
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDFilterCustomizationMenus : public CFlowBaseNode <eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_CustomizationMode,
		EIP_Allow,
		EIP_Forbid,
	};

public:
	CFlowNode_HUDFilterCustomizationMenus( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig<string>("CustomizationMode",_HELP("Block customization"), 0, _UICONFIG("enum_string:suit=suit, weapon=weapon")),
			InputPortConfig_Void("Allow", _HELP("Allow the suit customization")),
			InputPortConfig_Void("Forbid", _HELP("Forbid the suit customization")),
			{0}
		};
		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("Allow or forbid a certain customization screen");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(eFE_Activate == flowEvent)
		{
			if(IsPortActive(pActInfo, EIP_Allow))
			{
				string customizationMode = GetPortString(pActInfo, EIP_CustomizationMode);
				if (!stricmp(customizationMode.c_str(), "suit"))
				{
					g_pGame->GetFlashFrontEnd()->EnableSuitCustomization(true);
				}
				else if (!stricmp(customizationMode.c_str(), "weapon"))
				{
					g_pGame->GetFlashFrontEnd()->EnableWeaponCustomization(true);
				}
			}
			if(IsPortActive(pActInfo, EIP_Forbid))
			{
				string customizationMode = GetPortString(pActInfo, EIP_CustomizationMode);
				if (!stricmp(customizationMode.c_str(), "suit"))
				{
					g_pGame->GetFlashFrontEnd()->EnableSuitCustomization(false);
				}
				else if (!stricmp(customizationMode.c_str(), "weapon"))
				{
					g_pGame->GetFlashFrontEnd()->EnableWeaponCustomization(false);
				}
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};


//////////////////////////////////////////////////////////////////////////
class CFlowNode_RollCredits : public CFlowBaseNode<eNCT_Instanced>, public IMenuScreenListener 
{
	enum INPUTS
	{
		EIP_Trigger,
	};

	enum OUTPUTS
	{
		EIP_Ended,
	};

public:
	CFlowNode_RollCredits( SActivationInfo * pActInfo )
		: m_listening(false)
	{ }

	~CFlowNode_RollCredits()
	{
		if (g_pGame && g_pGame->GetFlashFrontEnd())
		{
			g_pGame->GetFlashFrontEnd()->RemoveMenuListener(this);
		}
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Trigger", _HELP("Triggers the credits.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void("CreditsEnded", _HELP("Outputs when the credits have done rolling (either canceled or ran through)")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Roll credits at the end of the game.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if (eFE_Initialize == flowEvent)
		{
			m_pActInfo = *pActInfo;
		}
		else if(eFE_Activate == flowEvent)
		{
			if(IsPortActive(pActInfo, EIP_Trigger))
			{
				CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
				if(pFrontEnd)
				{
					m_listening = true;
					pFrontEnd->RegisterMenuListener(this);
					pFrontEnd->ShowCreditsFromGame();
				}
			}
		}
	}

	void OnMenuOpened(CFlashFrontEnd::EFlashMenus menu, EFlashFrontEndScreens screen)
	{
	}

	void OnMenuClosed(CFlashFrontEnd::EFlashMenus menu, EFlashFrontEndScreens screen)
	{
		if(!m_listening)
			return;

		if (menu == CFlashFrontEnd::eFlM_IngameMenu)
		{
			if (screen == eFFES_credits)
			{
				ActivateOutput(&m_pActInfo, EIP_Ended, false);
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_RollCredits(pActInfo);
	}

private:
	SActivationInfo m_pActInfo;
	bool m_listening;
};


//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDCustomizationTracking : public CFlowBaseNode<eNCT_Instanced>, public IMenuScreenListener 
{
private:
	SActivationInfo m_pActInfo;
	bool m_bEnabled;

	enum INPUTS
	{
		EIP_Enable,
		EIP_Disable,
	};
	enum OUTPUTS
	{
		EOP_SuitCust,
		EOP_WeapCust,
	};

public:
	CFlowNode_HUDCustomizationTracking( SActivationInfo * pActInfo ):
	m_bEnabled(false)
	{ }

	~CFlowNode_HUDCustomizationTracking()
	{
		if (g_pGame && g_pGame->GetFlashFrontEnd())
		{
			g_pGame->GetFlashFrontEnd()->RemoveMenuListener(this);
		}
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Enable", _HELP("Enable customization tracking")),
			InputPortConfig_Void("Disable", _HELP("Disable customization tracking")),
			{0}
		};
		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig<bool>("SuitCustomization", _HELP("Outputs when going inor out of suit customization")),
			OutputPortConfig<bool>("WeaponCustomization", _HELP("Outputs when going in or out of weapon customization")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Allow or forbid a certain customization screen");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if (eFE_Initialize == flowEvent)
		{
			m_pActInfo = *pActInfo;
		}
		if(eFE_Activate == flowEvent)
		{
			if(IsPortActive(pActInfo, EIP_Enable))
			{
				g_pGame->GetFlashFrontEnd()->RegisterMenuListener(this);
				m_bEnabled = true;
			}
			if(IsPortActive(pActInfo, EIP_Disable))
			{
				g_pGame->GetFlashFrontEnd()->RemoveMenuListener(this);
				m_bEnabled = false;
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_HUDCustomizationTracking(pActInfo);
	}

	void OnMenuOpened(CFlashFrontEnd::EFlashMenus menu, EFlashFrontEndScreens screen)
	{
		if (menu == CFlashFrontEnd::eFlM_SuitCustomization)
		{
				ActivateOutput(&m_pActInfo, EOP_SuitCust, true);
		}
		else if (menu == CFlashFrontEnd::eFlM_WeaponCustomization)
		{
				ActivateOutput(&m_pActInfo, EOP_WeapCust, true);
		}
	}

	void OnMenuClosed(CFlashFrontEnd::EFlashMenus menu, EFlashFrontEndScreens screen)
	{
		if (menu == CFlashFrontEnd::eFlM_SuitCustomization)
		{
			ActivateOutput(&m_pActInfo, EOP_SuitCust, false);
		}
		else if (menu == CFlashFrontEnd::eFlM_WeaponCustomization)
		{
			ActivateOutput(&m_pActInfo, EOP_WeapCust, false);
		}
	}

	virtual void Serialize(SActivationInfo * pAct, TSerialize ser) 
	{
		ser.Value("m_bEnabled", m_bEnabled);

		if (ser.IsReading())
		{
			if (m_bEnabled)
			{
				g_pGame->GetFlashFrontEnd()->RegisterMenuListener(this);
			}
		}
	}
};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDDrawLine : public CFlowBaseNode<eNCT_Instanced>
{
private:
	enum INPUTS
	{
		EIP_DrawLine = 0,
		EIP_FromEntity,
		EIP_ToEntity,
		EIP_Time,
		EIP_RemoveLine
	};

	enum OUTPUTS
	{
		EOP_Done = 0
	};

public:
	CFlowNode_HUDDrawLine(SActivationInfo* pActInfo)
	{}

	virtual IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CFlowNode_HUDDrawLine(pActInfo);
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("DrawLine", _HELP("Triggers the line drawing")),
			InputPortConfig<EntityId>("FromEntity", 0,  _HELP("Line starts at this entity")),
			InputPortConfig<EntityId>("ToEntity", 0, _HELP("Line draws to this entity")),
			InputPortConfig<float>("Time", _HELP("Time it takes to draw the line")),
			InputPortConfig_Void("RemoveLine", _HELP("Removes the line")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Done", _HELP("Triggers when the line is done drawing")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Draws a line between two entities in screen space");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(eFE_Activate == flowEvent)
		{
			if(IsPortActive(pActInfo, EIP_DrawLine))
			{
				pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, true);

				SHUDEvent event(eHUDEvent_OnDrawLine);
				const float time = GetPortFloat(pActInfo, EIP_Time);
				const EntityId from = GetPortEntityId(pActInfo, EIP_FromEntity);
				const EntityId to = GetPortEntityId(pActInfo, EIP_ToEntity);
				event.AddData(SHUDEventData((int)eObjectiveLineDrawMode_EntityToEntity));
				event.AddData(SHUDEventData(time));
				event.AddData(SHUDEventData((int)from));
				event.AddData(SHUDEventData((int)to));
				CHUDEventDispatcher::CallEvent(event);

				m_time = time;
			}
			else if(IsPortActive(pActInfo, EIP_RemoveLine))
			{
				pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, false);

				SHUDEvent event(eHUDEvent_OnRemoveLine);
				const EntityId from = GetPortEntityId(pActInfo, EIP_FromEntity);
				const EntityId to = GetPortEntityId(pActInfo, EIP_ToEntity);
				event.AddData(SHUDEventData((int)from));
				event.AddData(SHUDEventData((int)to));
				CHUDEventDispatcher::CallEvent(event);
				m_time = 0.0f;
			}
		}
		if(eFE_Update == flowEvent)
		{
			if(m_time>0.0f)
			{
				const float time = m_time - gEnv->pTimer->GetFrameTime();
				if(time<=0.0f)
				{
					pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, false);
					ActivateOutput(pActInfo, EOP_Done, true);
				}
				m_time = time;
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual void Serialize(SActivationInfo * pActInfo, TSerialize ser) 
	{
		ser.Value("m_time", m_time);
		if (ser.IsReading())
		{
			if (m_time>0.0f)
			{
				pActInfo->pGraph->SetRegularlyUpdated(pActInfo->myID, true);
			}
		}
	}

	float m_time;

};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDForceDrawSubtitles : public CFlowBaseNode<eNCT_Singleton>
{
private:
	enum INPUTS
	{
		EIP_Enable,
		EIP_Disable,
	};

public:
	CFlowNode_HUDForceDrawSubtitles( SActivationInfo * pActInfo )
	{ }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Enable", _HELP("Enable force drawing of subtitles")),
			InputPortConfig_Void("Disable", _HELP("Disable force drawing of subtitles")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("Forces the drawing of subtitles");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(eFE_Activate == flowEvent)
		{
			if(IsPortActive(pActInfo, EIP_Enable))
			{
				SHUDEvent event(eHUDEvent_ForceDrawSubtitles);
				event.AddData(SHUDEventData(true));
				CHUDEventDispatcher::CallEvent(event);
			}
			if(IsPortActive(pActInfo, EIP_Disable))
			{
				SHUDEvent event(eHUDEvent_ForceDrawSubtitles);
				event.AddData(SHUDEventData(false));
				CHUDEventDispatcher::CallEvent(event);
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual void Serialize(SActivationInfo * pAct, TSerialize ser) 
	{}
};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDMouseWheelTracking : public CFlowBaseNode<eNCT_Instanced>, IMouseWheelTracker
{
private:
	enum INPUTS
	{
		EIP_Enable,
		EIP_Disable,
	};

	enum OUTPUTS
	{
		EOP_Visor,
		EOP_Armor,
		EOP_Stealth,
	};

	SActivationInfo	m_actInfo;
	bool m_bEnabled;

public:
	CFlowNode_HUDMouseWheelTracking( SActivationInfo * pActInfo ):m_bEnabled(false)
	{ }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Enable", _HELP("Enable tracking of mousewheel")),
			InputPortConfig_Void("Disable", _HELP("Disable tracking of mousewheel")),
			{0}
		};
		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void("Visor", _HELP("Outputs when going into visor mode")),
			OutputPortConfig_Void("Armor", _HELP("Outputs when going into armor mode")),
			OutputPortConfig_Void("Stealth", _HELP("Outputs when going into stealth mode")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("tracking of mousewheel");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		if(flowEvent == eFE_Initialize)
		{
			m_actInfo = *pActInfo;
		}
		if(eFE_Activate == flowEvent)
		{
			if(IsPortActive(pActInfo, EIP_Enable))
			{
				g_pGame->GetFlashFrontEnd()->RegisterMouseWheelTracker(this);
				m_bEnabled = true;
			}
			if(IsPortActive(pActInfo, EIP_Disable))
			{
				g_pGame->GetFlashFrontEnd()->RemoveMouseWheelTracker(this);
				m_bEnabled = false;
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_HUDMouseWheelTracking(pActInfo);
	}


	virtual void Serialize(SActivationInfo * pAct, TSerialize ser) 
	{
		ser.Value("m_bEnabled", m_bEnabled);

		if (ser.IsReading())
		{
			if (m_bEnabled)
			{
				IHUDObject* pObject = g_pGame->GetHUD()->GetObjectManager()->FindObjectByName("MouseWheel");
				if (pObject)
				{
					CHUD_MouseWheel* pMouseWheel = (CHUD_MouseWheel*)pObject;
					g_pGame->GetFlashFrontEnd()->RegisterMouseWheelTracker(this);
				}
			}
		}
	}

	void OnMouseWheelEvent(MouseWheelEvents event, bool open)
	{
		ActivateOutput(&m_actInfo, event, open);
	}
};


//////////////////////////////////////////////////////////////////////////
class CFlowNode_FireHUDEvent : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_FireEvent = 0,
		EIP_EventType,
	};

	enum OUTPUTS
	{
		EOP_FiredEvent = 0,
	};

public:

	CFlowNode_FireHUDEvent( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("FireEvent", _HELP("Fire hud event")),
			InputPortConfig<string> ("EventType", _HELP("Type of event"), 0, _UICONFIG("enum_string:OnScannedExternally=OnScannedExternally,OnHitEMP=OnHitEMP")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "FiredEvent", _HELP("Triggers when event is fired")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Fires hud event");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		switch(flowEvent)
		{
		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_FireEvent))
				{
					const char* szEventType = GetPortString(pActInfo, EIP_EventType);
					CRY_ASSERT(szEventType != NULL);
					EHUDEventType	eventType = CHUDEventDispatcher::GetEvent(szEventType);
					if (eventType != eHUDEvent_None)
					{
						SHUDEvent hudEvent(eventType);
						CHUDEventDispatcher::CallEvent(hudEvent);
					}
					else
					{
						GameWarning("CFlowNode_FireHUDEvent::ProcessEvent: Unable to match hud event name: %s", szEventType);
					}

					ActivateOutput(pActInfo, EOP_FiredEvent, true);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};

//////////////////////////////////////////////////////////////////////////
CFlowNode_HandleHUDEvent::~CFlowNode_HandleHUDEvent()
{
	Deinit();
}

void CFlowNode_HandleHUDEvent::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig in_ports[] = 
	{
		InputPortConfig_Void("Enable", _HELP("Enables handling of event")),
		InputPortConfig_Void("Disable", _HELP("Disables handling of event")),
		InputPortConfig<string> ("EventType", _HELP("Type of event"), 0, _UICONFIG("enum_string:OnScannedExternally=OnScannedExternally,OnHitEMP=OnHitEMP")),
		{0}
	};

	static const SOutputPortConfig out_ports[] =
	{
		OutputPortConfig_Void( "OnEvent", _HELP("Triggers when event happens")),
		{0}
	};

	config.pInputPorts = in_ports;
	config.pOutputPorts = out_ports;
	config.sDescription = _HELP("Handles hud event (This isn't a safe node, doesn't handle save/load, only for demo)");
	config.SetCategory(EFLN_APPROVED);
}

void CFlowNode_HandleHUDEvent::ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
{
	if (event == eFE_Activate)
	{
		if (IsPortActive(pActInfo, EIP_Enable))
		{
			if (!m_bActive)
			{
				const char* szEventType = GetPortString(pActInfo, EIP_EventType);
				CRY_ASSERT(szEventType != NULL);
				EHUDEventType	eventType = CHUDEventDispatcher::GetEvent(szEventType);
				if (eventType != eHUDEvent_None)
				{
					m_eventType = eventType;
					CHUDEventDispatcher::AddHUDEventListener(this, szEventType);
					m_actInfo = *pActInfo;
					m_bActive = true;
				}
				else
				{
					GameWarning("CFlowNode_HandleHUDEvent::ProcessEvent: Unable to match hud event name: %s", szEventType);
				}
			}
			else
			{
				GameWarning("CFlowNode_HandleHUDEvent::ProcessEvent: Already active");
			}
		}
		else if (IsPortActive(pActInfo, EIP_Disable))
		{
			Deinit();
		}
	}
}

void CFlowNode_HandleHUDEvent::OnHUDEvent(const SHUDEvent& event)
{
	if (IsActive())
	{
		if (m_eventType == event.eventType)
		{
			ActivateOutput(&m_actInfo, EOP_OnEvent, true);
		}
	}
}

void CFlowNode_HandleHUDEvent::Deinit()
{
	if (m_bActive)
	{
		m_bActive = false;
		CHUDEventDispatcher::RemoveHUDEventListener(this);
	}
}

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDChangeStyle : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Set = 0,
		EIP_Style,
		EIP_ShowEntryVideo,
	};

	enum OUTPUTS
	{
		EOP_Done = 0,
	};

public:

	CFlowNode_HUDChangeStyle( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Set", _HELP("Set hud style")),
			InputPortConfig<int> ("Style", 0, _HELP("Style type"), 0, _UICONFIG("enum_int:Normal=0,Alien=1")),
			InputPortConfig<bool> ("ShowEntryVideo", true, _HELP("True to show entry video (Currently only for Alien style).")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Done", _HELP("Triggers when set")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Changes hud style");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		switch(flowEvent)
		{
		case eFE_Activate:
			{

				if (IsPortActive(pActInfo, EIP_Set))
				{
					const int iStyle = GetPortInt(pActInfo, EIP_Style);
					const bool bShowEntryVideo = GetPortBool(pActInfo, EIP_ShowEntryVideo);
					SHUDEvent hudEvent(eHUDEvent_OnChangeHUDStyle);
					hudEvent.AddData(SHUDEventData(iStyle));
					hudEvent.AddData(false); //Hide normal ammo HUD
					hudEvent.AddData(bShowEntryVideo);
					CHUDEventDispatcher::CallEvent(hudEvent);
					ActivateOutput(pActInfo, EOP_Done, true);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDForceWeaponIcon : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Set = 0,
		EIP_WeaponName,
		EIP_FireModeName,
	};

	enum OUTPUTS
	{
		EOP_Done = 0,
	};

public:

	CFlowNode_HUDForceWeaponIcon( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Set", _HELP("Sets the weapon icon")),
			InputPortConfig<string>("WeaponName",_HELP("Weapon class name")),
			InputPortConfig<string>("FireModeName",_HELP("Firemode name")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Done", _HELP("Triggers when set")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Forces weapon icon");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		switch(flowEvent)
		{
		case eFE_Activate:
			{

				if (IsPortActive(pActInfo, EIP_Set))
				{
					const char* szWeaponName = GetPortString(pActInfo, EIP_WeaponName);
					const char* szFireModeName = GetPortString(pActInfo, EIP_FireModeName);
					SHUDEvent hudEvent(eHUDEvent_OnForceWeaponDisplay);
					hudEvent.AddData(SHUDEventData(szWeaponName));
					hudEvent.AddData(SHUDEventData(szFireModeName));
					CHUDEventDispatcher::CallEvent(hudEvent);
					ActivateOutput(pActInfo, EOP_Done, true);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};




//////////////////////////////////////////////////////////////////////////
class CFlowNode_HUDForceInfiniteAmmoIcon : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Force = 0,
		EIP_Revert,
		EIP_WeaponAmmo,
		EIP_InventoryAmmo,
	};

	enum OUTPUTS
	{
		EOP_Forced = 0,
		EOP_Reverted,
	};

public:

	CFlowNode_HUDForceInfiniteAmmoIcon( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Force", _HELP("forces the infite ammo icon")),
			InputPortConfig_Void("Revert", _HELP("reverts to normal")),
			InputPortConfig<bool> ("WeaponAmmo", false, _HELP("If checked, the infinite ammo icon on the weapon ammo is displayed.")),
			InputPortConfig<bool> ("InventoryAmmo", true, _HELP("If checked, the infinite ammo icon on the inventory ammo is displayed. In the Tutorial level (and only there) it will also make inventory ammo infinite.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Forced", _HELP("Triggers when forced")),
			OutputPortConfig_Void( "Reverted", _HELP("Triggers when reverted")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Forces weapon icon");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		switch(flowEvent)
		{
		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_Force))
				{
					const bool weaponAmmo = GetPortBool(pActInfo, EIP_WeaponAmmo);
					const bool inventoryAmmo = GetPortBool(pActInfo, EIP_InventoryAmmo);

					if(inventoryAmmo)
					{
						g_pGameCVars->g_infiniteAmmoTutorialMode = 1;
					}

					SHUDEvent hudEvent(eHUDEvent_ForceInfiniteAmmoIcon);
					hudEvent.AddData(SHUDEventData(true));
					hudEvent.AddData(SHUDEventData(weaponAmmo));
					hudEvent.AddData(SHUDEventData(inventoryAmmo));
					CHUDEventDispatcher::CallEvent(hudEvent);
					ActivateOutput(pActInfo, EOP_Forced, true);
				}
				else if (IsPortActive(pActInfo, EIP_Revert))
				{
					g_pGameCVars->g_infiniteAmmoTutorialMode = 0;

					SHUDEvent hudEvent(eHUDEvent_ForceInfiniteAmmoIcon);
					hudEvent.AddData(SHUDEventData(false));
					hudEvent.AddData(SHUDEventData(false));
					hudEvent.AddData(SHUDEventData(false));
					CHUDEventDispatcher::CallEvent(hudEvent);
					ActivateOutput(pActInfo, EOP_Reverted, true);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};




//////////////////////////////////////////////////////////////////////////

class CFlowNode_DebugDrawSubtitle : public CFlowBaseNode<eNCT_Singleton>
{
	enum
	{
		INP_Show = 0,
		INP_Text,
		INP_Duration,
	};

	enum
	{
		OUT_Show = 0,
		OUT_Done
	};

	enum EDeactivateOptions
	{
		TRIGGER_OUTPUT = 0,
		DONT_TRIGGER_OUTPUT
	};

public:
	CFlowNode_DebugDrawSubtitle( SActivationInfo * pActInfo )
		: m_isVisible( false )
		, m_showTimeLeft( 0 )
	{
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_AnyType("Show", _HELP("Activate to start showing the subtitle")),
			InputPortConfig<string>("Subtitle", _HELP("Text" )),
			InputPortConfig<float>( "Duration", 4.f, _HELP("Duration" )),
			{0}
		};
		static const SOutputPortConfig out_ports[] = 
		{
			OutputPortConfig_Void( "Show", _HELP("Triggers when the subtitle appears")),
			OutputPortConfig_Void( "Done", _HELP("Triggers when the subtitle disappear (or a diferent subtitle replaces it)")),
			{0}
		};
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.SetCategory(EFLN_DEBUG);
		config.sDescription = _HELP("Shows a raw text subtitle without using the actual subtitle system or the localization system.");
	}

	void Serialize(SActivationInfo *pActInfo, TSerialize ser)
	{
		ser.Value("m_isVisible", m_isVisible);
		ser.Value("m_showTimeLeft", m_showTimeLeft);
		m_actInfo = *pActInfo;
	}


	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		ScopedSwitchToGlobalHeap globalHeap;

		switch (event)
		{
		case eFE_Initialize:
			m_isVisible = false;
			break;

		case eFE_Activate:
			if (IsPortActive(pActInfo, INP_Show))
			{
				if (m_isVisible)
					DeactivateSubtitle( TRIGGER_OUTPUT );

				m_showTimeLeft = GetPortFloat( pActInfo, INP_Duration);
				pActInfo->pGraph->SetRegularlyUpdated( pActInfo->myID, true );
				ActivateOutput( pActInfo, OUT_Show, true );
				m_actInfo = *pActInfo;
				m_isVisible = true;
			}
			break;				

		case eFE_Update:
			if (!m_isVisible)
			{
				m_actInfo = *pActInfo;
				if (m_actInfo.pGraph)
					m_actInfo.pGraph->SetRegularlyUpdated( m_actInfo.myID, false );
			}
			else
			{
				m_showTimeLeft -= gEnv->pTimer->GetFrameTime();
				if (m_showTimeLeft<=0)
					DeactivateSubtitle( TRIGGER_OUTPUT );

				IRenderer *pRenderer = gEnv->pRenderer;
				if (pRenderer)
				{
					int screenX, screenY, screenWidth, screenHeight;
					pRenderer->GetViewport(&screenX, &screenY, &screenWidth, &screenHeight);

					#ifdef PS3
					const float BOTTOM_MARGIN = 150;
					#else
					const float BOTTOM_MARGIN = 50;
					#endif
					const float LINE_SEPARATION = 25;

					float x = screenWidth/2.f;
					float lineWrapAtAllX = screenWidth * .9f;  // if the line fits here, we dont wrap at all
					float lineWrapX = screenWidth * .75f;  // if we decide to wrap, then this is used as the wrap-to size
					float y = float(screenHeight - BOTTOM_MARGIN);

					IFFont* pFont = gEnv->pCryFont->GetFont("default");

					SDrawTextInfo ti;
					ti.xscale = ti.yscale = 2;
					ti.flags = eDrawText_2D| eDrawText_800x600 | eDrawText_FixedSize | eDrawText_Center;
					ti.color[0] = 1;
					ti.color[1] = 1;
					ti.color[2] = 1;

					STextDrawContext ctx;
					ctx.Reset();
					ctx.SetEffect(0);
					ctx.SetSizeIn800x600(true);
					ctx.SetProportional(true);
					ctx.SetCharWidthScale(1);
					ctx.SetFlags(ti.flags);

					stack_string Text = GetPortString( pActInfo, INP_Text);
					Text.replace("\\n", "\n");
					int pointer = Text.size() - 1;
					int lastPointer = Text.size();


					// separates in lines by "\n", and also does a rough (not perfect but who cares) auto wrap if a line is too wide.
					stack_string textLine; 
					stack_string textSubLine;
					while (pointer>=0)
					{
						if (pointer==0 || Text.at(pointer-1)=='\n')
						{
							textLine = Text.substr( pointer, lastPointer - pointer );
							int endSubLinePos = textLine.size();

							Vec2 textSize = pFont->GetTextSize( textLine, false, ctx );

							if (textSize.x>lineWrapAtAllX) // start wrapping
							{
								int numExtraLines = ( int(textSize.x / lineWrapX) );
								int aproxSubLineNumChars = textLine.size() / (numExtraLines+1);

								for (int i=0; i<numExtraLines; ++i)
								{
									int aproxCharPos = textLine.size() - aproxSubLineNumChars * (i+1);
									int charPos = textLine.find_first_of(' ', aproxCharPos);
									if (charPos!=string::npos && charPos<endSubLinePos)
									{
										textSubLine = textLine.substr( charPos, endSubLinePos-charPos );
										pRenderer->DrawTextQueued( Vec3(x,y,0.5f), ti, textSubLine.c_str() );
										y -= LINE_SEPARATION;
										endSubLinePos = charPos;
									}
								}
							}
							textSubLine = textLine.substr( 0, endSubLinePos );
							pRenderer->DrawTextQueued( Vec3(x,y,0.5f), ti, textSubLine.c_str() );
							lastPointer = pointer-1;
							y -= LINE_SEPARATION;  
						}
						--pointer;
					}
				}
			} 
			break;
		}
	}


	void DeactivateSubtitle( EDeactivateOptions option )
	{
		m_isVisible = false;
		if (m_actInfo.pGraph)
			m_actInfo.pGraph->SetRegularlyUpdated( m_actInfo.myID, false );
		if (option==TRIGGER_OUTPUT)
			ActivateOutput( &m_actInfo, OUT_Done, true );
	}


	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	// this node is a singleton, so the member variables are shared among all the instances, which is ok because we only want 1 subtitle active at any time
	// but need to have that in mind when looking at the code
	bool m_isVisible;
	float m_showTimeLeft;
	SActivationInfo m_actInfo;  // only valid while m_isVisible==true
};


//////////////////////////////////////////////////////////////////////////

class CFlowNode_HUDObjectiveAnalysis : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_StartID = 0,
		EIP_StartMode,
		EIP_Start,
		EIP_WorldSectionAnimStart,
		EIP_ScreenSectionAnimStart,
		EIP_LineDrawStart,
		EIP_LineDrawTime,
		EIP_AdvanceNextSection,
		EIP_ChoosingStart,
		EIP_Stop,
	};

	enum OUTPUTS
	{
		EOP_Done = 0,
	};

public:

	CFlowNode_HUDObjectiveAnalysis( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig<string>("StartID",_HELP("ID which contains analysis info (Key inside ObjectivesAnalysis.xml)")),
			InputPortConfig<int> ("StartMode", 0, _HELP("Starting mode"), 0, _UICONFIG("enum_int:CINEMATIC=0,GAMEPLAY=1")),
			InputPortConfig_Void("Start", _HELP("Starts the title animation)")),
			InputPortConfig_Void("WorldSectionAnimStart", _HELP("Starts the world section animation")),
			InputPortConfig_Void("ScreenSectionAnimStart", _HELP("Starts the screen section animation")),
			InputPortConfig_Void("LineDrawStart", _HELP("Starts the world pos line draw to next element")),
			InputPortConfig<float>("LineDrawTime", _HELP("Time line draws (s)")),
			InputPortConfig_Void("AdvanceNextSection", _HELP("Advances so above ports control next section")),
			InputPortConfig_Void("ChoosingStart", _HELP("Starts the choosing animations (Override as well if set in data")),
			InputPortConfig_Void("Stop", _HELP("Stops the effect and notifies objective switch")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Done", _HELP("Triggers when set")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Controls objective analysis");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		switch(flowEvent)
		{
		case eFE_Activate:
			{

				if (IsPortActive(pActInfo, EIP_Start))
				{
					const char* szID = GetPortString(pActInfo, EIP_StartID);
					const int iMode = GetPortInt(pActInfo, EIP_StartMode);

					CHUDMissionObjectiveSystem* pMOSystem = g_pGame->GetMOSystem();
					CRY_ASSERT(pMOSystem != NULL);
					pMOSystem->StartObjectiveAnalysis(szID, (EObjectiveAnalysisMode)iMode);
					ActivateOutput(pActInfo, EOP_Done, true);
				}
				else if (IsPortActive(pActInfo, EIP_WorldSectionAnimStart))
				{
					SHUDEvent hudEvent(eHUDEvent_OnObjectiveAnalysis);
					hudEvent.AddData(SHUDEventData(eOAE_WorldSectionAnimStart));
					CHUDEventDispatcher::CallEvent(hudEvent);
					ActivateOutput(pActInfo, EOP_Done, true);
				}
				else if (IsPortActive(pActInfo, EIP_ScreenSectionAnimStart))
				{
					SHUDEvent hudEvent(eHUDEvent_OnObjectiveAnalysis);
					hudEvent.AddData(SHUDEventData(eOAE_ScreenSectionAnimStart));
					CHUDEventDispatcher::CallEvent(hudEvent);
					ActivateOutput(pActInfo, EOP_Done, true);
				}
				else if (IsPortActive(pActInfo, EIP_LineDrawStart))
				{
					const float fTime = GetPortFloat(pActInfo, EIP_LineDrawTime);

					SHUDEvent hudEvent(eHUDEvent_OnObjectiveAnalysis);
					hudEvent.AddData(SHUDEventData(eOAE_LineDrawStart));
					hudEvent.AddData(SHUDEventData(fTime));
					CHUDEventDispatcher::CallEvent(hudEvent);
					ActivateOutput(pActInfo, EOP_Done, true);
				}
				else if (IsPortActive(pActInfo, EIP_AdvanceNextSection))
				{
					SHUDEvent hudEvent(eHUDEvent_OnObjectiveAnalysis);
					hudEvent.AddData(SHUDEventData(eOAE_AdvanceNextSection));
					CHUDEventDispatcher::CallEvent(hudEvent);
					ActivateOutput(pActInfo, EOP_Done, true);
				}
				else if (IsPortActive(pActInfo, EIP_Stop))
				{
					CHUDMissionObjectiveSystem* pMOSystem = g_pGame->GetMOSystem();
					CRY_ASSERT(pMOSystem != NULL);
					pMOSystem->StopObjectiveAnalysis();
					ActivateOutput(pActInfo, EOP_Done, true);
				}
				else if (IsPortActive(pActInfo, EIP_ChoosingStart))
				{
					SHUDEvent hudEvent(eHUDEvent_OnObjectiveAnalysis);
					hudEvent.AddData(SHUDEventData(eOAE_Choosing));
					CHUDEventDispatcher::CallEvent(hudEvent);
					ActivateOutput(pActInfo, EOP_Done, true);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

};

//////////////////////////////////////////////////////////////////////////

class CFlowNode_ButtonMash : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Start = 0,
		EIP_Stop,
		EIP_BarValue,
		EIP_PCButton,
		EIP_ConsoleButton
	};

	enum OUTPUTS
	{
		EOP_Started = 0,
		EOP_Stopped
	};

public:

	CFlowNode_ButtonMash( SActivationInfo * pActInfo ) : m_isActive(false) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Start", _HELP("Starts the ButtonMash sequence.")),
			InputPortConfig_Void("Stop", _HELP("Stops the ButtonMash sequence.")),
			InputPortConfig<float>("BarValue", 0.0f, _HELP("The value that the progress bar should show [0..1]")),
			InputPortConfig<string>("PCButton",_HELP("Wich button should be shown when using mouse and keyboard."), 0, _UICONFIG("enum_string:space=space,enter=enter,esc=esc,mouse1=mouse1,mouse2=mouse2,f=f,w=w,a=a,s=s,d=d,r=r")),
			InputPortConfig<string>("ConsoleButton",_HELP("Wich button should be shown when using gamepad or on consoles."), 0, _UICONFIG("enum_string:xi_a=xi_a,xi_b=xi_b,xi_y=xi_y,xi_x=xi_x,xi_shoulderr=xi_shoulderr,xi_shoulderl=xi_shoulderl,xi_triggerr_btn=xi_triggerr_btn,xi_triggerl_btn=xi_triggerl_btn,xi_thumbr=xi_thumbr,xi_thumbl=xi_thumbl,xi_dpad_up=xi_dpad_up,xi_dpad_down=xi_dpad_down,xi_dpad_left=xi_dpad_left,xi_dpad_right=xi_dpad_right,xi_back=xi_back")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Started", _HELP("Triggers when started.")),
			OutputPortConfig_Void( "Stopped", _HELP("Triggers when stopped.")),
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Shows button mashing interface.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		switch(flowEvent)
		{
		case eFE_Activate:
			{
				bool shouldSendEvent = false;
				if (IsPortActive(pActInfo, EIP_Start))
				{
					m_isActive = true;
					shouldSendEvent = true;
					ActivateOutput(pActInfo, EOP_Started, true);
				}
				else if (IsPortActive(pActInfo, EIP_Stop))
				{
					m_isActive = false;
					shouldSendEvent = true;
					ActivateOutput(pActInfo, EOP_Stopped, true);
				}
				else if (IsPortActive(pActInfo, EIP_BarValue))
				{
					shouldSendEvent = true;
				}

				if(shouldSendEvent)
				{
					const float barValue = GetPortFloat(pActInfo, EIP_BarValue);
					const char* pcButton = GetPortString(pActInfo, EIP_PCButton);
					const char* consoleButton = GetPortString(pActInfo, EIP_ConsoleButton);

					SHUDEvent hudEvent(eHUDEvent_OnButtonMashSequence);
					hudEvent.AddData(SHUDEventData(m_isActive));
					hudEvent.AddData(SHUDEventData(barValue));
					hudEvent.AddData(SHUDEventData((void*)pcButton));
					hudEvent.AddData(SHUDEventData((void*)consoleButton));
					CHUDEventDispatcher::CallEvent(hudEvent);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	bool m_isActive;
};

//////////////////////////////////////////////////////////////////////////

class CFlowNode_CheckInvertedYAxis : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS 
	{
		eIP_Check = 0
	};

	enum OUTPUTS 
	{
		eOP_NotInverted = 0,
		eOP_Inverted
	};

public:
	CFlowNode_CheckInvertedYAxis( SActivationInfo * pActInfo ){}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		// declare input ports
		static const SInputPortConfig inputs[] = 
		{
			InputPortConfig_Void( "Check", _HELP("Triggers the inverted y-axis check." )),
			{0}
		};
		static const SOutputPortConfig outputs[] = 
		{
			OutputPortConfig_Void("NotInverted", _HELP("Triggered when y-axis is not inverted." )),
			OutputPortConfig_Void("Inverted", _HELP("Triggered when y-axis is inverted." )),
			{0}
		};

		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("FlowNode to check whether y-axis is inverted.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if(event==eFE_Activate)
		{
			if (IsPortActive(pActInfo, eIP_Check))
			{
				CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
				if(pFrontEnd)
				{
					EControlScheme controlScheme = pFrontEnd->GetCurControlScheme();
					switch(controlScheme)
					{
					case eControlScheme_Keyboard:
					case eControlScheme_KeyboardMouse:
						{
							ActivateOutput(pActInfo, (g_pGameCVars->cl_invertMouse!=0) ? eOP_Inverted : eOP_NotInverted, true);
						}
						break;
					case eControlScheme_PS3Controller:
					case eControlScheme_XBoxController:
						{
							ActivateOutput(pActInfo, (g_pGameCVars->cl_invertController!=0) ? eOP_Inverted : eOP_NotInverted, true);
						}
						break;
					}
				}
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////

REGISTER_FLOW_NODE("CrysisFX:ScreenFader",	CFlowNode_ScreenFader);
REGISTER_FLOW_NODE("HUD:DrawSprite",				CFlowNode_DrawSprite);
REGISTER_FLOW_NODE("HUD:Reboot",	CFlowNode_HUDReboot);
REGISTER_FLOW_NODE("HUD:PlaySFDVideo",	CFlowNode_PlayVideo);
REGISTER_FLOW_NODE("HUD:PlayHUDVideo",	CFlowNode_PlayHUDVideo);
REGISTER_FLOW_NODE("HUD:PlayHUDSound",	CFlowNode_PlayHUDSound);
REGISTER_FLOW_NODE("HUD:ShowButtonHint",	CFlowNode_ButtonHints);
REGISTER_FLOW_NODE("HUD:NanosuitShowRoom",	CFlowNode_NanosuitShowroom);
REGISTER_FLOW_NODE("HUD:Tutorial",	CFlowNode_Tutorial);
REGISTER_FLOW_NODE("HUD:ShowSuitMessage",	CFlowNode_SuitMessage);
REGISTER_FLOW_NODE("HUD:ShowPopupWarning",	CFlowNode_ShowPopupWarning);
REGISTER_FLOW_NODE("HUD:CinematicMomentHud", CFlowNode_CinematicMomentHud);
REGISTER_FLOW_NODE("HUD:CinematicScanning", CFlowNode_CinematicScanning);
REGISTER_FLOW_NODE("HUD:ShowVisor",	CFlowNode_ToggleVisorMode);
REGISTER_FLOW_NODE("HUD:VisorCheck",	CFlowNode_VisorCheck);
REGISTER_FLOW_NODE("HUD:SwitchState", CFlowNode_SwitchHudState);
REGISTER_FLOW_NODE("HUD:CinematicVTOLHUD", CFlowNode_CinematicVTOLHUD);
REGISTER_FLOW_NODE("HUD:CinematicTurretHUD", CFlowNode_CinematicTurretHUD);
REGISTER_FLOW_NODE("HUD:RebootSpecific", CFlowNode_HUDRebootSpecific);
//REGISTER_FLOW_NODE_SINGLETON("HUD:TutorialBox", CFlowNode_HUDTutorialBox);
REGISTER_FLOW_NODE("HUD:FadeCrosshair", CFlowNode_HUDFadeCrosshair);
REGISTER_FLOW_NODE("HUD:FilterCustomizationMenus", CFlowNode_HUDFilterCustomizationMenus);
REGISTER_FLOW_NODE("HUD:RollCredits", CFlowNode_RollCredits);
REGISTER_FLOW_NODE("HUD:CustomizationTracking", CFlowNode_HUDCustomizationTracking);
REGISTER_FLOW_NODE("HUD:ForceDrawSubtitles", CFlowNode_HUDForceDrawSubtitles);
REGISTER_FLOW_NODE("HUD:ForceInfiniteAmmoIcon", CFlowNode_HUDForceInfiniteAmmoIcon);
REGISTER_FLOW_NODE("HUD:MouseWheelTracking", CFlowNode_HUDMouseWheelTracking);
REGISTER_FLOW_NODE("HUD:FireHUDEvent", CFlowNode_FireHUDEvent);
REGISTER_FLOW_NODE("HUD:DrawLine", CFlowNode_HUDDrawLine);
REGISTER_FLOW_NODE("HUD:HandleHUDEvent", CFlowNode_HandleHUDEvent);
REGISTER_FLOW_NODE("HUD:ChangeStyle", CFlowNode_HUDChangeStyle);
REGISTER_FLOW_NODE("HUD:ForceWeaponIcon", CFlowNode_HUDForceWeaponIcon);
REGISTER_FLOW_NODE("Debug:DrawSubtitle", CFlowNode_DebugDrawSubtitle);
REGISTER_FLOW_NODE("HUD:ObjectiveAnalysis", CFlowNode_HUDObjectiveAnalysis);
REGISTER_FLOW_NODE("HUD:ButtonMashSequence", CFlowNode_ButtonMash);
REGISTER_FLOW_NODE("Input:CheckInvertedYAxis", CFlowNode_CheckInvertedYAxis);
