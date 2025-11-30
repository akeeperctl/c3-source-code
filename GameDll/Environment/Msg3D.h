/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------

Description: 3D msg which can handle input parsing

-------------------------------------------------------------------------
History:
- 09:07:2012: Created by Dean Claassen

*************************************************************************/

#pragma once

#ifndef _MSG3D_H_
#define _MSG3D_H_

#include <IGameObject.h>
#include "../State.h"
#include <IFlashPlayer.h>
#include "FrontEnd/FlashFrontEndTypes.h"

//////////////////////////////////////////////////////////////////////////
/// FSM defines

enum EMsg3DStates
{
	eMsg3DState_Behavior = STATE_FIRST,
};

enum EMsg3DBehaviorEvent
{
	STATE_EVENT_MSG3D_HIDE = STATE_EVENT_CUSTOM,
	STATE_EVENT_MSG3D_UNHIDE,
	STATE_EVENT_MSG3D_UPDATEMSG,
	STATE_EVENT_MSG3D_RESET,
	STATE_EVENT_MSG3D_UPDATE,
	STATE_EVENT_MSG3D_STARTSHOWING,
	STATE_EVENT_MSG3D_STOPSHOWING,
};

struct SMsg3DResetEvent
	: public SStateEvent
{
	SMsg3DResetEvent( const bool bEnteringGameMode )
		: SStateEvent( STATE_EVENT_MSG3D_RESET )
	{
		AddData( bEnteringGameMode );
	}

	bool IsEnteringGameMode() const { return GetData( 0 ).GetBool(); }
};

struct SMsg3DUpdateEvent
	: public SStateEvent
{
	SMsg3DUpdateEvent( const SEntityUpdateContext& ctx )
		: SStateEvent( STATE_EVENT_MSG3D_UPDATE )
	{
		AddData( (void*)&ctx );
	}

	const SEntityUpdateContext& GetUpdateContext() const { return *((const SEntityUpdateContext*)GetData( 0 ).GetPtr()); }
};

//////////////////////////////////////////////////////////////////////////
/// MSG3D

class CMsg3D : public CGameObjectExtensionHelper<CMsg3D, IGameObjectExtension>, public IFrontEndControlSchemeListener
{
	friend class CMsg3DBehavior;

public:
	CMsg3D();
	virtual ~CMsg3D();

	// IGameObjectExtension
	virtual bool Init( IGameObject * pGameObject );
	virtual void InitClient( int channelId ) {};
	virtual void PostInit( IGameObject * pGameObject );
	virtual void PostInitClient( int channelId ) {};
	virtual bool ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params );
	virtual void PostReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params ) {}
	virtual bool GetEntityPoolSignature( TSerialize signature );
	virtual void Release();
	virtual void FullSerialize( TSerialize ser );
	virtual bool NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags ) { return false; };
	virtual void PostSerialize() {};
	virtual void SerializeSpawnInfo( TSerialize ser ) {}
	virtual ISerializableInfoPtr GetSpawnInfo() {return 0;}
	virtual void Update( SEntityUpdateContext& ctx, int slot );
	virtual void HandleEvent( const SGameObjectEvent& gameObjectEvent );
	virtual void ProcessEvent( SEntityEvent& entityEvent );
	virtual void SetChannelId( uint16 id ) {};
	virtual void SetAuthority( bool auth ) {};
	virtual void PostUpdate( float frameTime ) { CRY_ASSERT(false); }
	virtual void PostRemoteSpawn() {};
	virtual void GetMemoryUsage( ICrySizer *pSizer ) const;
	// ~IGameObjectExtension

	// IFrontEndControlSchemeListener
	virtual bool OnControlSchemeChanged( const EControlScheme controlScheme );
	// ~IFrontEndControlSchemeListener

private:
	DECLARE_STATE_MACHINE( CMsg3D, Behavior );

	void Reset( const bool bEnteringGameMode );
	void UpdateMsg( const char* szMsg );
	void EnableUpdate( const bool bUpdate );
	void ActivateOutputPortBool( const char* szPortName );

	void SetupEntity();
	void DrawSlot( const int iSlot, const bool bEnable );
	void SwitchSlot( const int iSlot );
	IMaterial* CreateClonedMaterial(  IMaterial* pMaterial  );
	bool SetupFlash();
	bool SetupFlashFromMaterial( IMaterial* pMaterial );
	void UpdateFlashVisibility( const bool bVisible );
	void DeinitFlashResources();

	void ChangeMaterial( const int iSlot, IMaterial* pMaterial );
	void ChangeMaterial( const int iSlot, const char* szMaterial );
	void ReplaceAnimatedMaterial( IMaterial* pOriginalMaterial, IMaterial* pAnimatedMaterial );

	TInteractiveMsgLocalizedStr					m_msgLocalized;
	TInteractiveMsgStr									m_msg;
	SInteractiveMsgSpecialParseKeyData	m_specialParseKeyData;
	SInteractiveMsgFlashObjects					m_msgObjects;
	_smart_ptr<IMaterial>								m_pOriginalAnimatedMaterial;
	_smart_ptr<IMaterial>								m_pActualAnimatedMaterial;
	IFlashPlayer*												m_pFlashPlayer;
	IFlashVariableObject*								m_pFlashObjectRoot;
	Vec3																m_vAreaTriggerBox;
	float																m_fShowDuration;
	float																m_fFadeInTime;
	float																m_fFadeOutTime;
	float																m_fTypeWriterTime;
	int																	m_iCurrentVisibleSlot;
	bool																m_bEntityVisible;
	bool																m_bAlwaysFacing;
	bool																m_bStartShowing;
	bool																m_bUseTypeWriterEffect;
	bool																m_bUseAreaTrigger;
};

#endif //_MSG3D_H_