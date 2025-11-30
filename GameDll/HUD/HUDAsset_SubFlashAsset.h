#ifndef __HUDASSET_SUBFLASHASSET_H__
#define __HUDASSET_SUBFLASHASSET_H__

#include "HUD/HUDAsset.h"


class CHUDAsset_SubFlash : public CFlashAsset
{
public:

	SC_API CHUDAsset_SubFlash(IFlashPlayer* pPlayer, const char* rootObjectPath);
	virtual ~CHUDAsset_SubFlash();

	//CFlashAsset
	virtual void PreDelete();
	virtual void SetVisible( const bool show, const bool force = false );
	virtual bool GetVisible() const { return m_visible; }

	// the source HUDAsset should control all of these :
	virtual void SetPath( const string& path ){}
	virtual void Update( float frameTime ){}
	virtual void Draw(){}
	virtual bool LoadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag = false);
	virtual bool UnloadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag = false);
#if ENABLE_HUD_EXTRA_DEBUG
	virtual void  DebugDraw( void );
#endif //ENABLE_HUD_EXTRA_DEBUG
	//~CFlashAsset

	virtual void GetMemoryUsage(ICrySizer *pSizer ) const
	{
		pSizer->AddObject(this, sizeof(*this));
	}

private:
	void InitFlashObjects(IFlashPlayer* pPlayer, const char* szRootObjectPath);

#if ENABLE_HUD_EXTRA_DEBUG
	string       m_flashFilePath;
#endif //ENABLE_HUD_EXTRA_DEBUG
	string								m_flashObjectPath;
	IFlashVariableObject* m_voRoot;
	bool                  m_visible;

};

#endif // __HUDASSET_SUBFLASHASSET_H__
