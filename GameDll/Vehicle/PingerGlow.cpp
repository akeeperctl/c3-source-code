/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Implements a glow for the C3MP Pinger vehicle

*************************************************************************/
#include "StdAfx.h"

#include "PingerGlow.h"
#include "PNoise3.h"
#include "GameRules.h"

static AUTOENUM_BUILDNAMEARRAY(s_glowColourNameArray, EGCList);

//------------------------------------------------------------------------
CVehiclePingerGlow::CVehiclePingerGlow()
	: m_pVehicle(NULL)
	, m_healthyBeatsPerSecond(1.66f)
	, m_deadBeatsPerSecond(0.91f)
	, m_invDeathFadeTime(0.2f)
	, m_deathTimer(0.f)
	, m_beatTimer(0.f)
	, m_flickerTimer(0.f)
	, m_damageDissipateTime(0.1f)
	, m_damageIntensity(0.f)
	, m_damageIntensityRate(0.f)
	, m_damageApplyScale(0.05f)
	, m_isDead(0)
	, m_empActive(0)
{
}

//------------------------------------------------------------------------
CVehiclePingerGlow::~CVehiclePingerGlow()
{
	m_pVehicle->UnregisterVehicleEventListener(this);
}

//------------------------------------------------------------------------
bool CVehiclePingerGlow::Init(IVehicle* pVehicle, const CVehicleParams& table)
{
	m_pVehicle = pVehicle;

	pVehicle->SetObjectUpdate(this, IVehicle::eVOU_Visible);

	pVehicle->RegisterVehicleEventListener(this, "PingerGlow");

	if(table.getAttr("deathFadeTime", m_invDeathFadeTime))
	{
		m_invDeathFadeTime = __fres(m_invDeathFadeTime);
	}

	if(table.getAttr("healthyBPM", m_healthyBeatsPerSecond))
	{
		m_healthyBeatsPerSecond /= 60.f;
	}
	if(table.getAttr("deadBPM", m_deadBeatsPerSecond))
	{
		m_deadBeatsPerSecond /= 60.f;
	}

	table.getAttr("damageDissipateTime", m_damageDissipateTime);
	float maxDamage = 0.f;
	if(table.getAttr("damageToMax", maxDamage))
	{
		m_damageApplyScale = maxDamage>0.f?__fres(maxDamage):0.f;
	}

	m_isDead = 0;
	m_empActive = 0;

	const int numGlows = table.getChildCount();
	m_glowMaterials.resize(numGlows);
	for(int i=0; i<numGlows; i++)
	{
		CGlowMaterial& glow = m_glowMaterials[i];
		glow.Init(table.getChild(i), *m_pVehicle->GetEntity());
	}
	
	return true;
}

//------------------------------------------------------------------------
void CVehiclePingerGlow::Reset()
{
	m_isDead = 0;
	m_empActive = 0;
}

//------------------------------------------------------------------------
void CVehiclePingerGlow::Release()
{
	delete this;
}

//------------------------------------------------------------------------
void CVehiclePingerGlow::OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params)
{
	switch(event)
	{
	case eVE_Damaged:
		{
			const float damage = params.fParam;
			AddDamage(damage);
		}
		break;
	case eVE_Destroyed:
		{
			m_isDead = 1;
			m_deathTimer = __fres(m_invDeathFadeTime);
		}
		break;
	//case eVE_ElectroMagneticPulse:
	//	{
	//		m_empActive = (!m_isDead && params.bParam);
	//	}
	//	break;
	case eVE_PassengerEnter:
		{
			CGameRules * pGameRules = g_pGame->GetGameRules();
			if(pGameRules->GetThreatRating(g_pGame->GetClientActorId(), params.entityId)==CGameRules::eHostile)
			{
				SetDesiredGlowColour(eGC_Enemy);
			}
			else
			{
				SetDesiredGlowColour(eGC_Friend);
			}
		}
		break;
	case eVE_PassengerExit:
	case eVE_SeatFreed:
		{
			const float fDamageRatio = m_pVehicle->GetDamageRatio();
			if(fDamageRatio<1.f)
			{
				SetDesiredGlowColour(eGC_Neutral);
			}
		}
		break;
	}
}

//------------------------------------------------------------------------
void CVehiclePingerGlow::Serialize(TSerialize ser, EEntityAspects aspects)
{

}

//------------------------------------------------------------------------
void CVehiclePingerGlow::Update(const float frameTime)
{
	const float damageRatio = m_pVehicle->GetDamageRatio();
	const float flickerScalar = m_empActive ? 1.f : damageRatio*damageRatio*damageRatio;

	const float deathIntensity = UpdateDeath(frameTime);
	const float flickerIntensity = flickerScalar * UpdateFlicker(frameTime) * deathIntensity;
	const float heartbeatIntensity = (1.f-flickerScalar) * UpdateBeat(damageRatio, frameTime) * deathIntensity;

	const float finalIntensity = flickerIntensity + heartbeatIntensity;

	// Update Glows.
	TGlowMaterialsVec::const_iterator end = m_glowMaterials.end();
	for(TGlowMaterialsVec::iterator it = m_glowMaterials.begin(); it!=end; ++it)
	{
		CGlowMaterial& glow = *it;
		glow.Update( finalIntensity, m_damageIntensity, frameTime );
	}

	// Reduce the damage glow.
	SmoothCD( m_damageIntensity, m_damageIntensityRate, frameTime, 0.f, m_damageDissipateTime );
}

//------------------------------------------------------------------------
float CVehiclePingerGlow::UpdateFlicker( float frameTime )
{
	// Generate Noise.
	m_flickerTimer += frameTime;
	float noise = gEnv->pSystem->GetNoiseGen()->Noise1D(100*m_flickerTimer);

	// Polarise the noise.
	static float threshold = 0.1f;
	return (float)__fsel(noise-threshold,1.f,0.f);
}

//------------------------------------------------------------------------
float CVehiclePingerGlow::UpdateBeat(float damageRatio, float frameTime)
{
	const float beatsPerSec = LERP(m_deadBeatsPerSecond, m_healthyBeatsPerSecond, damageRatio);

	m_beatTimer += (frameTime * beatsPerSec);
	m_beatTimer = (float)__fsel(m_beatTimer-1.0f, m_beatTimer-1.0f, m_beatTimer);

	static const float low = -0.5f;
	static const float mid = 0.7f;
	static const float high = 10.f;

	const float intensity = GenerateHearbeat( m_beatTimer, mid, low, high );
	return intensity;
}

//------------------------------------------------------------------------
float CVehiclePingerGlow::UpdateDeath(float frameTime)
{
	float intensityScalar = 1.0f;
	if(m_isDead)
	{
		m_deathTimer = (float)__fsel(m_deathTimer-frameTime,m_deathTimer-frameTime,0.f);
		intensityScalar = m_deathTimer*m_invDeathFadeTime;
	}
	return intensityScalar;
}

//------------------------------------------------------------------------
void CVehiclePingerGlow::SetDesiredGlowColour( const EGlowColour col )
{
	TGlowMaterialsVec::const_iterator end = m_glowMaterials.end();
	for(TGlowMaterialsVec::iterator it = m_glowMaterials.begin(); it!=end; ++it)
	{
		CGlowMaterial& glow = *it;
		glow.SetTargetCol(col);
	}
}

/*static*/ float CVehiclePingerGlow::GenerateHearbeat( float phaseTime, const float base, const float low, const float high )
{
	CRY_ASSERT( low<base );
	CRY_ASSERT( base<high );

#define ADDPEAK( res, startTime, endTime, peakHeight ) \
	float res = 0.0f; \
	{ \
		static const float peakTime = (endTime+startTime)*0.5f; \
		static const float halfDuration = (endTime-startTime)*0.5f; \
		static const float invHalfDuration = __fres(halfDuration); \
		const float peakDist = fabs_tpl(phaseTime-peakTime); \
		res = (float)__fsel(halfDuration-peakDist,(halfDuration-peakDist)*invHalfDuration*peakHeight,0.f); \
	}

	//           r
	//           /\
	//   __     /  \     ___
	//__/p \_  /    \  _/ t \___
	//       \/      \/
	//       q        s

	const float rHeight = (high-base);
	const float pHeight = 0.09f*rHeight;
	const float sDepth = (base-low)*__fres(high-base);
	const float qDepth = sDepth*0.45f;
	const float tHeight = 0.09f*rHeight;

	const float qrsInvTotal = __fres(qDepth + rHeight + sDepth);
	
	static const float qStart = 0.3f;
	static const float sEnd = 0.45f;

	const float qr = LERP(qStart,sEnd,qDepth*qrsInvTotal);
	const float rs = LERP(sEnd,qStart,sDepth*qrsInvTotal);

	ADDPEAK(p,0.1f,0.2f,pHeight);
	ADDPEAK(q,qStart,qr,-qDepth);
	ADDPEAK(r,qr,rs,rHeight);
	ADDPEAK(s,rs,sEnd,-sDepth);
	ADDPEAK(t,0.6f,0.84f,tHeight);

	return (p+q+r+s+t)+base;
}


DEFINE_VEHICLEOBJECT(CVehiclePingerGlow);


//////////////////////////////////////////////////////////////////////////

void CGlowMaterial::Init( const CVehicleParams& xmlNode, IEntity& entity )
{
	const char* pName;
	if(xmlNode.getAttr("glowParam",&pName))
	{
		m_glowParamName = pName;
	}
	if(xmlNode.getAttr("material",&pName))
	{
		m_materialName = pName;
	}

	Crc32Gen* pCrc = gEnv->pSystem->GetCrc32Gen();
	static const uint32 crcAttachment = pCrc->GetCRC32("Attachment");
	static const uint32 crcSubGlow = pCrc->GetCRC32("SubGlow");

	const int childCount = xmlNode.getChildCount();
	for(int i=0; i<childCount; i++)
	{
		CVehicleParams childNode = xmlNode.getChild(i);
		const uint32 crcTag = pCrc->GetCRC32(childNode.getTag());
		if(crcTag==crcSubGlow)
		{
			m_subGlows.push_back(SSubGlow());
			SSubGlow& subGlow = m_subGlows[m_subGlows.size()-1];
			subGlow.Init(childNode);
		}
		else if(crcTag==crcAttachment)
		{
			if(childNode.getAttr("name",&pName))
			{
				m_attachments.push_back(pCrc->GetCRC32(pName));
			}
		}
	}

	InitCloneMaterial(entity);
}

void CGlowMaterial::InitCloneMaterial(IEntity& entity)
{
	if (!m_pCloneMaterial)
	{
		IMaterialManager* pMatManager = gEnv->p3DEngine->GetMaterialManager();
		IMaterial* originalMaterial = pMatManager->LoadMaterial(m_materialName, false);
		CRY_ASSERT(originalMaterial && "Failed to load pinger base material.");

		if (originalMaterial)
		{
			m_pCloneMaterial = pMatManager->CloneMaterial(originalMaterial);
			CRY_ASSERT(m_pCloneMaterial && "Failed to clone pinger material.");	

			// Apply new material to RenderNode
			if(IEntityRenderProxy* pRenderProxy = (IEntityRenderProxy*)entity.GetProxy(ENTITY_PROXY_RENDER))
			{
				if(IRenderNode* pRenderNode = pRenderProxy->GetRenderNode())
				{
					pRenderNode->SetMaterial(m_pCloneMaterial);
				}
			}

			// Apply new material to attachments.
			if (ICharacterInstance* pCharacter = entity.GetCharacter(0))
			{
				if (IAttachmentManager* pAttachmentManager = pCharacter->GetIAttachmentManager())
				{
					const int numAttachments = m_attachments.size();
					for(int i=0; i<numAttachments; ++i)
					{
						if (IAttachment* pAttachment = pAttachmentManager->GetInterfaceByNameCRC(m_attachments[i]))
						{
							if (IAttachmentObject* pAttachmentObj = pAttachment->GetIAttachmentObject())
							{
								pAttachmentObj->SetReplacementMaterial(m_pCloneMaterial);
							}
						}
					}
				}
			}
		}
	}
}

void CGlowMaterial::Update( float intensity, const float damageMultiplier, const float frameTime )
{
	CRY_ASSERT(m_targetCol>=0 && m_targetCol<eGC_NUM);

	TSubGlowsVec::const_iterator end = m_subGlows.end();
	for(TSubGlowsVec::iterator it = m_subGlows.begin(); it!=end; ++it)
	{
		SSubGlow& subGlow = *it;
		subGlow.Update(m_targetCol, intensity, damageMultiplier, frameTime, m_pCloneMaterial, m_glowParamName.c_str());
	}
}

//////////////////////////////////////////////////////////////////////////

void CGlowMaterial::SSubGlow::Init( const CVehicleParams& xmlNode )
{
	xmlNode.getAttr("colChangeTime", m_colChangeTime);
	xmlNode.getAttr("intensityScalar", m_intensityScalar);

	Crc32Gen* pCrc = gEnv->pSystem->GetCrc32Gen();
	static const uint32 crcSubMatIndex = pCrc->GetCRC32("SubMatIndex");
	static const uint32 crcColour = pCrc->GetCRC32("Colour");

	const int childCount = xmlNode.getChildCount();
	for(int i=0; i<childCount; i++)
	{
		CVehicleParams childNode = xmlNode.getChild(i);
		const uint32 crcTag = pCrc->GetCRC32(childNode.getTag());
		if(crcTag==crcSubMatIndex)
		{
			int index = 0;
			if(childNode.getAttr("index", index))
			{
				m_subMaterialIndices.push_back(index);
			}
		}
		else if(crcTag==crcColour)
		{
			const char* pName;
			if(childNode.getAttr("name", &pName))
			{
				int colIndex = 0;
				if(!AutoEnum_GetEnumValFromString(pName, s_glowColourNameArray, eGC_NUM, &colIndex))
				{
					CRY_ASSERT_MESSAGE(false, "Could not find colour.");
				}
				ColorF& col = m_colours[colIndex];
				childNode.getAttr("r", col.r);
				childNode.getAttr("g", col.g);
				childNode.getAttr("b", col.b);
				col/=255.f;
				col.a = 1.f;
			}
		}
	}

	m_smoothCol = m_colours[eGC_Neutral];
	m_colDelta.Set(0.f,0.f,0.f,0.f);
}

void CGlowMaterial::SSubGlow::Update( const EGlowColour col, const float intensity, const float damageMultiplier, const float frameTime, IMaterial* pClone, const char* pGlowName )
{
	// Overall scalar to compensate for the brightness range of the texture.
	const float scaledIntensity = clamp_tpl( intensity*m_intensityScalar, 0.f, 1.f );

	// Set the new colour.
	SmoothCD<ColorF>(m_smoothCol, m_colDelta, frameTime, m_colours[col], m_colChangeTime);

	// Lerp with Damage glow.
	ColorF finalColor(m_smoothCol*scaledIntensity);
	finalColor.a = m_smoothCol.a * intensity * 50.f;
	finalColor = LERP( finalColor, m_colours[eGC_Damage], damageMultiplier );

	// Apply Colour.
	ApplyColour(finalColor, pClone, pGlowName);
}

void CGlowMaterial::SSubGlow::ApplyColour( const ColorF& colour, IMaterial* pClone, const char* pGlowName )
{
	if (pClone)
	{
		UParamVal alphaGlowParam;
		alphaGlowParam.m_Float = colour.a;	// But we can fully fade out any 'glow'

		// Set colour of glowing section(s)
		const int cloneMatSubCount = pClone->GetSubMtlCount();
		const int matIndexCount = m_subMaterialIndices.size();
		CRY_ASSERT_MESSAGE(matIndexCount<cloneMatSubCount, "Invalid pinger glow material index.");
		const int count = min(matIndexCount,cloneMatSubCount);
		for (int i=0; i<count; ++i)
		{
			const int matIndex = m_subMaterialIndices[i];
			if(IMaterial* pGlowMtl = pClone->GetSubMtl(matIndex))
			{
				const SShaderItem& shaderItem = pGlowMtl->GetShaderItem();
				IRenderShaderResources* pShaderRes = shaderItem.m_pShaderResources;
				if (pShaderRes && shaderItem.m_pShader)
				{
					// Set diffuse colour
					ColorF matDiffCol = pShaderRes->GetColorValue(EFTT_DIFFUSE);
					matDiffCol = colour;
					matDiffCol.a = 1.0f; // Don't want to make base texture transparent.

					// Set alpha glow multiplier
					DynArrayRef<SShaderParam>& shaderParams = pShaderRes->GetParameters();
					SShaderParam::SetParam(pGlowName, &shaderParams, alphaGlowParam);

					// Apply changes
					pShaderRes->UpdateConstants(shaderItem.m_pShader);
				}
			}
			else
			{
				CRY_ASSERT_MESSAGE(false, "Failed to find pinger glow sub-material.");
			}
		}
	}
}