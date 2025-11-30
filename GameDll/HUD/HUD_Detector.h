//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2001.
// -------------------------------------------------------------------------
//  File Name        : HUD_Detector.h
//  Author           : Jan Neugebauer
//  Description      : Shows grenade icons on screen
//  Notice           : /
//
///////////////////////////////////////////////////////////////////////////////
#ifndef __HUD_DETECTOR_H__
#define __HUD_DETECTOR_H__

#include "HUD/Objects/HUDObject.h"
#include <CryFixedArray.h>
#include "NanoSuitDefs.h"

//-----------------------------------------------------------------------------------------------------

class CHUD_Detector : public CHUDObject
{
public:

	struct SDetection
	{
		explicit SDetection(const EntityId id, const float range, const bool isLocalActorsExplosive)
			: m_id(id)
			, m_range(range)
			, m_timeSinceSpawn(0.0f)
			, m_distance(0.0f)
			, m_pEntity(NULL)
			, m_delayed(false)
			, m_isLocalActorsExplosive(isLocalActorsExplosive)
		{

		}

		bool operator ==( const SDetection& compare ) const
		{
			return fabs(m_distance - compare.m_distance) < FLT_EPSILON;
		}

		bool operator <( const SDetection& compare ) const
		{
			return (compare.m_distance - m_distance) > FLT_EPSILON;
		}

		bool UpdateAndTestShouldRender(const float dtFTime);

		float			m_distance;
		float			m_range;
		float     m_timeSinceSpawn;
		EntityId	m_id;
		IEntity*	m_pEntity;	//retrieved every frame to save GetEntity calls
		bool			m_delayed;
		bool      m_isLocalActorsExplosive;
	};

	struct SDetectorIcon
	{
		SDetectorIcon()
			: m_object(NULL)
			, m_distanceTextCont(NULL)
			, m_distanceText(NULL)
			, m_weaponIconLoader(NULL)
			, m_weaponIcons(NULL)
			, m_nearIcon(NULL)
			, m_posX(0.0f)
			, m_posY(0.0f)
			, m_size(1.0f)
			, m_distance(-1.0f) // init to -1.0f to force first update.
			, m_alpha(100.f)
			, m_targetAlpha(100.f)
			, m_visible(false)
			, m_rotationDegs(0.0f)
		{

		}
	
		IFlashVariableObject*		m_object;
		IFlashVariableObject*		m_distanceTextCont;
		IFlashVariableObject*		m_distanceText;
		IFlashVariableObject*		m_weaponIconLoader;
		IFlashVariableObject*		m_weaponIcons;
		IFlashVariableObject*		m_nearIcon;
		int                     m_classNameHash;
		float										m_posX;
		float										m_posY;
		float										m_size;
		float										m_distance;
		float										m_alpha;
		float										m_targetAlpha;
		float										m_rotationDegs;
		bool										m_visible;
	};

	CHUD_Detector();
	virtual ~CHUD_Detector();

	// CHUDObject
	virtual void Update (float frameTime);
	virtual void Init();
	virtual void PreDelete();
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

#if ENABLE_HUD_EXTRA_DEBUG
	static void CmdSetLookAtAsThreat(IConsoleCmdArgs *pArgs);
#endif //ENABLE_HUD_EXTRA_DEBUG

private:

	void OnExplosiveSpawned(const EntityId grenade, const float range, const int maxDamage, const bool isFriendlyExplosive, const bool isLocalActorsExplosive);
	void OnExplosiveDetonationDelayed(const EntityId grenadeId);
	void CalculateThreatScreenPosMP(const Vec3& threatWorldPos, ScreenLayoutManager* pScreenLayout,CHUDCVars* pCvars, float& x, float& y, float& degrees)const;

	const static int k_maxDetectionsSupported = 16;

	typedef std::vector<SDetection> TDetectedObjects;
	TDetectedObjects m_detected;

	const static int k_maxFlashIconsSupported = 4;

	SDetectorIcon m_icons[k_maxFlashIconsSupported];

	Vec3    m_camRight;          // camera's right vector
	Vec2    m_lookAlong2D;       // actor look-along vector in 2D plane
	Vec2		m_edge;
	Vec2		m_assetSize;
	Vec2		m_textOffset;

	float		m_xOffset;

	uint32 m_fraggrenade;

	bool		m_bUseTriangularIcons;
};

#endif

