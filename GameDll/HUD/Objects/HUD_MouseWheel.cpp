#include "StdAfx.h"
#include "HUD_MouseWheel.h"
#include "HUD/IHUDAsset.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "Player.h"
#include "GameActions.h"
#include "Weapon.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"

#define OFFSET 25.f
#define SQR_OFFSET (OFFSET*OFFSET)
#define THRESHOLD 20.f
#define OFFSET_THRESHOLD (OFFSET+THRESHOLD)
#define SELECTED 2
#define DESELECTED 1


CHUD_MouseWheel::CHUD_MouseWheel():
	m_p2DAllInOneAsset(0)
,	m_pMouseWheelRoot(0)
, m_pStealthRoot(0)
, m_pArmorRoot(0)
, m_pStealth(0)
, m_pArmor(0)
, m_pWeaponCust(0)
, m_pSuitCust(0)
, m_pVisor(0)
, m_pCore(0)
, m_pRoot(0)
, m_pArrow(0)
, m_eCurrentState(eNone)
, m_active(false)
, m_suitStateButtonsEnabled(true)
, m_visorActive(false)
{

}
//////////////////////////////////////////////////////////////////////////
CHUD_MouseWheel::~CHUD_MouseWheel()
{
	// Jan Neugebauer: 	in theory if the hud was unloaded while the mousewheel was open the subscription would never be removed.
	// adding a removelistener to the destructor of HUD_MouseWheel should fix this.
	gEnv->pSystem->GetIHardwareMouse()->RemoveListener(this);
}
//////////////////////////////////////////////////////////////////////////
void CHUD_MouseWheel::Init()
{
	m_p2DAllInOneAsset = GetAsset("MouseWheelFlash");

	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "_root", m_pRoot);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel", m_pMouseWheelRoot);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel.mwStealth.stealthRot", m_pStealth);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel.mwArmor.armorRot", m_pArmor);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel.mwWeapon.weaponRot", m_pWeaponCust);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel.mwSuit.suitRot", m_pSuitCust);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel.mwCore", m_pCore);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel.mwVisor.visorRot", m_pVisor);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel.mwArrow", m_pArrow);

	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel.mwStealth", m_pStealthRoot);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "mouseWheel.mwArmor", m_pArmorRoot);

	m_pMouseWheelRoot->SetVisible(false);

	if(gEnv->bMultiplayer)
	{
		m_pWeaponCust->SetVisible(false);
		m_pSuitCust->SetVisible(false);
	}
}
//////////////////////////////////////////////////////////////////////////
void CHUD_MouseWheel::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_pMouseWheelRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_pStealthRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_pArmorRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_pStealth);
	HUD_FLASHOBJ_SAFERELEASE(m_pArmor);
	HUD_FLASHOBJ_SAFERELEASE(m_pWeaponCust);
	HUD_FLASHOBJ_SAFERELEASE(m_pSuitCust);
	HUD_FLASHOBJ_SAFERELEASE(m_pCore);
	HUD_FLASHOBJ_SAFERELEASE(m_pVisor);
	HUD_FLASHOBJ_SAFERELEASE(m_pArrow);
}
//////////////////////////////////////////////////////////////////////////
void CHUD_MouseWheel::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_ShowMouseWheel:
		{
			OpenMouseWheel();
		}
		break;
	case eHUDEvent_HideMouseWheel:
		{
			CloseMouseWheel();
		}
		break;
	case eHUDEvent_OnVisorChanged:
		{
			m_visorActive = event.GetData(0).GetBool();
		}
		break;
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUD_MouseWheel::Update(float frameTime)
{
	if (m_active)
	{
		UpdateSuitStateButtons();
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUD_MouseWheel::ApplyCurrentState(E_MOUSEWHEELSTATE state)
{
	switch(state)
	{
	case eSTEALTH:
		ActivateSuitMode(eNanoSuitMode_Stealth);
		break;
	case eARMOR:
		ActivateSuitMode(eNanoSuitMode_Armor);
		break;
	case eWEAPONCUST:
		if (m_visorActive) // In order for weapon customization to function, visor has to be closed first
		{
			ActivateVisor();
		}
		g_pGame->GetFlashFrontEnd()->Schedule(eSchedule_DeferredWeaponCustomization);
		break;
	case eSUITCUST:
		g_pGame->GetFlashFrontEnd()->ScheduleInitialize(CFlashFrontEnd::eFlM_SuitCustomization);
		break;
	case eVISOR:
		ActivateVisor();
		break;
	}
}
void CHUD_MouseWheel::ResetHoverState()
{
	switch(m_eCurrentState)
	{
	case eCORE:
		m_pCore->GotoAndStop(DESELECTED);
		break;
	case eSTEALTH:
		m_pStealth->GotoAndStop(DESELECTED);
		break;
	case eARMOR:
		m_pArmor->GotoAndStop(DESELECTED);
		break;
	case eWEAPONCUST:
		m_pWeaponCust->GotoAndStop(DESELECTED);
		break;
	case eSUITCUST:
		m_pSuitCust->GotoAndStop(DESELECTED);
		break;
	case eVISOR:
		m_pVisor->GotoAndStop(DESELECTED);
		break;
	}
}
//////////////////////////////////////////////////////////////////////////
void CHUD_MouseWheel::ActivateHoverState(E_MOUSEWHEELSTATE state)
{
	if (state == m_eCurrentState)
	{
		return;
	}

	ResetHoverState();

	switch(state)
	{
	case eCORE:
		m_pCore->GotoAndStop(SELECTED);
		m_pArrow->SetVisible(false);
		break;
	case eSTEALTH:
		m_pStealth->GotoAndStop(SELECTED);
		m_pArrow->SetVisible(true);
		break;
	case eARMOR:
		m_pArmor->GotoAndStop(SELECTED);
		m_pArrow->SetVisible(true);
		break;
	case eWEAPONCUST:
		m_pWeaponCust->GotoAndStop(SELECTED);
		m_pArrow->SetVisible(true);
		break;
	case eSUITCUST:
		m_pSuitCust->GotoAndStop(SELECTED);
		m_pArrow->SetVisible(true);
		break;
	case eVISOR:
		m_pVisor->GotoAndStop(SELECTED);
		m_pArrow->SetVisible(true);
		break;
	}

	m_eCurrentState = state;
}
//////////////////////////////////////////////////////////////////////////
void CHUD_MouseWheel::OnHardwareMouseEvent(int iX,int iY, EHARDWAREMOUSEEVENT eHardwareMouseEvent, int wheelDelta)
{
	UpdateMouseWheel(iX, iY);
}

void CHUD_MouseWheel::ActivateSuitMode(ENanoSuitMode suitMode)
{
	IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
	if (pClientActor)
	{
		CPlayer* pPlayer = (CPlayer*)pClientActor;

		CNanoSuit* pNanoSuit = pPlayer->GetNanoSuit();
		if (pNanoSuit)
		{
			const SNanoSuitGameParameters& suitParams = pNanoSuit->GetGameParams();
			bool alreadyInMode = (suitParams.GetMode() == suitMode);
			bool isPossibleToActivateMode = suitParams.IsStateNormal();

			if (alreadyInMode)
			{
				switch(suitMode)
				{
				case eNanoSuitMode_Armor:
					g_pGame->GetFlashFrontEnd()->NotifyMouseWheelListeners(EMW_Armor, false);
					break;
				case eNanoSuitMode_Stealth:
					g_pGame->GetFlashFrontEnd()->NotifyMouseWheelListeners(EMW_Stealth, false);
					break;
				}
				pNanoSuit->ActivateMode(eNanoSuitMode_Default);
			}
			else if (isPossibleToActivateMode)
			{
				switch(suitMode)
				{
				case eNanoSuitMode_Armor:
					g_pGame->GetFlashFrontEnd()->NotifyMouseWheelListeners(EMW_Armor, true);
					break;
				case eNanoSuitMode_Stealth:
					g_pGame->GetFlashFrontEnd()->NotifyMouseWheelListeners(EMW_Stealth, true);
					break;
				}
				pNanoSuit->ActivateMode(suitMode);
			}
		}
	}
}

void CHUD_MouseWheel::ActivateVisor()
{
	float currentTime = gEnv->pTimer->GetCurrTime();

	IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
	if (pClientActor)
	{
		CPlayer* pPlayer = (CPlayer*)pClientActor;

		bool toggleVisor = !pPlayer->IsDead();

		IInventory* pInventory = pPlayer->GetInventory();
		if (pInventory)
		{
			EntityId itemId = pInventory->GetCurrentItem();
			if (itemId)
			{
				CWeapon* pWeapon = pPlayer->GetWeapon(itemId);
				toggleVisor = pWeapon ? !pWeapon->IsReloading() : toggleVisor;
			}
		}

		CNanoSuit* pNanoSuit = pPlayer->GetNanoSuit();
		if (pNanoSuit != NULL && toggleVisor)
		{
			CCCPOINT(PlayerState_ToggleVisor);
			pNanoSuit->ToggleVisor();

			bool isVisorOn = false;
			EntityId goToItemId = pPlayer->GetActorStats()->exchangeItemStats.switchingToItemID;
			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(goToItemId);
			if(pEntity != NULL && pEntity->GetClass() == CItem::sBinocularsClass)
			{
				isVisorOn = true;
			}
			g_pGame->GetFlashFrontEnd()->NotifyMouseWheelListeners(EMW_Visor, isVisorOn);
		}
	}
}

void CHUD_MouseWheel::OpenMouseWheel()
{
	if(!m_active)
	{
		m_pMouseWheelRoot->SetVisible(true);
		gEnv->pSystem->GetIHardwareMouse()->GetHardwareMouseClientPosition(&m_vMouseStartPos.x, &m_vMouseStartPos.y);

		ActivateHoverState(eCORE);
		m_pRoot->Invoke0("openMouseWheel");

		g_pGame->GetFlashFrontEnd()->SetMouseEnabled(true);
		g_pGameActions->FilterNoMouse()->Enable(true);
		gEnv->pSystem->GetIHardwareMouse()->AddListener(this);
		
		m_active = true;

		UpdateSuitStateButtons();
	}
}

void CHUD_MouseWheel::CloseMouseWheel()
{
	if(m_active)
	{
		m_pMouseWheelRoot->SetVisible(false);

		ApplyCurrentState(m_eCurrentState);
		m_pRoot->Invoke0("resetMouseWheel");
		g_pGame->GetFlashFrontEnd()->SetMouseEnabled(false);

		gEnv->pSystem->GetIHardwareMouse()->RemoveListener(this);
		g_pGameActions->FilterNoMouse()->Enable(false);
		
		m_active = false;
	}
}

void CHUD_MouseWheel::UpdateMouseWheel(int iX, int iY)
{
	const Vec2 vCurrentMousePos((float)iX, (float)iY);
	const Vec2 mouseDiff = ( vCurrentMousePos - m_vMouseStartPos);
	const bool bHasOffset = (mouseDiff).GetLength2() > SQR_OFFSET;
	const Vec2 mouseDiffNormalized = mouseDiff.GetNormalized();

	if (!bHasOffset)
	{
		ActivateHoverState(eCORE);
		return;
	}
	else if (mouseDiff.GetLength() > OFFSET_THRESHOLD)
	{
		m_vMouseStartPos = vCurrentMousePos;
		m_vMouseStartPos += (mouseDiffNormalized * -OFFSET_THRESHOLD);

	}

	float fAngle;
	if(mouseDiffNormalized.y < 0)
	{
		fAngle = RAD2DEG(acos_tpl(mouseDiffNormalized.x));
	}
	else
	{
		fAngle = RAD2DEG(gf_PI2 - acos_tpl(mouseDiffNormalized.x));
	}

	if (fAngle < 54.f || fAngle >= 342.f)
	{
		ActivateHoverState(eSTEALTH);
	}
	else if (fAngle < 198.f && fAngle >= 126.f)
	{
		ActivateHoverState(eARMOR);
	}
	else if (fAngle < 126.f && fAngle >= 54.f)
	{
		ActivateHoverState(eVISOR );
	}
	else if(gEnv->bMultiplayer)
	{
		ActivateHoverState(eCORE);
		return;
	}
	else
	{
		if (fAngle < 342.f && fAngle >= 270.f)
		{
			ActivateHoverState(eWEAPONCUST);
		}
		else 
		{
			ActivateHoverState(eSUITCUST );
		}
	}

	SFlashDisplayInfo info;
	info.SetRotation(90.f - fAngle);
	m_pArrow->SetDisplayInfo(info);
}

void CHUD_MouseWheel::UpdateSuitStateButtons()
{
	bool bSuitStateButtonsEnabled = false;
	IActor* pPlayer = g_pGame->GetIGameFramework()->GetClientActor();
	if(pPlayer)
	{
		CPlayer* pActualPlayer = (CPlayer*)pPlayer;
		CNanoSuit* pNanoSuit = pActualPlayer->GetNanoSuit();
		if (pNanoSuit)
		{
			if (pNanoSuit->GetGameParams().GetState() != eNanoSuitState_Disabled)
			{
				bSuitStateButtonsEnabled = true;
			}
		}
	}

	if (m_suitStateButtonsEnabled != bSuitStateButtonsEnabled)
	{
		m_suitStateButtonsEnabled = bSuitStateButtonsEnabled;

		if (bSuitStateButtonsEnabled)
		{
			m_pStealthRoot->GotoAndStop(1);
			m_pArmorRoot->GotoAndStop(1);
		}
		else
		{
			m_pStealthRoot->GotoAndStop(2);
			m_pArmorRoot->GotoAndStop(2);
		}
	}
}