#include "StdAfx.h"
#include "HUD/HUD_Detector.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h" 
#include "HUD/IHUDAsset.h"
#include "HUD/ScreenLayoutManager.h"
#include "StringUtils.h"

#include "Cry_Math.h"

#include "WeaponSystem.h"
#include "Projectile.h"

#if ENABLE_HUD_EXTRA_DEBUG
#include <IRenderer.h>
#include "IWorldQuery.h"
#include "Graphics/2DRenderUtils.h"
#include "Utility/CryWatch.h"
static const ColorF COLOR_DEBUG_ThreatDetector(1.0f, 0.0f, 1.0f, 1.0f);
#define HUD_DEBUG_THREATS(...)                          \
	{                                                     \
		if(g_pGame->GetHUD()->GetCVars()->hud_threat_debug) \
		{                                                   \
			CryWatch("<HUDTHREAT> " __VA_ARGS__);             \
		}                                                   \
	}                                                     \

#define HUD_THREATS_DGB_DRAW_FUNC(a)                                    \
	{                                                                     \
		if(g_pGame->GetHUD()->GetCVars()->hud_threat_debug)                 \
		{                                                                   \
			C2DRenderUtils* p2DUtils = g_pGame->GetHUD()->Get2DRenderUtils(); \
			p2DUtils->PreRender();                                            \
			p2DUtils->a;                                                      \
			p2DUtils->PostRender();                                           \
		}                                                                   \
	}                                                                     \

#else
#define HUD_DEBUG_THREATS(...) {}
#define HUD_THREATS_DGB_DRAW_FUNC(a) {}
#endif //ENABLE_HUD_EXTRA_DEBUG

//////////////////////////////////////////////////////////////////////////

bool CHUD_Detector::SDetection::UpdateAndTestShouldRender(const float dtFTime)
{
	const float newTimeSinceSpawn = m_timeSinceSpawn+dtFTime;
	m_timeSinceSpawn = newTimeSinceSpawn;
	if(m_isLocalActorsExplosive)
	{
		CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
		const bool showShow = (newTimeSinceSpawn > pCvars->hud_threat_showLocalPlayersAfterXTime);
		return showShow;
	}

	return true;
}

//////////////////////////////////////////////////////////////////////////

CHUD_Detector::CHUD_Detector()
: m_camRight(ZERO)
, m_lookAlong2D(0.0f, 0.0f)
, m_edge(0.0f, 0.0f)
, m_assetSize(0.0f, 0.0f)
, m_textOffset(-1.0f, -1.0f)
, m_xOffset (0.0f)
, m_bUseTriangularIcons(false)
{
	m_detected.reserve(k_maxFlashIconsSupported);
}



CHUD_Detector::~CHUD_Detector()
{
}



void CHUD_Detector::Init()
{
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	m_bUseTriangularIcons = !gEnv->bMultiplayer || pCvars->hud_mp_use_triangle_icons;

	IHUDAsset* pAsset = GetAsset("threatdetector");

	m_assetSize.x = (float)pAsset->GetWidth();
	m_assetSize.y = (float)pAsset->GetHeight();

	float visibleAssetWidth = 0.0f;

	if(gEnv->pRenderer)
	{
		const float renderWidth = (float)gEnv->pRenderer->GetWidth();
		const float renderHeight = (float)gEnv->pRenderer->GetHeight();
		const float invRenderHeight = __fres(renderHeight);
		const float invRenderWidth = __fres(renderWidth);
		visibleAssetWidth = ( renderWidth*invRenderHeight ) * m_assetSize.y;
		m_edge.x = (OBJECTIVES_MIN_PIXEL_FROM_EDGE * invRenderWidth);
		m_edge.y = (OBJECTIVES_MIN_PIXEL_FROM_EDGE * invRenderHeight);
	}

	m_xOffset = m_assetSize.x - visibleAssetWidth;

	for(int i=0; i<k_maxFlashIconsSupported; ++i)
	{
		HUD_FLASHVAROBJ_REG(pAsset, string().Format("ThreatIndicators_Root.Grenade%d", i).c_str(), m_icons[i].m_object);
		if( !m_bUseTriangularIcons )
		{
			m_icons[i].m_object->GotoAndStop(3);
			pAsset->GetFlashPlayer()->Advance(0.0f);
		}
		HUD_FLASHVAROBJ_REG(pAsset, string().Format("ThreatIndicators_Root.Grenade%d.TextCont", i).c_str(), m_icons[i].m_distanceTextCont);
		HUD_FLASHVAROBJ_REG(pAsset, string().Format("ThreatIndicators_Root.Grenade%d.TextCont.Text", i).c_str(), m_icons[i].m_distanceText);

		if( !m_bUseTriangularIcons )
		{
			if( m_textOffset.x < 0.0f )
			{
				SFlashDisplayInfo di;
				if(m_icons[i].m_distanceTextCont->GetDisplayInfo(di))
				{
					m_textOffset.set(di.GetX(), di.GetY());
				}
			}

			HUD_FLASHVAROBJ_REG(pAsset, string().Format("ThreatIndicators_Root.Grenade%d.Grenade.Icon", i).c_str(), m_icons[i].m_weaponIconLoader );
			HUD_FLASHVAROBJ_REG(pAsset, string().Format("ThreatIndicators_Root.Grenade%d.Grenade.Icon.WeaponIcon", i).c_str(), m_icons[i].m_weaponIcons );
			m_icons[i].m_weaponIconLoader->SetMember( "WeaponIconClass", "Empty" );
			m_icons[i].m_weaponIconLoader->SetMember( "UseBattleBoardVariant", 1 );
			m_icons[i].m_weaponIcons->Invoke0( "Update" );
		}
		else
		{
			HUD_FLASHVAROBJ_REG(pAsset, string().Format("ThreatIndicators_Root.Grenade%d.Icon", i).c_str(), m_icons[i].m_weaponIcons);
			HUD_FLASHVAROBJ_REG(pAsset, string().Format("ThreatIndicators_Root.Grenade%d.Near", i).c_str(), m_icons[i].m_nearIcon);
		}
	}
}



void CHUD_Detector::PreDelete()
{
	for(int i=0; i<k_maxFlashIconsSupported; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_icons[i].m_object);
		HUD_FLASHOBJ_SAFERELEASE(m_icons[i].m_distanceTextCont);
		HUD_FLASHOBJ_SAFERELEASE(m_icons[i].m_distanceText);
		HUD_FLASHOBJ_SAFERELEASE(m_icons[i].m_weaponIcons);

		if( !m_bUseTriangularIcons )
		{
			HUD_FLASHOBJ_SAFERELEASE(m_icons[i].m_weaponIconLoader);
		}
		else
		{
			HUD_FLASHOBJ_SAFERELEASE(m_icons[i].m_nearIcon);
			// should be NULL for SP.
			assert(!m_icons[i].m_weaponIconLoader);
			assert(!m_icons[i].m_weaponIcons);
		}
	}
}



void CHUD_Detector::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnExplosiveSpawned:
		{
			const EntityId grenadeId = event.GetData(0).GetInt();
			const float range = event.GetData(1).GetFloat();
			const int maxDamage = event.GetData(2).GetInt();
			const bool isFriendlyExplosive = event.GetData(3).GetBool();
			const bool isLocalActorsExplosive = event.GetData(4).GetBool();

			OnExplosiveSpawned( grenadeId, range, maxDamage, isFriendlyExplosive, isLocalActorsExplosive );
		}
		break;
	case eHUDEvent_OnExplosiveDetonationDelayed:
		{
			const EntityId grenadeId = event.GetData(0).GetInt();
			OnExplosiveDetonationDelayed(grenadeId);
		}
		break;
	case eHUDEvent_OnViewUpdate :
		{
			const CCamera *pCamera = static_cast<const CCamera *>(event.GetData(0).GetPtr());
			if(pCamera)
			{
				Matrix34 camMat = pCamera->GetMatrix();
				const Vec3 lookAlong(camMat.GetColumn1()); // pointing along the cross-hair
				m_lookAlong2D.set(lookAlong.x, lookAlong.y);
				const Vec3 upVec(camMat.GetColumn2());
				m_camRight = -(upVec.cross(lookAlong));
			}
		}	
		break;
	default :
		HUDWarning( "HUD: Unhandled event type in CHUD_Detector" );
		break;
	}
}
 


void CHUD_Detector::Update(float frameTime)
{
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();

	SFlashDisplayInfo info;
	SFlashDisplayInfo infoText;

	IActor* pLocalActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
	IEntity* pLocalActorEntity = pLocalActor ? pLocalActor->GetEntity() : NULL;
	AABB localPlayerAABB;
	if( pLocalActorEntity )
	{
		pLocalActorEntity->GetWorldBounds(localPlayerAABB);
	}
	else
	{
		localPlayerAABB.Reset();
	}

	// update and sanitize the list of tracked entities
	int i;
	int size = m_detected.size();
	for(i=0; i<size; ++i)
	{
		SDetection& detected = m_detected[i];
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(detected.m_id);
		const bool removeEntity = (!pEntity) || (pEntity && pEntity->IsHidden());
		if(removeEntity)
		{
			// entity has gone, remove from detected array.
			detected = m_detected[size-1];
			m_detected.pop_back();
			--i; --size;
			continue;
		}
		// Update the ptr for the entity (entities may have been moved in memory, e.g. after migration)
		detected.m_pEntity = pEntity;

		detected.m_distance = max(localPlayerAABB.GetDistance(pEntity->GetWorldPos()), 0.0f);
	}

	ScreenLayoutManager* pScreenLayout = g_pGame->GetHUD()->GetLayoutManager();

	// Sort based on distance.
	std::sort(m_detected.begin(), m_detected.end());

	size = min(m_detected.size(), (size_t)k_maxFlashIconsSupported);
	for(i=0; i<size; ++i)
	{
		SDetection& detected = m_detected[i]; // has timers which are ticked
		IEntity* pEntity = detected.m_pEntity;
		const Vec3 threatWorldPos = pEntity->GetWorldPos();
		const float distance = floorf(detected.m_distance);

		CProjectile* pProjectile = g_pGame->GetWeaponSystem()->GetProjectile(detected.m_id);
		const bool collidedOnce = (pProjectile != NULL && pProjectile->CheckAnyProjectileFlags(CProjectile::ePFlag_collided));
		const bool shouldShow = (collidedOnce || detected.UpdateAndTestShouldRender(frameTime) || !gEnv->bMultiplayer);

#if ENABLE_HUD_EXTRA_DEBUG
		if( g_pGame->GetHUD()->GetCVars()->hud_threat_debug )
		{
			HUD_DEBUG_THREATS( "THREAT: name:$3%s$o, class:%s", pEntity->GetName(), pEntity->GetClass()->GetName() );
			HUD_DEBUG_THREATS( "        $3%.2fm$o FROM PLAYER", detected.m_distance );
			HUD_DEBUG_THREATS( "        $3%.2fm$o FROM PLAYER [DRAWN]", distance );
			HUD_DEBUGSPHERE( pEntity->GetWorldPos() );
		}
#endif 

		const bool shouldBeVisible = (shouldShow && (gEnv->bMultiplayer ? distance <= detected.m_range : true));

		SDetectorIcon& icon = m_icons[i];

		float x=0.0f, y=0.0f, degrees=0.0f;

		if( m_bUseTriangularIcons )
		{
			// Triangle icons are `placed` on screen.

			Vec3 screenPos;
			gEnv->pRenderer->ProjectToScreen(threatWorldPos.x,threatWorldPos.y,threatWorldPos.z,&screenPos.x,&screenPos.y,&screenPos.z);
			CHUDUtils::ClampToScreen(screenPos, CHUDUtils::IsInFront(threatWorldPos));

			x = screenPos.x * 0.01f;
			y = screenPos.y * 0.01f;

			x = clamp_tpl(x, m_edge.x, 1.0f-m_edge.x);
			y = clamp_tpl(y, m_edge.y, 1.0f-m_edge.y);
		}
		else
		{ 
			const ScreenLayoutStates prevSlState = pScreenLayout->GetState();
			pScreenLayout->SetState(eSLO_FullScreen);
			CalculateThreatScreenPosMP(threatWorldPos, pScreenLayout, pCvars, x, y, degrees);
			pScreenLayout->SetState(prevSlState);
		}

		const float iconDepthWhenBehindPlayer = 0.3f;
		bool behindPlayer = false;
		if(pLocalActorEntity)
		{
			behindPlayer = pLocalActorEntity->GetForwardDir().Dot(threatWorldPos - pLocalActorEntity->GetWorldPos()) < 0;
		}
		
		// TODO : Stop these x & y values from floating with different aspect/safeares...
		if(icon.m_posX != x)
		{
			info.SetX(x * (m_assetSize.x-m_xOffset) + m_xOffset*0.5f);
			info.SetZ(behindPlayer ? iconDepthWhenBehindPlayer : icon.m_distance);
			icon.m_posX = x;
		}

		if(icon.m_posY != y)
		{
			info.SetY(y * (m_assetSize.y));
			info.SetZ(behindPlayer ? iconDepthWhenBehindPlayer : icon.m_distance);
			icon.m_posY = y;
		}

		if( fabs(icon.m_rotationDegs-degrees) > FLT_EPSILON )
		{
			info.SetRotation(degrees);
			infoText.SetRotation(-degrees);
			icon.m_rotationDegs = degrees;
		}

		if(icon.m_visible != shouldBeVisible)
		{
			info.SetVisible(shouldBeVisible);
			icon.m_visible = shouldBeVisible;
		}

		if(m_bUseTriangularIcons)
		{
			float iconSize = 1.0f;
			if(distance>=0.0f)
			{
				const float farSize = 0.2f;
				const float nearSize = 1.5f;
				const float farDist = 20.0f;
				const float nearDist = 0.0f;

				const float calcDist = farDist - nearDist;
				const float calcSize = nearSize - farSize;

				const float curDist = clamp_tpl(distance-nearDist, nearDist, farDist);

				iconSize = ((1.0f - (curDist/calcDist)) * calcSize) + farSize;
			}

			if(icon.m_size != iconSize)
			{
				info.SetXScale(100.0f * iconSize);
				info.SetYScale(100.0f * iconSize);
				icon.m_size = iconSize;
			}
		}

		if(!m_bUseTriangularIcons)
		{
			if(detected.m_delayed)
			{
				float deltaAlpha = frameTime * 200.f * pCvars->hud_detector_detonationDelayFlashRate; //times 200 to accommodate alpha changing from 100 -> 0 -> 100
				float newAlpha = icon.m_alpha;
				newAlpha += (icon.m_alpha > icon.m_targetAlpha) ? -deltaAlpha : deltaAlpha;				

				if(newAlpha > 100.f)
				{
					newAlpha = 100.f - (icon.m_alpha - 100.f); //wrapping value round
					icon.m_targetAlpha = 0.f;
				}
				else if(newAlpha < 0.f)
				{
					newAlpha = -icon.m_alpha; //wrapping value round
					icon.m_targetAlpha = 100.f;
				}

				HUD_DEBUG_THREATS( "        $4DELAYED$o alpha:", newAlpha);
				info.SetAlpha(newAlpha);
				icon.m_alpha = newAlpha;
			}
			else
			{
				HUD_DEBUG_THREATS( "        $3NOT DELAYED$o");
			}

			const char* threatClassName = detected.m_pEntity->GetClass()->GetName();
			const int curClassNameHash = CryStringUtils::CalculateHash(threatClassName);
			if( icon.m_classNameHash != curClassNameHash )
			{
				assert(icon.m_weaponIcons);
				assert(icon.m_weaponIconLoader);
				icon.m_weaponIconLoader->SetMember( "WeaponIconClass", threatClassName );
				icon.m_weaponIcons->Invoke0( "Update" );
				icon.m_classNameHash = curClassNameHash;
			}
		}
		else
		{
			icon.m_distanceTextCont->SetVisible(false);
			icon.m_weaponIcons->SetVisible(!detected.m_isLocalActorsExplosive);
			const char* className = detected.m_pEntity->GetClass()->GetName();
			icon.m_weaponIcons->GotoAndStop(className);
			icon.m_nearIcon->GotoAndStop(className);
			icon.m_nearIcon->SetVisible((icon.m_distance<0.0f) ? false : (icon.m_distance<10.0f && !detected.m_isLocalActorsExplosive));
		}

		if(info.IsAnyFlagSet())
		{
			icon.m_object->SetDisplayInfo(info);
		}

		if(infoText.IsAnyFlagSet()) // should only be set by MP
		{
			assert(icon.m_weaponIconLoader); // only alloc'd for MP
			icon.m_distanceTextCont->SetDisplayInfo(infoText);
			icon.m_weaponIconLoader->SetDisplayInfo(infoText);
			infoText.Clear();
		}

		info.Clear();

		float roundedDist = floor_tpl(0.5f + distance);
		
		if(fabs(icon.m_distance - roundedDist) >= 1.0f)
		{
			CryFixedStringT<16> distanceString;
			distanceString.Format("%.0fm", roundedDist);
			icon.m_distanceText->SetText(distanceString.c_str());
			icon.m_distance = roundedDist;
		}
	}

	info.SetVisible(false);

	while(i<k_maxFlashIconsSupported)
	{
		SDetectorIcon& icon = m_icons[i];
		if(icon.m_visible != false)
		{
			icon.m_object->SetDisplayInfo(info);
			icon.m_visible = false;
		}

		++i;
	}
}

void CHUD_Detector::CalculateThreatScreenPosMP(const Vec3& threatWorldPos, ScreenLayoutManager* pScreenLayout, CHUDCVars* pCvars, float& x, float& y, float& degrees)const
{
	// Multi-player's icons are displayed radialy, showing the direction of the 
	// threat i.e. indicates which direction the player need move to _avoid_ the threat.
	const Vec3& clientPos = CHUDUtils::GetClientPos();

	const Vec2 virtScreenCen(pScreenLayout->GetVirtualWidth()*0.5f, pScreenLayout->GetVirtualHeight()*0.5f);

	if( pCvars->hud_threat_useRotationFromPlayer )
	{
		assert(!pCvars->hud_threat_useScaledThreatLocation);

		// direction to threat from forward angle.
		// i.e. projects the top-down view of where the threat is relative to
		// the player's look at direction on to the screen, radially.

		// vector from client to threat.
		const Vec3 threatVec = threatWorldPos - clientPos;

		// calculate the angle between the lookAlong and the
		// and the threat vector (in 2D).
		const Vec2 lookAlong2D = m_lookAlong2D;
		const Vec2 threatVec2D(threatVec.x, threatVec.y);
		const float dot = threatVec2D.Dot(lookAlong2D);
		const float lenThreat = threatVec2D.GetLength();
		const float lenLookAlong = lookAlong2D.GetLength();
		float radsThreat2Lookalong = 0.0f;
		if( fabs(lenThreat)>FLT_EPSILON && fabs(lenLookAlong)>FLT_EPSILON )
		{
			const float cosval = CLAMP(dot * __fres(lenLookAlong*lenThreat), -1.0f, 1.0f );
			radsThreat2Lookalong = acos(cosval); // there probably a faster way of doing this.
		}

		// calculate whether the `threat` is left of the player,
		// as this dictates whether the angle needs to be flipped (dot returns smallest angle).
		const bool isLeft = (m_camRight.dot(threatVec)<0.0f);
		HUD_DEBUG_THREATS( "        '%s' OF PLAYER", (isLeft?"$3LEFT$o":"$4RIGHT$o") );
		if( isLeft )
		{
			radsThreat2Lookalong = (gf_PI*2.0f) - radsThreat2Lookalong;
		}

		const float radius = pCvars->hud_threat_radius*virtScreenCen.y;
		Vec2 threatPosOnScreen(radius,radius); 
		threatPosOnScreen.x *= sin(radsThreat2Lookalong);
		threatPosOnScreen.y *= -cos(radsThreat2Lookalong);
		threatPosOnScreen += virtScreenCen;

		Vec2 textPos(m_textOffset.x, m_textOffset.y);
		textPos.x *= sin(radsThreat2Lookalong);
		textPos.y *= -cos(radsThreat2Lookalong);
		textPos += virtScreenCen;

		x = threatPosOnScreen.x;
		y = threatPosOnScreen.y;

		degrees = RAD2DEG(radsThreat2Lookalong-gf_PI);

		HUD_THREATS_DGB_DRAW_FUNC( DrawLine( virtScreenCen.x, virtScreenCen.y, threatPosOnScreen.x, threatPosOnScreen.y, COLOR_DEBUG_ThreatDetector ) );
	}
	else
	{
		assert(pCvars->hud_threat_useScaledThreatLocation);

		// Get the location of the threat, projected to the screen.
		Vec3 threatScreenPos(ZERO);
		pScreenLayout->GetWorldPositionInScreenSpace( threatWorldPos, &threatScreenPos );

		// Vec to threat on screen.
		Vec3 cenToThreat = threatScreenPos - virtScreenCen;
		Vec2 threatPosOnScreen(cenToThreat.x, cenToThreat.y);
		const float radius = pCvars->hud_threat_radius*virtScreenCen.y;
		threatPosOnScreen.Normalize();

		// get the angle of teh vector before it's put into screen space.
		degrees = RAD2DEG(atan2_tpl(threatPosOnScreen.x, threatPosOnScreen.y));

		threatPosOnScreen *= radius;
		threatPosOnScreen += virtScreenCen;

		x = threatPosOnScreen.x;
		y = threatPosOnScreen.y;

		HUD_THREATS_DGB_DRAW_FUNC( DrawLine( virtScreenCen.x, virtScreenCen.y, threatPosOnScreen.x, threatPosOnScreen.y, COLOR_DEBUG_ThreatDetector) );
	}

	pScreenLayout->ConvertFromVirtualToNormalisedScreenSpace(&x, &y);
}

void CHUD_Detector::OnExplosiveSpawned(const EntityId grenade, const float range, const int maxDamage, const bool isFriendlyExplosive, const bool isLocalActorsExplosive)
{
	const CGameRules* pGameRules = g_pGame->GetGameRules();
	const float friendlyFireRatio = (isFriendlyExplosive && pGameRules) ? pGameRules->GetFriendlyFireRatio() : 1.0f;
	if( (!gEnv->bMultiplayer) || (friendlyFireRatio>0.0f) || (isLocalActorsExplosive))
	{
		if(m_detected.size()<k_maxDetectionsSupported)
		{
			stl::push_back_unique(m_detected, SDetection(grenade, range, isLocalActorsExplosive));
		}
	}
}

void CHUD_Detector::OnExplosiveDetonationDelayed(const EntityId grenadeId)
{
	int numDetected = min(m_detected.size(), (size_t)k_maxFlashIconsSupported);

	for(int i = 0; i < numDetected; i++)
	{
		SDetection& detected = m_detected[i];
		if(detected.m_id == grenadeId)
		{
			detected.m_delayed = true;
			return;
		}
	}
}


#if ENABLE_HUD_EXTRA_DEBUG
/*static*/ void CHUD_Detector::CmdSetLookAtAsThreat(IConsoleCmdArgs *pArgs)
{
	float range = 999.9f;
	/*if( pArgs && pArgs->GetArgCount() )
	{
		range = atof(pArgs->GetArg(1));
	}*/

	IActor* pActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
	if(!pActor)
	{
		CryLogAlways("Could not get local actor!");
		return;
	}

	IGameObject* pGameObject = pActor->GetGameObject();
	if(!pGameObject)
	{
		CryLogAlways("Could not get local actor's game object!");
		return;
	}

	const EntityId lookAt = pGameObject->GetWorldQuery()->GetLookAtEntityId();

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(lookAt);
	if(pEntity)
	{
		CryLogAlways("Setting entity '%s' as threat!", pEntity->GetName());
	}
	else
	{
		CryLogAlways("Unable to find look at in Entity System!");
		return;
	}
	
	const int maxDamage(100);
	const bool isFriendlyExplosive(false);
	const bool isLocalActorsExplosive(false);

	SHUDEvent newGrenadeEvent(eHUDEvent_OnExplosiveSpawned);
	newGrenadeEvent.AddData(SHUDEventData((int)lookAt));
	newGrenadeEvent.AddData(SHUDEventData(range));
	newGrenadeEvent.AddData(SHUDEventData(maxDamage));
	newGrenadeEvent.AddData(SHUDEventData(isFriendlyExplosive));
	newGrenadeEvent.AddData(SHUDEventData(isLocalActorsExplosive));
	CHUDEventDispatcher::CallEvent(newGrenadeEvent);
}
#endif //ENABLE_HUD_EXTRA_DEBUG



//////////////////////////////////////////////////////////////////////////
