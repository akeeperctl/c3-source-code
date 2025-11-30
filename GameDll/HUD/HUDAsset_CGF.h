#ifndef __HUDASSET_CGFFLASHASSET_H__
#define __HUDASSET_CGFFLASHASSET_H__

#include "HUDAsset.h"
#include "HUDEventDispatcher.h"


//////////////////////////////////////////////////////////////////////////

#define AEHUDPositionList(f)   \
	f(eHUDPosition_center_front) \
	f(eHUDPosition_center_back)  \
	f(eHUDPosition_left_front)   \
	f(eHUDPosition_left_back)    \
	f(eHUDPosition_right_front)  \
	f(eHUDPosition_right_back)   \

AUTOENUM_BUILDENUMWITHTYPE_WITHINVALID_WITHNUM(EHUDPosition, AEHUDPositionList, eHUDPosition_Invalid, eHUDPosition_NumPositions);

//////////////////////////////////////////////////////////////////////////

class CHUDAsset_CgfFlash : public CFlashAsset
{
private :
	CHUDAsset_CgfFlash(IFlashPlayer* pPlayer){};
public:

	SC_API CHUDAsset_CgfFlash();
	SC_API void Init(const char* cgfSpawnName, const char* cgfFilePath, const XmlNodeRef asset);

	virtual void SetVisible( const bool show, const bool force = false );

	ILINE EntityId GetEntityId() const { return m_entityId; }

	void SetPosScaleRightOffset(const float fPosScaleRightOffset) { m_fPosScaleRightOffset = fPosScaleRightOffset; }
	float GetPosScaleRightOffset() const { return m_fPosScaleRightOffset; }
	void SetPosScaleUpOffset(const float fPosScaleUpOffset) { m_fPosScaleUpOffset = fPosScaleUpOffset; }
	float GetPosScaleUpOffset() const { return m_fPosScaleUpOffset; }
	EHUDPosition GetHUDPosition() const { return m_position; }
private :
	virtual ~CHUDAsset_CgfFlash();

	//CFlashAsset
	virtual void PreDelete();
	virtual void SetPath(const string& path);
	virtual void SetEntityVisible(const bool show, const bool force = false);
	virtual bool GetVisible() const { return m_visible; }
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Draw() {};
	virtual bool LoadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag = false);
	virtual bool UnloadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag = false);
	virtual void ManagerAdvanceAndRender(const float deltaFTime, CHUDObjectManager* pObjectManager);
	virtual void Update(float frameTime) {};
#if ENABLE_HUD_EXTRA_DEBUG
	virtual void DebugDraw( void );
#endif //ENABLE_HUD_EXTRA_DEBUG
	//~CFlashAsset

	virtual void GetMemoryUsage(ICrySizer *pSizer ) const
	{
		pSizer->AddObject(this, sizeof(*this));
	}

	// View and position updating functions
	void          UpdateView(CActor* pActor, const CCamera *pCamera);
	void					UpdateView(CActor* pActor, const SViewParams *pViewParams);
	void					UpdateView(CActor* pActor, Vec3 viewPosition, const Quat& viewRotation, const float fov);
	void          SnapToCameraPosition();

private:
	void InitFlashObjects(IFlashPlayer* pPlayer, const char* szRootObjectPath);

#if ENABLE_HUD_EXTRA_DEBUG
	string m_cgfSpawnName;
	string m_cgfFilePath;
	Vec3	 m_prevViewPos;
#endif //ENABLE_HUD_EXTRA_DEBUG

	string								m_flashpath;

	IFlashVariableObject* m_mainObject;

	EntityId              m_entityId;
	EHUDPosition          m_position;

	float                 m_offset3D;
	float									m_fPosScaleRightOffset; // To control X pos per plane
	float									m_fPosScaleUpOffset; // To control Y pos per plane

	int                   m_frameLastUpdate;

	bool                  m_snapToCameraPosition;
	bool                  m_visible;
	bool									m_noFlashObjectPath;
};


#endif // __HUDASSET_CGFFLASHASSET_H__
