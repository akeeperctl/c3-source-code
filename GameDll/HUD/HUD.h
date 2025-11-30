#ifndef __HUD_H__
#define __HUD_H__

#include <IGameFramework.h>
#include "GameRulesTypes.h"
#include "IMovieSystem.h"
#include "ISubtitleManager.h"
#include "IViewSystem.h"


//////////////////////////////////////////////////////////////////////////

struct IHUDObject;
struct IHUDState;
struct IHUDAsset;
struct IFlashVariableObject;
struct IHUDEventListener;

class CHUDObject;
class CHUDEventTranslator;
class CHUDObjectManager;
class CHUDStateManager;
class CHUDSubtitles;
class CUIElementManager;
class CHUDSilhouettes;
class CHUDFaderObject;

struct SHUDSizeAndPositionInfo;

class ScreenLayoutManager;
class C2DRenderUtils;
class SafeAreaRenderer;

class CHUDTacticalInformations;

class CHUDCVars;

struct ITweakMenuController;

class CHUDAsset_CgfFlash;
class CAlienHudGameEffect;
struct SAlienHudGameEffectParams;


//////////////////////////////////////////////////////////////////////////


class CHUD : public IGameFrameworkListener
	, public IViewSystemListener
	//, ISoundSystemEventListener
{
	typedef std::vector<SHUDSizeAndPositionInfo*> TSizeInfoRegistrations;

public:
	enum EHUDOnDemandLoadingParam
	{
		eHUDOnDemandLoadingParam_2DHud = 0,
		eHUDOnDemandLoadingParam_3DHud,
		eHUDOnDemandLoadingParam_2DAnd3DHud,
	};
	                          CHUD();
	virtual                   ~CHUD();

	// IGameFrameworkListener
	virtual void							OnPostUpdate(float fDeltaTime);
	virtual void							OnSaveGame(ISaveGame* pSaveGame);
	virtual void							OnLoadGame(ILoadGame* pLoadGame);
	virtual void							OnLevelEnd(const char* nextLevel) {}
	virtual void							OnActionEvent(const SActionEvent& event);
	virtual void							OnPreRender();
	//~IGameFrameworkListener

	// IViewSystemListener
	virtual bool OnBeginCutScene(IAnimSequence* pSeq, bool bResetFX);
	virtual bool OnEndCutScene(IAnimSequence* pSeq);
	virtual bool OnCameraChange(const SCameraParams& cameraParams) { return false; }
	//~IViewSystemListener

	// ISoundSystemEventListener
	//virtual void OnSoundSystemEvent( ESoundSystemCallbackEvent event,ISound *pSound );
	//~ISoundSystemEventListener

	void                      ActivateState( const char* stateName );
	// Please use sparingly this ticks the HUD.
	void                      ActivateStateImmediate( const char* stateName ); 
	void                      ActivateDefaultState( );
	void                      ActivateDefaultStateImmediate( );
	void											OnAction(const ActionId& action, int activationMode, float value);

	void                      Load();
	void											Reload( const bool bFromSerialize = false );
	void											Unload( const bool bFromSerialize = false );
	void											CommonPostLoadSetup(); // Items that need to be loaded which are common to enterin level (Called from FlashFrontEnd::PreloadResources) or loading (Called from CGame::PostSerialize)
	void											UnloadOnDemand(const EHUDOnDemandLoadingParam onDemandParam);
	void											LoadOnDemand(const EHUDOnDemandLoadingParam onDemandParam);

	void											UnloadOnDemandAsset(IHUDObject* pObjectWithAsset, IHUDAsset* pAsset, const char* szAssetName);
	void											LoadOnDemandAsset(IHUDObject* pObjectWithAsset, IHUDAsset* pAsset, const char* szAssetName);

	bool											ShouldShowHUD();
	void											UpdateHudShowing();
	void											SetCustomHudHide(const bool bVisible, const bool bUpdate = true);
	bool											IsCustomHudHide() const { return m_isCustomHUDHide; }

	const bool								IsCutScenePlaying() const;
	const bool								IsCutSceneSkippable() const;

	ILINE void								SetCinematicScanningPlaying(const bool bPlaying) { m_isCinematicScanningPlaying = bPlaying; }
	ILINE bool								IsCinematicScanningPlaying() const { return m_isCinematicScanningPlaying; }

	ScreenLayoutManager*      GetLayoutManager( void ) { return m_layoutManager; }
	C2DRenderUtils*           Get2DRenderUtils( void ) const { return m_p2DRenderUtils; }
	CHUDSilhouettes*          GetSilhouettes( void ) const { return m_pSilhouettes; }
	CHUDFaderObject*          GetFader( void ) const { return m_pHUDFader; }
	CUIElementManager*        GetElementManager( void ) const { return m_elementManager; }
	CHUDObjectManager*        GetObjectManager( void ) const { return m_objectManager; }
	CHUDStateManager*         GetStateManager( void ) const { return m_stateManager; }
	ILINE CHUDCVars*          GetCVars( void ) const { return m_pHUDCVars; }
	ILINE CHUDSubtitles*      GetSubtitles( void ) const { return m_pSubtitles; }
	ILINE CHUDTacticalInformations* GetTacticalInfo( void ) const { return m_pTacticalInformations; }
	ILINE bool								IsLoaded(){return m_isLoaded;}

	ILINE CAlienHudGameEffect* GetAlienHudGameEffect( void ) const { return m_pAlienHudGameEffect; }
	SC_API void AddLeftHudPlaneToAlienHudGameEffect(CHUDAsset_CgfFlash* pAsset);
	SC_API void AddRightHudPlaneToAlienHudGameEffect(CHUDAsset_CgfFlash* pAsset);

	void                      RegisterElementsDrawn( TBitfield drawnElements );

	
	//////////////////////////////////////////////////////////////////////////

	void GetMemoryUsage(ICrySizer *pSizer) const;

private:
	void											SetHudShowing(const bool bShow);
	void											ResetCutSceneStatus();
	void											InitializeAlienHudEffect();

public : // Data members
	SC_API static IHUDAsset*					s_pHUDAssetNULL;

private : // Data members

	CHUDSilhouettes*					m_pSilhouettes;
	CHUDFaderObject*          m_pHUDFader;

	Vec2											m_overscanBorders;
	Vec2i                     m_canvasSize;
	TSizeInfoRegistrations    m_sizeObjects;

	TBitfield                 m_lastElementsDrawn;
	TBitfield                 m_elementsDrawn;

	CHUDEventTranslator*			m_pEventTranslator;
	ITweakMenuController*			m_pTweakMenuController;
	CHUDObjectManager*        m_objectManager;
	CHUDStateManager*         m_stateManager;
	CUIElementManager*        m_elementManager;
	ScreenLayoutManager*      m_layoutManager;
	C2DRenderUtils*           m_p2DRenderUtils;
	SafeAreaRenderer*         m_safeAreas;
	CHUDCVars*								m_pHUDCVars;
	CHUDSubtitles*						m_pSubtitles;
	CHUDTacticalInformations* m_pTacticalInformations;

	CAlienHudGameEffect*				m_pAlienHudGameEffect;
	SAlienHudGameEffectParams*	m_pAlienHudGameEffectParams;

	bool											m_isLoaded;
	bool											m_isCutScenePlaying;
	bool											m_isCutSceneSkippable;
	bool											m_isCantJoinDisplaying;
	bool											m_isCinematicScanningPlaying;
	bool											m_isCustomHUDHide; // Set by game logic (i.e. flow nodes)
	bool											m_bHUD2DDynamicallyUnloaded;
	bool											m_bHUD3DDynamicallyUnloaded;
};

#endif

