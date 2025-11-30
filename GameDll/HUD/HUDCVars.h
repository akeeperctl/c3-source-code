#ifndef __HUDCVARS_H__
#define __HUDCVARS_H__

//////////////////////////////////////////////////////////////////////////

#include "HUD/HUDDefines.h"

//////////////////////////////////////////////////////////////////////////

#define HUD_CVARS_NAMES_AS_WS_WITH_CLAN "[WWWW] WWWWWWWWWWWWWWWW"
#define HUD_CVARS_NAMES_AS_WS "WWWWWWWWWWWWWWWW"
#define HUD_CVARS_CLANS_AS_WS "[WWWW]"

#if defined(_RELEASE)
#define HUD_ENABLE_NON_RELEASE_CVARS 0
#else
#define HUD_ENABLE_NON_RELEASE_CVARS 1
#endif 

// NON RELEASE CVARS
// Define CVars which will not be in the final release (_RELEASE) here.
#if !(HUD_ENABLE_NON_RELEASE_CVARS)

#define HUD_CVAR_LIST_NONRELEASE_INT(f)

#define HUD_CVAR_LIST_NONRELEASE_FLOAT(f)

#else

#define HUD_CVAR_LIST_NONRELEASE_INT(f)                                                 \
						/* Menus */                                                                 \
					f(   int, hud_hideMenus )                                                     \
          f(   int, menu_useTestData)                                                   \
          f(   int, menu_namesAsWs)																											\
          f(   int, menu_debugScreenStack)                                              \
          f(   int, menu_debugWatches)                                                  \
          f(   int, menu_serverListTest_addAllServers)                                  \
          f(   int, menu_serverListTest_numServers)                                     \
          f(   int, menu_serverListTest_serversIncrements)															\
          f(   int, menu_friends_menus_debug)																						\
					f(   int, menu_friends_manager_debug)																					\
          f(   int, menu_recentplayers_manager_debug)																		\
					f(   int, menu_dogtagsUnlockAll )																							\
					f(   int, fea_debug)                                                          \
					/* hud tests. */                                                              \
					f(   int, hud_test_timeBetweenTestScreenShots )                               \
					f(   int, hud_quitAfterTest )                                                 \
					f(   int, hud_test_iterateResolutions )                                       \
					f(   int, hud_test_iterateSafeAreas )                                         \
					f(   int, hud_test_takeScreenShots )                                          \
					/* hud debug and helpers. */                                                  \
					f(   int, hud_debugActiveStates )                                             \
					f(   int, hud_debugDrawAssets )                                               \
					f(   int, hud_drawSafeAreas )                                                 \
					f(   int, hud_detach )																												\
					f(   int, hud_debugNoHUDCalls )																								\
					/* XP & Messages */                                                           \
					f(   int, hud_messages_debug )                                                \
					/* HUD Scores */                                                              \
					f(   int, hud_scores_debug )                                                  \
					/* Battle log */                                                              \
					f(   int, hud_battlelog_debug )                                               \
					/* Chat log */											                                          \
					f(   int, hud_chatlog_debug )			                                            \
          /* Crosshair */                                                               \
					f(   int, hud_Crosshair_debug )                                               \
					f(   int, hud_forceLowAmmoOn )                                                \
					/* Objectives and objective helpers */                                        \
					f(   int, hud_capturing_debug )                                               \
					/* radar */                                                                   \
					f(   int, hud_radarDebug )                                                    \
					f(	 int,	hud_minimapLevelsDebug )																						\
					/* Navigation Path */                                                         \
					f(   int, hud_navPath_debugDraw )                                             \
					/* Tag Names */                                                               \
					f(   int, hud_tagnames_debug )                                                \
					f(   int, hud_tagnames_debugdata )                                            \
					f(   int, hud_tagnames_debugZDepths )                                         \
					f(   int, hud_tagnames_forceZSwap )                                           \
					f(   int, hud_tagnames_incrementFrame )                                       \
					f(   int, hud_tagnames_disable )                                              \
					f(   int, hud_tagnames_ForceDraw )                                            \
					f(   int, hud_tagnames_randomiseIsSpeaking )                                  \
					f(   int, hud_tagnames_occlude_debug)  																				\
					f(   int, hud_tagnames_occlude_debugGraphics)  																\
					f(	 int, hud_tagnames_useOcclusion	)																					\
					f(   int, hud_tagnames_ThroughGeom_enemies )                                  \
					/* Objective Icons MP */                                                      \
					f(   int, hud_mpObjectives_debug )                                            \
					/* Hacking */														                                      \
					f(   int, hud_HackingLineOfSightEnabled )                                     \
					f(   int, hud_HackingDebugDraw )                                              \
					/* Perks */																																		\
					f(  int, hud_perk_debug )																							        \
					/* Threat Detector */																							            \
					f(   int, hud_threat_debug)                                                   \
					/* Debug Layout */																							              \
					f(   int, hud_drawCentreOfScreen )                                            \
					/* HUD Debug */																							                  \
					f(   int, hud_errors_show)                                                    \
					f(   int, hud_errors_designer_warnings)                                       \
					f(   int, hud_localize_ws_instead)                                            \
					f(   int, hud_prematch_debug )																				        \
					f(   int, hud_om_debug )																				              \
					f(   int, hud_sb_debug )                                                      \
					/* PC invites */																															\
					f(   int, hud_pc_invite_debug )																								\
					f(   int, hud_pc_invite_test )																								\



#define HUD_CVAR_LIST_NONRELEASE_FLOAT(f)																								\
					/* radar */                                                                   \
					f( float, hud_minimapOverrideRadarRange )                                     \
					f( float, hud_radarOverrideMapRotation )                                      \
					f( float, hud_radarOverrideMapScale )                                         \
					f( float, hud_minimapOverrideScale )																					\


#endif

//////////////////////////////////////////////////////////////////////////

// MAIN CVAR COLLECTION - Define ALL remaining and persistent CVars here
// Please keep the CVars grouped appropriately.
// The order that CVars are defined in this list is not important (unlike autoenums)
//   HOW TO USE : 
//			Simply define a macro function which takes two parameters the first will be the
//			type and the second will be the variable. Obviously standard XMACRO stuff applies
//			such that 'var' prints 'var' in code (without quotes)
//			such that '#var' prints '"var"' in code (without single-quotes)
#define HUD_CVAR_LIST_INT(f)                                                            \
																																												\
					HUD_CVAR_LIST_NONRELEASE_INT(f)                                               \
					                                                                              \
					/* hide hud. */                                                               \
					f(   int, hud_hide )                                                          \
					f(   int, hud_dontdestroyonrespawn )																					\
					/* XP & Messages */                                                           \
					f(	 int, hud_messages_bracketsInterpolateMethod )														\
					/* Battle log */                                                              \
					f(   int, hud_battlelog_enableFlashReadback )                                 \
					f(   int, hud_battlelog_queueSizeBeforeFast )                                 \
					f(   int, hud_battlelog_pause )                                               \
					/* Chat log */											                                          \
					f(	 int, hud_chatlog_queueSizeBeforeFast )																		\
					f(	 int, hud_chatlog_pause )																									\
          /* Crosshair */                                                               \
					f(   int, hud_Crosshair )                                                     \
					f(   int, hud_CrosshairDifficulty )                                           \
					f(   int, hud_CrosshairUseSmoothSpread )                                      \
					f(   int, hud_CrosshairHideOnReload )                                         \
          /* Interest Points */                                                         \
					f(	 int, hud_InterestPointsAtActorsHeads )																		\
					/* Objectives and objective helpers */                                        \
					f(   int, hud_objectiveLeadingMode )                                          \
					/* When Player Shot */                                                        \
					f(   int, hud_onshot_enabled )                                                \
					f(   int, hud_onshot_radarEnabled )                                           \
					/* Tagging */                                                                 \
					f(   int, hud_tagging_enabled )                                               \
					/* radar */                                                                   \
					f(   int, hud_radarTypeMP )                                                   \
					/* minimap */																																	\
					f( int,		hud_minimapLevelsEnable )																						\
					/* Navigation Path */                                                         \
					f(   int, hud_navPath_enable )                                                \
					f(   int, hud_navPath_autoClearAtEnd )                                        \
					f(   int, hud_navPath_maxPoints )                                             \
					f(   int, hud_navPath_smoothLevel )                                           \
					/* Tag Names */                                                               \
					f(   int, hud_tagnames_FadeInOutDuringEnemyLock)                              \
					f(   int, hud_tagnames_ThroughGeom_friendies )                                \
					f(   int, hud_tagnames_ThroughGeom_dead )                                     \
					f(   int, hud_tagnames_showOverCorpses )                                      \
					f(	 int, hud_tagnames_RankFontSize	)																					\
					f(	 int, hud_tagnames_occludedFriendlyShowArrows	)														\
					f(	 int, hud_tagnames_occludedEnemyShowArrows )															\
					f(	 int, hud_tagnames_occludeAll )																						\
					f(   int, hud_tagnames_occludeBoxTest )																				\
					\
					/* Objective Icons MP */                                                      \
					f(   int, hud_mpObjectives_atEdgeUseFixedDepth )															\
					f(   int, hud_mpObjectives_chamfering )                                       \
					f(	 int, hud_mpObjectives_iconRotate )																				\
					/* Menus */                                                                   \
					f(   int, hud_DPad_enable)																										\
					/* Dogtags */                                                                 \
					f(   int, hud_dogtagsEnable )													  			                \
					f(   int, hud_dogtagsHUDPopupEnable )                                         \
					f(	 int, hud_dogtagsDbgDrawSpawnImpulseHelpers )															\
					f(   int, menu_dogtagsMenuEnable )                                            \
					/* Threat Detector */																							            \
					f(   int, hud_threat_stopGrenadesExploding)                                   \
					f(   int, hud_threat_useRotationFromPlayer)                                   \
					f(   int, hud_threat_useScaledThreatLocation)                                 \
					/* Misc */                                                                    \
					f(   int, hud_DMode )                                                         \
					f(   int, hud_hitIndicators_forceShow )                                       \
					f(   int, hud_lowAmmoOn_timesOut)                                             \
					f(   int, hud_posteffects_enable)                                             \
					f(   int, hud_skipLoadingAssets)                                              \
					f(   int, hud_mpHasOwnAssets)                                                 \
					f(   int, hud_findDeepestWorkingPathOnGetVariableFail)                        \
					f(   int, hud_enable_tutorial_box )																						\
					f(   int, hud_alloc_show )                                                    \
					f(   int, hud_boot_enableForMP )                                              \
					/* Input prompts */																														\
					f(   int, hud_inputprompts_enabled )																					\
					/* Interactive msgs */																												\
					f(     int, hud_interactive_enable )																					\
					f(		 int, hud_loadingmsgs_enableperlevel )																  \
					f(		 int, hud_loadingmsgs_number )																				  \
					f(		 int, hud_deathmsgs_enableperlevel )																    \
					/* HUD Detector */																														\
					f(   int, hud_mp_use_triangle_icons )																					\
					/* DO NOT PUT ANY HUD INT CVARS AFTER THIS ONE - REQUIRED TO BE LAST*/				\
					f(		 int, hud_deathmsgs_number )																				    \
					\


#define HUD_CVAR_LIST_FLOAT(f)                                                          \
																																												\
					HUD_CVAR_LIST_NONRELEASE_FLOAT(f)                                             \
																																												\
					/* hide hud. */                                                               \
					f(   float, hud_style_InterferenceCutOff )                                    \
					f(   float, hud_style_InterferenceDecay )                                     \
					f(   float, hud_style_InterferenceRandomRateMin )                             \
					f(   float, hud_style_InterferenceRandomRateMax )                             \
					f(   float, hud_style_InterferenceRandomIntensityMin )                        \
					f(   float, hud_style_InterferenceRandomIntensityMax )                        \
					/* XP & Messages */                                                           \
					f( float, hud_messages_bracketsInterpolateScalar )														\
					f( float, hud_messages_bracketsOpeningSpeedScale )                            \
					f( float, hud_messages_bracketsClosingSpeedScale )                            \
					f( float, hud_messages_speedScale )																						\
					/* Battle log */                                                              \
					f( float, hud_battlelog_timeMuliplier_slow )                                  \
					f( float, hud_battlelog_timeMuliplier_fast )                                  \
					f( float, hud_battlelog_iconOffset )                                          \
					f( float, hud_battlelog_iconPadding )                                         \
					/* Chat log */											                                          \
					f( float, hud_chatlog_timeMuliplier_slow )																		\
					f( float, hud_chatlog_timeMuliplier_fast )																		\
					/* Crosshair */                                                               \
					f( float, hud_CrosshairSpreadMultiplier )                                     \
					f( float, hud_CrosshairMinSpread )                                            \
					f( float, hud_Crosshair_underradar_flashtime)                                 \
					f( float, hud_Crosshair_underradar_flashcount)                                \
					f( float, hud_Crosshair_ironsight_fadeInTime)	                                \
					f( float, hud_Crosshair_ironsight_fadeOutTime)						                    \
					f( float, hud_Crosshair_ironsight_fadeInDelay)						                    \
					f( float, hud_Crosshair_laser_fadeInTime)										                  \
					f( float, hud_Crosshair_laser_fadeOutTime)									                  \
					f( float, hud_Crosshair_shotgun_spreadMultiplier)															\
					f( float, hud_CrosshairHitIndicator_AfterSuitFailFadeoutMultiplier)           \
					f( float, hud_Crosshair_blinkout_startrate)																		\
					f( float, hud_Crosshair_blinkout_endrate)		   																\
					f( float, hud_Crosshair_blinkin_startrate)																		\
					f( float, hud_Crosshair_blinkin_endrate)																			\
					\
					/* Interest Points */                                                         \
					f( float, hud_InterestPointsQueryRate )                                       \
					f( float, hud_InterestPointsMinDist )	                                        \
					f( float, hud_InterestPointsMinDistSize )                                     \
					f( float, hud_InterestPointsMaxDist )	                                        \
					f( float, hud_InterestPointsMaxDistSize )                                     \
					f( float, hud_InterestPointsPingDistance )																		\
					f( float, hud_ObjectiveRangeDistance )																				\
					f( float, hud_ObjectiveTypeWriterTime )																				\
					f( float, hud_ObjectiveDisplayTime )																					\
					f( float, hud_ObjectiveFailedDisplayTime )																		\
					/* Interest Points */                                                         \
					f( float, hud_turrethud_lockRadius )                                          \
					f( float, hud_turrethud_lockTime )                                            \
					/* Hacking */					                                                        \
					f( float, hud_HackingVisibleRangeDistance )																		\
					f( float, hud_HackingHackRangeDistance )																			\
					f( float, hud_HackingMsgRefreshTime )																					\
					f( float, hud_HackingRecheckLineOfSightTimer )																\
					f( float, hud_HackingFailNoHackTime )																					\
					f( float, hud_HackingEncryptionTimeNone )																			\
					f( float, hud_HackingEncryptionTimeLight )																		\
					f( float, hud_HackingEncryptionTimeMedium )																		\
					f( float, hud_HackingEncryptionTimeStrong )																		\
					f( float, hud_HackingEncryptionTimeInsane )																		\
					f( float, hud_HackingEncryptionTimeLudicrous )																\
					f( float, hud_HackingPerkTimeReduction )																			\
					f( float, hud_HackingPerkCooldownPercentageChange )														\
					f( float, hud_HackingPerkMaximumTimeReduction )																\
					f( float, hud_HackingPerkMaximumCooldownPercentageChange )										\
					f( float, hud_HackingLookatInterpolationTime )																\
					f( float, hud_HackingInfoShowDelay )																					\
					/* stereo distances */                                                        \
					f(   float, hud_stereo_minDist )                                              \
					f(   float, hud_stereo_maxDist )                                              \
					f(   float, hud_stereo_multiplier )                                           \
					f(   float, hud_stereo_icon_depth_multiplier)																	\
					f(   float, hud_stereo_objective_icon_depth)																	\
					/* Objectives and objective helpers */                                        \
					f( float, hud_capturing_timeToExplode )                                       \
					/* Objective analysis */																											\
					f( float, hud_objanalysis_startSingleAnalyzeDelay )                           \
					f( float, hud_objanalysis_screenAnimDelay )																		\
					f( float, hud_objanalysis_lineDrawLength )																		\
					f( float, hud_objanalysis_worldAnimStartDelay )																\
					f( float, hud_objanalysis_completeSingleAnalysisDelay )                       \
					f( float, hud_objanalysis_choosingDelay )																			\
					f( float, hud_objanalysis_overrideDelay )																			\
					f( float, hud_objanalysis_completedDelay )																		\
					/* Tagging */                                                                 \
					f( float, hud_tagging_duration )                                              \
					f( float, hud_tagging_duration_assaultDefenders )                             \
					f( float, hud_tagging_colour_alerted_r )																			\
					f( float, hud_tagging_colour_alerted_g )																			\
					f( float, hud_tagging_colour_alerted_b )																			\
					f( float, hud_tagging_colour_combat_r )																				\
					f( float, hud_tagging_colour_combat_g )																				\
					f( float, hud_tagging_colour_combat_b )																				\
					/* radar */                                                                   \
					f( float, hud_radarOnShootTimeOnRadar )                                       \
					f( float, hud_radarSpottedTimeOnRadar )                                       \
					f( float, hud_radarScaleSP )																									\
					f( float, hud_radarScaleMP )																									\
					f( float, hud_radarSweepSpeed )																								\
					f( float, hud_radarSweepVisibleDistance )																			\
					f( float, hud_radarNorthRotationSP )																					\
					f( float, hud_radarNorthRotationMP )																					\
					/* minimap */																																	\
					f( float, hud_minimapLevelsZToUpdate )																				\
					f( float, hud_minimapLevelsAlphaToUpdate )																		\
					/* Navigation Path */                                                         \
					f( float, hud_navPath_updateDistance )                                        \
					f( float, hud_navPath_autoClearDistance )                                     \
					f( float, hud_navPath_minSegmentLength )                                      \
					f( float, hud_navPath_segmentLengthIncrease )                                 \
					f( float, hud_navPath_compassDistance )                                       \
					/* Weapon Select */                                                           \
					f( float, hud_WeaponSelectDisplayTime )                                       \
					/* Weapon Info */                                                             \
					f( float, hud_WeaponInfo_changeWeaponDisplayTime )                            \
					f( float, hud_WeaponInfo_changeFiremodeDisplayTime )                          \
					/* Tag Names */                                                               \
					f( float, hud_tagnames_EnemyLockOnDuration )                                  \
					f( float, hud_tagnames_EnemyTimeUntilLockObtained )                           \
					f( float, hud_tagnames_occlusionCylinderWidth )																\
					f( float, hud_tagnames_scale_minScaleGlobal )                                 \
					f( float, hud_tagnames_scale_maxScaleGlobal )                                 \
					f( float, hud_tagnames_scale_nearScale )                                      \
					f( float, hud_tagnames_scale_midScale )                                       \
					f( float, hud_tagnames_scale_farScale )                                       \
					f( float, hud_tagnames_scale_nearDist )                                       \
					f( float, hud_tagnames_scale_midDist )                                        \
					f( float, hud_tagnames_scale_farDist )                                        \
					f( float, hud_tagnames_scale_vehicleFarDist )                                 \
					f( float, hud_tagnames_zoffset_nearOffset )                                   \
					f( float, hud_tagnames_zoffset_nearDist )                                     \
					f( float, hud_tagnames_zoffset_midOffset )                                    \
					f( float, hud_tagnames_zoffset_midDist )                                      \
					f( float, hud_tagnames_zoffset_farOffset )                                    \
					f( float, hud_tagnames_zoffset_farDist )                                      \
					/* Objective Icons MP */                                                      \
					f( float, hud_mpObjectives_globalScale )                                      \
					f( float, hud_mpObjectives_shrinkWithDistance )                               \
					f( float, hud_mpObjectives_shrinkWithDistanceEdge )                           \
					f( float, hud_mpObjectives_atEdgeFixedDepthValue )														\
					f( float, hud_mpObjectives_boxWidth )																					\
					f( float,	hud_mpObjectives_boxHeight )																				\
					f( float,	hud_mpObjectives_chamferRadius )																		\
					/* Menus */                                                                   \
					f( float, hud_DPad_visual_time)																								\
					/* Dogtags */                                                                 \
					f( float, hud_dogtagsSpawnHeightBump )																				\
					f( float, hud_dogtagsSpawnDirectionalBump )																		\
					f( float, hud_dogtagsSpawnImpulseAngDegZ )																		\
					f( float, hud_dogtagsSpawnImpulseMag )																				\
					/* Explosive Detector */																											\
					f( float, hud_detector_detonationDelayFlashRate )															\
					/* Perks */																																		\
					f(float, hud_perk_iconFlashRate )																							\
					f(float, hud_perk_speedMuliplier )																						\
					f(float, hud_perk_deploymentIconScale )																				\
					f(float, hud_perk_iconFadeDelay )		      																		\
					f(float, hud_perk_iconFadeTime )															      					\
					/* Threat Detector */																							            \
					f( float, hud_threat_radius)                                                  \
					f( float, hud_threat_distanceAboveThreat)                                     \
					f( float, hud_threat_showLocalPlayersAfterXTime)                              \
					/* Misc */                                                                    \
					f( float, hud_hitIndicators_timeOnScreen )                                    \
					f( float, hud_hitIndicators_depth )                                           \
					f( float, hud_warningDisplayTimeSP )                                          \
					f( float, hud_warningDisplayTimeMP )                                          \
					f( float, hud_warningDisplayTimeMP_lowEnergy)                                 \
					f( float, hud_cgf_positionBase )																							\
					f( float, hud_cgf_positionScaleFOV )																					\
					f( float, hud_cgf_positionUpScale )																						\
					f( float, hud_cgf_positionRightScale )																				\
					f( float, hud_double_taptime)																									\
					f( float, hud_scannedExternalTime)																						\
					f( float, hud_hitEMPTime )																										\
					/* Controller mouse */                                                        \
					f( float, hud_controllerMouse_speed )                                         \
					/* Input prompts */																														\
					f( float, hud_inputprompts_dropPromptTime )																		\
					/* Custom text display */																											\
					f( float, hud_customtext_initialAnimDelay )																		\
					f( float, hud_customtext_afterTextFadeAnimDelay )	 														\
					/* Interactive msgs */																												\
					f(   float, hud_interactive_fadein )																					\
					f(   float, hud_interactive_fadeout )																					\
					f(   float, hud_interactive3d_fadein )																				\
					f(   float, hud_interactive3d_fadeout )																				\
					/* Visor */																																		\
					f( float, hud_visor_failedrescantime )																				\
					/* Overscan borders */																												\
					f( float, hud_overscanBorder_defaultDepth )																		\
					f( float, hud_overscanBorder_depthScale )																			\
					/* Render in nearest - avoids precision problems by rendering in camera space */ \
					f( int, hud_renderInNearest )																									\



//The HUD Cvars are not encapsulated in a struct like the perk cvars, so we need a marker for the start of the block.
#define HUD_CVAR_LIST_START int __HUDCVARSSTART;


//////////////////////////////////////////////////////////////////////////

// A simple macro function to pass to the HUD_CVAR_LIST(f)
// simply instantiates the variable with it's type.
#define INSTANTIATE_CVARS(myType,myName) myType myName;

//////////////////////////////////////////////////////////////////////////

// Main HUD Cvars class.

class CHUDCVars
{

public:

	CHUDCVars();
	virtual     ~CHUDCVars();

private :

	void        ReadCvarData( void );
	void        RegisterCallBacks( void );
	void        RegisterCMDS( void );
	void        RegisterConsoleCommandsAndVars( void );
	void        UnregisterConsoleCommandsAndVars( void );

public :

	// Console CMDS
	static void CmdOnHideHUD(ICVar* pCVar);
#if !defined(_RELEASE)
	static void	CmdReloadHUD(IConsoleCmdArgs *pArgs);
	static void CmdUpdatePostEffectFlag(ICVar* pCVar);
	static void	CmdActivateState(IConsoleCmdArgs *pArgs);	
	static void CmdCreateStateWithSingleObject(IConsoleCmdArgs *pArgs);
	static void CmdClearDebugState(IConsoleCmdArgs *pArgs);	
	static void	CmdOnCrosshairSelected(ICVar* pCVar);
	static void CmdReloadUI(IConsoleCmdArgs* pArgs);
	static void CmdFrontEndRefreshPage(IConsoleCmdArgs* pArgs);
	static void CmdFrontEndCommand(IConsoleCmdArgs* pArgs);
	static void CmdFrontEndNewDisplayFlags(IConsoleCmdArgs *pArgs);
	static void CmdFrontEndHostMigration(IConsoleCmdArgs *pArgs);
	static void CmdFrontEndAddWarning(IConsoleCmdArgs *pArgs);
	static void CmdHUDCustomTextMsg(IConsoleCmdArgs *pArgs);
	static void CmdHUDSetInteractionMsg(IConsoleCmdArgs *pArgs);
	static void CmdHUDClearInteractionMsg(IConsoleCmdArgs *pArgs);
	static void CmdListLoadingHints(IConsoleCmdArgs *pArgs);
	static void CmdToggleBattleAreaState(IConsoleCmdArgs* pArgs);
	static void CmdForceDrawAll( IConsoleCmdArgs *pArgs );

	static void CmdOnChangeThreatType_UseRotationFromPlayer(ICVar* pCVar);
	static void CmdOnChangeThreatType_UseScaledThreatLocation(ICVar* pCVar);
	
#endif //!defined(_RELEASE)

	static void CmdFrontEndSwitchPage(IConsoleCmdArgs* pArgs);

	void GetMemoryUsage(ICrySizer *pSizer) const
	{	
		pSizer->AddObject(this, sizeof(*this));
	}

public:

	// CVar Defs
	HUD_CVAR_LIST_START
	HUD_CVAR_LIST_INT(INSTANTIATE_CVARS);
	HUD_CVAR_LIST_FLOAT(INSTANTIATE_CVARS);

	ICVar*      hud_debugDrawAssets_search;
	ICVar*      hud_colour_enemy;
	ICVar*      hud_colour_friend;
	ICVar*      hud_colour_squaddie;
	ICVar*      hud_colour_localclient;

#if !defined(_RELEASE)
	ICVar*      hud_loadingmsgs_overridemsg_sp;
	ICVar*      hud_deathmsgs_overridemsg_sp;
	ICVar*      hud_loadingmsgs_overridemsg_mp;
	ICVar*      hud_nyfeed_overridemsg;
	ICVar*      hud_nyfeed_overridemsg_type;
#endif

#if ENABLE_HUD_EXTRA_DEBUG
	ICVar*      menu_testdata_string;
#endif
};


//////////////////////////////////////////////////////////////////////////

#endif


