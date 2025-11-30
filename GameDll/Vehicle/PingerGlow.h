/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Implements a glow for the C3MP Pinger vehicle

-------------------------------------------------------------------------
History:
- Created by Rich Semmens based on code by Jon Bunner

*************************************************************************/
#ifndef __VEHICLEPINGERGLOW_H__
#define __VEHICLEPINGERGLOW_H__

#include "IVehicleSystem.h"

#define EGCList(f) \
	f(eGC_Damage)\
	f(eGC_Neutral)\
	f(eGC_Enemy)\
	f(eGC_Friend)\

AUTOENUM_BUILDENUMWITHTYPE_WITHNUM(EGlowColour, EGCList, eGC_NUM);


class CGlowMaterial
{
	struct SSubGlow
	{
		SSubGlow()
			: m_colDelta(0.f)
			, m_colChangeTime(0.f)
			, m_intensityScalar(1.f)
		{}

		void Init(const CVehicleParams& xmlNode);
		void Update( const EGlowColour col, const float intensity, const float damageMultiplier, const float frameTime, IMaterial* pClone, const char* pGlowName );
		void ApplyColour(const ColorF& colour, IMaterial* pClone, const char* pGlowName );

		std::vector<int> m_subMaterialIndices;
		ColorF m_colours[eGC_NUM];
		ColorF m_smoothCol;
		ColorF m_colDelta;
		float m_colChangeTime;
		float m_intensityScalar;
	};

public:
	CGlowMaterial()
		: m_pCloneMaterial(NULL)
		, m_targetCol(eGC_Neutral)
	{}
	
	void Init( const CVehicleParams& xmlNode, IEntity& entity);
	void Update( float intensity, const float damageMultiplier, const float frameTime );
	ILINE void SetTargetCol( const EGlowColour colour ) {	m_targetCol = colour; }

protected:
	void InitCloneMaterial(IEntity& entity);

private:
	typedef std::vector<SSubGlow> TSubGlowsVec;
	TSubGlowsVec m_subGlows;
	std::vector<uint32> m_attachments;
	CryFixedStringT<32> m_glowParamName;
	CryFixedStringT<64> m_materialName;
	IMaterial* m_pCloneMaterial;
	EGlowColour m_targetCol;
};

class CVehiclePingerGlow
	: public IVehicleAction
{
	IMPLEMENT_VEHICLEOBJECT;

public:
	CVehiclePingerGlow();
	virtual ~CVehiclePingerGlow();

	virtual bool Init(IVehicle* pVehicle, const CVehicleParams& table);
	virtual void Reset();
	virtual void Release();

	virtual void OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params);
	virtual int OnEvent(int eventType, SVehicleEventParams& eventParams) { return 0; }

	// IVehicleObject
	virtual void Serialize(TSerialize ser, EEntityAspects aspects);
	virtual void Update(const float deltaTime);
	// ~IVehicleObject

protected:
	ILINE void AddDamage ( const float amount ) { m_damageIntensity = clamp_tpl(m_damageIntensity+(amount*m_damageApplyScale), 0.f, 1.f); }
	void SetDesiredGlowColour(const EGlowColour col);

	static float GenerateHearbeat( float phase, const float base, const float low, const float high );

	float UpdateBeat(float damageRatio, float frameTime);
	float UpdateDeath(float frameTime);
	float UpdateFlicker(float frameTime);

	typedef std::vector<CGlowMaterial> TGlowMaterialsVec;
	TGlowMaterialsVec m_glowMaterials;
	IVehicle*		m_pVehicle;

	float				m_healthyBeatsPerSecond;
	float				m_deadBeatsPerSecond;
	float				m_invDeathFadeTime;
	float				m_deathTimer;
	float				m_beatTimer;
	float				m_flickerTimer;
	float				m_damageDissipateTime;
	float				m_damageIntensity;
	float				m_damageIntensityRate;
	float				m_damageApplyScale;
	
	uint8				m_isDead:1;
	uint8				m_empActive:1;
};

#endif //__VEHICLEPINGERGLOW_H__
