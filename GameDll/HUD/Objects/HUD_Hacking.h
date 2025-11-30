//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2011.
// -------------------------------------------------------------------------
//  File Name        : HUD_Hacking.h
//  Author           : Dean Claassen, Jan Neugebauer
//  Description      : Controls the hacking visuals after starting hacking
//  Notice           : N/A
//
///////////////////////////////////////////////////////////////////////////////

#ifndef __HUDHACKING_H__
#define __HUDHACKING_H__

#include "HUD/Objects/HUDObject.h"
#include "FrontEnd/MinigameFramework/MinigameFrameworkTypes.h"
#include "Audio/AudioSignalPlayer.h"

#define NUM_HEXAGONS 2
#define HEXAGON_TIME_SPLIT (1.0f * __fres((float)NUM_HEXAGONS))

//////////////////////////////////////////////////////////////////////////

class CHUD_Hacking : public CHUDObject, public IMinigameEventListener
{	
private:
	enum DirtyFlags
	{
		eDF_None	= 0,
		eDF_ReloadXML = BIT(1),
		eDF_All		= 0xFF
	};

	struct SHUDHackingHex
	{
		SHUDHackingHex()
		: m_bPlayed(false)
		, m_iAnim(-1)
		, m_iPos(-1)
		, m_fTime(-1.0f)
		{}

		int			m_iAnim;
		int			m_iPos;
		float		m_fTime;
		bool		m_bPlayed;
	};

	struct SHUDHackingTextVid
	{
		SHUDHackingTextVid()
			: m_bPlayed(false)
			, m_iID(-1)
			, m_fTime(-1.0f)
		{}

		int			m_iID;
		float		m_fTime;
		bool		m_bPlayed;
	};

	struct SHUDHackingSound
	{
		SHUDHackingSound()
			: m_soundName("")
			, m_bPlayed(false)
			, m_fTime(-1.0f)
		{}

		CryFixedStringT<32> m_soundName;
		float		m_fTime;
		bool		m_bPlayed;
	};

	typedef std::vector<SHUDHackingHex> THUDHackingHexagons;
	typedef std::vector<SHUDHackingTextVid> THUDHackingVideos;
	typedef std::vector<SHUDHackingTextVid> THUDHackingText;
	typedef std::vector<SHUDHackingSound> THUDHackingSound;

	struct SHUDHackingAnim
	{
		THUDHackingHexagons m_hexagons;
		THUDHackingVideos		m_videos;
		THUDHackingText			m_text;
		THUDHackingSound		m_sound;
	};

	typedef std::vector<SHUDHackingAnim> THUDHackingAnims;

	struct SHUDHackingAnimGroup
	{
		THUDHackingAnims m_animations;
	};

	struct SHUDHackingAnimGroupTimed : public SHUDHackingAnimGroup
	{
		float m_fTimeKey;
	};

	typedef std::vector<SHUDHackingAnimGroupTimed> THUDHackingTimedAnimGroups;
	typedef std::map<CryFixedStringT<32>, SHUDHackingAnimGroup> THUDHackingCustomAnimGroups;

	enum EHUDHackingState
	{
		eHUDHackingState_None = 0,
		eHUDHackingState_HackingInProgress,
		eHUDHackingState_HackSuccess,
		eHUDHackingState_HackFailure,
	};

public:
	CHUD_Hacking();
	virtual ~CHUD_Hacking();

	//CHUDObject
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		OnFSCommand(const char* command, const char* param);
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		SetVisible(const bool show);
	//~CHUDObject

	// IMinigameEventListener
	virtual void OnMinigameEvent(const EMinigameEvent event);
	// ~IMinigameEventListener

#if !defined(_RELEASE)
	static void	ReloadXML(IConsoleCmdArgs *pArgs);
#endif

private:
	void SetHackingState(const EHUDHackingState state);
	void StopHacking();
	void StartHackingGame(const char* szMinigameName, const char* szDifficultyKey);
	void StopHackingGame(const bool success);
	void ShowHackingElements(const bool bShow);
	void ResetHexagons();
	void ResetVideos();
	void ResetText();
	void ResetSound();
	void SetHackingBlur(const bool bShow);

	bool InitDataFromXML();
	bool InitTimedAnimGroupsData(const XmlNodeRef node);
	bool InitCustomAnimGroupsData(const XmlNodeRef node);
	bool InitProgressData(const XmlNodeRef node);
	void InitAnimData(const XmlNodeRef node, SHUDHackingAnim& animData);

	void SetProgressVideo(const int iID);
	void SetProgressText(const int iID);

	CryFixedStringT<128>				m_videoPath;
	CryFixedStringT<128>				m_tempFormatStr; // Used for progression video and text strings

	THUDHackingTimedAnimGroups  m_timedAnimGroups;
	THUDHackingCustomAnimGroups m_customAnimGroups;
	SHUDHackingAnimGroup*				m_pCurrentAnimGroup;
	SHUDHackingAnim*						m_pCurrentAnim;

	IFlashVariableObject*				m_hexagons[NUM_HEXAGONS];

	IFlashVariableObject*				m_pRootObject;
	IFlashVariableObject*				m_pCenterObject; // Moves with pos of icon
	IFlashVariableObject*				m_pScreenBasedObject; // Doesn't move with pos of icon
	IFlashVariableObject*				m_pProgressVideoObject;

	CAudioSignalPlayer					m_hackingLoopSound;

	float												m_fHackingTime;
	float												m_fHackingTimer;

	float												m_fHackingSuccessTime;
	float												m_fTextSucessLength;
	float												m_fTextStartFromSucessTime;
	float												m_fPercentMatchedStartFromSucessTime;
	float												m_fSoundStartFromSuccessTime;

	float												m_fHackingFailureTime;
	float												m_fTextFailureLength;
	float												m_fTextStartFromFailureTime;
	float												m_fSoundStartFromFailureTime;

	EntityId										m_entity;
	EHUDHackingState						m_hackingState;

	bool												m_bVisible;
	bool												m_bHackingGame;

	bool												m_bTextStartFromSuccessFailureTime;
	bool												m_bPercentMatchedStartFromSucessTime;
	bool												m_bSoundStartFromSuccessFailureTime;

	static uint8								m_dirty;
};

//////////////////////////////////////////////////////////////////////////

#endif //__HUDHACKING_H__

