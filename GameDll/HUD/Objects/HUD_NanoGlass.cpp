#include "StdAfx.h"

#include "HUD_NanoGlass.h"
#include "HUD/HUDAsset_CGF.h"
#include "Effects/GameEffects/NanoGlassGameEffect.h"

//////////////////////////////////////////////////////////////////////////
// Hud nano glass used for armour post effect and menu background

//--------------------------------------------------------------------------------------------------
// Name: CHUD_NanoGlass
// Desc: Constructor
//--------------------------------------------------------------------------------------------------
CHUD_NanoGlass::CHUD_NanoGlass()
{
	m_pNanoGlassFullScreen = NULL;;
	m_pNanoGlassVignette = NULL;;
	m_bIsVisible = false;
	m_bIsFullScreenAsset = false;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ~CHUD_NanoGlass
// Desc: Destructor
//--------------------------------------------------------------------------------------------------
CHUD_NanoGlass::~CHUD_NanoGlass()
{

}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Init
// Desc: Initialises hud object
//--------------------------------------------------------------------------------------------------
void CHUD_NanoGlass::Init()
{
	// Set nano glass post effect on hud render proxies
	CHUDAsset_CgfFlash* pNanoGlassFullScreen = static_cast<CHUDAsset_CgfFlash*>(GetAsset("nanoGlassFullScreen"));
	SetPostEffect(pNanoGlassFullScreen);
	m_pNanoGlassFullScreen = pNanoGlassFullScreen;

	CHUDAsset_CgfFlash* pNanoGlassVignette = static_cast<CHUDAsset_CgfFlash*>(GetAsset("nanoGlassVignette"));
	SetPostEffect(pNanoGlassVignette);
	m_pNanoGlassVignette = pNanoGlassVignette;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetPostEffect
// Desc: Set custom post effect on hud asset
//--------------------------------------------------------------------------------------------------
void CHUD_NanoGlass::SetPostEffect(CHUDAsset_CgfFlash* pHudAsset)
{
	if(pHudAsset)
	{
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(pHudAsset->GetEntityId());
		if(pEntity)
		{
			IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
			if(pRenderProxy)
			{
				pRenderProxy->SetCustomPostEffect("NanoGlass");
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: OnHUDEvent
// Desc: Event handler
//--------------------------------------------------------------------------------------------------
void CHUD_NanoGlass::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
		case eHUDEvent_ShowNanoGlass:
		{
			const bool showNanoGlass = event.GetData(0).GetBool();
			SetVisible(showNanoGlass);
			break;
		}
		case eHUDEvent_OnBlind:
		{
			const float alpha = event.GetData(0).GetFloat();
			SetAlphaOverride(alpha);
			break;
		}
			
		case eHUDEvent_OnEndBlind:
		{
			SetAlphaOverride(1.0f);
			break;
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetVisible
// Desc: Set visible status
//			 Ignore show flag, and use the post effect active status to decide whether to render or not
//			 otherwise SetVisible(true) will be called every time each hud state is activated, so if 
//			 nanoglass isn't being rendered at the start of the game this mesh will still get rendered
//			 and we only want to render when the post effect is active
//--------------------------------------------------------------------------------------------------
void CHUD_NanoGlass::SetVisible( const bool show )
{
	float isNanoGlassPostEffectActive = 0.0f;
	gEnv->p3DEngine->GetPostEffectParam("NanoGlass_Active",isNanoGlassPostEffectActive);
	
	const bool bNanoGlassVisible = (isNanoGlassPostEffectActive > 0.0f) ? true : false;
	inherited::SetVisible(bNanoGlassVisible);
	m_bIsVisible = bNanoGlassVisible;
	const bool bForceUpdate = true;
	UpdateAssetSelection(bForceUpdate);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetAlphaOverride
// Desc: Sets the alpha override of the post effect, needed for features like the flashbang
//--------------------------------------------------------------------------------------------------
void CHUD_NanoGlass::SetAlphaOverride(const float alphaOverride)
{
	CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
	if(pNanoGlassGameEffect)
	{
		pNanoGlassGameEffect->SetAlphaOverride(alphaOverride);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Update
// Desc: Updates HUD object
//--------------------------------------------------------------------------------------------------
void CHUD_NanoGlass::Update(float frameTime)
{
	UpdateAssetSelection();
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateAssetSelection
// Desc: We swap assets at runtime for the optimal amount of rendering
//--------------------------------------------------------------------------------------------------
void CHUD_NanoGlass::UpdateAssetSelection(const bool forceUpdate)
{
	if(m_bIsVisible && m_pNanoGlassVignette && m_pNanoGlassFullScreen)
	{
		CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
		if(pNanoGlassGameEffect)
		{
			const uint8 nanoGlassState = pNanoGlassGameEffect->GetCurrentState();

			const bool bFullScreenAsset = (nanoGlassState & MENU_ACTIVE) ? true : false;

			if((bFullScreenAsset != m_bIsFullScreenAsset) || forceUpdate)
			{
				m_bIsFullScreenAsset = bFullScreenAsset;
				if(bFullScreenAsset)
				{
					m_pNanoGlassVignette->SetVisible(false);
					m_pNanoGlassFullScreen->SetVisible(true);
				}
				else
				{
					m_pNanoGlassFullScreen->SetVisible(false);
					m_pNanoGlassVignette->SetVisible(true);
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------