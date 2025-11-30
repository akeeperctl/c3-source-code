#ifndef __IHUDASSET_H__
#define __IHUDASSET_H__

//////////////////////////////////////////////////////////////////////////

#include "HUD/HUDDefines.h" 

//////////////////////////////////////////////////////////////////////////
 
#define HUDASSET_STRLEN 64

//////////////////////////////////////////////////////////////////////////

struct SHUDSizeAndPositionInfo;
struct SFlashVarValue;
struct IFlashVariableObject;
class CHUDObjectManager;

//////////////////////////////////////////////////////////////////////////

struct IHUDAsset
{
	typedef CryFixedStringT<HUDASSET_STRLEN> THUDAssetStr;

	virtual ~IHUDAsset() {}

	virtual void	PreDelete() = 0;
	virtual void	SetPositionAndSize(const float x, const float y, const float sizeX, const float sizeY) = 0;
	virtual void	Update(float frameTime) = 0;
	virtual void	Draw( void ) = 0;
	virtual void	ManagerAdvanceAndRender(const float deltaFTime, CHUDObjectManager* pObjectManager) = 0;
	virtual void	SetVisible( const bool show, const bool force = false ) = 0;
	virtual bool	GetVisible() const = 0;
	virtual void	SetEntityVisible(const bool show, const bool force = false) = 0;

	virtual void	Invoke(const char* path, SFlashVarValue* pResult = 0) = 0;
	virtual void	Invoke(const char* path, int arg, SFlashVarValue* pResult = 0) = 0;
	virtual void	Invoke(const char* path, float arg, SFlashVarValue* pResult = 0) = 0;
	virtual void	Invoke(const char* path, bool arg, SFlashVarValue* pResult = 0) = 0;
	virtual void	Invoke(const char* path, const char* arg, SFlashVarValue* pResult = 0) = 0;
	virtual void	Invoke(const char* path, const wchar_t* arg, SFlashVarValue* pResult = 0) = 0;
	virtual void	Invoke(const char* path, const SFlashVarValue& arg, SFlashVarValue* pResult = 0) = 0;
	virtual void	Invoke(const char* path, SFlashVarValue* args,  unsigned int numArgs, SFlashVarValue* pResult = 0) = 0;

	virtual void	SetVariable(const char* path, int arg) = 0;
	virtual void	SetVariable(const char* path, float arg) = 0;
	virtual void	SetVariable(const char* path, bool arg) = 0;
	virtual void	SetVariable(const char* path, const char* arg) = 0;
	virtual void	SetVariable(const char* path, const wchar_t* arg) = 0;
	virtual void	SetVariable(const char* path, const SFlashVarValue& arg) = 0;

	virtual bool	GetVariable(const char* path, int& arg) const = 0;
	virtual bool	GetVariable(const char* path, float& arg) const = 0;
	virtual bool	GetVariable(const char* path, string& arg) const = 0;
	virtual bool	GetVariable(const char* path, SFlashVarValue& arg) const = 0;
	virtual bool	GetVariable(const char* path, IFlashVariableObject*& arg) const = 0;

	virtual void	SetVariableArrayDouble(const char* path, std::vector<double> *doubleArray) = 0;

	virtual IFlashPlayer*       GetFlashPlayer() = 0;
	virtual const IFlashPlayer* GetFlashPlayer() const = 0;

	virtual int		GetWidth() const = 0;
	virtual int		GetHeight() const = 0;

	virtual bool	IsLoaded() const = 0;
	virtual bool	IsLoadableOnDemand() const { return false; }
	virtual bool	LoadOnDemand(IFlashPlayer* pReplacementPlayer = NULL, const bool bForceWithoutFlag = false) { return false; };
	virtual bool	UnloadOnDemand(IFlashPlayer* pReplacementPlayer = NULL, const bool bForceWithoutFlag = false) { return false; };

	virtual void GetMemoryUsage(ICrySizer *pSizer ) const=0;

#if ENABLE_HUD_EXTRA_DEBUG
	virtual void  DebugDraw( void ) = 0;
#endif //ENABLE_HUD_EXTRA_DEBUG

#if ENABLE_HUD_TESTS
	virtual void                           SetName(const char* name) {m_name = name; }
	virtual const char*	                   GetName() const           { return m_name.c_str(); }
	virtual const SHUDSizeAndPositionInfo* GetInfo() const =0;

private :
	THUDAssetStr m_name;
#endif //ENABLE_HUD_TESTS

};

#endif // __IHUDASSET_H__
