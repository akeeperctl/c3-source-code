#ifndef __HUD_MPOBJECTIVES_H___
#define __HUD_MPOBJECTIVES_H___

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUD.h"
#include <CryFixedArray.h>
#include "GameRulesTypes.h"

#include <IFlashPlayer.h>

//////////////////////////////////////////////////////////////////////////

#define HUD_MAX_OBJECTIVE_ICONS 16

#define HUD_OBJ_NUMBER_STRINGS_TOP 2
#define HUD_OBJ_NUMBER_STRINGS_BOTTOM 2

//////////////////////////////////////////////////////////////////////////

class CHUD_MPObjectives : public CHUDObject //, public CTagnameCommon
{
private :

	struct SObjectiveIDToFrame 
	{
		int m_groupFrame;
		int m_stateFrame;
		int8 m_idx;
	};

	typedef std::map<EGameRulesMissionObjectives, SObjectiveIDToFrame> TObjectiveToFlashMap;

	typedef CryFixedStringT<64> TFixedString;

	struct SIconInfo 
	{
		// Each Gamemode has 1 root object with text, rotation, scale.
		// it contain each of the states.
		struct SObjectiveIconFlash
		{
			IFlashVariableObject* m_voRoot; // used for rotation (on the frame 0-100, currently)
			IFlashVariableObject* m_voObjectiveState;	
			IFlashVariableObject* m_voTextTop[HUD_OBJ_NUMBER_STRINGS_TOP];
			IFlashVariableObject* m_voTextBottom[HUD_OBJ_NUMBER_STRINGS_BOTTOM];
			IFlashVariableObject* m_voClock;	// only used by a limited number of actual icons :/
			IFlashVariableObject* m_voArrowState;

			EGameRulesMissionObjectives m_iconObjectiveId;  // ObjectiveId for this objective icon, Each IconInfo maps to exactly one objectiveID.

			SObjectiveIconFlash();
			~SObjectiveIconFlash();
			
			void Init(IHUDAsset* pAsset, const char* objectiveGroupPath, const int stateId );

			void SetState( const int frameId, const char *pTopText, const char *pTopTextColour );
			void SetRotation( const unsigned int degrees );
			void SetTopText( const char* sz, const char *colour );
			void SetBottomText( const char* sz );
			void SetClockFrame( const int inFrame);
			void SetIconVisible(const bool visible);
			void SetVisibleTopText(const bool visible);
			void SetVisibleArrow(const bool visible);

			// Called when depths are swapped.
			void ZSwapWith( SObjectiveIconFlash& inout_tn )
			{
				std::swap( m_voRoot, inout_tn.m_voRoot );
				std::swap( m_voObjectiveState, inout_tn.m_voObjectiveState );

				for(int i=0; i<HUD_OBJ_NUMBER_STRINGS_TOP; i++ )
				{
					std::swap( m_voTextTop[i], inout_tn.m_voTextTop[i] );
				}

				for(int i=0; i<HUD_OBJ_NUMBER_STRINGS_BOTTOM; i++ )
				{
					std::swap( m_voTextBottom[i], inout_tn.m_voTextBottom[i] );
				}

				std::swap (m_voClock, inout_tn.m_voClock);
				std::swap (m_voArrowState, inout_tn.m_voArrowState);
			}
		};

		// ----

		SIconInfo();
		~SIconInfo();

		void Init(IHUDAsset* pAsset, const int iconIdx, /*const*/ TObjectiveToFlashMap& objectToFlashFrameMap );
		void PreDelete( void );
		void Clear( void );
		void Update( const float frameDeltaTime /*, const EntityId lookingAt */ );
		void PostZSortUpdate( void );
		void SetVisible( const bool visible );
		void SetBottomText( const char* sz );
		void SetClockFrame( const int inFrame );

		void Set( const EntityId entityId, const Vec3& pos, const float size, const float distance, const bool visible, const bool bShowEntityName, const bool bUseVisTable, const char *pText, const char *pColourStr );

		void SetIcon( const SObjectiveIDToFrame* flashInfo, const EGameRulesMissionObjectives objectiveType );

		// Swap out the references to the flash objects used for rendering
		// for faked Z-depths in flash.
		// NB: It may be faster to use flash itself to do this; '_depth' or similar.
		void ZSwapWith( const int depth, SIconInfo& inout_ti );

	private :
		//bool CanSee( void );
		void ClampToVisibleNormalizedScreenSpace( const bool isBehind, bool bIsRight, const Vec3& in_pos, Vec3* pOut_pos, int* pOut_FrameId, bool* pOut_OnScreen ) const;
		void ConvertNormalizedScreenToFlashSpace( Vec3& inout_pos ) const;
		void ApplyChamfering(float& normX, float& normY, const Vec2& cornerOrigin, const float radius, const CHUDCVars* pCvars) const;
		float SafeEvaluation(const float screenFraction, const float length) const;
		// ----

	public :
		SObjectiveIconFlash*        m_vosIcons;     //[eGM_NUM_GAMEMODES]; // flash pointer to each frame's data one each for friend, enemy, dead.
		SFlashDisplayInfo           m_di;           // pos, alpha, size, etc. in scaleform terms.
		TFixedString								m_text;					// Text to show above the icon
		TFixedString								m_colourStr;		// Colour in hex for text
		Vec3                        m_pos;          // pos in flash-screen space.
		Vec3                        m_worldPos;     // pos in flash-screen space.
		IFlashVariableObject*       m_voIcon;       // base flash icon, rendered in screen space, flash object to apply di_tagname's properties to 
		const SObjectiveIDToFrame*  m_curFrameInfo; // which frame are we one.
		EntityId                    m_entityId;     // Entity begin tracked. Owns this data
		EGameRulesMissionObjectives m_objectiveId;  // ObjectiveId for this objective icon.
		//int                         m_size;         // Todo add back in for optimisation.
		float                       m_distance;     // distance of entity from locl player.
		float                       m_timeTillUpdateWorldPos;     // distance of entity from locl player.
		float                       m_alpha;
		int                         m_numberOfStoredIcons;
		bool                        m_visible;
		bool                        m_isOnScreen;
		bool												m_bShowEntityName;
		bool												m_bUseVisTable;

		// flash update flags and state
		//int8     m_flags;
		int8     m_curDepth;
		int8     m_lastDepth;
		int8     m_rotationFrame;

#if ENABLE_HUD_EXTRA_DEBUG // DEBUG ONLY 
		Vec3  m_normalizedScreenPos;
		Vec3  m_clampedToSafeNormalizedScreenPos;
		float m_dot;
		bool  m_isBehind;
#endif // ENABLE_HUD_EXTRA_DEBUG
	};

public :

	CHUD_MPObjectives();
	~CHUD_MPObjectives();

	//CHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void Update( float frameTime );
	virtual void Draw( void );
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

	//CTagnameCommon
	virtual void ZSort( void );
	//~CTagnameCommon

	void      RecalcScaleFactor( void );
	const int GetIconIdxForEntity( const EntityId enittyId );

	void      NewMissionObjective( const EntityId remotePlayerId, const EGameRulesMissionObjectives objectiveType, const float progress, const int priority, const char *pNameOverride, const char *pColourStr );
	void      RemoveMissionObjective( const EntityId objectiveEntityId, const int priority );

protected :

	SIconInfo           m_tagInfo[HUD_MAX_OBJECTIVE_ICONS];
	TObjectiveToFlashMap m_objectToFlashFrameMap;
	int                 m_zsortedTagInfos[HUD_MAX_OBJECTIVE_ICONS];
	int                 m_zsortedTagInfosPrev[HUD_MAX_OBJECTIVE_ICONS];
	SFlashDisplayInfo   m_objectivesRootDI;
	int                 m_tagsCount;

	float               m_scaleFactor;
};

#endif //__HUD_MPOBJECTIVES_H___
