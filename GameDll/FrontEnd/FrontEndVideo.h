#ifndef __FRONTENDVIDEO_H__
#define __FRONTENDVIDEO_H__

//////////////////////////////////////////////////////////////////////////

#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEndTypes.h"

//////////////////////////////////////////////////////////////////////////
enum EFrontEndVideoFlags
{
	eVideoFlag_Skippable = BIT(0),
	eVideoFlag_Background = BIT(1),
	eVideoFlag_Queue = BIT(2),
	eVideoFlag_KeepAspectRatio = BIT(3),
	eVideoFlag_CoverFullScreen = BIT(4),
	eVideoFlag_Subtitles = BIT(5),
	eVideoFlag_ShowFollowUpAnimation = BIT(6),
	eVideoFlag_KeepBackgroundMusic = BIT(9),
	eVideoFlag_BlackBackground = BIT(10),
	eVideoFlag_MusicFadeInsteadPause = BIT(11),
	eVideoFlag_ForceSubtitles = BIT(12),
	eVideoFlag_DisableSceneRendering = BIT(13),
	eVideoFlag_IsLoadingVideo = BIT(14),
	eVideoFlag_ShowingHints = BIT(15),
	eVideoFlag_Default = eVideoFlag_Skippable | eVideoFlag_Queue | eVideoFlag_KeepAspectRatio | eVideoFlag_CoverFullScreen,
};

enum EFrontEndVideoStatus
{
	eVideoStatus_PrePlaying	= 0,
	eVideoStatus_Playing		= 1,
	eVideoStatus_Stopped		= 2,
	eVideoStatus_Finished		= 3,
	eVideoStatus_Error			= 4,
};


struct IFrontEndVideoListener
{
	virtual	~IFrontEndVideoListener(){}
	virtual void OnVideoFinished(const bool finishedCorrectly) = 0;
};


class CFrontEndVideo : public IFSCommandHandler
{
public:

	struct SFrontEndVideoFile
	{
		CryFixedStringT<128>		m_file;
		CryFixedStringT<128>		m_overlay;
		uint32									m_videoOptions;
		int											m_audioChannel;
		int											m_voiceChannel;
		IFrontEndVideoListener*	m_pListener;
		uint16									m_flags;
	};

	CFrontEndVideo();
	virtual ~CFrontEndVideo();

	// IFSCommandHandler
	virtual void HandleFSCommand(const char* pCommand, const char* pArgs, void* pUserData = 0) {}
	// ~IFSCommandHandler

  float GetVideoLength(const char* videoPath);
	bool PlayVideo(const char* pVideoFile, uint16 flags = eVideoFlag_Default, IFrontEndVideoListener* pListener = NULL, const char* pOverlay = "", unsigned int videoOptions = 0, int audioCh = 0, int voiceCh = -1);
	void PauseCurrentVideo(const bool bPause);
	void StopCurrentVideo();
	bool OnInputEvent(const SInputEvent &rInputEvent);
	void Update(const float frameTime, bool bAdvance, bool bRender);

	void RemoveListener(IFrontEndVideoListener* pListener);
	void Clear();

	uint16 GetFlags() const { return m_videoFlags; }

	ILINE IFlashPlayer* GetFlashPlayer() const {return m_pFlashPlayer;}

	ILINE bool IsPlaying() const { return m_pFlashPlayer!=NULL; }
	ILINE bool IsBackground() const { return (m_videoFlags&eVideoFlag_Background) != 0; }
	void SkipVideo(int count = 1);
	ILINE size_t NumVideosInQueue() const { return m_queue.size(); }

	void OnUpdateWhileLoading(float fDt);

	void SetupMPHints();
	int ChooseLocalizedAudioChannel();
	int ChooseLocalizedSubtitleChannel();

	void SetReenableBgMoviesOnMoviesDone(const bool bReenableBgMoviesOnMoviesDone) { m_bReenableBgMoviesOnMoviesDone = bReenableBgMoviesOnMoviesDone; }

	void ForceSkipVideos();

private:

	bool PlayVideoInternal(const char* pVideoFile, uint16 flags, IFrontEndVideoListener* pListener, const char* pOverlay, unsigned int videoOptions, int audioCh, int voiceCh);

	void SkipNextVideo();
  void ReadVideoLength();

	void UpdateSubtitles(float frameTime);
	void UpdateControlScheme(const EControlScheme controlScheme);

	EFrontEndVideoStatus GetCurrentStatus();

	void UpdateViewport(IFlashPlayer* pFlashPlayer, const uint16 flags);
	void SetViewportIfChanged(IFlashPlayer* pFlashPlayer, const int x, const int y, const int width, const int height, const float pixelAR);

	typedef std::vector<SFrontEndVideoFile>	TVideoQueue;

  typedef std::map<uint32, float> TVideoDuration;
  TVideoDuration m_videoDurationContainer;

	TVideoQueue							m_queue;

	CryFixedStringT<64>			m_currentSubtitle;

	IFlashPlayer*						m_pFlashPlayer;
	IFlashVariableObject*		m_skipPrompt;

	EControlScheme					m_controlScheme;

	IFrontEndVideoListener*	m_pCurrentListener;

	uint16									m_videoFlags;
	uint16									m_prePauseFlags;

	float										m_fLoadTimeInterval;

	bool										m_isPaused;
	bool										m_validSPLoadingHint;
	bool										m_bReenableBgMoviesOnMoviesDone;
};


//////////////////////////////////////////////////////////////////////////

#endif
