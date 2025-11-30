#ifndef __FRONTENDAUDIO_H__
#define __FRONTENDAUDIO_H__

//////////////////////////////////////////////////////////////////////////

#include "Audio/AudioSignalPlayer.h"
#include "FrontEnd/MenuData.h"
#include "FrontEnd/FlashFrontEnd.h"

//////////////////////////////////////////////////////////////////////////

class CFrontEndAudio
{
public:

	enum EFrontEndSound
	{
		eFES_Start,
		eFES_Confirm,
		eFES_Cancel,
		eFES_Move,
		eFES_Ambient,
		eFES_EnterMenu,
		eFES_LeaveMenu,
		eFES_EnterScreen,
		eFES_LeaveScreen,
		eFES_Last
	};

	CFrontEndAudio();
	virtual ~CFrontEndAudio();

	void EnterMenu(const bool gameRunning, const CFlashFrontEnd::EFlashMenus menu);
	void LeaveMenu(const bool gameRunning, const bool wasSerializing);
	void PlaySound(const EFrontEndSound eSound, const bool bPlay);
	bool HandleCommand(const char* sound);

	void SetAudioOverrideFromScreen(const int audioIndex, const EFlashFrontEndScreens screen);
	void UnSetAudioOverride();

	void SetAudioFromScreen(const int audioIndex, const EFlashFrontEndScreens screen);
	void SetAudioFromMenu(const CFlashFrontEnd::EFlashMenus menu);
	int GetAudioIndex(const char* name);

	void InitGameType(const bool multiplayer, const bool fromInit);

	void CleanupPlayingSounds();
	bool ShouldStopEnterScreenSignalOnLeave();

#if !defined(_RELEASE)
	void DebugWatches();
	std::deque <string> m_watches;
#endif

private:
	void SetAudioOverride(const int audioIndex);
	void SetAudio(const int audioIndex);
	int GetCurrentAudio();
	const bool ShouldSetAudioFromMenu(const CFlashFrontEnd::EFlashMenus menu);

	struct SAudioSet
	{
		string m_name;
		CAudioSignalPlayer m_signals[eFES_Last];
		bool m_stopEnterSignalOnLeave;
		bool m_neverOverrideMe;

		SAudioSet() :
			m_stopEnterSignalOnLeave(false),
			m_neverOverrideMe(false)
		{

		}
	};
	
	typedef std::vector<SAudioSet> TAudioSetVector;
	TAudioSetVector m_sets;

	CFlashFrontEnd::EFlashMenus m_previousMenu;

	int m_menuSet[CFlashFrontEnd::eFlM_Last];
	EntityId m_soundListener;
	int m_currentAudio;
	int m_overrideAudio;	// able to override m_currentAudio whilst valid
	int m_overrideAudioRefCount;
};


//////////////////////////////////////////////////////////////////////////

#endif
