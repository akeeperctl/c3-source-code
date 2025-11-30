#ifndef __HUDASSET_H__
#define __HUDASSET_H__

//////////////////////////////////////////////////////////////////////////

#include "HUD/IHUDAsset.h"
#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/ScreenLayoutManager.h"

#include "IFlashPlayer.h"
#include "Flash/Flash.h"

//////////////////////////////////////////////////////////////////////////

struct SHUDSizeAndPositionInfo
{
public:

	SHUDSizeAndPositionInfo();
	~SHUDSizeAndPositionInfo();

	void Init(const XmlNodeRef asset, ScreenLayoutManager* pScreenLayout);
	void SetPositionAndSize(float x, float y, float sizeX, float sizeY);
	void SetAssetSize(int width, int height);

	void Recalculate();

	void CalculateSize();
	void CalculatePosition();

	void DebugDraw( const char* label );

	void SetCanvasSize(int width, int height);

public :

	int x;
	int y;
	int w;
	int h;

private :

	Vec2 m_canvasSize;
	Vec2 m_assetSize;

	Vec2 m_size;

	Vec2 m_relPos;

	Vec2i m_pivotAlignment;

	ScreenLayoutManager* m_screenLayout;
	ScreenLayoutStates   m_layoutFlags;

};


//////////////////////////////////////////////////////////////////////////

// A 2D Assets which is entirely controlled by it's containing HUDObject
class CFlashAsset : public IHUDAsset, public IHUDEventListener
{

public:

	SC_API CFlashAsset();
	CFlashAsset(IFlashPlayer* pPlayer);

	SC_API void 	Init(const char* path, const XmlNodeRef asset, ScreenLayoutManager* pScreenLayout);
	
	// visibility has no meaning for 2D Flash assets, the 2D [source] container will always be visible. 
	// only CGF and SubGFx assets will have any meaning re visibility.
	virtual void	SetVisible( const bool show, const bool force = false ) {};
	virtual bool	GetVisible() const { return true; };  

	virtual void	Invoke(const char* path, SFlashVarValue* pResult = 0);
	virtual void	Invoke(const char* path, int arg, SFlashVarValue* pResult = 0);
	virtual void	Invoke(const char* path, float arg, SFlashVarValue* pResult = 0);
	virtual void	Invoke(const char* path, bool arg, SFlashVarValue* pResult = 0);
	virtual void	Invoke(const char* path, const char* arg, SFlashVarValue* pResult = 0);
	virtual void	Invoke(const char* path, const wchar_t* arg, SFlashVarValue* pResult = 0);
	virtual void	Invoke(const char* path, const SFlashVarValue& arg, SFlashVarValue* pResult = 0);
	virtual void	Invoke(const char* path, SFlashVarValue* args,  unsigned int numArgs, SFlashVarValue* pResult = 0);

	virtual void	SetVariable(const char* path, int arg);
	virtual void	SetVariable(const char* path, float arg);
	virtual void	SetVariable(const char* path, bool arg);
	virtual void	SetVariable(const char* path, const char* arg);
	virtual void	SetVariable(const char* path, const wchar_t* arg);
	virtual void	SetVariable(const char* path, const SFlashVarValue& arg);

	virtual bool	GetVariable(const char* path, int& arg) const;
	virtual bool	GetVariable(const char* path, float& arg) const;
	virtual bool	GetVariable(const char* path, string& arg) const;
	virtual bool	GetVariable(const char* path, SFlashVarValue& arg) const;
	virtual bool	GetVariable(const char* path, IFlashVariableObject*& arg) const;

	virtual void	SetVariableArrayDouble(const char* path, std::vector<double> *doubleArray);

	virtual bool	IsLoaded() const { return m_loaded; }
	virtual bool	IsLoadableOnDemand() const { return !m_pathForLoadOnDemand.empty(); }
	virtual bool	LoadOnDemand(IFlashPlayer* pReplacementPlayer = NULL, const bool bForceWithoutFlag = false);
	virtual bool	UnloadOnDemand(IFlashPlayer* pReplacementPlayer = NULL, const bool bForceWithoutFlag = false);

protected :
 
	virtual ~CFlashAsset();

	virtual void	PreDelete();

	virtual void	SetPositionAndSize(const float x, const float y, const float sizeX, const float sizeY);
	virtual void	Update(float frameTime); // aka Advance() for 2D assets, should delete.
	virtual void	Draw();  // In 2D does the RenderRecord() and RenderPlayback(), should do nothing in 3D/Subgfx Assets.
	
	// Control 
	virtual void	ManagerAdvanceAndRender(const float deltaFTime, CHUDObjectManager* pObjectManager){ };
		
	virtual void	SetEntityVisible( const bool show, const bool force = false ){}; // only for 3D assets.

	virtual IFlashPlayer* GetFlashPlayer() { return m_pPlayer; }
	virtual const IFlashPlayer* GetFlashPlayer() const { return m_pPlayer; }

	virtual int		GetWidth() const;
	virtual int		GetHeight() const;

	//IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~IHUDEventListener

	virtual void GetMemoryUsage(ICrySizer *pSizer ) const
	{
		pSizer->AddObject(this, sizeof(*this));
	}

	void OnPostInitFlashPlayer();

#if ENABLE_HUD_EXTRA_DEBUG
	virtual void  DebugDraw( void );
#endif //ENABLE_HUD_EXTRA_DEBUG

#if ENABLE_HUD_TESTS
	virtual const SHUDSizeAndPositionInfo* GetInfo() const { return &m_info; }
#endif // ENABLE_HUD_TESTS

private :
	void SetPath(const char* path);
	IFlashPlayer::ECategory GetLoadOnDemandMemoryTypeFromStr(const char* szTypeStr);

protected:
	void SetLoaded(const bool bLoaded) { m_loaded = bLoaded; };

	SHUDSizeAndPositionInfo m_info;
	string m_pathForLoadOnDemand;
	IFlashPlayer* m_pPlayer;
	IFlashPlayer::ECategory m_loadOnDemandMemoryType;
	bool m_loaded;
};


//////////////////////////////////////////////////////////////////////////

#endif

