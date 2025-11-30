#ifndef ___HUDOBJECTMANAGER_H___
#define ___HUDOBJECTMANAGER_H___

#include <TypeLibrary.h>

struct IHUDObject;
struct IHUDAsset;
class CHUDObjectFactory;

class CHUDObjectManager : public ISoftCodeListener
{
	friend struct SHUDHUDObjectsAutoComplete;
private : // Typedefs

	typedef std::map<CryFixedStringT<32>,IHUDObject*> THUDObjectNameMap;
	typedef std::vector<IHUDObject*> THUDObjectList ;
	typedef std::vector<IFlashPlayer*> TFlashPlayers;

public : // Interface

	CHUDObjectManager( );
	~CHUDObjectManager();

	//ISoftCodeListener
	virtual void InstanceReplaced(void* pOldInstance, void* pNewInstance);
	//~ISoftCodeListener

	void LoadObjectsFromFileList( char* xml_path );

	void InitObjects( void );

	void OnlyInitObjects( void );

	void UnloadObject( const IHUDObject* );

	void ClearObjects( void );

	void PreDeleteObjects( void );

	// TODO : Return an HUDObjectID instead.
	SC_API IHUDObject* FindObjectByName( const char* object_ref_name );

	SC_API const char* FindObjectName( const IHUDObject* ) const;

	IHUDObject* GetHUDObjectInstance(const char* className);

	const bool RequestFlashPlayerAdvance( IFlashPlayer* pPlayer );	// Objects can request an advance this frame in case they are not updated (i.e. might not be visible)
	void       ProcessRequestedFlashPlayerAdvances( const float frameTime );

	void       ResetFlashPlayersTickStatus();
	const bool FlashPlayerAlreadyRenderedThisFrame( IFlashPlayer* pPlayer );

	void Serialize( TSerialize ser );

	void GetMemoryUsage(ICrySizer *pSizer) const;

	void ForceObjectsVisible(const bool visible);

	void UnloadOnDemandAsset(IHUDObject* pObjectWithAsset, IHUDAsset* pAsset, const char* szAssetName);
	void LoadOnDemandAsset(IHUDObject* pObjectWithAsset, IHUDAsset* pAsset, const char* szAssetName);
	void UnloadOnDemand3DAssets(IFlashPlayer* pHud3DFlashPlayer, const char* szObjectName, const char* szAssetName);
	void LoadOnDemand3DAssets(IFlashPlayer* pHud3DFlashPlayer, const char* szObjectName, const char* szAssetName);

private :

	void LoadObject( const char* xml_path, const XmlNodeRef xml_bit, const char* whichAssetType );
	void LoadObjects( const char* xml_path, const XmlNodeRef hud_objects );
	XmlNodeRef LoadObjectsFile( const char* xml_path ) const;

	int  GetObjectsInNode( const XmlNodeRef hud_objects );

	const bool FlashPtrExistsInArray(const TFlashPlayers& testArray, IFlashPlayer* pPlayer );

#if !defined(_RELEASE)
	const THUDObjectNameMap* GetNameMap() const { return &m_objectsNameMap; }
#endif // !defined(_RELEASE)

private : // Data members
	CHUDObjectFactory* m_pObjectFactory;
	THUDObjectNameMap  m_objectsNameMap;
	THUDObjectList     m_objects;
	TFlashPlayers      m_playersRenderedThisFrame;
	TFlashPlayers      m_playersRequestingAdvanceThisFrame;

};

#endif //___HUDOBJECTMANAGER_H___
