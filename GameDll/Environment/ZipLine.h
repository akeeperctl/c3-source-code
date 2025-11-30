/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Player usable Zip line

-------------------------------------------------------------------------
History:
- 25:01:2012   Created by Benito Gangoso Rodriguez

*************************************************************************/

#pragma once

#ifndef _ZIP_LINE_H_
#define _ZIP_LINE_H_

#include <IGameObject.h>
#include "Utility/Splines.h"

class CZipLine : public CGameObjectExtensionHelper<CZipLine, IGameObjectExtension>
{
	struct ZipLineProperties
	{
		ZipLineProperties(const IEntity& entity);

		Vec3  line_splineControl;
		float	line_Thickness;
		float line_TextureTileU;
		float line_TextureTileV;
		bool  line_Render;

		Vec3  usableArea_Size;
		Vec3  usableArea_Offset;
		float usableArea_StartOffset;
		float usableArea_EndOffset;

		bool  animation_StopAtEnd;
		bool  animation_ManualExit;

	private:
		ZipLineProperties();
	};

public:

	CZipLine();
	virtual ~CZipLine();

	// IGameObjectExtension
	virtual bool Init( IGameObject * pGameObject );
	virtual void InitClient( int channelId ) {};
	virtual void PostInit( IGameObject * pGameObject );
	virtual void PostInitClient( int channelId ) {};
	virtual bool ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params );
	virtual void PostReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params ) {}
	virtual bool GetEntityPoolSignature( TSerialize signature );
	virtual void Release();
	virtual void FullSerialize( TSerialize ser ) {};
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

private:

	void SetupZipLine();
	
	bool GetLineSegment( Vec3* pStart, Vec3* pEnd ) const;

	ILINE IEntityTriggerProxy* GetTriggerProxy() const;
	ILINE IRopeRenderNode* GetRopeRenderNode() const;

	void  Activate();
	void  Deactivate();
	ILINE bool IsActive() const { return m_active; }
	ILINE bool IsUserInside() const { return (m_userId != 0); }

	CZipLineSpline	m_spline;

	EntityId  m_userId;
	bool      m_active;
	bool			m_manualExitEnabled;
	bool			m_stopAtEndEnabled;

	static const int DEBUG_UPDDATE_SLOT = 0;
};

#endif //_ZIP_LINE_H_