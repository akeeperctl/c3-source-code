/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2005.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: UI draw functions

-------------------------------------------------------------------------
History:
- 01:04:2010: Created by Frank Harrison for console TRC compliance.

*************************************************************************/
#include "StdAfx.h"
#include "HUD_MPObjectives.h"

#include "HUD/HUDDefines.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUD_Crosshair.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/IHUDAsset.h"
#include "HUD/UI/UIObjectives.h" // TODO : Remove
#include "HUD/UI/UITagNames.h" // TODO : Remove
#include "HUD/HUDUtils.h"
#include "Utility/FlashUtils.h"
#include "Flash/Flash.h"

#include "IViewSystem.h"

#include "Player.h"
#include "PlayerVisTable.h"

#include "Utility/CryWatch.h"


#include <IWorldQuery.h>
#include <IRenderer.h>

#include <GameXmlParamReader.h>

#if ENABLE_HUD_EXTRA_DEBUG
#include "Graphics/2DRenderUtils.h"
#endif
//////////////////////////////////////////////////////////////////////////

#define HUDMPOBJS_ORIGWIDTH 1280.0f
#define HUDMPOBJS_ORIGHEIGHT 720.0f

#ifndef PI
#define PI 3.14159265358979323f  /* You know this number, don't you? */
#endif

#define EMPTY_STRING " "

static const ColorF COLOR_DEBUG(1.0f,0.8f,0.0f);

//////////////////////////////////////////////////////////////////////////

#undef DEBUG_MPOBJECTIVES
#if ENABLE_HUD_EXTRA_DEBUG
#define DEBUG_MPOBJECTIVES(...) if(g_pGame->GetHUD()->GetCVars()->hud_mpObjectives_debug > 0) { CryWatch("<MPObjectives> " __VA_ARGS__); }
#else
#define DEBUG_MPOBJECTIVES(...) (0)
#endif

//////////////////////////////////////////////////////////////////////////

// Flash FrameIds
// (0,0) is top-left of screen.
// so miny is top
// minx is left
#define OBJ_TL 37
#define OBJ_BL 12
#define OBJ_BR 88
#define OBJ_TR 62
#define OBJ_R 75
#define OBJ_T 50
#define OBJ_L 25
#define OBJ_B 1


//////////////////////////////////////////////////////////////////////////

CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::SObjectiveIconFlash( void )
: m_voRoot(NULL)
, m_voObjectiveState(NULL)
, m_voClock(NULL)
, m_voArrowState(NULL)
, m_iconObjectiveId(EGRMO_Unknown)
{
	for(int i=0; i<HUD_OBJ_NUMBER_STRINGS_TOP; i++ )
	{
		m_voTextTop[i] = NULL;
	}

	for(int i=0; i<HUD_OBJ_NUMBER_STRINGS_BOTTOM; i++ )
	{
		m_voTextBottom[i] = NULL;
	}
}

void CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::Init( IHUDAsset* pAsset, const char* objectiveGroupPath, const int stateId )
{
	HUD_FLASHVAROBJ_REG( pAsset, objectiveGroupPath, m_voRoot );

	CryFixedStringT<64> pathObjectiveState;
	pathObjectiveState.Format( "%s.ObjectiveState", objectiveGroupPath );

	HUD_FLASHVAROBJ_REG( pAsset, pathObjectiveState.c_str(), m_voObjectiveState );

	m_voObjectiveState->GotoAndStop(stateId);

	CryFixedStringT<64> path;
	path.Format( "%s.TopText.Text", pathObjectiveState.c_str() );
	HUD_FLASHVAROBJ_REG( pAsset, path.c_str(), m_voTextTop[0] );
	path.Format( "%s.TopText.TextShadow", pathObjectiveState.c_str() );
	HUD_FLASHVAROBJ_REG( pAsset, path.c_str(), m_voTextTop[1] );

	path.Format( "%s.BottomText.Text", pathObjectiveState.c_str() );
	HUD_FLASHVAROBJ_REG( pAsset, path.c_str(), m_voTextBottom[0] );
	path.Format( "%s.BottomText.TextShadow", pathObjectiveState.c_str() );
	HUD_FLASHVAROBJ_REG( pAsset, path.c_str(), m_voTextBottom[1] );
	
	const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( m_iconObjectiveId );
	
	path.Format( "%s.clock", pathObjectiveState.c_str() );
	if (iconData.m_hasClock)
	{
		HUD_FLASHVAROBJ_REG(pAsset, path.c_str(), m_voClock);
	}
	else if (FlashUtils::DoesPathExist(pAsset->GetFlashPlayer(), path.c_str()))
	{
		HUD_FLASHVAROBJ_REG(pAsset, path.c_str(), m_voClock);
		m_voClock->SetVisible(false);
	}

	CryFixedStringT<64> pathArrowState;
	pathArrowState.Format("%s.ArrowState", objectiveGroupPath);
	HUD_FLASHVAROBJ_REG(pAsset, pathArrowState.c_str(), m_voArrowState);
}

CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::~SObjectiveIconFlash()
{
	HUD_FLASHOBJ_SAFERELEASE( m_voRoot );
	HUD_FLASHOBJ_SAFERELEASE( m_voObjectiveState );
	HUD_FLASHOBJ_SAFERELEASE( m_voClock );
	HUD_FLASHOBJ_SAFERELEASE( m_voArrowState );

	for(int i=0; i<HUD_OBJ_NUMBER_STRINGS_TOP; i++ )
	{
		HUD_FLASHOBJ_SAFERELEASE(m_voTextTop[i]);
	}

	for(int i=0; i<HUD_OBJ_NUMBER_STRINGS_BOTTOM; i++ )
	{
		HUD_FLASHOBJ_SAFERELEASE(m_voTextBottom[i]);
	}
}

void CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::SetState( const int frameId, const char *pTopText, const char *pTopTextColour )
{
	m_voObjectiveState->GotoAndStop(frameId);

	SetTopText(pTopText, pTopTextColour);
	
	const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( m_iconObjectiveId );
	if (!iconData.m_hasBottomTextSet)
	{
		SetBottomText(EMPTY_STRING);
	}
}

void CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::SetRotation( const unsigned int frameId )
{
	//const int degs = degrees%360*100;
	//const int normddegs = degs/360;
	assert( frameId>0 && frameId<=100 );
	m_voRoot->GotoAndStop( frameId );
}

void CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::SetTopText( const char* sz, const char *colour )
{
	for(int i=0; i<HUD_OBJ_NUMBER_STRINGS_TOP; i++ )
	{
		// preserve the shadow text colour
		if (i==0 && colour && strlen(colour) > 0)
		{
			CryFixedStringT<128> colouredIconName;
			colouredIconName.Format("<FONT color=\"%s\">%s</FONT>", colour, sz);

			m_voTextTop[i]->SetTextHTML(colouredIconName.c_str());
		}
		else
		{
			m_voTextTop[i]->SetText(sz);
		}
	}
}

void CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::SetBottomText( const char* sz )
{
	for(int i=0; i<HUD_OBJ_NUMBER_STRINGS_BOTTOM; i++ )
	{
		m_voTextBottom[i]->SetText(sz);
	}
}

void CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::SetClockFrame( const int inFrame)
{
	if (m_voClock)
	{
		CRY_ASSERT(inFrame > 0 && inFrame <= 100);
		m_voClock->GotoAndStop(inFrame);
	}
}

void CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::SetIconVisible(const bool visible)
{
	m_voRoot->SetVisible(visible);
}

void CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::SetVisibleTopText(const bool visible)
{
	for(int i=0; i<HUD_OBJ_NUMBER_STRINGS_TOP; i++ )
	{
		m_voTextTop[i]->SetVisible(visible);
	}
}

void CHUD_MPObjectives::SIconInfo::SObjectiveIconFlash::SetVisibleArrow(const bool visible)
{
	m_voArrowState->SetVisible(visible);
}

//////////////////////////////////////////////////////////////////////////

CHUD_MPObjectives::SIconInfo::SIconInfo()
: m_vosIcons(NULL)
, m_pos(ZERO)
, m_worldPos(ZERO)
, m_voIcon(NULL)
, m_curFrameInfo(NULL)
, m_entityId(0)
, m_objectiveId(EGRMO_Unknown)
//, m_size(0) // TODO : Add back in for optimisation.
, m_distance(0.0f)
, m_timeTillUpdateWorldPos(0.0f)
, m_alpha(100.0f)
, m_numberOfStoredIcons(0)
, m_visible(false)
, m_isOnScreen(false)
//, m_flags(eTIUF_None) // TODO : Add back in for optimisation.
, m_curDepth(-1)
, m_lastDepth(-1)
, m_rotationFrame(0)
{
	m_di.Clear();
	assert( m_objectiveId != EGRMO_DONOTUSE );
	assert( m_objectiveId == EGRMO_Unknown );
}

CHUD_MPObjectives::SIconInfo::~SIconInfo()
{
	//...
}

void CHUD_MPObjectives::SIconInfo::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE(m_voIcon);

	assert( m_vosIcons );
	delete[] m_vosIcons;
	m_vosIcons=NULL;
}

void CHUD_MPObjectives::SIconInfo::Init( IHUDAsset* pAsset, const int iconIdx, /*const*/ TObjectiveToFlashMap& objectToFlashFrameMap )
{
	// Allocate memory for all the possible states this icon _may_ be in:
	// TODO : optimise such that only memory is allocated _only_ for those states this icon _will_ be in.
	const int numberOfFlashIconsToStore = objectToFlashFrameMap.size(); // max number of icons possible.
	m_numberOfStoredIcons = numberOfFlashIconsToStore;
	assert( !m_vosIcons );
	m_vosIcons = new SObjectiveIconFlash[numberOfFlashIconsToStore];

	// PATHS :
	// In flash -> ObjectiveIcons.objective1.Frame[groupId].ObjectiveIcon
	//                                                     |             .Rotation [framId 0->100]
	//                                                     |             .ObjectiveState
	//                                                     |             |              .Frame[stateid]
	//                                                     |             |              .TopText
	//                                                     |             |              .BottomText
	CryFixedStringT<64> objectiveIconInstancePath;
	CryFixedStringT<64> objectiveGroupPath; // should be constant for all groups/states

	objectiveIconInstancePath.Format( "ObjectiveIcons.objective%d", iconIdx );
	objectiveGroupPath.Format( "%s.ObjectiveIcon", objectiveIconInstancePath.c_str() );

	// Get the root icon
	// Used for
	//         * depth swapping.
	//         * screen space positioning.
	//         * scaling.
	HUD_FLASHVAROBJ_REG( pAsset, objectiveIconInstancePath.c_str(), m_voIcon );
	m_voIcon->GetDisplayInfo(m_di);

	// Iterate over the each of the objectiveIds and the corresponding groups/states combinations
	// grabbing the various references to the flash entities which will be used.
	TObjectiveToFlashMap::iterator objectiveStateInfo = objectToFlashFrameMap.begin();
	TObjectiveToFlashMap::const_iterator end = objectToFlashFrameMap.end();
	for(int curIdx=0; objectiveStateInfo!=end; ++objectiveStateInfo, ++curIdx )
	{
		SObjectiveIconFlash& objectiveFlash = m_vosIcons[curIdx];                  // the flash information (rendering)
		SObjectiveIDToFrame& objectiveIdFrame = objectiveStateInfo->second;        // the map from objectiveId to group & state Ids (flash)
		EGameRulesMissionObjectives objectiveId = objectiveStateInfo->first;       // the objective Id, the flash information should always apply to the same objective ID, 
		assert( objectiveId != EGRMO_DONOTUSE );
		objectiveFlash.m_iconObjectiveId = objectiveId; //   the order of the map should never change at runtime, therefore array idx to objectiveId correlation should always be the same.
		objectiveIdFrame.m_idx = curIdx;

		m_voIcon->GotoAndStop( objectiveIdFrame.m_groupFrame );
		objectiveFlash.Init( pAsset, objectiveGroupPath.c_str(), objectiveIdFrame.m_stateFrame );
		pAsset->Update(0.0f);
	}

	m_lastDepth = m_curDepth;
	m_curDepth = iconIdx;

	Clear();
	Update(0);
}

void CHUD_MPObjectives::SIconInfo::Clear( void )
{
	// Clear/hide the clock.
	if(m_curFrameInfo)
	{
		const int8 whichIconIdx = m_curFrameInfo->m_idx;
		if(m_vosIcons && whichIconIdx>=0 && whichIconIdx<m_numberOfStoredIcons)
		{
			SObjectiveIconFlash& curIcon = m_vosIcons[whichIconIdx];
			if (curIcon.m_voClock)
			{
				curIcon.m_voClock->SetVisible(false);
			}
		}
	}

	Set( 0, Vec3(0.0f,0.0f,0.0f), 0, 0, false, false, false, EMPTY_STRING, NULL );
	SetIcon( NULL, EGRMO_Unknown );
}

void CHUD_MPObjectives::SIconInfo::Set( const EntityId entityId, 
																	const Vec3&    pos, 
																	const float    size, 
																	const float    distance, 
																	const bool     visible,
																	const bool     bShowEntityName,
																	const bool		 bUseVisTable,
																	const char		*pText,
																	const char		*pColourStr )
{
	m_entityId = entityId;
	m_pos      = pos;
	m_distance = distance;
	m_visible  = visible;
	m_bShowEntityName = bShowEntityName;
	m_bUseVisTable = bUseVisTable;
	m_text = pText;
	m_colourStr = pColourStr;

	m_alpha = 100.f;

	if( m_voIcon )
	{
		SetVisible(visible);
	}

	//m_flags = eTIUF_Frame | eTIUF_Health | eTIUF_Name | eTIUF_HealthVisiblity;
}


void CHUD_MPObjectives::SIconInfo::SetIcon( const SObjectiveIDToFrame* pFlashFrameInfo, const EGameRulesMissionObjectives objectiveType )
{
	assert( objectiveType != EGRMO_DONOTUSE );
	assert( m_objectiveId != EGRMO_DONOTUSE );

	if( pFlashFrameInfo )
	{
		SetVisible(true);
		m_voIcon->GotoAndStop( pFlashFrameInfo->m_groupFrame );

		assert(m_vosIcons);

		// TODO init rotation when optimised : m_vosIcons[pFlashFrameInfo->m_idx].m_voRoot->GotoAndStop(rotation);

		m_vosIcons[pFlashFrameInfo->m_idx].SetState( pFlashFrameInfo->m_stateFrame, m_text.c_str(), m_colourStr.c_str() );
		assert(objectiveType== m_vosIcons[pFlashFrameInfo->m_idx].m_iconObjectiveId);

		const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( objectiveType );
		if (iconData.m_hasClock)
		{
			//CryLog("CHUD_MPObjectives::SIconInfo::SetIcon() found objectiveType=%d; hasClock == true", objectiveType);
			assert(m_vosIcons[pFlashFrameInfo->m_idx].m_voClock);
			if (m_vosIcons[pFlashFrameInfo->m_idx].m_voClock)
			{
				m_vosIcons[pFlashFrameInfo->m_idx].m_voClock->SetVisible(true);
			}		
		}
		else 
		{
			if (m_vosIcons[pFlashFrameInfo->m_idx].m_voClock)
			{
				m_vosIcons[pFlashFrameInfo->m_idx].m_voClock->SetVisible(false);
			}
		}
	}
	else
	{
		assert( objectiveType == EGRMO_Unknown );
		SetVisible(false);
	}

	m_objectiveId = objectiveType;
	m_curFrameInfo = pFlashFrameInfo;
}

/* Not used, yet ...
bool CHUD_MPObjectives::SIconInfo::CanSee( void )
{
	const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();

	if(pCvars->hud_tagnames_ForceDraw)
		return true;

	if( m_ignore )
		return false;

	if( m_friendly )
		return (pCvars->hud_tagnames_ThroughGeom_friendies>0);

	if( m_dead )
		return (pCvars->hud_tagnames_ThroughGeom_dead>0) && g_pGame->GetPlayerVisTable()->CanLocalPlayerSee(m_entityId, 5);

	// Dealing with  enemy
	if( m_locked )
	{
		if( pCvars->hud_tagnames_ThroughGeom_enemies )
			return true;

		if( g_pGame->GetPlayerVisTable()->CanLocalPlayerSee(m_entityId, 5) )
			return true;
	}

	return false;
}
*/

// Gets the middle of the top of the BoundingBox for the entity.
void GetEntityTopWorldPos( IEntity* pEntity, Vec3* pOut_WorldSpace )
{
	//old skool : vWorldPos = pTarget->GetWorldPos();
	AABB entAABB;
	pEntity->GetWorldBounds(entAABB);
	pOut_WorldSpace->z = entAABB.max.z;
	pOut_WorldSpace->x = entAABB.min.x + ( 0.5f*(entAABB.max.x - entAABB.min.x) );
	pOut_WorldSpace->y = entAABB.min.y + ( 0.5f*(entAABB.max.y - entAABB.min.y) );
}

// Gets the world pos of the objective.
// this will either be the same point used by the TagNames if the objective is a player.
// or the point returned by GetEntityTopWorldPos()
void GetObjectiveWorldPos( IEntity* pEntity, const EGameRulesMissionObjectives objectiveType, Vec3* pOut_WorldSpace )
{
	IActor* pActor = pEntity ? gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId()) : NULL;
	if( pActor != NULL && pActor->IsPlayer() )
	{
		static float unused(0.0f);
		GetTagNamePositionWorld( pEntity, pOut_WorldSpace, &unused );
	}
	else
	{
		GetEntityTopWorldPos( pEntity, pOut_WorldSpace );

		// Project the objective entity into screen space
		const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( objectiveType );
		pOut_WorldSpace->z += iconData.zOffset;
	}
}

void CHUD_MPObjectives::SIconInfo::Update( const float frameDeltaTime )
{
	if( !m_entityId )
	{
		return;
	}

	CActor* const pClientActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetClientActor());	
	if( !pClientActor )
	{
		return;
	}

	assert( m_objectiveId != EGRMO_Unknown );

	/* 
	Visible, TODO? - we'll see whether a different icon state is wanted when objective is occluded.
	const bool canSee = CanSee();
	m_canSee = canSee;
	SetVisible( canSee );
	*/

	IEntity* pObjectiveEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
	if( !pObjectiveEntity )
	{
		assert(0);
		return;
	}

	// Rotation Frame
	int rotationFrame = 1;

	// Render Position
	Vec3 worldPos(m_worldPos);
	Vec3 normalizedScreenPos(m_pos);
	Vec3 clampedToSafeNormalizedScreenPos(m_pos);

	ScreenLayoutManager* pScreenLayout = g_pGame->GetHUD()->GetLayoutManager();

	const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( m_objectiveId );
	const bool staggeredUpdates = (iconData.m_staggerTime>0.0f);

	if( m_timeTillUpdateWorldPos <= 0.0f )
	{
		GetObjectiveWorldPos( pObjectiveEntity, m_objectiveId, &worldPos );
		m_worldPos = worldPos;
		if( staggeredUpdates )
		{
			m_timeTillUpdateWorldPos = iconData.m_staggerTime;
			CAudioSignalPlayer::JustPlay(iconData.m_staggerSignalId, m_entityId);
		}
	}
	else if( staggeredUpdates )
	{
		m_timeTillUpdateWorldPos -= frameDeltaTime;

		const float staggerFadeTime = (iconData.m_staggerTime * iconData.m_staggerFadePcnt);
		const float alpha = (1.f - CLAMP(((iconData.m_staggerTime - m_timeTillUpdateWorldPos) / staggerFadeTime), 0.f, 1.f)) * 100.f;
		m_alpha = alpha;
	}
	else
	{
		m_timeTillUpdateWorldPos = 0.0f;
	}

	pScreenLayout->GetWorldPositionInNormalizedScreenSpace( worldPos, &normalizedScreenPos );

	// Dedicated builds have no active view but, at time of writing, can still have an instance of this class! [TF]
	IView*  pView = g_pGame->GetIGameFramework()->GetIViewSystem()->GetActiveView();
	if (!pView)
	{
		return;
	}

	const SViewParams* pViewParams = pView->GetCurrentParams();
	const Vec3& viewPos            = pViewParams->position;
	const Quat& qCurRot            = pViewParams->rotation;
	const Vec3 vViewDir            = qCurRot.GetColumn1();
	Vec3 forwardDir								 = vViewDir;
	forwardDir.z = 0.f;

	const Vec3 playerToTarget = (worldPos - viewPos);
	const Vec3 dirToTarget    = playerToTarget.normalized();

	const float dot = dirToTarget.Dot(forwardDir);
	const bool isBehind = dot < 0.f;

	const Vec3 rightDir = forwardDir.cross(Vec3(0.f, 0.f, 1.f));
	const float rightDotTarget = playerToTarget.dot(rightDir);
	const bool bIsRight = rightDotTarget > 0.f;

	const float distance = playerToTarget.len();

	bool isOnScreen = false;

	// The calculation for 'screen Y' gets messed up if we just the normalizedScreenPos calculated above because:
	//		'Screen Y' position is dependent on the direction vector intersecting with the view plane, if the player
	//		is side on to the objective, this intersection happens far too late
	//	Solution:
	//		Rotate the objective position so that it's in front of us in world x,y but use it's real world z
	//		position.  That way we get the correct 'screen y' co-ordinate without having to worry about dividing
	//		by x or flipping if the objective is behind us etc.
	const float distance2d = playerToTarget.GetLength2D();

	Vec2 viewDir2d(vViewDir);
	viewDir2d.NormalizeSafe();

	Vec3 pretendWorldPos(viewPos);
	pretendWorldPos.x += (viewDir2d.x * distance2d);
	pretendWorldPos.y += (viewDir2d.y * distance2d);
	pretendWorldPos.z += (playerToTarget.z);

#ifdef ENABLE_HUD_EXTRA_DEBUG
	const float dist2 = (pretendWorldPos - viewPos).len();
	CRY_ASSERT(((fabs(dist2 - distance)) < 0.5f) && "CG: objective icon position calculation went wrong");
#endif

	Vec3 normalizedScreenPos2(m_pos);
	pScreenLayout->GetWorldPositionInNormalizedScreenSpace( pretendWorldPos, &normalizedScreenPos2 );

	normalizedScreenPos.y = normalizedScreenPos2.y;

	ClampToVisibleNormalizedScreenSpace( isBehind, bIsRight, normalizedScreenPos, &clampedToSafeNormalizedScreenPos, &rotationFrame, &isOnScreen );

	Vec3 clampedFlashScreenPos(clampedToSafeNormalizedScreenPos);
	ConvertNormalizedScreenToFlashSpace( clampedFlashScreenPos );

	m_rotationFrame = rotationFrame;
	m_pos = clampedFlashScreenPos;
	if (isOnScreen)
	{
		m_pos.z = distance;
	}
	else
	{
		CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
		m_pos.z = pCvars->hud_mpObjectives_atEdgeUseFixedDepth == 0 ? distance : pCvars->hud_mpObjectives_atEdgeFixedDepthValue;
	}
	m_distance = distance;
	m_isOnScreen = isOnScreen;

	if(isOnScreen && m_bUseVisTable)
	{
		CPlayerVisTable::SVisibilityParams targetQueryParams(m_entityId);
		targetQueryParams.queryParams = eVQP_IgnoreGlass;
		const bool isVisible = g_pGame->GetPlayerVisTable()->CanLocalPlayerSee(targetQueryParams, 5);
		isOnScreen = isVisible;
	}

	if (isOnScreen)
	{
		m_vosIcons[m_curFrameInfo->m_idx].SetIconVisible(true);

		if (iconData.m_hideTopTextAtEdge)
		{
			m_vosIcons[m_curFrameInfo->m_idx].SetVisibleTopText(true);
		}

		if (iconData.m_hideArrowsOnScreen)
		{
			m_vosIcons[m_curFrameInfo->m_idx].SetVisibleArrow(false);
		}
	}
	else
	{
		if (iconData.m_hideWhenOffScreen)
		{
			m_vosIcons[m_curFrameInfo->m_idx].SetIconVisible(false);
		}
		else
		{
			m_vosIcons[m_curFrameInfo->m_idx].SetIconVisible(true);

			if (iconData.m_hideTopTextAtEdge)
			{
				m_vosIcons[m_curFrameInfo->m_idx].SetVisibleTopText(false);
			}

			if (iconData.m_hideArrowsOnScreen)
			{
				m_vosIcons[m_curFrameInfo->m_idx].SetVisibleArrow(true);
			}
		}
	}

#if ENABLE_HUD_EXTRA_DEBUG // DEBUG ONLY 
	m_normalizedScreenPos = normalizedScreenPos;
	m_clampedToSafeNormalizedScreenPos = clampedToSafeNormalizedScreenPos;
	m_dot = dot;
	m_isBehind = isBehind;
#endif // ENABLE_HUD_EXTRA_DEBUG
}

void CHUD_MPObjectives::SIconInfo::ZSwapWith( const int newDepth, SIconInfo& inout_ti )
{
	assert( newDepth == inout_ti.m_curDepth );
	if( newDepth == m_curDepth )
	{
		return;
	}

	// Readdress objective flash representations
	std::swap( m_voIcon, inout_ti.m_voIcon );
	m_voIcon->SetDisplayInfo( m_di );

	// TODO : this could be optimized.
	for(int i=0; i<eGM_NUM_GAMEMODES; ++i)
	{
		m_vosIcons[i].ZSwapWith( inout_ti.m_vosIcons[i] );
	}

	// set last depths
	m_lastDepth = m_curDepth;
	inout_ti.m_lastDepth = inout_ti.m_curDepth;
	// set new depths
	m_curDepth = inout_ti.m_lastDepth;
	inout_ti.m_curDepth = m_lastDepth;
}

void CHUD_MPObjectives::SIconInfo::PostZSortUpdate( void )
{
	bool doUpdate = m_visible;

	if( !m_visible && m_objectiveId == EGRMO_Unknown )
	{
		return;
	}
	else
	{
		assert( m_objectiveId != EGRMO_Unknown );   // if visible cannot be unknown
	}

	const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( m_objectiveId );

	// Update thing which only matter if shows
	// # distance strings
	// # scale based on distance
	float fscale = -1.0f;
	if( m_visible )
	{
		assert( m_curFrameInfo ); // can't be visible without a frame data struct.

		if( iconData.m_doShrinkWithDistance )
		{
			CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
			float useVal(0.0f);
			float scaleMultiplier(1.0f);
			float mininumScale(0.0f);
			if( m_isOnScreen )
			{
				scaleMultiplier = iconData.m_scale;
				mininumScale = iconData.m_onScreenMinScaleSize;

#if ENABLE_HUD_EXTRA_DEBUG
				if( pCvars->hud_mpObjectives_shrinkWithDistance > 0 )
				{
					useVal = pCvars->hud_mpObjectives_shrinkWithDistance;
				}
				else
#endif // ENABLE_HUD_EXTRA_DEBUG
				{
					useVal = iconData.m_onScreenShrinkWithDistanceVal;
				}
			}
			else
			{
				scaleMultiplier = iconData.m_scaleAtEdge;
				mininumScale = iconData.m_atEdgeMinScaleSize;

#if ENABLE_HUD_EXTRA_DEBUG
				if( pCvars->hud_mpObjectives_shrinkWithDistanceEdge > 0 )
				{
					useVal = pCvars->hud_mpObjectives_shrinkWithDistanceEdge;
				}
				else
#endif // ENABLE_HUD_EXTRA_DEBUG
				{
					useVal =iconData.m_atEdgeShrinkWithDistanceVal;
				}
			}
			const float scaleSizes = useVal / (useVal + m_distance);
			fscale = scaleSizes * pCvars->hud_mpObjectives_globalScale;
			fscale = MAX( fscale, mininumScale ); // clamp to minimum scale
			fscale *= scaleMultiplier;
			const float scalePercent = fscale*100.0f;
			m_di.SetXScale( scalePercent );
			m_di.SetYScale( scalePercent );
		}

		// update position/display info
		m_di.SetPosition(m_pos.x, m_pos.y);
		m_di.SetZ(CHUDUtils::GetIconDepth(m_pos.z));
		m_di.SetAlpha(m_alpha);
		m_voIcon->SetDisplayInfo(m_di);
	}

	// Update everything else if the depth has been swapped
	if( m_curDepth != m_lastDepth )
	{
		// update everything
		//m_flags |= eTIUF_Frame | eTIUF_Health | eTIUF_Name | eTIUF_HealthVisiblity;
		doUpdate = true;
	}

	// Do update
	if( doUpdate )
	{
		// Set Icon
		SetIcon( m_curFrameInfo, m_objectiveId );

		// distance feed back
		static CryFixedStringT<16> distanceStr;
		distanceStr.Format( "%.0fm", m_distance );

		// update text fields (distance, names, etc.)
		assert(m_curFrameInfo);
		if( m_curFrameInfo )
		{
			// Distance goes underneath
			if( iconData.m_showDistanceTo )
			{
				m_vosIcons[m_curFrameInfo->m_idx].SetBottomText( distanceStr.c_str() );
			}

			m_vosIcons[m_curFrameInfo->m_idx].SetRotation( m_rotationFrame );
		}
	}

#if ENABLE_HUD_EXTRA_DEBUG
	if( g_pGame->GetHUD()->GetCVars()->hud_mpObjectives_debug )
	{
		Vec3 worldPos(ZERO);
		Vec3 playerPos(ZERO);
		Vec3 objectivePos(ZERO);
		C2DRenderUtils* p2DUtils = g_pGame->GetHUD()->Get2DRenderUtils();
		CActor* pClientActor = static_cast<CActor*>( gEnv->pGame->GetIGameFramework()->GetClientActor() );
		ScreenLayoutManager* pScreenLayout = g_pGame->GetHUD()->GetLayoutManager();

		float unused=0.0f;

		IEntity* pObjectiveEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
		if (pObjectiveEntity)
		{
			GetObjectiveWorldPos( pObjectiveEntity, m_objectiveId, &worldPos );
			GetTagNamePositionWorld( pClientActor->GetEntity(), &playerPos, &unused );
			gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere( playerPos, 0.03f, COLOR_DEBUG, true );
			const ScreenLayoutStates prevSlState = pScreenLayout->GetState();
			pScreenLayout->SetState(eSLO_FullScreen);
			pScreenLayout->GetWorldPositionInScreenSpace( worldPos, &objectivePos );
			pScreenLayout->GetWorldPositionInScreenSpace( playerPos, &playerPos );
			p2DUtils->PreRender();
			const float virtScreenCenX = pScreenLayout->GetVirtualWidth()*0.5f;
			const float virtScreenCenY = pScreenLayout->GetVirtualHeight()*0.5f;
			p2DUtils->DrawLine( playerPos.x, playerPos.y, objectivePos.x, objectivePos.y, ColorF(0.0f, 0.0f, 1.0f, 1.0f));
			p2DUtils->DrawLine( virtScreenCenX, virtScreenCenY, objectivePos.x, objectivePos.y, ColorF(1.0f, 1.0f, 0.0f, 1.0f));
			p2DUtils->DrawLine( virtScreenCenX, virtScreenCenY, pScreenLayout->GetVirtualWidth()*m_clampedToSafeNormalizedScreenPos.x, pScreenLayout->GetVirtualHeight()*m_clampedToSafeNormalizedScreenPos.y, ColorF(1.0f, 0.0f, 0.0f, 1.0f));
			p2DUtils->DrawLine( virtScreenCenX, virtScreenCenY, pScreenLayout->GetVirtualWidth()*m_normalizedScreenPos.x, pScreenLayout->GetVirtualHeight()*m_normalizedScreenPos.y, ColorF(0.0f, 1.0f, 0.0f, 1.0f));
			p2DUtils->PostRender();
			pScreenLayout->SetState(prevSlState);
			DEBUG_MPOBJECTIVES("Rendering '%s' (%d) at s(%.2f,%.2f) cs(%.2f,%.2f) fs(%d,%d), dot(%.2f)%s at %fm: Z%d.", pObjectiveEntity->GetName(), (int)m_entityId, m_normalizedScreenPos.x, m_normalizedScreenPos.y, m_clampedToSafeNormalizedScreenPos.x, m_clampedToSafeNormalizedScreenPos.y, int_round(m_pos.x), int_round(m_pos.y), m_dot, (m_isBehind?"behind, ":""), m_distance, m_curDepth );
			DEBUG_MPOBJECTIVES("               RotationFrame(%d) scale(%.2f)", m_rotationFrame, fscale );
			// Draw a sphere at the reg point for the tag name.
			gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere( worldPos, 0.03f, COLOR_DEBUG, true );
		}
	}
#endif // ENABLE_HUD_EXTRA_DEBUG
}

void CHUD_MPObjectives::SIconInfo::SetVisible( const bool visible )
{
	//if( m_visible != visible )
	{
		m_voIcon->SetVisible(visible);
		m_di.SetVisible(visible);
		m_visible = visible;
	}
}

void CHUD_MPObjectives::SIconInfo::SetBottomText( const char* sz )
{
	if( m_curFrameInfo )
	{
		m_vosIcons[m_curFrameInfo->m_idx].SetBottomText(sz);
	}
}

void CHUD_MPObjectives::SIconInfo::SetClockFrame( const int inFrame )
{
	if (m_curFrameInfo)
	{
		m_vosIcons[m_curFrameInfo->m_idx].SetClockFrame(inFrame);
	}
}

void CHUD_MPObjectives::SIconInfo::ClampToVisibleNormalizedScreenSpace( const bool isBehind, bool bIsRight, const Vec3& in_normdPos, Vec3* pOut_pos, int* pOut_FrameId, bool* pOut_OnScreen ) const
{
	int frameId(1); // 1 is default (under)
	Vec2 newNormedPos(in_normdPos);
	ScreenLayoutManager* pLayoutManager = g_pGame->GetHUD()->GetLayoutManager(); // should _never_ be null when retrieved from HUD elements.

	bool calcRotation = false;

	// get normalised space, (0,0) is now center of screen.
	// Range is [-0.5.. +0.5f]
	float normX = newNormedPos.x - 0.5f; 
	float normY = newNormedPos.y - 0.5f;

	CHUD* pHud = g_pGame->GetHUD();
	const CHUDCVars* pCvars = pHud->GetCVars();

	Vec2 visibleScreenFraction = pLayoutManager->GetSafeAreaScreenProportion( pLayoutManager->GetCurSafeAreaId() );
	visibleScreenFraction.x *= pCvars->hud_mpObjectives_boxWidth;
	visibleScreenFraction.y *= pCvars->hud_mpObjectives_boxHeight;
	visibleScreenFraction *= 0.5f;

	float normalizingMultiplier = 1.0f;

	// Quick sanity check on the position - since isBehind is not done using the view direction anymore, the behind
	// check is sometimes wrong
	if ((bIsRight && (normX < 0.f)) || (!bIsRight && (normX > 0.f)))
	{
		normX = -normX;
	}

	// If the icon is behind us, invert the position and push it towards the sides of the screen to show the user they need
	// to turn around before looking up or down
	if (isBehind)
	{
		calcRotation = true;

		if (bIsRight)
		{
			if (normX > visibleScreenFraction.x)
			{
				normalizingMultiplier = min(normalizingMultiplier, SafeEvaluation(visibleScreenFraction.x,normX));
			}
			else
			{
				normX = visibleScreenFraction.x;
			}
		}
		else
		{
			if (normX < -visibleScreenFraction.x)
			{
				normalizingMultiplier = min(normalizingMultiplier, SafeEvaluation(-visibleScreenFraction.x,normX));
			}
			else
			{
				normX = -visibleScreenFraction.x;
			}
		}

		if (normY < -visibleScreenFraction.y)
		{
			normalizingMultiplier = min(normalizingMultiplier, SafeEvaluation(-visibleScreenFraction.y,normY));
		}
		else if (normY > visibleScreenFraction.y)
		{
			normalizingMultiplier = min(normalizingMultiplier, SafeEvaluation(visibleScreenFraction.y,normY));
		}
	}
	else
	{
		if (normY < -visibleScreenFraction.y)
		{
			normalizingMultiplier = SafeEvaluation(-visibleScreenFraction.y,normY);
			calcRotation = true;
		}
		else if (normY > visibleScreenFraction.y)
		{
			normalizingMultiplier = SafeEvaluation(visibleScreenFraction.y,normY);
			calcRotation = true;
		}

		// Clamp position into safe areas
		if (normX < -visibleScreenFraction.x)
		{
			normalizingMultiplier = min(normalizingMultiplier,SafeEvaluation(-visibleScreenFraction.x,normX));
			calcRotation = true;
		}
		else if (normX > visibleScreenFraction.x)
		{
			normalizingMultiplier = min(normalizingMultiplier, SafeEvaluation(visibleScreenFraction.x,normX));
			calcRotation = true;
		}
	}

	normX *= normalizingMultiplier;
	normY *= normalizingMultiplier;

	DEBUG_MPOBJECTIVES("in_normdPos=%.2f, %.2f; newNorm=%.2f, %.2f", newNormedPos.x, newNormedPos.y, normX, normY);

#if ENABLE_HUD_EXTRA_DEBUG
	string tmpstr("");
	IEntity* pObjectiveEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
	tmpstr.Format( "ID#%d ent'%s'(%d)", (int)m_objectiveId, (pObjectiveEntity?pObjectiveEntity->GetName():"Unknown"), (int)m_entityId );
#define HMPO_TMPSTR_APPEND( cstr ) \
	tmpstr.append( cstr );
#else
#define HMPO_TMPSTR_APPEND( cstr ) \
	{ \
	/* ... */ \
	} 
#endif

	// the normalised screen-space point we've just calc'd 
	// should be within reasonable clamped limits.
	assert( normX >= -0.5f && normX <= 0.5f );
	assert( normY >= -0.5f && normY <= 0.5f );

	if( calcRotation )
	{
		*pOut_OnScreen = false;

		Vec2 screenCen(0.5f, 0.5f);
		Vec2 screenPos(0.0f,0.0f);
		if (pCvars->hud_mpObjectives_iconRotate == 1) // Clamped
		{
			screenPos = Vec2( normX, normY );
			screenCen = Vec2(0.0f, 0.0f);
		}
		else /*if (pCvars->hud_mpObjectives_iconRotate == 2)*/ // Unclamped
		{
			screenPos = Vec2( in_normdPos.x, in_normdPos.y );			
		}
		
		const Vec2 OA =	Vec2(screenPos - screenCen).NormalizeSafe();
		const Vec2 UpVec(0.0f, -1.0f);
		const float dotProd = UpVec.Dot(OA);
		float T = PI - acos( dotProd );//atan( OA.x/OA.y );

		if (normX > 0.0f)
		{
			T = (2*PI) - T;
		}

		if( T < 0.0f )
		{
			T += 2*PI;
		}

		CRY_ASSERT_MESSAGE( T>=0.0f && T<=2*PI, string().Format( "HUD: Objective: Theta \"%f\" is out of bounds.", T ).c_str() );
		const float Tpercent = T/(2.0f*PI) *99.0f;
		frameId = int_round(Tpercent) + 1;
		CRY_ASSERT_MESSAGE( frameId>0 && frameId<=100 , string().Format( "HUD: Objective: frameId \"%d\" is out of bounds.", frameId ).c_str() );
		
		const float radius = pCvars->hud_mpObjectives_chamferRadius;
		const float cornerOffsetX = visibleScreenFraction.x - radius;
		const float cornerOffsetY = visibleScreenFraction.y - radius;

		const bool mx = ( (normX - radius) < -visibleScreenFraction.x);
		const bool gx = ( (normX + radius) > visibleScreenFraction.x);
		const bool my = ( (normY - radius) < -visibleScreenFraction.y);
		const bool gy = ( (normY + radius) > visibleScreenFraction.y);

		if( mx && my )
		{
			ApplyChamfering(normX, normY, Vec2(-cornerOffsetX, -cornerOffsetY), radius, pCvars);
		}
		else if( mx & gy )
		{
			ApplyChamfering(normX, normY, Vec2(-cornerOffsetX, cornerOffsetY), radius, pCvars);
		}
		else if( gx & gy )
		{
			ApplyChamfering(normX, normY, Vec2(cornerOffsetX, cornerOffsetY), radius, pCvars);
		}
		else if( gx & my )
		{
			ApplyChamfering(normX, normY, Vec2(cornerOffsetX, -cornerOffsetY), radius, pCvars);
		}
	}
	else
	{
		HMPO_TMPSTR_APPEND( "not rotating" );
		*pOut_OnScreen = true;
		frameId = OBJ_B;
	}

	newNormedPos.x = (normX+0.5f);
	newNormedPos.y = (normY+0.5f);

	DEBUG_MPOBJECTIVES( "[%s] visibleScreenFraction=(%.2f, %.2f) normX=%.2f normY=%.2f", tmpstr.c_str(), visibleScreenFraction.x, visibleScreenFraction.y, normX, normY );

	*pOut_FrameId = frameId;
	*pOut_pos = newNormedPos;
}

float CHUD_MPObjectives::SIconInfo::SafeEvaluation(const float screenFraction, const float length) const
{
	if (fabs(length) > FLT_EPSILON)
	{
		return screenFraction/length;
	}

	return 1.0f;
}

void CHUD_MPObjectives::SIconInfo::ApplyChamfering(float& normX, float& normY, const Vec2& cornerOrigin, const float radius, const CHUDCVars* pCvars) const
{
	if (!pCvars || pCvars->hud_mpObjectives_chamfering > 0)
	{
		Vec2 direction = Vec2(normX, normY) - cornerOrigin;
		direction.Normalize();
		direction *= radius;

		normX = cornerOrigin.x + direction.x;
		normY = cornerOrigin.y + direction.y;
	}
}

void CHUD_MPObjectives::SIconInfo::ConvertNormalizedScreenToFlashSpace( Vec3& inout_pos ) const
{
	// Flash space in this case ranges from (0,0) -> (HUDMPOBJS_ORIGWIDTH,HUDMPOBJS_ORIGHEIGHT)
	// So normalise first (x,y) in render space first.
	// The multiply by (HUDMPOBJS_ORIGWIDTH,HUDMPOBJS_ORIGHEIGHT)

	inout_pos.x *= HUDMPOBJS_ORIGWIDTH;
	inout_pos.y *= HUDMPOBJS_ORIGHEIGHT;
}

//////////////////////////////////////////////////////////////////////////

CHUD_MPObjectives::CHUD_MPObjectives()
: m_tagsCount(0)
, m_scaleFactor(0.0f)
{
	memset( m_zsortedTagInfosPrev, 0, HUD_MAX_OBJECTIVE_ICONS*sizeof(m_zsortedTagInfosPrev[HUD_MAX_OBJECTIVE_ICONS]));

	for(int i=0; i<HUD_MAX_OBJECTIVE_ICONS; ++i)
	{
		m_zsortedTagInfos[i] = i; // 0 near, HUD_MAX_OBJECTIVE_ICONS far
	}
}

CHUD_MPObjectives::~CHUD_MPObjectives()
{
}

void CHUD_MPObjectives::Init( void )
{
	const char* filename = "Scripts/HUD/HUDObjectivesToFlashFrameList.xml";
	XmlNodeRef frameMap = GetISystem()->LoadXmlFromFile( filename );
	if(frameMap)
	{
		CGameXmlParamReader frameMapReader(frameMap);

		const int numGroups = frameMapReader.GetUnfilteredChildCount();

		//  Iterate over game mode icon groups
		// Game mode groups specify which frame to goto for a particular grouped set of icons
		// i.e. the game mode group denotes frame 1, frame 1 contains a MC instance which is that group's parent MC.
		for( int groupId = 0; groupId < numGroups; groupId++ )
		{
			const XmlNodeRef groupNode = frameMapReader.GetFilteredChildAt(groupId);

			IF_UNLIKELY(groupNode == NULL)
			{
				continue;
			}

			SObjectiveIDToFrame frameInfo;
			
			const char* szName = groupNode->getAttr("name");
			groupNode->getAttr("frameId", frameInfo.m_groupFrame);
			if(frameInfo.m_groupFrame<=0)
			{
				HUDWarning( "[HUD] Objectives: Invalid frame id for objectives flash frame to objective ID!" );
				continue;
			}

			CGameXmlParamReader groupReader(groupNode);

			const int numberStates = groupReader.GetUnfilteredChildCount();
			// Iterate over each of the states getting the frame Ids of those frames which represent particular states.
			for( int statusId = 0; statusId < numberStates; statusId++ )
			{
				const XmlNodeRef stateNode = groupReader.GetFilteredChildAt(statusId);

				IF_UNLIKELY(stateNode == NULL)
				{
					continue;
				}

				const char* objectiveIdName = stateNode->getAttr("id");
				const EGameRulesMissionObjectives objectiveId = CUIMissionObjectives::GetIconId(objectiveIdName);

				stateNode->getAttr("subFrame", frameInfo.m_stateFrame);
				if(frameInfo.m_stateFrame<=0)
				{
					HUDWarning( "[HUD] Objectives: Invalid frame id for objectives flash frame to objective ID!" );
					continue;
				}

				if( m_objectToFlashFrameMap.end() == m_objectToFlashFrameMap.find(objectiveId) )
				{
					m_objectToFlashFrameMap[objectiveId] = frameInfo;
				}
				else
				{
					HUDWarning( "[HUD] Warning: Mission objectives flash frame to objective ID already defined for '%s' (%d)!", objectiveIdName, (int)objectiveId );
				}
			}
		}
	}
	else
	{
		HUDWarning( "[HUD] Warning: Mission objectives flash frame to objective ID file not found!");
	}

	IHUDAsset* pAsset = GetAsset( "MPObjectives" );
	pAsset->GetFlashPlayer()->StereoEnforceFixedProjectionDepth(true);

	for( int i=0; i<HUD_MAX_OBJECTIVE_ICONS; ++i )
	{
		m_tagInfo[i].Init( pAsset, i+1, m_objectToFlashFrameMap );
	}
}

void CHUD_MPObjectives::PreDelete( void )
{
	for( int i=0; i<HUD_MAX_OBJECTIVE_ICONS; ++i )
	{
		m_tagInfo[i].PreDelete();
	}
}

void CHUD_MPObjectives::Update( float frameTime )
{
	CActor* pClientActor = static_cast<CActor*>( gEnv->pGame->GetIGameFramework()->GetClientActor() );

	if (!pClientActor)
	{
		DEBUG_MPOBJECTIVES("Not Entering update (%s)", pClientActor == NULL ? "Null Client Actor" : "Valid Client Actor");
		return;
	}

	CHUD* pHud = g_pGame->GetHUD();
	const CHUDCVars* pCvars = pHud->GetCVars();

	// first update data : visibility, distance, screen space pos, etc.
	for( int idx=0; idx<HUD_MAX_OBJECTIVE_ICONS; idx++ )
	{
		SIconInfo& sti = m_tagInfo[idx];
		if (sti.m_entityId)
		{
			IEntity* pObjectiveEntity = gEnv->pEntitySystem->GetEntity(sti.m_entityId);
			if( !pObjectiveEntity )
			{
				CryLog("CHUD_MPObjectives::Update() has an objectiveEntity=%d that isn't resolving. Removing objective and early returning", sti.m_entityId);
				RemoveMissionObjective(sti.m_entityId, 0);
				continue;
			}
			sti.Update(frameTime);
		}
	}

	// ZSort based on distance.
	//ZSort();

	const bool spectating = (pClientActor->GetSpectatorMode() != CActor::eASM_None);

	// Update date after ZSort (variable object pointers may be obsolete).
	for( int idx=0; idx<HUD_MAX_OBJECTIVE_ICONS; idx++ )
	{
		SIconInfo& sti = m_tagInfo[idx];
		sti.PostZSortUpdate( );
		if (spectating)
		{
			sti.SetVisible(false);
		}
	}

	IHUDAsset* pAsset = GetAsset( "MPObjectives" );
	pAsset->Update(frameTime);
}

void CHUD_MPObjectives::Draw( )
{
	IHUDAsset* pAsset = GetAsset( "MPObjectives" );
	pAsset->Draw();

#if ENABLE_HUD_EXTRA_DEBUG
	if( g_pGame->GetHUD()->GetCVars()->hud_mpObjectives_debug )
	{
		string trackedEnts("");
		int numberOfTrackedEnts = 0;
		for( int i=0; i<HUD_MAX_OBJECTIVE_ICONS; i++ )
		{
			if( m_tagInfo[i].m_entityId )
			{
				numberOfTrackedEnts++;
				IActor *pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_tagInfo[i].m_entityId);
				trackedEnts.Format( "%s, %s", trackedEnts.c_str(), (pActor ? pActor->GetEntity()->GetName() : string().Format( "Unkown Actor #%d", m_tagInfo[i].m_entityId ).c_str() ) );
			}
		}
		DEBUG_MPOBJECTIVES( "Tracking %d entities: %s", numberOfTrackedEnts, trackedEnts.c_str() );
	}
#endif // ENABLE_HUD_EXTRA_DEBUG
}

void CHUD_MPObjectives::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
	case eHUDEvent_OnNewObjective :
		{
			const EntityId objectiveEntityId = static_cast<EntityId>( event.GetData(0).GetInt() );
			const EGameRulesMissionObjectives objectiveType = static_cast<EGameRulesMissionObjectives>( event.GetData(1).GetInt() );
			float progress = 0.0f;
			int priority = 0;
			const char *pNameOverride = NULL;
			const char *pColourStr = NULL;

			const unsigned int dataSize = event.GetDataSize();
			if ( dataSize >= 3 )
			{
				progress = event.GetData(2).GetFloat();
			}

			if ( dataSize >= 4 )
			{
				priority = event.GetData(3).GetInt();
			}

			if ( dataSize >= 5 )
			{
				pNameOverride = static_cast<const char*>(event.GetData(4).GetPtr());
			}

			if (dataSize >= 6 )
			{
				pColourStr = static_cast<const char *>(event.GetData(5).GetPtr());
			}

			NewMissionObjective( objectiveEntityId, objectiveType, progress, priority, pNameOverride, pColourStr );
		}
		break;
	case eHUDEvent_OnRemoveObjective :
		{
			EntityId targetId = static_cast<EntityId>( event.GetData(0).GetInt() );
			int priority = 0;
			if( event.GetDataSize() == 2 )
			{
				priority = event.GetData(1).GetInt();
			}
			RemoveMissionObjective( targetId, priority );
		}
		break;
	case  eHUDEvent_OnHUDUnload:
		{
			for(int curIdx=0; curIdx<HUD_MAX_OBJECTIVE_ICONS; ++curIdx )
			{
				m_tagInfo[curIdx].Clear();
			}
		}
		break;
	case eHUDEvent_OnEndBlind : // Fall through intentional
	case eHUDEvent_OnSpawn :
		m_objectivesRootDI.SetAlpha(100.0f);
		break;
	case eHUDEvent_ObjectivesUpdateText :
		{
			const EntityId objectiveEntityId = static_cast<EntityId>( event.GetData(0).GetInt() );
			const char* msg = static_cast<const char*>( event.GetData(1).GetPtr() );
			assert(msg);

			const int objectiveIdx = GetIconIdxForEntity( objectiveEntityId );

			if( objectiveIdx >= 0)
			{
				m_tagInfo[objectiveIdx].SetBottomText(msg);
			}
		}
		break;
	case eHUDEvent_ObjectiveUpdateClock :
		{
			const EntityId objectiveEntityId = static_cast<EntityId>( event.GetData(0).GetInt() );
			const int frame = event.GetData(1).GetInt();
			
			const int objectiveIdx = GetIconIdxForEntity( objectiveEntityId );

			if( objectiveIdx >= 0)
			{
				m_tagInfo[objectiveIdx].SetClockFrame(frame);
			}
		}
		break;
	default :
		assert( event.eventType == eHUDEvent_OnBlind );
		//don't want to alpha out the map screen
		m_objectivesRootDI.SetAlpha(100.0f*event.GetData(0).GetFloat());
		break;
	}
}


void CHUD_MPObjectives::ZSort( void )
{
	// z sort
	memcpy(&m_zsortedTagInfosPrev, &m_zsortedTagInfos, HUD_MAX_OBJECTIVE_ICONS*sizeof(m_zsortedTagInfos[0]) );

	for(int i = 0; i < HUD_MAX_OBJECTIVE_ICONS; i++)
	{
		if( m_tagInfo[i].m_entityId > 0 ) // have a tracked entity
		{
			const float di = m_tagInfo[i].m_distance;
			m_zsortedTagInfos[i] = i;

			for(int j = 0; j < i; j++)
			{
				const float dj = m_tagInfo[j].m_distance;
				if( di > dj && m_tagInfo[j].m_entityId > 0 ) // di is further away and have a tracked entity)
				{
					// shift j down 1
					memmove((void*)&m_zsortedTagInfos[j+1],(const void*)&m_zsortedTagInfos[j], (i-j)*sizeof(m_zsortedTagInfos[0]) );

					// insert i at j
					m_zsortedTagInfos[j] = i;
					break;
				}
			}
		}
	}

#if ENABLE_HUD_EXTRA_DEBUG
	if( g_pGame->GetHUD()->GetCVars()->hud_mpObjectives_debug )
	{
		string curZ;
		string prevZ;
		for(int i = 0; i < HUD_MAX_OBJECTIVE_ICONS; i++)
		{
			curZ.Format( "%s, %d", curZ.c_str(), m_zsortedTagInfos[i] );
			prevZ.Format( "%s, %d", prevZ.c_str(), m_zsortedTagInfosPrev[i] );
		}
		DEBUG_MPOBJECTIVES( "%s", curZ.c_str() );
		DEBUG_MPOBJECTIVES( "%s", prevZ.c_str() );
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	// update flash depths
	for(int i = 0; i < HUD_MAX_OBJECTIVE_ICONS; i++)
	{
		const int newTagRepresentationDepth  = m_zsortedTagInfos[i];
		int prevTagRepresentationDepth = m_zsortedTagInfosPrev[i];
		if( newTagRepresentationDepth != prevTagRepresentationDepth )
		{
			const int flashDepthId = (i+1);

			assert(newTagRepresentationDepth >= 0 && newTagRepresentationDepth < HUD_MAX_OBJECTIVE_ICONS);
			if( m_tagInfo[newTagRepresentationDepth].m_curDepth != flashDepthId )
			{
				if( flashDepthId != m_tagInfo[prevTagRepresentationDepth].m_curDepth )
				{// need to find the correct element to swap with
					for(int k = 0; k < HUD_MAX_OBJECTIVE_ICONS; k++)
					{
						if( m_tagInfo[k].m_curDepth == flashDepthId )
						{
							//if( i!=k )
							{
								prevTagRepresentationDepth = k;
								break;
							}
						}
					}
				}

				// this call simply readdressed the flash rep used for this flag.
				m_tagInfo[newTagRepresentationDepth].ZSwapWith( flashDepthId, m_tagInfo[prevTagRepresentationDepth] );
			}
		}
	}
}

void CHUD_MPObjectives::RecalcScaleFactor( void )
{
	// Assuming that the asset was designed at a specific resolution
	// set the scale factor for the icon contained within so that 
	// the objective icon appear a consistent size across resolutions.
	m_scaleFactor = HUDMPOBJS_ORIGHEIGHT * ScreenLayoutManager::GetInvRenderHeight();
}

const int CHUD_MPObjectives::GetIconIdxForEntity( const EntityId entityId ) 
{
	int firstFree = -1;
	for(int i=0; i<HUD_MAX_OBJECTIVE_ICONS; ++i)
	{
		if( m_tagInfo[i].m_entityId == entityId )
		{
			return i;
		}
		else if( firstFree==-1 && m_tagInfo[i].m_entityId == 0 )
		{
			firstFree = i;
		}
	}

	return firstFree;
}

void CHUD_MPObjectives::NewMissionObjective( const EntityId objectiveEntityId, const EGameRulesMissionObjectives objectiveType, const float progress, const int priority, const char *pNameOverride, const char *pColourStr )
{
	TObjectiveToFlashMap::const_iterator iterator = m_objectToFlashFrameMap.find( objectiveType );

	if( iterator == m_objectToFlashFrameMap.end() )
	{
		return;
	}

	const SObjectiveIDToFrame& frames = iterator->second;
	const int objectiveIdx = GetIconIdxForEntity( objectiveEntityId );
	const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( objectiveType );

	const char *pName = EMPTY_STRING;
	if (iconData.m_doShowEntityName)
	{
		if (pNameOverride)
		{
			pName = pNameOverride;
		}
		else
		{
			if (objectiveEntityId)
			{
				IEntity *pEntity = gEnv->pEntitySystem->GetEntity(objectiveEntityId);
				if (pEntity)
				{
					// Default to entity name
					pName = pEntity->GetName();
				}
			}
		}
	}

	m_tagInfo[objectiveIdx].Set( objectiveEntityId, Vec3(0.0f, 0.0f, 0.0f), 1.0f, 0.0f, true, iconData.m_doShowEntityName, iconData.m_useVisTable, pName, pColourStr );
	m_tagInfo[objectiveIdx].SetIcon( &frames, objectiveType );
}


void CHUD_MPObjectives::RemoveMissionObjective( const EntityId objectiveEntityId, const int priority )
{
	const int objectiveIdx = GetIconIdxForEntity( objectiveEntityId );

	if( objectiveIdx >= 0)
	{
		m_tagInfo[objectiveIdx].Clear();
	}
}

#undef EMPTY_STRING
