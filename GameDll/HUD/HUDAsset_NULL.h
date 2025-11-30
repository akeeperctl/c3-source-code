#ifndef ___HUDASSETNULL___
#define ___HUDASSETNULL___

//////////////////////////////////////////////////////////////////////////

#include "HUD/IHUDAsset.h"

//////////////////////////////////////////////////////////////////////////

class CHUDAssetNull : public IHUDAsset
{

public:

	CHUDAssetNull() {}
	virtual ~CHUDAssetNull() {}

private : // nothing should call or inherit from this class directly

	virtual void	PreDelete() {};
	virtual void	SetPositionAndSize(const float x, const float y, const float sizeX, const float sizeY) {}
	virtual void	Update(float frameTime) {}
	virtual void	Draw() {}
	virtual void	ManagerAdvanceAndRender(const float deltaFTime, CHUDObjectManager* pObjectManager) {}
	virtual void	SetVisible( const bool show, const bool force = false ){};
	virtual void  SetEntityVisible(const bool show, const bool force = false){};
	virtual bool	GetVisible() const { return false; };

	virtual void	Invoke(const char* path, SFlashVarValue* pResult = 0) {}
	virtual void	Invoke(const char* path, int arg, SFlashVarValue* pResult = 0) {}
	virtual void	Invoke(const char* path, float arg, SFlashVarValue* pResult = 0) {}
	virtual void	Invoke(const char* path, bool arg, SFlashVarValue* pResult = 0) {}
	virtual void	Invoke(const char* path, const char* arg, SFlashVarValue* pResult = 0) {}
	virtual void	Invoke(const char* path, const wchar_t* arg, SFlashVarValue* pResult = 0) {}
	virtual void	Invoke(const char* path, const SFlashVarValue& arg, SFlashVarValue* pResult = 0) {}
	virtual void	Invoke(const char* path, SFlashVarValue* args,  unsigned int numArgs, SFlashVarValue* pResult = 0) {}

	virtual void	SetVariable(const char* path, int arg) {}
	virtual void	SetVariable(const char* path, float arg) {}
	virtual void	SetVariable(const char* path, bool arg) {}
	virtual void	SetVariable(const char* path, const char* arg) {}
	virtual void	SetVariable(const char* path, const wchar_t* arg) {};
	virtual void	SetVariable(const char* path, const SFlashVarValue& arg) {}

	virtual bool	GetVariable(const char* path, int& arg) const { return true; }
	virtual bool	GetVariable(const char* path, float& arg) const { return true; }
	virtual bool	GetVariable(const char* path, string& arg) const { return true; }
	virtual bool	GetVariable(const char* path, SFlashVarValue& arg) const { return true; }
	virtual bool	GetVariable(const char* path, IFlashVariableObject*& arg) const { arg = FlashUtils::GetNullFlashVariableObject(); return true; };

	virtual void	SetVariableArrayDouble(const char* path, std::vector<double> *doubleArray) {}

	virtual bool	IsLoaded() const { return false; }
	virtual bool	IsLoadableOnDemand() const { return false; }
	virtual bool	LoadOnDemand(IFlashPlayer* pReplacementPlayer = NULL, const bool bForceWithoutFlag = false) { return false; };
	virtual bool	UnloadOnDemand(IFlashPlayer* pReplacementPlayer = NULL, const bool bForceWithoutFlag = false) { return false; };

	virtual IFlashPlayer* GetFlashPlayer() { return CFlash::GetNullPlayer(); }
	virtual const IFlashPlayer* GetFlashPlayer() const { return CFlash::GetNullPlayer(); }

	virtual int		GetWidth() const { return 100; }
	virtual int		GetHeight() const { return 100; }

	virtual void GetMemoryUsage(ICrySizer *pSizer ) const
	{
		pSizer->AddObject(this, sizeof(*this));
	}

#if ENABLE_HUD_EXTRA_DEBUG
	virtual void  DebugDraw( void );
#endif //ENABLE_HUD_EXTRA_DEBUG

#if ENABLE_HUD_TESTS
	virtual const SHUDSizeAndPositionInfo* GetInfo() const { return NULL; }
#endif // ENABLE_HUD_TESTS

};

#endif //___HUDASSETNULL___
