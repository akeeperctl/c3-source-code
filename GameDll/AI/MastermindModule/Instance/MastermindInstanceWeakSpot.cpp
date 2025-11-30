// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Weak Spot
// ====
// ==== A simple controller for showing the Mastermind's weak-spot.
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceWeakSpot.h"

#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "Graphics/2DRenderUtils.h"

#include "MastermindInstance.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceWeakSpot -- ModuleInstanceWeakSpot -- ModuleInstanceWeakSpot --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceWeakSpot::ModuleInstanceWeakSpot() :
	m_OwnerInstance(NULL)	
	, m_JointID((JointID)-1)
	, m_ShownFlag(false)
	, m_WeakSpotRevealStartTimeIndex(0.0f)
	, m_DebugMarkerRotationAngle(0.0f)
	, m_AlwaysShowFlag(false)
{
}


// ============================================================================
//	Setup the weak-spot controller.
//
//	In:		The owner module instance (NULL is invalid!)
//
void ModuleInstanceWeakSpot::Setup(MastermindModuleInstance* ownerInstance)
{
	assert(ownerInstance != NULL);

	m_OwnerInstance = ownerInstance;
	m_ShownFlag = false;
	m_WeakSpotRevealStartTimeIndex = 0.0f;
	LinkWithJoints();
	Hidden();
}


// ============================================================================
//	Destroy the controller (release all resources).
//
void ModuleInstanceWeakSpot::Destroy()
{
	if (m_ShownFlag)
	{
		Hide();
	}
}


void ModuleInstanceWeakSpot::Serialize(TSerialize ser)
{
	ser.BeginGroup("MastermindModuleInstanceWeakSpot");

	// Note: not everything needs to be serialized here.
	ser.Value("AlwaysShowFlag", m_AlwaysShowFlag);
	ser.Value("WeakSpotRevealStartTimeIndex", m_WeakSpotRevealStartTimeIndex);

	if (ser.IsReading())
	{
		LinkWithJoints();
	}

	ser.EndGroup();
}


// ============================================================================
//	Update the weak-spot controller.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceWeakSpot::Update(const float frameTime)
{
	const bool showWeakSpotFlag = ShouldWeakSpotBeShown();
	if (showWeakSpotFlag != m_ShownFlag)
	{
		if (showWeakSpotFlag)
		{
			Show();
		}
		else
		{
			Hide();
		}
	}

	// This is placeholder code until we get proper HUD support.
	if (g_pGameCVars->g_MastermindDebugWeakSpotMarker != 0)
	{
		if (m_ShownFlag)
		{
			RenderDebugMarker(frameTime);
		}
	}
}


// ============================================================================
//	Notify: the weak-spot is shown by intent.
//
void ModuleInstanceWeakSpot::Revealed()
{
	m_AlwaysShowFlag = true;
}


// ============================================================================
//	Notify: the weak-spot is not shown by intent.
//
void ModuleInstanceWeakSpot::Hidden()
{
	m_AlwaysShowFlag = false;
}


// ============================================================================
//	Query if the weak-spot should be shown now.
//
//	Returns:	True if it should be shown; otherwise false.
//
bool ModuleInstanceWeakSpot::ShouldWeakSpotBeShown() const
{
	if (!m_AlwaysShowFlag)
	{	// Don't show the marker when seen from behind.
		IEntity* entity = m_OwnerInstance->GetEntity();
		assert(entity != NULL);
		const Vec3& clientWorldPos = CHUDUtils::GetClientPos();
		const Vec3& entityWorldPos = entity->GetWorldPos();
		const Vec3 entityToClientVec = entityWorldPos - clientWorldPos;
		if (entity->GetWorldRotation().GetColumn1().Dot(entityToClientVec) < 0.0f)
		{
			return false;
		}
	}
	
	return true;
}


// ============================================================================
//	Show the weak-spot.
//
void ModuleInstanceWeakSpot::Show()
{
	m_ShownFlag = true;
	m_WeakSpotRevealStartTimeIndex = gEnv->pTimer->GetCurrTime();
}


// ============================================================================
//	Hide the weak-spot.
//
void ModuleInstanceWeakSpot::Hide()
{
	m_ShownFlag = false;
}


// ============================================================================
//	Link with owner instance joints.
//
void ModuleInstanceWeakSpot::LinkWithJoints()
{
	m_JointID = m_OwnerInstance->GetJointIDByName(g_MastermindWeakSpotJointName);
}


// ============================================================================
//	Retrieve the position of the weak-spot in world-space.
//
//	Out:	The world-space position of thr weak-spot (NULL is invalid!)
//
//	Returns:	True if a position was returned; otherwise false.
//
bool ModuleInstanceWeakSpot::RetrieveWeakSpotPos(Vec3* worldPos) const
{
	assert(worldPos != NULL);

	if (m_OwnerInstance == NULL)
	{
		assert(false);
		return false;
	}

	if (m_JointID == ((JointID)-1))
	{
		return false;
	}
	
	return m_OwnerInstance->RetrieveJointWorlPos(m_JointID, worldPos);
}


// ============================================================================
//	Render debug marker (temporary code until we get the HUD support!)
//
//	This function should be removed once we get proper HUD support!
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceWeakSpot::RenderDebugMarker(const float frameTime)
{
	Vec3 worldPos;

	if (!RetrieveWeakSpotPos(&worldPos))
	{
		return;
	}

	if (!CHUDUtils::IsInFront(worldPos))
	{
		return;
	}		

	IView* view = gEnv->pGame->GetIGameFramework()->GetIViewSystem()->GetActiveView();
	if (view == NULL)
	{
		return;
	}

	const float markerAngularVelocity = 3.0f;

	m_DebugMarkerRotationAngle = AngleModRad(m_DebugMarkerRotationAngle + (frameTime * markerAngularVelocity));

	IPersistantDebug* debugRenderer = gEnv->pGame->GetIGameFramework()->GetIPersistantDebug();
	assert(debugRenderer != NULL);

	debugRenderer->Begin("MastermindModuleInstanceDebugGraphics", false);

	const Vec3& lookNormal = view->GetCurrentParams()->rotation.GetColumn1();
	const Vec3& rightNormal = view->GetCurrentParams()->rotation.GetColumn0();
	const Vec3& upNormal = view->GetCurrentParams()->rotation.GetColumn2();

	const int crosshairCount = 4;
	const float crosshairOutwardsAdjust = 0.4f; // How far to push the cross hairs from the center.
	const float crosshairRadius = 0.1f; // The radius of the cross hair cylinders.
	const float crosshairLength = 1.2f; // The length of the cross hair.
	const float crosshairCameraOffset = 1.0f; // How far to move the crosshair forwards towards the camera so that it doesn't clip too much with the model.
	const float crosshairAnimationExpandDistance = 0.5f;

	Vec3 markerWorldPos = worldPos - (lookNormal * crosshairCameraOffset);

	int angleIndex;
	float angle;
	float angleSin;
	float angleCos;
	Vec3 crosshairAxis;
	const float animationOffset = sin_tpl(m_DebugMarkerRotationAngle * 2.0f) * 0.5f * crosshairAnimationExpandDistance;
	for (angleIndex = 0 ; angleIndex < crosshairCount ; angleIndex++)
	{
		angle = m_DebugMarkerRotationAngle + ((((float)angleIndex) * gf_PI2)/ (float)crosshairCount);
		sincos_tpl(angle, &angleSin, &angleCos);

		crosshairAxis = (rightNormal * angleCos) + (upNormal * angleSin);

		debugRenderer->AddCylinder(
			markerWorldPos + (crosshairAxis * (crosshairOutwardsAdjust + animationOffset + (crosshairLength * 0.5f) )),
			crosshairAxis, crosshairRadius, crosshairLength, Col_Yellow, 0.1f);
	}
}


} // namespace Mastermind
