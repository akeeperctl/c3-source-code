/************************************************************************/
/* HUD State management system for Crysis2, 2009									*/
/************************************************************************/

#ifndef __HUDSTATEMANAGER_H__
#define __HUDSTATEMANAGER_H__

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "GameRulesTypes.h"

//////////////////////////////////////////////////////////////////////////

struct IHUDState;
struct IHUDObject;
class CHUDObjectManager;
class CUIElementManager;

//////////////////////////////////////////////////////////////////////////

#define HUD_STATEMGR_GAMEMODEADDONS_LEN  2
#define HUD_STATEMGR_MODEADDONSET_OBJS_LEN  2
#define HUD_STATEMGR_GAMEMODEADDONS_TYPENAME_LEN  16

//////////////////////////////////////////////////////////////////////////

enum EHUDStateHiddenForGameVariantsFlags
{
	eHSVM_None          = NULL,
	eHSVM_Pro           = BIT(0),
	eHSVM_Vanilla       = BIT(1),
	eHSVM_Standard      = BIT(2),
};

//////////////////////////////////////////////////////////////////////////

struct SHUDModeAddonSet
{
public:
	void Init(const XmlNodeRef node, CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager, CHUDStateManager* pStateManager);
	void Update(float ftime);
	void Draw();
	void ManagerAdvanceAndRender(const float dftime, CHUDObjectManager* pObjectManager);
	void SetVisible(const bool show);

	void InstanceReplaced(void* pOldInstance, void* pNewInstance);
#if ENABLE_HUD_EXTRA_DEBUG
	void DebugDraw();
#endif //ENABLE_HUD_EXTRA_DEBUG
private:
	IHUDObject*  m_objs[HUD_STATEMGR_MODEADDONSET_OBJS_LEN];
	int  m_numObjs;
};

struct SHUDStateGameModeAddon
{
public:
	void Init(const XmlNodeRef node, CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager, CHUDStateManager* pStateManager);
	void Update(const EGameMode gameModeIdx, float ftime);
	void Draw(const EGameMode gameModeIdx);
	void ManagerAdvanceAndRender(const EGameMode gameModeIdx, const float dftime, CHUDObjectManager* pObjectManager);
	const char* GetTypeName() { return m_typeName; }
	void StateActivated(const EGameMode gameModeIdx, const bool active);

	void InstanceReplaced(void* pOldInstance, void* pNewInstance);
#if ENABLE_HUD_EXTRA_DEBUG
	void DebugDraw(const EGameMode gameModeIdx);
#endif //ENABLE_HUD_EXTRA_DEBUG
private:
	SHUDModeAddonSet  m_modeSets[eGM_NUM_GAMEMODES];
	char  m_typeName[HUD_STATEMGR_GAMEMODEADDONS_TYPENAME_LEN];
};

//////////////////////////////////////////////////////////////////////////

class CHUDStateManager
{
public : // Types

	typedef CryFixedStringT<32> TStateName;
	typedef std::map<TStateName, IHUDState*> TStates;

public : // Interface

	 CHUDStateManager(CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager);
	~CHUDStateManager();

	void InstanceReplaced(void* pOldInstance, void* pNewInstance);

	void LoadStatesFromFileList( char* xml_path );

	void LoadStates( const char* filename );

	void DeactivateAllStates( void );

	void ActivateState( const char* name );
	void ActivateState( const TStateName& name );
	void ProcessDefferedStateChange();

	void ClearStates( void );

	IHUDState* FindStateByName( const char* name );
	IHUDState* FindStateByName( const TStateName& name );
	const char* FindStateName( const IHUDState* pState ) const;

	SHUDStateGameModeAddon* FindGameModeAddonByTypeName(const char* typeName);

	const TStates*    GetStates( void ) const { return &m_hudStates; }
	IHUDState*        GetActiveState( void ){ return m_activeState; }
	const TStateName& GetActiveStateName( ) const { return m_requestedStateName; }

	SC_API EHUDStateHiddenForGameVariantsFlags GetGameVariantsHiddenForBitSet( const char* csvModes );
	EHUDStateHiddenForGameVariantsFlags GetHiddenGameVariantsIdFromString( const char* name );

#if ENABLE_HUD_EXTRA_DEBUG
	void PrintStateInfo( void ) const;
	void PrintStateObjectInfo( const IHUDState* pState ) const;
	void SetStateWithSingleObject( const char* objectName );
	void ClearDebugState();
#endif

	void GetMemoryUsage(ICrySizer *pSizer) const
	{	
		pSizer->AddObject(this, sizeof(*this));
		pSizer->AddContainer(m_hudStates);
	}

private:
	bool ShouldStorePreviousState(const TStateName& gotoStateName)const;

public : // Data members
	static IHUDState*  s_pHUDStateNULL;

private : // Data members
	SHUDStateGameModeAddon  m_gameModeAddons[HUD_STATEMGR_GAMEMODEADDONS_LEN];

	TStates    m_hudStates;
	TStateName m_requestedStateName;
	TStateName m_storedStateName; // var used to store a prev. hud state, in order to get back to an old hud state like for example going in and out a menu

	int        m_numGameModeAddons;

	IHUDState*         m_activeState;
	CHUDObjectManager* m_objectManager;
	CUIElementManager*  m_elementManager;
#if ENABLE_HUD_EXTRA_DEBUG
	IHUDState*         m_debugState;
#endif // ENABLE_HUD_EXTRA_DEBUG

	bool m_stateChangeRequested;
};


#endif // __HUDSTATEMANAGER_H__
