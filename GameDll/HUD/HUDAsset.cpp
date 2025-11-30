#include "StdAfx.h"
#include "HUDAsset.h"
#include "HUD/HUDAsset_NULL.h"

#include "Flash/Flash.h"

#include "HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDObjectManager.h"

#include "FrontEnd/FlashFrontEnd.h"

#include "Graphics/2DRenderUtils.h"
#include "Utility/CryWatch.h"

#include <GameXmlParamReader.h>

//////////////////////////////////////////////////////////////////////////

#if ENABLE_HUD_EXTRA_DEBUG
void CHUDAssetNull::DebugDraw( void )
{
	CryWatch( "NULL ASSET!" );
}
#endif //ENABLE_HUD_EXTRA_DEBUG

//////////////////////////////////////////////////////////////////////////


CFlashAsset::CFlashAsset() 
: m_pathForLoadOnDemand("")
, m_pPlayer(NULL)
, m_loaded(false)
{
	m_pPlayer = CFlash::CreateSafeFlashPlayerInstance();

	CHUDEventDispatcher::AddHUDEventListener(this, "OnResolutionChange");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnOverscanBordersChange");
}



CFlashAsset::CFlashAsset(IFlashPlayer* pPlayer) 
: m_pathForLoadOnDemand("")
, m_pPlayer(pPlayer)
, m_loadOnDemandMemoryType(IFlashPlayer::eCat_Temp_TessHeavy)
, m_loaded(false)
{
	if(m_pPlayer)
	{
		m_pPlayer->AddRef();
		SetLoaded(true);
	}
}



CFlashAsset::~CFlashAsset()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
	SAFE_RELEASE(m_pPlayer);
}



void CFlashAsset::PreDelete()
{
	// TODO : if any flash-variable-objects are added.
}



void CFlashAsset::SetPath( const char* filepath )
{
	bool loaded = m_pPlayer->Load( filepath );
	
	if(loaded)
	{
		m_pPlayer->SetBackgroundAlpha(0.0f);
		m_info.SetAssetSize(m_pPlayer->GetWidth(), m_pPlayer->GetHeight());
	}
	else
	{
		HUDWarning( "HUD: Failed to load flash file '%s'.", filepath );
	}
	SetLoaded(loaded);
}



IFlashPlayer::ECategory CFlashAsset::GetLoadOnDemandMemoryTypeFromStr(const char* szTypeStr)
{
	if (strcmp(szTypeStr, "DEFAULT") == 0)
	{
		return IFlashPlayer::eCat_Default;
	}
	else if (strcmp(szTypeStr, "TEMP") == 0)
	{
		return IFlashPlayer::eCat_Temp;
	}
	else
	{
		return IFlashPlayer::eCat_Temp_TessHeavy;
	}
}



void CFlashAsset::Init(const char* filepath, const XmlNodeRef assetXml, ScreenLayoutManager* pScreenLayout)
{
	CGameXmlParamReader assetReader(assetXml);

	bool shouldLoad = true;
	
	if(const XmlNodeRef levels = assetReader.FindFilteredChild("Levels"))
	{
		const char* levelName = g_pGame->GetFlashFrontEnd()->GetLevelName();
		if(!levelName || !levelName[0])
		{
			levelName = g_pGame->GetIGameFramework()->GetLevelName();
		}
		if(levelName!=NULL)
		{
			shouldLoad = false;
			CGameXmlParamReader levelsReader(levels);
			const size_t numLevels = levelsReader.GetUnfilteredChildCount();
			for(size_t i = 0; i < numLevels; ++i)
			{
				const XmlNodeRef childLevel = levelsReader.GetFilteredChildAt(i);

				const char* check = childLevel ? childLevel->getTag() : NULL;
				if((check != NULL) && !stricmp(check, levelName))
				{
						shouldLoad = true;
						break;
				}
			}
		}
	}

	m_info.Init( assetXml, pScreenLayout );

	if(shouldLoad)
	{
		int iUseOnDemandLoading = 0;
		assetXml->getAttr("UseOnDemandLoading", iUseOnDemandLoading); // Check if want to use on demand asset loading to load / unload player instance when needed or not needed
		if (iUseOnDemandLoading != 1)
		{
			SetPath(filepath);
			OnPostInitFlashPlayer();
		}
		else // Store file path for on demand loading
		{
			const char* szLoadOnDemandMemoryType = assetXml->getAttr("OnDemandMemoryType");
			IFlashPlayer::ECategory loadOnDemandMemoryType = GetLoadOnDemandMemoryTypeFromStr(szLoadOnDemandMemoryType);
			m_loadOnDemandMemoryType = loadOnDemandMemoryType;

			CFlash::Preload(filepath); // Create bootstrapper for later
			m_pathForLoadOnDemand = filepath;

			if (loadOnDemandMemoryType == IFlashPlayer::eCat_Default) // Currently always load immediately for assets which are used from beginning (i.e. 2D hud)
			{
				LoadOnDemand();
			}
		}
	}
}

void CFlashAsset::SetPositionAndSize(const float x, const float y, const float sizeX, const float sizeY)
{
	m_info.SetPositionAndSize(x, y, sizeX, sizeY);
	float invPixelAR = 1.0f;
	if(gEnv->pRenderer)
	{
		invPixelAR = 1.0f / (float)gEnv->pRenderer->GetPixelAspectRatio();
	}
	m_pPlayer->SetViewport( m_info.x, m_info.y, m_info.w, m_info.h, invPixelAR );
}

void CFlashAsset::Invoke(const char* path, SFlashVarValue* pResult)
{
	m_pPlayer->Invoke0(path, pResult);
}



void CFlashAsset::Invoke(const char* path, int arg, SFlashVarValue* pResult)
{
	Invoke(path, SFlashVarValue(arg), pResult);
}



void CFlashAsset::Invoke(const char* path, float arg, SFlashVarValue* pResult)
{
	Invoke(path, SFlashVarValue(arg), pResult);
}



void CFlashAsset::Invoke(const char* path, bool arg, SFlashVarValue* pResult)
{
	Invoke(path, SFlashVarValue(arg), pResult);
}



void CFlashAsset::Invoke(const char* path, const char* arg, SFlashVarValue* pResult)
{
	Invoke(path, SFlashVarValue(arg), pResult);
}



void CFlashAsset::Invoke(const char* path, const wchar_t* arg, SFlashVarValue* pResult)
{
	Invoke(path, SFlashVarValue(arg), pResult);
}



void CFlashAsset::Invoke(const char* path, const SFlashVarValue& arg, SFlashVarValue* pResult)
{
	m_pPlayer->Invoke1(path, arg, pResult);
}



void CFlashAsset::Invoke(const char* path, SFlashVarValue* args, unsigned int numArgs, SFlashVarValue* pResult)
{
	m_pPlayer->Invoke(path, args, numArgs, pResult);
}



void CFlashAsset::SetVariable(const char* path, int arg)
{
	SetVariable(path, SFlashVarValue(arg));
}



void CFlashAsset::SetVariable(const char* path, float arg)
{
	SetVariable(path, SFlashVarValue(arg));
}



void CFlashAsset::SetVariable(const char* path, bool arg)
{
	SetVariable(path, SFlashVarValue(arg));
}



void CFlashAsset::SetVariable(const char* path, const char* arg)
{
	SetVariable(path, SFlashVarValue(arg));
}


void CFlashAsset::SetVariable(const char* path, const wchar_t* arg)
{
	SetVariable(path, SFlashVarValue(arg));
}


void CFlashAsset::SetVariable(const char* path, const SFlashVarValue& arg)
{
	m_pPlayer->SetVariable(path, arg);
}



bool CFlashAsset::GetVariable(const char* path, int& arg) const
{
	SFlashVarValue flashArg(arg);
	if (GetVariable(path, flashArg) && flashArg.IsDouble())
	{
		arg = (int)flashArg.GetDouble();
		return true;
	}

	return false;
}



bool CFlashAsset::GetVariable(const char* path, float& arg) const
{
	SFlashVarValue flashArg(arg);
	if (GetVariable(path, flashArg) && flashArg.IsDouble())
	{
		arg = (float)flashArg.GetDouble();
		return true;
	}

	return false;
}



bool CFlashAsset::GetVariable(const char* path, string& arg) const
{
	SFlashVarValue flashArg(arg.c_str());
	if (GetVariable(path, flashArg))
	{
		arg = flashArg.GetConstStrPtr();
		return true;
	}

	return false;
}



bool CFlashAsset::GetVariable(const char* path, SFlashVarValue& arg) const
{
	return m_pPlayer->GetVariable(path, arg);
}



bool	CFlashAsset::GetVariable(const char* path, IFlashVariableObject*& arg) const
{
	bool bRes = m_pPlayer->GetVariable(path, arg);

	if( !arg )
	{
		arg = FlashUtils::GetNullFlashVariableObject();
	}

	return bRes;
}



void CFlashAsset::SetVariableArrayDouble(const char* const path, std::vector<double> *doubleArray)
{
	m_pPlayer->SetVariableArray(FVAT_Double, path, 0, &(*doubleArray)[0], doubleArray->size());
}



int CFlashAsset::GetWidth() const
{
	return m_pPlayer->GetWidth();
}



int CFlashAsset::GetHeight() const
{
	return m_pPlayer->GetHeight();
}



void CFlashAsset::Update(float frameTime)
{
	m_pPlayer->Advance(frameTime);
}

// Drawing of 2D assets [sources] only.
void CFlashAsset::Draw()
{
	if( !g_pGame->GetHUD()->GetObjectManager()->FlashPlayerAlreadyRenderedThisFrame(m_pPlayer) &&
			!g_pGame->GetFlashFrontEnd()->IsFlashRenderingDuringLoad()		
		)
	{
		HUD_PIXMARKER("RenderLockless_%s", m_pPlayer->GetFilePath());
		m_pPlayer->RenderRecordLockless();
		HUD_PIXMARKER("RenderLocklessEND_%s", m_pPlayer->GetFilePath());
		
		HUD_PIXMARKER("RenderPlaybackLockless_%s", m_pPlayer->GetFilePath());
		m_pPlayer->RenderPlaybackLockless(true);
		HUD_PIXMARKER("RenderPlaybackLocklessEND_%s", m_pPlayer->GetFilePath());
	}
}

#if ENABLE_HUD_EXTRA_DEBUG
void CFlashAsset::DebugDraw( void )
{
	m_info.DebugDraw(m_pPlayer->GetFilePath());

	CryWatch( "$5GFx$o : '%s' ", m_pPlayer->GetFilePath());
}
#endif //ENABLE_HUD_EXTRA_DEBUG

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

SHUDSizeAndPositionInfo::SHUDSizeAndPositionInfo()
	:	x(0)
	, y(0)
	, w(100)
	, h(100)
	, m_canvasSize(1280.0f, 720.0f)
	, m_assetSize(100.0f, 100.0f)
	, m_size(-1.0f, -1.0f)
	, m_relPos(0.0f, 0.0f)
	, m_pivotAlignment(UIDRAWHORIZONTAL_CENTER, UIDRAWVERTICAL_CENTER)
	, m_screenLayout(NULL)
	, m_layoutFlags(eSLO_Default)
{
	//...
}

SHUDSizeAndPositionInfo::~SHUDSizeAndPositionInfo()
{
	//...
}

void SHUDSizeAndPositionInfo::Init(const XmlNodeRef asset, ScreenLayoutManager* pScreenLayout)
{
	assert( pScreenLayout );
	m_screenLayout = pScreenLayout;

	CGameXmlParamReader assetReader(asset);

	if(const XmlNodeRef node = assetReader.FindFilteredChild("Position"))
	{
		node->getAttr("x", m_relPos.x);
		node->getAttr("y", m_relPos.y);
	}

	if(const XmlNodeRef size = assetReader.FindFilteredChild("Size"))
	{
		size->getAttr("x", m_size.x);
		size->getAttr("y", m_size.y);
	}

	if(const XmlNodeRef alignment = assetReader.FindFilteredChild("Alignment"))
	{
		string strAlignment = alignment->getAttr("x");
		if(!strAlignment.compareNoCase("left"))
			m_pivotAlignment.x = UIDRAWHORIZONTAL_LEFT;
		else if(!strAlignment.compareNoCase("right"))
			m_pivotAlignment.x = UIDRAWHORIZONTAL_RIGHT;
		else
			m_pivotAlignment.x = UIDRAWHORIZONTAL_CENTER;

		strAlignment = alignment->getAttr("y");
		if(!strAlignment.compareNoCase("top"))
			m_pivotAlignment.y = UIDRAWVERTICAL_TOP;
		else if(!strAlignment.compareNoCase("bottom"))
			m_pivotAlignment.y = UIDRAWVERTICAL_BOTTOM;
		else
			m_pivotAlignment.y = UIDRAWVERTICAL_CENTER;
	}

	Recalculate();
}

void SHUDSizeAndPositionInfo::SetPositionAndSize(float x, float y, float sizeX, float sizeY)
{
	m_relPos.x = x;
	m_relPos.y = y;

	m_size.x = sizeX;
	m_size.y = sizeY;

	Recalculate();
}

void SHUDSizeAndPositionInfo::SetCanvasSize(int width, int height)
{
	m_canvasSize.x = (float)width;
	m_canvasSize.y = (float)height;
}



void SHUDSizeAndPositionInfo::SetAssetSize(int width, int height)
{
	m_assetSize.x = (float)width;
	m_assetSize.y = (float)height;
}

#if ENABLE_HUD_EXTRA_DEBUG
void SHUDSizeAndPositionInfo::DebugDraw( const char* label )
{
	if( g_pGame->GetHUD()->GetCVars()->hud_debugDrawAssets == 2 )
	{
		if( NULL == strstr( label, g_pGame->GetHUD()->GetCVars()->hud_debugDrawAssets_search->GetString() ) )
		{			
			return; // the substring wasn't found, don't debug draw this asset.
		}
	}
	// Adjust to safe areas
	float fx = (float)x;
	float fy = (float)y;
	float fw = (float)w;
	float fh = (float)h;

	ColorF col_debug(1.0f,0.8f,0.6f,0.5f);
	IFFont* pFont = gEnv->pCryFont->GetFont("default");
	C2DRenderUtils* p2dRenderUtils = g_pGame->GetHUD()->Get2DRenderUtils();

	if( m_screenLayout )
	{
		m_screenLayout->SetState(eSLO_DoNotAdaptToSafeArea|eSLO_ScaleMethod_None);
		p2dRenderUtils->SetFont( pFont );
		m_screenLayout->ConvertFromRenderToVirtualScreenSpace( &fx, &fy );
		m_screenLayout->ConvertFromRenderToVirtualScreenSpace( &fw, &fh );
		p2dRenderUtils->DrawRect( fx,fy, fw,fh, col_debug );
		p2dRenderUtils->DrawText( fx,fy, 20.0f,20.0f, string().Format("p(%d,%d) s(%d,%d) %s", (int)fx, (int)fy, (int)fw, (int)fh, label ).c_str(), col_debug );
	}

}
#endif

void SHUDSizeAndPositionInfo::Recalculate()
{
	CalculateSize();
	CalculatePosition();

	if( !m_screenLayout )
	{
		return;
	}

	m_screenLayout->SetState(m_layoutFlags);

	// Adjust to safe areas
	float fx = (float)x;
	float fy = (float)y;
	float fw = (float)w;
	float fh = (float)h;

	// Adjust in virtual space.
	m_screenLayout->AdjustToSafeArea( &fx, &fy, &fw, &fh, static_cast<EUIDRAWHORIZONTAL>(m_pivotAlignment.x), static_cast<EUIDRAWVERTICAL>(m_pivotAlignment.y), UIDRAWHORIZONTAL_LEFT, UIDRAWVERTICAL_TOP );

	// Convert to screenspace for rendering.
	m_screenLayout->ConvertFromVirtualToRenderScreenSpace( &fx, &fy );
	m_screenLayout->ConvertFromVirtualToRenderScreenSpace( &fw, &fh );

	x = int_round(fx);
	y = int_round(fy);
	w = int_round(fw);
	h = int_round(fh);
}



void SHUDSizeAndPositionInfo::CalculateSize()
{
	bool validX = (m_size.x != -1.0f);
	bool validY = (m_size.y != -1.0f);

	m_layoutFlags = eSLO_Default;

	if( validX && validY )
	{
		m_layoutFlags = eSLO_ScaleMethod_None;
		// Use proportions in XML
		w = int_round(m_size.x*m_screenLayout->GetVirtualWidth());
		h = int_round(m_size.y*m_screenLayout->GetVirtualHeight());
	}
	else if( validX && !validY )
	{
		m_layoutFlags = eSLO_ScaleMethod_WithX;
		// scale Y with proportional changes in X
		w = int_round(m_size.x*m_screenLayout->GetVirtualWidth());

		if (m_assetSize.y > 0.0f)
		{
			h = int_round((float)w/m_assetSize.x*m_assetSize.y);
		}
		else
		{
			h = 0;
		}
	}
	else if( !validX && validY )
	{
		m_layoutFlags = eSLO_ScaleMethod_WithY;
		// scale X with proportional changes in Y
		h = int_round(m_size.y*m_screenLayout->GetVirtualHeight());

		if (m_assetSize.x > 0.0f)
		{
			w = int_round((float)h/m_assetSize.y*m_assetSize.x);
		}
		else
		{
			w = 0;
		}
	}
	else //if( !validX && !validY )
	{
		m_layoutFlags = eSLO_ScaleMethod_None;
		// use asset size, always.
		w = int_round(m_assetSize.x);
		h = int_round(m_assetSize.y);
	}
}



void SHUDSizeAndPositionInfo::CalculatePosition()
{
	float tempPosX = 0.0f;
	float tempPosY = 0.0f;

	tempPosX = m_relPos.x * m_screenLayout->GetVirtualWidth();
	tempPosY = m_relPos.y * m_screenLayout->GetVirtualHeight();

	x = int_round(tempPosX);
	y = int_round(tempPosY);
}

void CFlashAsset::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
		case eHUDEvent_OnResolutionChange:
		{
			m_info.SetCanvasSize( (int)event.GetData(0).GetFloat(), (int)event.GetData(1).GetFloat() );
			m_info.Recalculate();
			if(m_pPlayer)
			{
				float invPixelAR = 1.0f;
				if(gEnv->pRenderer)
				{
					invPixelAR = 1.0f / (float)gEnv->pRenderer->GetPixelAspectRatio();
				}
				m_pPlayer->SetViewport( m_info.x, m_info.y, m_info.w, m_info.h, invPixelAR );
			}
			break;
		}
		case eHUDEvent_OnOverscanBordersChange:
		{
			m_info.Recalculate();
			if(m_pPlayer)
			{
				float invPixelAR = 1.0f;
				if(gEnv->pRenderer)
				{
					invPixelAR = 1.0f / (float)gEnv->pRenderer->GetPixelAspectRatio();
				}
				m_pPlayer->SetViewport( m_info.x, m_info.y, m_info.w, m_info.h, invPixelAR );
			}
			break;
		}
		default:
		{
			CRY_ASSERT_MESSAGE(0, "HUD: Asset invalid update.");
			break;
		}
	}
}

void CFlashAsset::OnPostInitFlashPlayer()
{
	if (m_pPlayer)
	{
		m_pPlayer->SetBackgroundAlpha(0.0f);
		m_info.SetAssetSize(m_pPlayer->GetWidth(), m_pPlayer->GetHeight());
		m_info.Recalculate();
		float invPixelAR = 1.0f;
		if(gEnv->pRenderer)
		{
			invPixelAR = 1.0f / (float)gEnv->pRenderer->GetPixelAspectRatio();
		}
		m_pPlayer->SetViewport( m_info.x, m_info.y, m_info.w, m_info.h, invPixelAR );
	}
}

bool CFlashAsset::LoadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag)
{
	if (!m_loaded && (IsLoadableOnDemand() || bForceWithoutFlag))
	{
		SAFE_RELEASE(m_pPlayer); // Get rid of dummy player
		if (!pReplacementPlayer)
		{
			m_pPlayer = CFlash::CreateSafeFlashPlayerInstance(m_pathForLoadOnDemand.c_str(), m_loadOnDemandMemoryType);
		}
		else
		{
			m_pPlayer = pReplacementPlayer;
			pReplacementPlayer->AddRef();
		}
		
		OnPostInitFlashPlayer();

		SetLoaded(true);
		return true;
	}
	
	return false;
}

bool CFlashAsset::UnloadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag)
{
	if (m_pPlayer)
	{
		if (m_loaded && (IsLoadableOnDemand() || bForceWithoutFlag))
		{
			SAFE_RELEASE(m_pPlayer);
			SetLoaded(false);
			if (!pReplacementPlayer)
			{
				m_pPlayer = CFlash::CreateSafeFlashPlayerInstance(); // Need to always make sure have a player
			}
			else
			{
				m_pPlayer = pReplacementPlayer;
				pReplacementPlayer->AddRef();
			}
			
			return true;
		}
		else
		{
			GameWarning("CFlashAsset::UnloadOnDemand: Failed to unload, needs a stored path to be able to load again on demand, xml parameter: UseOnDemandLoading must be set");
		}
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////
