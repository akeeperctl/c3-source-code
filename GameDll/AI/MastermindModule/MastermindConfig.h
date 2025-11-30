// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Config
// ====
// ==== Various settings and definitions that configure the Mastermind module.
// ====
//


#pragma once

#ifndef MastermindConfig_h
#define MastermindConfig_h


namespace Mastermind
{

// ============================================================================
// ============================================================================
// ============================================================================
//
// -- Settings -- Settings -- Settings -- Settings -- Settings -- Settings --
//
// ============================================================================
// ============================================================================
// ============================================================================


// When defined we will compile code that should only be present in the editor
#if !defined(_RELEASE)
#define MASTERMIND_EDITOR_ONLY
#endif


// If this label is defined then we will use refill stations.
//#define MASTERMIND_USE_REFILL_STATIONS

// If this label is defined then we will use animation controlled
// Husk formations.
#define MASTERMIND_ANIMATION_CONTROLLED_HUSK_FORMATION
// Script functions that were only used by the old husks:
// GameAI.UnregisterSlaveFromMastermind()
// GameAI.MastermindHuskDestructorCleanUp()


// If this label is defined then we only spawn one husk every time (should
// only be used for debugging).
//#define MASTERMIND_FORCED_SPAWN_JUST_1_HUSK (1)


// If this label is defined then we use the lightning arc system for 
// rendering the linked effects (instead of the normal system).
#define MASTERMIND_USE_LIGHTNING_ARCS_FOR_LINK_EFFECT


// ===[ Resurrection: ]===

// The maximum amount of Husks that can be in existence.
static const int g_MaxHusksAmount = 20;

// The maximum amount of resurrection targets (e.g. corpses) that are allowed to be
// used (> 0). If we need more husks then we will allow the Mastermind to cheat.
static const int g_MaxResurrectionTargetsAllowed = 4;

// How long to delay before we actually start lifting dead bodies from 
// the ground during the resurrection state (>= 0.0f) (in seconds).
static const float g_HuskResurrectionLeadInDelay = 0.0f;

// How long to delay before we have covered all real corpses with enough particles
// to hide the fact that we are swapping them with fake corpses (>= 0.0f) (in seconds).
static const float g_HuskResurrectionStartCoverCorpsesWithParticlesDelay = 0.0f;

// The minimum amount of time to take to replace all the real corpses with fake ones.
// This delay is used so that the particles that cover the corpses will remain
// visible long enough (>= 0.0f) (in seconds).
static const float g_HuskResurrectionMinReplaceCorpsesWithFakesDuration = 0.0f;

// How long it takes to display the lifting animation on the corpses (>= 0.0f) (in seconds).
static const float g_HuskResurrectionAnimationLiftingDuration = 1.0f;

// How long it takes to lift the dead bodies from the ground during the 
// resurrection state (>= 0.0f) (in seconds).
static const float g_HuskResurrectionLiftingDuration = 2.0f;

// How fast the dead bodies are lifted from the ground (additional velocity) (>= 0.0f) (in meters / second).
static const float g_HuskResurrectionMinLifingSpeed = 0.1f;
static const float g_HuskResurrectionMaxLifingSpeed = 0.4f;

// How fast to accelerate the lifting of the the dead bodies (in meters / meter / second) (>= 0.0f)
static const float g_HuskFormationLiftingAccel = 2.0f;

// The maximum base velocity with which dead bodies are lifted from the ground (>= 0.0f) (in meters / seconds).
static const float g_HuskResurrectionMaxLiftingBaseSpeed = 2.5f;

// If true then we pull the corpses inwards while spinning; false if not.
static const bool g_HuskResurrectionSpinInwardsFlag = false;

// How long it normally takes to spin the Husks inwards (>= 0.0f) (in seconds).
static const float g_HuskResurrectionNormalSpiningInwardsDuration = 1.0f;

// How long to delay at the most in an attempt for make sure the player witnesses
// the conversion of corpse to husk (>= 0.0f) (in seconds).
static const float g_HuskResurrectionMaxDelayForConversionVisible = 0.5f;

// How long to wait before pulling the Husks into formation (>= 0.0f) (in seconds).
static const float g_HuskResurrectionPullIntoFormationDelay = 0.3f;

// How long it takes to pull the husks into formation (>= 0.0f) (in seconds).
static const float g_HuskResurrectionPullIntoFormationDuration = 0.5f;

// How long it takes to synchronize the Husks into their actual formation
// positions after having been pulled in (>= 0.0f) (in seconds).
static const float g_HuskResurrectionSyncIntoFormationDuration = 1.0f;

// How long it takes for the formation of husks to spin all the way upwards
// during the resurrection sequence (>= 0.0f) (in seconds).
// If the resurrection sequence takes longer then they will just keep spinning
// at the highest position.
static const float g_HuskResurrectionSpinUpwardsDuration = 1.0f;

// How close the Husks will come to the Mastermind when performing the
// corpse to husk conversion (>= 0.0f) (in meters).
static const float g_HuskResurrectionConnversionMinRadiusToMastermind = 4.5f;
static const float g_HuskResurrectionConnversionMaxRadiusToMastermind = 5.5;

// How close the Husks will come to the Mastermind during the resurrection 
// phase (>= 0.0f) (in meters).
static const float g_HuskResurrectionMinRadiusToMastermind = 1.0f;

// How long to delay before converting the next corpse into a husk (>= 0.0f)
// (in seconds).
static const float g_HuskResurrectionNextHuskConversionMinDelay = 0.05f;
static const float g_HuskResurrectionNextHuskConversionMaxDelay = 0.12f;

// The minimum and maximum angular velocity of the Husks when spinning
// around the Mastermind during resurrection (>= 0.0f) (in radians / second).
static const float g_HuskResurrectionMinAngularVelocity = 1.0f;
static const float g_HuskResurrectionMaxAngularVelocity = 3.0f;

// The minimum and maximum resurrection height offsets when spinning
// around the Mastermind during resurrection (>= 0.0f) (in meters).
static const float g_HuskResurrectionMinHeight = 3.5f;
static const float g_HuskResurrectionMaxHeight = 5.5f;

// In which direction the Husk should spin around the Mastermind while
// he is performing a resurrection (+1.0f = counter-clockwise, -1.0f = clockwise).
static const float g_HuskResurrectionSpinAngleSign = -1.0f;

// The maximum allowed height offset of the Husks relative to the Mastermind's pivot
// (in meters) (this is basically a fail-safe).
static const float g_HuskMaxHeightOffsetRelativeToMastermind = 5.0f; // Console players 'never look up' so make sure it stays in the screen.

// The Z offset to add to the Mastermind's pivot position when spawning
// Husks to retain a minimum amount of them (= cheating basically).
static const float g_CheatHuskSpawnZOffset = 1.0f;

// The cosined half view-angle of the player when we are trying to to guessimate
// if a corpse conversion would be visible to the player (>= 0.0f).
static const float g_PlayerPerceptionOfCorpseHalfCosinedVOF = cos_tpl(DEG2RAD(90.0f) * 2.0f);

// If true then Husk Replenishers will never run out; false if they should only
// be used once.
static const bool g_MastermindHuskReplenisherHasInfiniteSupply = true;


#if defined(MASTERMIND_EDITOR_ONLY)

// Debug color used during resurrection.
static const ColorF g_HuskResurrectionDebugColor = Col_Cyan;

#endif


// ===[ Formation: ]===

// The maximum smoothing factors for the husk formation. The closer to 1.0f,
// the more exact the positioning will be, but we want to smooth it a bit!

// The normal smoothing factor.
static const float g_HuskFormationNormalSmoothingFactor = 0.95f;

// The smoothing factor when Husk are being pulled into the formation.
static const float g_HuskFormationIntoFormationmoothingFactor = 0.05f;

// The smoothing factor when Husk are being 'synced' into the formation.
static const float g_HuskFormationSyncFormationmoothingFactor = 0.4f;

// The name of the joint that should be the actual pivot at which a Husk
// is positioned in world-space.
static const char g_HuskPivotJointName[] = "husk_Def_COG_JNT";

// How far to space husks apart then multiple of them are sharing a joint.
static const float g_HuskFormationSharingSpacingDistance = 0.8f;


// ===[ Offensive Formation: ]===

// The offensive formation pivot offset (in meters).
static const Vec3 g_HuskFormationOfsPivotOffset(0.0f, 0.0f, 0.7f);

// The minimum offensive radius around the husk formation pivot position (>= 0.0f) (in meters).
static const float g_HuskFormationOfsRadiusMin = 2.8f;

// The maximum offensive radius around the husk formation pivot position (>= 0.0f) (in meters).
static const float g_HuskFormationOfsRadiusMax = 3.5f;

// The minimum offensive formation wobble angular velocity 
static const float g_HuskFormationOfsWobbleAngularVelocityMin = 1.0f;

// The maximum offensive formation wobble angular velocity 
static const float g_HuskFormationOfsWobbleAngularVelocityMax = 3.0f;

// The maximum offensive formation plane angle adjust (>= 0.0f) (in radians).
static const float g_HuskFormationOfsPlaneMaxAngle = DEG2RAD(35.0f);

// The angular velocity of the entire formation (>= 0.0f) (in radians / second).
static const float g_HuskFormationOriOfsAngularVelocity = DEG2RAD(20.0f);


// ===[ Defensive Formation: ]===

// The defensive formation pivot offset (in meters).
static const Vec3 g_HuskFormationDefPivotOffset(0.0f, 0.0f, 0.5f);

// The defensive radius around the husk formation pivot position (>= 0.0f) (in meters).
static const float g_HuskFormationDefRadius = 3.0f;


// ===[ Flux formation: ]===

// The flux formation pivot offset (in meters).
static const Vec3 g_HuskFormationFLuxPivotOffset(0.0f, 0.0f, 3.0f);

// The flux radius around the husk formation pivot position (>= 0.0f) (in meters).
static const float g_HuskFormationFluxRadius = 3.0f;

// The flux formation plane angle (in radians).
static const float g_HuskFormationFluxPlaneMaxAngle = DEG2RAD(45.0f);

// The flux formation angular velocity (>= 0.0f) (in radians / second).
// This defines how fast the husks spin around the Mastermind.
static const float g_HuskFormationFluxAngularVelocity = DEG2RAD(400.0f);


// ===[ Deflector shield: ]===

// The name of the deflector shield game object extension module.
static const char g_DeflectorShieldGameObjectExtensionName[] = "DeflectorShield";


// ===[ Husk perception: ]===

// How long to suppress incoming 'enemy seen' notifications from the Husks 
// after we have just reported it to the Mastermind (this is to prevent
// cascading, because the mastermind also notifies all the other Husks
// of this event).
static const float g_HuskPerceptionNotifyCascadeDelay = 1.0f;


// ===[ Load balancing: ]===

// How long to delay between successive resurrection tracking intervals
// (>= 0.0f) (in seconds).
static const float g_ResurrectTrackingPeriod = 1.0f;


// ===[ Mastermind joints: ]===

// The name of the fall back joint where the directed EMP is launched from.
static const char g_MastermindFallBackDirectedEMPLaunchJointName[] = "DEF_Head_JNT";

// The name of the joint that represents the Mastermind's weak-spot.
static const char g_MastermindWeakSpotJointName[] = "weak_JNT";

// The number of Husk joints in the Mastermind rig (these indicate the positions
// where the Husks will be positioned at).
static const char g_MastermindHuskJointAmount = 20;

// The names of the Husk joints in the Mastermind rig (will be formatted printf() style).
static const char g_MastermindHuskJointNameTemplatePivot[] = "husk0%i_Def_COG_JNT";
static const char g_MastermindHuskJointNameTemplateUpper[] = "husk0%i_Def_Upper_Part_JNT";
static const char g_MastermindHuskJointNameTemplateLower[] = "husk0%i_Def_Lower_Part_JNT";
static const char g_MastermindHuskJointNameTemplateLeft[]  = "husk0%i_Def_Left_Part_JNT";
static const char g_MastermindHuskJointNameTemplateRight[] = "husk0%i_Def_Right_Part_JNT";

// The hand indices.
enum MastermindHandIndex
{
	MastermindHandIndex_Invalid = -1,

	MastermindHandIndex_UpperRight = 0,
	MastermindHandIndex_UpperLeft,
	MastermindHandIndex_LowerRight,
	MastermindHandIndex_LowerLeft,

	MastermindHandIndex_TotalAmount    // The total amount of hands the Mastermind has.
};

// The names of the joints that represent the Mastermind's hands.
static const char g_MastermindHandJointName1[] = "Def_R_UpperWrist_JNT";	// MastermindHandIndex_UpperRight
static const char g_MastermindHandJointName2[] = "Def_L_UpperWrist_JNT";	// MastermindHandIndex_UpperLeft
static const char g_MastermindHandJointName3[] = "Def_R_LowerWrist_JNT";	// MastermindHandIndex_LowerRight
static const char g_MastermindHandJointName4[] = "Def_L_LowerWrist_JNT";	// MastermindHandIndex_LowerLeft

// The names of the attachments on the Mastermind's hands.
static const char g_MastermindAttachmentName_HandUpperRight[] = "energyhook_rightupper_hand";	// MastermindHandIndex_UpperRight
static const char g_MastermindAttachmentName_HandUpperLeft[]  = "energyhook_leftupper_hand";	// MastermindHandIndex_UpperLeft
static const char g_MastermindAttachmentName_HandLowerRight[] = "energyhook_rightlower_hand";	// MastermindHandIndex_LowerRight
static const char g_MastermindAttachmentName_HandLowerLeft[]  = "energyhook_leftlower_hand";	// MastermindHandIndex_LowerLeft



// ===[ Target tracking: ]===

// How much the attention target must have moved from its last known position
// to be noticeable by the Mastermind (this helps suppress rapid oscillations).
static const float g_MastermindAttentionTargetLastKnowPosChangedThresholdDistance = 0.1f;


// ===[ Directed EMP: ]===

// How far to fire left or right per interval from the last known position of the attention target 
// when firing directed EMP (as part of a 'guessing game') (>= 0.0f) (in meters).
static const float g_MastermindDirectedEMPGuessAdjustInterval = 8.0f;


// ===[ Buffing: ]===

// The maximum buffable targets amount (> 0). Note: this value should be large 
// enough to never cause any problems.
static const int g_MastermindMaxBuffableTargetsAmount = 8;

// Signal names for when enough or not enough buffable candidates are in front of the Mastermind.
static const char g_MastermindBuffingEnoughCandidatesInFrontSignal[] = "OnEnoughBuffableCandidatesInFront";
static const char g_MastermindBuffingNotEnoughCandidatesInFrontSignal[] = "OnNotEnoughBuffableCandidatesInFront";

// Signal names for when enough or not enough buffed candidates are in front of the Mastermind.
static const char g_MastermindBuffingEnoughEntitiesInFrontSignal[] = "OnEnoughBuffedTroopsInFront";
static const char g_MastermindBuffingNotEnoughEntitiesInFrontSignal[] = "OnNotEnoughBuffedTroopsInFront";


// The spacing between grunts that guard the Mastermind (>= 0.0f) (in meters).
static const float g_MastermindGuardingSpacing = 2.0f;


// ===[ MindGame / button-mashing: ]===

// The ADB file name that contains the animations which are to be played on the enslaved chararacter.
static const char g_MastermindPlayerEnslaveADB[] = "Animations/Mannequin/ADB/playerEnslaveByMastermindAnims1P.adb";

// The names of the parameters that are send into the animation system to synchronize with the
// player's fight.
static const char g_MastermindAnimationParamFightProgress[] = "fightProgress";
static const char g_MastermindAnimationParamFightProgressInv[] = "fightProgressInv";

// The offset and spacing of the points where the 'tractor beam' effects between
// the Mastermind's hands and the player will be linked up.
static const float g_MastermindLinkWithPlayerEffectVerticalOffset = 1.0f;
static const float g_MastermindLinkWithPlayerEffectHorizontalSpacingOffset = 0.2f;



}; // namespace Mastermind


#endif // MastermindConfig_h