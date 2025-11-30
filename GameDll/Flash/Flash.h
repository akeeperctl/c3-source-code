#ifndef __FLASH_H__
#define __FLASH_H__

#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEndTypes.h"

//////////////////////////////////////////////////////////////////////////

class CFlashPlayerNull : public IFlashPlayer
{

public:

	virtual void AddRef() {}
	virtual void Release() {}

	// Summary:
	//	 Initialization.
	virtual bool Load(const char* pFilePath, unsigned int options = DEFAULT, unsigned int cat = eCat_Default) {return true; }
	virtual void SetBackgroundColor(const ColorB& color) {}
	virtual void SetBackgroundAlpha(float alpha) {}
	virtual float GetBackgroundAlpha() const { return 1.0f; }
	virtual void SetViewport(int x0, int y0, int width, int height, float aspectRatio = 1.0f) {}
	virtual void GetViewport(int& x0, int& y0, int& width, int& height, float& aspectRatio) const {}
	virtual void SetViewScaleMode(EScaleModeType scaleMode) {}
	virtual EScaleModeType GetViewScaleMode() const { return eSM_NoScale; }
	virtual void SetViewAlignment(EAlignType viewAlignment) {}
	virtual EAlignType GetViewAlignment() const { return eAT_Center; }
	virtual void SetScissorRect(int x0, int y0, int width, int height) {}
	virtual void GetScissorRect(int& x0, int& y0, int& width, int& height) const {}
	virtual void Advance(float deltaTime) {}
	virtual void Render(bool stereo = false) {}
	virtual size_t RenderRecordLockless() { return 0; }
	virtual void RenderPlaybackLockless(bool stereo = false, bool finalPlayback = true) {}
	virtual void SetCompositingDepth(float depth) {}
	virtual void StereoEnforceFixedProjectionDepth(bool enforce) {}
	virtual void StereoSetCustomMaxParallax(float maxParallax = -1.0f) {}
	virtual void AvoidStencilClear(bool avoid) {}
	virtual void EnableMaskedRendering(bool enable) {}
	virtual void ExtendCanvasToViewport(bool extend) {}
	virtual void Restart() {}
	virtual bool IsPaused() const { return false; }
	virtual void Pause(bool pause) {}
	virtual void GotoFrame(unsigned int frameNumber) {}
	virtual bool GotoLabeledFrame(const char* pLabel, int offset = 0) { return true; }
	virtual unsigned int GetCurrentFrame() const { return 0; }
	virtual bool HasLooped() const { return false; }
	virtual void SetFSCommandHandler(IFSCommandHandler* pHandler, void* pUserData = 0) {}
	virtual void SetExternalInterfaceHandler(IExternalInterfaceHandler* pHandler, void* pUserData = 0){}
	virtual void SendCursorEvent(const SFlashCursorEvent& cursorEvent) {}
	virtual void SendKeyEvent(const SFlashKeyEvent& keyEvent) {}
	virtual void SendCharEvent(const SFlashCharEvent& charEvent) {}
	virtual void SetVisible(bool visible) {}
	virtual bool GetVisible() const {return false; }
	virtual bool SetVariable(const char* pPathToVar, const SFlashVarValue& value) {return true; }
	virtual bool SetVariable(const char* pPathToVar, const IFlashVariableObject* pVarObj) { return true; }
	virtual bool GetVariable(const char* pPathToVar, SFlashVarValue& value) const {return true; }
	virtual bool GetVariable(const char* pPathToVar, IFlashVariableObject*& pVarObj) const { pVarObj = 0; return true; }
	virtual bool IsAvailable(const char* pPathToVar) const {return true; }
	virtual bool SetVariableArray(EFlashVariableArrayType type, const char* pPathToVar, unsigned int index, const void* pData, unsigned int count) {return true; }
	virtual unsigned int GetVariableArraySize(const char* pPathToVar) const {return 0; }
	virtual bool GetVariableArray(EFlashVariableArrayType type, const char* pPathToVar, unsigned int index, void* pData, unsigned int count) const {return true; }
	virtual bool Invoke(const char* pMethodName, const SFlashVarValue* pArgs, unsigned int numArgs, SFlashVarValue* pResult = 0) {return true; }
	virtual bool CreateString(const char* pString, IFlashVariableObject*& pVarObj) { pVarObj = 0; return true; }
	virtual bool CreateStringW(const wchar_t* pString, IFlashVariableObject*& pVarObj) { pVarObj = 0; return true; }
	virtual bool CreateObject(const char* pClassName, const SFlashVarValue* pArgs, unsigned int numArgs, IFlashVariableObject*& pVarObj) { pVarObj = 0; return true; }
	virtual bool CreateArray(IFlashVariableObject*& pVarObj) { pVarObj = 0; return true; }
	virtual bool CreateFunction(IFlashVariableObject*& pFuncVarObj, IActionScriptFunction* pFunc, void* pUserData = 0) { pFuncVarObj = 0; return true; };
	virtual unsigned int GetFrameCount() const { return 0; }
	virtual float GetFrameRate() const { return 0; }
	virtual int GetWidth() const {return 100; }
	virtual int GetHeight() const {return 100; }
	virtual size_t GetMetadata(char* pBuff, unsigned int buffSize) const {return 0; }
	virtual const char* GetFilePath() const {return ""; }
	virtual void ResetDirtyFlags() {}
	virtual void ScreenToClient(int& x, int& y) const {}
	virtual void ClientToScreen(int& x, int& y) const {}
#if defined(ENABLE_DYNTEXSRC_PROFILING)
	virtual void LinkDynTextureSource(const struct IDynTextureSource* pDynTexSrc) {}
#endif

	CFlashPlayerNull() {}
	virtual ~CFlashPlayerNull() {}

};

//////////////////////////////////////////////////////////////////////////

class CFlash
{

private:

	typedef std::map<string,IFlashPlayerBootStrapper*> TFlashMovieViewMap;
	typedef std::map<EFrontEndPreloadGroup, TFlashMovieViewMap> TFlashMovieGroups;

public:
	
	static IFlashPlayer* CreateSafeFlashPlayerInstance()
	{
		IFlashPlayer* pPlayer = gEnv->pSystem->CreateFlashPlayerInstance();
		return pPlayer ? pPlayer : &s_flashPlayerNull;
	}

	static IFlashPlayer* CreateSafeFlashPlayerInstance(const char* path, unsigned int cat = IFlashPlayer::eCat_Default);

	static void SetCurrentPreloadGroup(const EFrontEndPreloadGroup preloadGroup) { s_currentPreloadGroup = preloadGroup; }
	static EFrontEndPreloadGroup GetCurrentPreloadGroup() { return s_currentPreloadGroup; }
	static void Preload(const char* path);
	static void ReloadAll();
	static void ReloadByGroup(const EFrontEndPreloadGroup preloadGroup);
	static void Reload(TFlashMovieViewMap& movieViews);
	static void UnloadAll();
	static void UnloadByGroup(const EFrontEndPreloadGroup preloadGroup);
	static void Unload(TFlashMovieViewMap& movieViews);
	static void Clear();
	static void ClearByGroup(const EFrontEndPreloadGroup preloadGroup);

	static bool IsNullPlayer(IFlashPlayer* pPlayer)
	{
		return pPlayer == &s_flashPlayerNull;
	}

	static IFlashPlayer* GetNullPlayer()
	{
		return &s_flashPlayerNull;
	}

private:

	static CFlashPlayerNull s_flashPlayerNull;
	static CFlash::TFlashMovieGroups s_movieGroups;
	static EFrontEndPreloadGroup s_currentPreloadGroup;

};

//////////////////////////////////////////////////////////////////////////

#endif

