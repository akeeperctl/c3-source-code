
#include "StdAfx.h"

#include "FrontEndVideo.h"
#include "ILocalizationManager.h"
#include "GameCVars.h"
#include "Flash/Flash.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "Utility/FlashUtils.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FrontendUtils.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "HUD/ControllerButtons.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDNULLFlashVariableObject.h"

//////////////////////////////////////////////////////////////////////////

static const int VIDEOPLAYER_LOCALIZED_AUDIOCHANNEL = -1;

// this maps languages to audio channels
static const char* g_languageMapping[] =
{
	"main",			// channel 0, music and sound effects
	"english",	// channel 1
	"french",		// channel 2
	"german",		// channel 3
	"italian",	// channel 4
	"russian",	// channel 5
	"polish", 	// channel 6
	"spanish",	// channel 7
	"turkish",	// channel 8
	"japanese"  // channel 9
};

static const size_t g_languageMappingCount = (sizeof(g_languageMapping) / sizeof(g_languageMapping[0]) );

// this maps languages to subtitle channels
static const char* g_subtitleMapping[] =
{
	"main",				// channel 0, music and sound effects
	"english",		// channel 1
	"french",			// channel 2
	"german",			// channel 3
	"italian",		// channel 4
	"russian",		// channel 5
	"polish", 		// channel 6
	"spanish",		// channel 7
	"turkish",		// channel 8
	"japanese",		// channel 9
	"czech",			// channel 10
	"chineset"		// channel 11
};

static const size_t g_subtitleMappingCount = (sizeof(g_subtitleMapping) / sizeof(g_subtitleMapping[0]) );

//////////////////////////////////////////////////////////////////////////


CFrontEndVideo::CFrontEndVideo()
: m_currentSubtitle("")
, m_pFlashPlayer(NULL)
, m_pCurrentListener(NULL)
, m_skipPrompt(NULL)
, m_videoFlags(0)
, m_prePauseFlags(0)
, m_fLoadTimeInterval(0.f)
, m_controlScheme(eControlScheme_NotSpecified)
, m_isPaused(false)
, m_validSPLoadingHint(false)
, m_bReenableBgMoviesOnMoviesDone(false)
{
	m_queue.reserve(5);
  ReadVideoLength();
}



CFrontEndVideo::~CFrontEndVideo()
{
	SAFE_RELEASE(m_skipPrompt);
	SAFE_RELEASE(m_pFlashPlayer);
}



bool CFrontEndVideo::OnInputEvent(const SInputEvent &rInputEvent)
{
	if(!FrontEndUtils::IsMovementKey(rInputEvent.keyId))
	{
		if((m_videoFlags&eVideoFlag_Skippable)!=0 && (m_videoFlags&eVideoFlag_ShowFollowUpAnimation)==0)
		{
			if(m_skipPrompt)
			{
				m_skipPrompt->Invoke0("showSkipPrompt");
			}
		}
	}
	return false;
}



void CFrontEndVideo::SkipVideo(int count)
{
	if((m_videoFlags&eVideoFlag_Skippable) == 0)
		return;

	if(count)
	{
		if(m_pFlashPlayer)
		{
			m_pFlashPlayer->Invoke0("vStop");
		}

		for(int i=1; i<count; ++i)
		{
			SkipNextVideo();
		}
	}
}



void CFrontEndVideo::SkipNextVideo()
{
	SFrontEndVideoFile& file = m_queue.back();
	if(file.m_pListener)
	{
		file.m_pListener->OnVideoFinished(false);
	}
	m_queue.pop_back();
	m_isPaused = false;
}




void CFrontEndVideo::Update(const float frameTime, bool bAdvance, bool bRender)
{
	if(m_pFlashPlayer)
	{
		EFrontEndVideoStatus status = GetCurrentStatus();

		switch (status)
		{
		case eVideoStatus_Stopped:
		case eVideoStatus_Error:
			{
				if(m_pCurrentListener)
				{
					m_pCurrentListener->OnVideoFinished(false);
				}
				StopCurrentVideo();
			}
			break;
		case eVideoStatus_Finished:
			{
				if(m_pCurrentListener)
				{
					m_pCurrentListener->OnVideoFinished(true);
				}
				StopCurrentVideo();
			}
			break;
		}
	}

	if(!m_pFlashPlayer)
	{
		size_t size = m_queue.size();
		if(size>0)
		{
			SFrontEndVideoFile& file = m_queue.back();
			PlayVideoInternal(file.m_file.c_str(), file.m_flags, file.m_pListener, file.m_overlay.c_str(), file.m_videoOptions, file.m_audioChannel, file.m_voiceChannel);
			m_queue.pop_back();
		}
		else
		{
			if (m_bReenableBgMoviesOnMoviesDone)
			{
				CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
				if (pFlashFrontEnd && !pFlashFrontEnd->IsGameActive())
				{
					pFlashFrontEnd->SetBackgroundObject(true);
				}

				SetReenableBgMoviesOnMoviesDone(false);
			}
		}
		return;
	}

	if(m_pFlashPlayer)
	{
		//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
		CFlashFrontEnd* pFlashMenu = g_pGame->GetFlashMenu();

#if defined(PS3) || defined(XENON)
		const bool isPaused = (pFlashMenu ? pFlashMenu->IsInSysMenu() : false) || m_isPaused;
		if (isPaused != m_pFlashPlayer->IsPaused())
			m_pFlashPlayer->Pause(isPaused);
#endif

		if(bAdvance)
		{

			const EControlScheme controlScheme = pFlashMenu ? pFlashMenu->GetCurControlScheme() : eControlScheme_XBoxController;
			if(m_controlScheme!=controlScheme)
			{
				UpdateControlScheme(controlScheme);
				m_controlScheme = controlScheme;
			}

			UpdateViewport(m_pFlashPlayer, m_videoFlags);
			m_pFlashPlayer->Advance(frameTime);
		}

		if (bRender)
		{
			//m_pFlashPlayer->Render(true);
			m_pFlashPlayer->RenderRecordLockless();
			m_pFlashPlayer->RenderPlaybackLockless(true);
		}
	}
}



void CFrontEndVideo::Clear()
{
	if (gEnv->IsFMVPlaying())
	{
		gEnv->pLog->Log("... re-enable scene rendering after playback of FMV sequence.");
	}
	gEnv->SetFMVIsPlaying(false);

	m_fLoadTimeInterval = 0.f;
	SAFE_RELEASE(m_skipPrompt);
	SAFE_RELEASE(m_pFlashPlayer);
	m_isPaused = false;

	m_queue.clear();
}



void CFrontEndVideo::RemoveListener(IFrontEndVideoListener* pListener)
{
	TVideoQueue::iterator it = m_queue.begin();
	while(it!=m_queue.end())
	{
		TVideoQueue::iterator temp = it;
		it++;
		if(temp->m_pListener == pListener)
		{
			m_queue.erase(temp);
		}
	}
	if(m_pCurrentListener == pListener)
	{
		m_pCurrentListener = NULL;
		SkipVideo();
	}
}



int CFrontEndVideo::ChooseLocalizedAudioChannel()
{
	// returns -1 if we don't have localized audio for the language (so subtitles will be needed)

	const char* language = gEnv->pSystem->GetLocalizationManager()->GetLanguage();
	if (language == 0 || *language == 0)
		return -1; 

	for (int i = 0; i < g_languageMappingCount; ++i)
	{
		if (stricmp(g_languageMapping[i], language) == 0)
			return i;
	}

	return -1;
}



int CFrontEndVideo::ChooseLocalizedSubtitleChannel()
{
	// returns -1 if we don't have localized audio for the language (so subtitles will be needed)

	const char* language = gEnv->pSystem->GetLocalizationManager()->GetLanguage();
	if (language == 0 || *language == 0)
		return -1; 

	for (int i = 0; i < g_subtitleMappingCount; ++i)
	{
		if (stricmp(g_subtitleMapping[i], language) == 0)
			return i;
	}

	return -1;
}



bool CFrontEndVideo::PlayVideo(const char* pVideoFile, uint16 flags /*= eVideoFlag_Default*/, IFrontEndVideoListener* pListener /*= NULL*/, const char* pOverlay /*= ""*/, unsigned int videoOptions /*= 0*/, int audioCh /*= 0*/, int voiceCh /*= -1*/)
{
	bool ret = false;
	if (pVideoFile && pVideoFile[0])
	{
		if(IsPlaying())
		{
			if(flags&eVideoFlag_Queue)
			{
				SFrontEndVideoFile file;
				file.m_file = pVideoFile;
				file.m_overlay = pOverlay;
				file.m_flags = flags;
				file.m_videoOptions = videoOptions;
				file.m_audioChannel = audioCh;
				file.m_voiceChannel = voiceCh;
				file.m_pListener = pListener;
				m_queue.insert(m_queue.begin(), 1, file);
				return true;
			}
			else
			{
				if(m_pCurrentListener)
				{
					m_pCurrentListener->OnVideoFinished(false);
				}
				while(m_queue.size())
				{
					SkipNextVideo();
				}
			}
		}

		ret = PlayVideoInternal(pVideoFile, flags, pListener, pOverlay, videoOptions, audioCh, voiceCh);
	}

	return ret;
}

//////////////////////////////////////////////////////////////////////////
void CFrontEndVideo::ReadVideoLength()
{
  XmlNodeRef sFDVideosNode = gEnv->pSystem->LoadXmlFromFile(PathUtil::GetGameFolder() + "/Videos/VideoDuration.xml");
  if (sFDVideosNode)
  {
    const uint32 videoCount = sFDVideosNode->getChildCount();
    float duration;
    for (uint32 index = 0; index < videoCount; ++index)
    {
      const XmlNodeRef curNode = sFDVideosNode->getChild(index); 
      curNode->getAttr("duration", duration);
      const char* name = curNode->getAttr("name");
      if ( strlen(name) > 0 )
      {
        m_videoDurationContainer.insert(TVideoDuration::value_type( CryStringUtils::CalculateHash(name), duration));
      }
      else
      {
        CryWarning( VALIDATOR_MODULE_SCRIPTSYSTEM, VALIDATOR_WARNING, "CFrontEndVideo::ReadVideoLength: Non specified video. I'm skipping.");
      }
    }
  }
  else
  {
    CryWarning( VALIDATOR_MODULE_SCRIPTSYSTEM, VALIDATOR_ERROR, "CFrontEndVideo::ReadVideoLength: Failed to load'/Videos/VideoDuration.xml'");
  }
}

//////////////////////////////////////////////////////////////////////////
float CFrontEndVideo::GetVideoLength(const char* videoPath)
{
  TVideoDuration::iterator iter = m_videoDurationContainer.find(CryStringUtils::CalculateHash(videoPath));
  if ( iter != m_videoDurationContainer.end() )
  {
    return iter->second;
  }
  CryWarning( VALIDATOR_MODULE_SCRIPTSYSTEM, VALIDATOR_WARNING, "CFrontEndVideo::GetVideoLength: video path '%s' not found in XML", videoPath);
  return 0;
}

//////////////////////////////////////////////////////////////////////////
bool CFrontEndVideo::PlayVideoInternal(const char* pVideoFile, uint16 flags, IFrontEndVideoListener* pListener, const char* pOverlay, unsigned int videoOptions, int audioCh, int voiceCh)
{
	SAFE_RELEASE(m_skipPrompt);
	SAFE_RELEASE(m_pFlashPlayer);
	ScopedSwitchToGlobalHeap globalHeap;

	bool	ret = false;
	ICVar* pCVar = gEnv->pConsole->GetCVar("g_language");
	
	bool french = false;
	if(pCVar)
		french = stricmp(pCVar->GetString(),"french")==0;

	if(g_pGameCVars->hud_subtitles || french || (flags&eVideoFlag_ForceSubtitles)!=0)
	{
		flags |= eVideoFlag_Subtitles;
	}
	
	if (voiceCh == VIDEOPLAYER_LOCALIZED_AUDIOCHANNEL)
	{
		voiceCh = ChooseLocalizedAudioChannel();
		if (voiceCh >= 0) // we found a matching language which has localized audio, turn off subtitles
		{
			// if we have localized audio, we turn off subtitles unless somebody explicitly turned them in
			if (g_pGame->GetCVars()->hud_subtitles == 0 && (flags&eVideoFlag_ForceSubtitles)==0) // nobody turned on subtitles, so really turn off
			{
				flags &= ~eVideoFlag_Subtitles;
				CryLog("CFlashMenuObject::PlayVideo: Turning off subtitles for Video '%s' as localized version is available and Subtitle Option is not selected.", pVideoFile);
			}
		}
		else
		{
			// Use English
			voiceCh = 1;
		}
	}

	m_videoFlags = flags;
	m_pCurrentListener = pListener;

	m_fLoadTimeInterval = 0.f;
	const bool gfxFound = (strstr(pVideoFile, ".gfx") != NULL);
	if(gfxFound)
	{
		m_pFlashPlayer = CFlash::CreateSafeFlashPlayerInstance(pVideoFile, IFlashPlayer::eCat_Temp);
	}
	else
	{
		if((flags&eVideoFlag_IsLoadingVideo)==0 && ((flags&eVideoFlag_Background)!=0 || (flags&eVideoFlag_KeepBackgroundMusic)==0))
		{
			gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(true);
		}

		m_pFlashPlayer = CFlash::CreateSafeFlashPlayerInstance("/libs/ui/usm_player.gfx", IFlashPlayer::eCat_Temp);
		m_pFlashPlayer->Advance(0.f);

		if(!gEnv->bMultiplayer)
		{
			FlashUtils::CScopedFlashVariableObjectRef infoText(m_pFlashPlayer, "FollowUpAnimation.HintText");
			//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
			CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
			CRY_ASSERT(pFlashFrontEnd != NULL);
			CryFixedStringT<64> hintText;
			CryFixedWStringT<256> localizedHintText;
			pFlashFrontEnd->GetLoadingHint(hintText);
			localizedHintText = CHUDUtils::LocalizeStringW(hintText.c_str());
			infoText.Get()->SetText(localizedHintText.c_str());
			m_validSPLoadingHint = (localizedHintText.size()>0);
		}
	}

	m_pFlashPlayer->SetFSCommandHandler(this);
	m_pFlashPlayer->SetBackgroundAlpha(0.0f);
	m_pFlashPlayer->Advance(0.0f);

	if(!gfxFound)
	{
		//setup the video player for a .USM file

		const bool useSubTitles = ((flags&eVideoFlag_Subtitles) != 0);
		if(useSubTitles)
		{
			m_pFlashPlayer->SetVariable("showSubtitle", true);

#if !defined(XENON) && !defined(PS3)
			const bool psycho = g_pGameCVars->hud_psychoPsycho!=0;
			m_pFlashPlayer->SetVariable("easterEgg", SFlashVarValue(psycho));
#endif

			SFlashVarValue subtitleArgs[2] = {0, 0};
			CryFixedStringT<32> tmp;

			const size_t numSubtitleCharacters = CHUDUtils::GetNumSubtitleCharacters();
			for(size_t i=0; i<numSubtitleCharacters; ++i)
			{
				tmp.Format("@%s", CHUDUtils::GetSubtitleCharacter(i));
				subtitleArgs[0] = CHUDUtils::LocalizeStringW(tmp.c_str());
				subtitleArgs[1] = CHUDUtils::GetSubtitleColor(i);
				m_pFlashPlayer->Invoke("addSubtitleCharacter", subtitleArgs, 2);
			}

			m_pFlashPlayer->Invoke1("setSeparator", CHUDUtils::LocalizeStringW("@ui_subtitle_separator"));

			int subtitleCh = ChooseLocalizedSubtitleChannel();
			if(subtitleCh <= 0)
			{
				subtitleCh = 1;
			}
			m_pFlashPlayer->SetVariable("selectedSubtitle", subtitleCh);
		}
		else
		{
			m_pFlashPlayer->SetVariable("showSubtitle", SFlashVarValue(false));
			m_pFlashPlayer->SetVariable("selectedSubtitle", 0);
		}

		m_pFlashPlayer->SetVariable("selectedSubAudio", voiceCh);
		m_pFlashPlayer->SetVariable("canSkip", SFlashVarValue(((flags&eVideoFlag_Skippable) != 0)));
		
		m_pFlashPlayer->Invoke1("setMoviePath", pVideoFile);

		{
			CryFixedStringT<128> video(pVideoFile);
			size_t lastSlash = video.rfind('/');
			size_t totalLength = video.length();

			video = video.substr(lastSlash+1, totalLength - lastSlash);
			if(	video.length()>2 &&
					(	(video.at(0) =='f' && video.at(1)=='b') ||
					(	!video.compare("prism2.usm")))
				)
			{
				m_pFlashPlayer->Invoke1("setOverlayPath", "/libs/ui/overlays/flashbacks.gfx");
			}
			else if(pOverlay && pOverlay[0])
			{
				m_pFlashPlayer->Invoke1("setOverlayPath", pOverlay);
			}
		}


		m_pFlashPlayer->Invoke1("setFollowUpAnimation", (flags&eVideoFlag_ShowFollowUpAnimation) != 0);

		const bool bBlackBackground = ((flags&(eVideoFlag_ShowFollowUpAnimation|eVideoFlag_BlackBackground)) != 0);
		m_pFlashPlayer->Invoke1("setBlackBackground", SFlashVarValue(bBlackBackground));


		CFlashFrontEnd* pFlashMenu = g_pGame->GetFlashMenu();

		//some magic so we get the correct action button
		CControllerButtons button;
		button.SetAsset(m_pFlashPlayer, "SkipPrompt.Console.Console.ButtonIcon");
		button.SetActionButton("skip_cutscene", "default");
		button.UpdateActionButton(eControlScheme_XBoxController);
		const int buttonToSkipCutscene = button.GetIcon();
		button.ClearAsset();

		button.SetAsset(m_pFlashPlayer, "SkipMessage.Console.ButtonIcon");
		button.SetActionButton("skip_loadingscreen", "default");
		button.UpdateActionButton(eControlScheme_XBoxController);
		const int buttonToEnterGame = button.GetIcon();
		button.ClearAsset();

		CryFixedWStringT<128> skipCutsceneText(L"");

		const SActionInput* pInputData = pFlashMenu ? pFlashMenu->GetInputDataFromAction("skip_cutscene", "default", eControlScheme_KeyboardMouse) : NULL;
		if (pInputData != NULL)
		{
			CryFixedStringT<16> inputString;
			inputString.Format("@cc_%s", pInputData->input.c_str());
			skipCutsceneText = CHUDUtils::LocalizeStringW("@menu_skipcutscene_pc", inputString.c_str());
		}

		CryFixedWStringT<128> enterGameText = CHUDUtils::LocalizeStringW("@ui_loading_entergame_pc");

		m_pFlashPlayer->SetVariable("skipCutsceneTextPC", skipCutsceneText.c_str());
		m_pFlashPlayer->SetVariable("enterGameTextPC", enterGameText.c_str());
		m_pFlashPlayer->SetVariable("skipCutsceneButton", buttonToSkipCutscene);
		m_pFlashPlayer->SetVariable("enterGameButton", buttonToEnterGame);

		if(strcmp(pVideoFile, "invalid") == 0 )
		{
			m_pFlashPlayer->Invoke0("showFollowUpAnimation");
		}
		else if( strcmp( pVideoFile, "none" ) != 0 )
		{
			m_pFlashPlayer->Invoke0("vPlay");
		}

		//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
		if((flags&eVideoFlag_Skippable)!=0 && (flags&eVideoFlag_ShowFollowUpAnimation)==0)
		{
			//Don't use FE_FLASHVAROBJ_REG here. It assumes the flashplayer is the frontend flashplayer and complains
			//if variables are dangling on frontend clear. Which could certainly be the case for the video flashplayer,
			m_pFlashPlayer->GetVariable("SkipPrompt", m_skipPrompt);
			if(!m_skipPrompt)
			{
				m_skipPrompt = new CNULLFlashVariableObject();
			}
		}
		const EControlScheme controlScheme = pFlashMenu ? pFlashMenu->GetCurControlScheme() : eControlScheme_XBoxController;
		UpdateControlScheme(controlScheme);
		m_controlScheme = controlScheme;
	}

	if (flags&eVideoFlag_Subtitles)
	{
		m_currentSubtitle.clear();
	}

	ret = true;

	if((flags&eVideoFlag_KeepBackgroundMusic) == 0)
	{
		if((flags&eVideoFlag_MusicFadeInsteadPause) == 0)
		{
			gEnv->pMusicSystem->Pause(true);
		}
		else
		{
			gEnv->pMusicSystem->EndTheme(EThemeFade_FadeOut);
		}
	}

	if(ret)
	{
		gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_VIDEO, 1, 0); // Play event
	}

	const bool disableSceneRendering = (flags & eVideoFlag_CoverFullScreen) != 0 || (flags & eVideoFlag_DisableSceneRendering) != 0;
	if (disableSceneRendering)
		gEnv->pLog->Log("Disable scene rendering for playback of FMV sequence...");
	gEnv->SetFMVIsPlaying(disableSceneRendering);

	return ret;
}



void CFrontEndVideo::UpdateViewport(IFlashPlayer* pFlashPlayer, const uint16 flags)
{
	if(!pFlashPlayer)
		return;

	int videoWidth(pFlashPlayer->GetWidth());
	int videoHeight(pFlashPlayer->GetHeight());

	const int screenWidth(gEnv->pRenderer->GetNativeWidth());
	const int screenHeight(gEnv->pRenderer->GetNativeHeight());

	const float pixelAR = gEnv->pRenderer->GetPixelAspectRatio();

#if defined(XENON) || defined(PS3) //probably back buffer scaling going on so don't affect the viewport as much here

	SetViewportIfChanged(pFlashPlayer, 0, 0, screenWidth, screenHeight, __fres(pixelAR));

#else

	const float scaleX((float)screenWidth / (float)videoWidth);
	const float scaleY((float)screenHeight / (float)videoHeight);

	float scale(scaleY);

	if(flags&eVideoFlag_KeepAspectRatio)
	{
		if (flags&eVideoFlag_CoverFullScreen)
		{
			float videoRatio((float)videoWidth / (float)videoHeight);
			float screenRatio((float)screenWidth / (float)screenHeight);

			if (videoRatio < screenRatio)
				scale = scaleX;
		}
		else
		{
			if (scaleY * videoWidth > screenWidth)
				scale = scaleX;
		}
	}
	else
	{
		scale = 1.0f;
		videoWidth = screenWidth;
		videoHeight = screenHeight;
	}

	int w(int_round(videoWidth * scale));
	int h(int_round(videoHeight * scale));
	int x((screenWidth - w) / 2);
	int y((screenHeight - h) / 2);

	SetViewportIfChanged(pFlashPlayer, x, y, w, h, 1.0f);

#endif
}



void CFrontEndVideo::SetViewportIfChanged(IFlashPlayer* pFlashPlayer, const int x, const int y, const int width, const int height, const float pixelAR)
{
	int oldX, oldY, oldWidth, oldHeight = 0;
	float oldAR = 1.0f;
	pFlashPlayer->GetViewport(oldX, oldY, oldWidth, oldHeight, oldAR);
	if(x!=oldX || y!=oldY || width!=oldWidth || height!=oldHeight || fabs(oldAR-pixelAR)>FLT_EPSILON)
	{
		pFlashPlayer->SetViewport(x, y, width, height, pixelAR);
	}
}

void CFrontEndVideo::PauseCurrentVideo(const bool bPause)
{
	if(IsPlaying() && m_isPaused!=bPause)
	{
		m_isPaused = bPause;
		if(bPause)
		{
			m_pFlashPlayer->Invoke0("vPause");
			m_prePauseFlags = m_videoFlags;
			m_videoFlags |= eVideoFlag_Background;
			gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_VIDEO, 2, 0); // Pause event
		}
		else
		{
			m_videoFlags = m_prePauseFlags;
			m_pFlashPlayer->Invoke0("vResume");
			gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_VIDEO, 3, 0); // Resume event
		}
	}
}

void CFrontEndVideo::StopCurrentVideo()
{
	m_fLoadTimeInterval = 0.f;
	if(m_pFlashPlayer)
	{
		SAFE_RELEASE(m_skipPrompt);
		SAFE_RELEASE(m_pFlashPlayer);
		m_isPaused = false;
		gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_VIDEO, 0, 0); // Stop event
	}
	if (gEnv->IsFMVPlaying())
		gEnv->pLog->Log("... re-enable scene rendering after playback of FMV sequence.");
	gEnv->SetFMVIsPlaying(false);
	m_currentSubtitle.clear();
	if((m_videoFlags&eVideoFlag_KeepBackgroundMusic) == 0 && (m_videoFlags&eVideoFlag_MusicFadeInsteadPause) == 0)
	{
		gEnv->pMusicSystem->Pause(false);
	}
	gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(false);
}



EFrontEndVideoStatus CFrontEndVideo::GetCurrentStatus()
{
	if (m_pFlashPlayer)
	{
		SFlashVarValue val(0.0);
		const bool variableFound = m_pFlashPlayer->GetVariable("m_status", val);
		if(variableFound)
		{
			const EFrontEndVideoStatus status = (EFrontEndVideoStatus)int_round(val.GetDouble());
			return status;
		}
		else
		{
			FrontendWarning("A Frontend GFX video file '%s' is missing an m_status variable!",m_pFlashPlayer->GetFilePath());
		}
	}
	return eVideoStatus_Error;
}



void CFrontEndVideo::UpdateSubtitles(float frameTime)
{
	if((m_videoFlags&eVideoFlag_Subtitles) == 0)
		return;

	if (!m_pFlashPlayer)
		return;
}



void CFrontEndVideo::OnUpdateWhileLoading(float fDt)
{
	const float hintRefreshTime = !gEnv->bMultiplayer ? GetGameConstCVar(g_loadingHintRefreshTimeSP) : GetGameConstCVar(g_loadingHintRefreshTimeMP);
	float fLoadTimeInterval = m_fLoadTimeInterval;

	fLoadTimeInterval += fDt;

	bool showSavingSpinner=false;

	if (m_videoFlags & eVideoFlag_ShowingHints)
	{
		// showing hints videos are SP/MP/SP transitions support the ability to show the saving spinner if required
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		CRY_ASSERT(pFlashFrontEnd != NULL);

		pFlashFrontEnd->UpdateShowSaveMessage(fDt, false);

		showSavingSpinner	= pFlashFrontEnd->IsShowingSavingSpinner();
		//CryLog("CFrontEndVideo::OnUpdateWhileLoading() showSavingSpinner=%d", showSavingSpinner);

		FlashUtils::CScopedFlashVariableObjectRef saveSpinner(m_pFlashPlayer, "Root.SaveProgress");
		if (showSavingSpinner)
		{
			saveSpinner.Get()->SetVisible(true);
		}
		else
		{
			saveSpinner.Get()->SetVisible(false);
		}
	}

	if(!gEnv->bMultiplayer)
	{
		if (!m_validSPLoadingHint || fLoadTimeInterval >= hintRefreshTime) // in consoles, GetLoadingHint() will fail until the savegame is loaded in memory because we dont know the level name until then
		{
			CryFixedStringT<64> hintText;
			CryFixedWStringT<256> localizedHintText;
			//don't use boost ptr because its reference counting is not threadsafe and this code here is accessed from different threads
			CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
			CRY_ASSERT(pFlashFrontEnd != NULL);
			pFlashFrontEnd->GetLoadingHint(hintText);
			if (hintText.size()>0)
			{
				localizedHintText = CHUDUtils::LocalizeStringW(hintText.c_str());
				FlashUtils::CScopedFlashVariableObjectRef infoText(m_pFlashPlayer, "FollowUpAnimation.HintText");
				infoText.Get()->SetText(localizedHintText.c_str());
				m_validSPLoadingHint = true;
				fLoadTimeInterval = 0.f;
			}
		}
	}
	else
	{
		if (fLoadTimeInterval >= hintRefreshTime)
		{
			fLoadTimeInterval = 0.f;
			CryFixedStringT<64> hintText;
			CryFixedWStringT<256> localizedHintText;

			CMPMenuHub *pMPH = CMPMenuHub::GetMPMenuHub();
			if(pMPH)
			{
				pMPH->GetGeneralLoadingHint(hintText);
			}
			localizedHintText = CHUDUtils::LocalizeStringW(hintText.c_str());
			FlashUtils::CScopedFlashVariableObjectRef infoText(m_pFlashPlayer, "_root.LSMLoader.MPHintText.Text");
			infoText.Get()->SetText(localizedHintText.c_str());
		}
	}
	m_fLoadTimeInterval = fLoadTimeInterval;
}



void CFrontEndVideo::SetupMPHints()
{
	if(gEnv->bMultiplayer)
	{
		CryFixedStringT<64> hintText;

		FlashUtils::CScopedFlashVariableObjectRef infoText(m_pFlashPlayer, "_root.LSMLoader.MPHintText.Text");

		CMPMenuHub *pMPH = CMPMenuHub::GetMPMenuHub();
		hintText.Format("%s", pMPH ? pMPH->GetLoadingHintForGameMode() : "");

		infoText.Get()->SetVisible(true);
		infoText.Get()->SetText(hintText.c_str());
	}
}



void CFrontEndVideo::UpdateControlScheme(const EControlScheme controlScheme)
{
	switch(controlScheme)
	{
	case eControlScheme_Keyboard:
	case eControlScheme_KeyboardMouse:
		{
			if(m_skipPrompt)
			{
				m_skipPrompt->Invoke1("switchControlScheme", "pc");
			}
		}
		break;
	case eControlScheme_PS3Controller:
	case eControlScheme_XBoxController:
		{
			if(m_skipPrompt)
			{
				m_skipPrompt->Invoke1("switchControlScheme", "console");
			}
		}
		break;
	}
	if(m_pFlashPlayer)
	{
		m_pFlashPlayer->Invoke1("ControlSchemeChanged", SFlashVarValue((int)controlScheme));
	}
}

void CFrontEndVideo::ForceSkipVideos()
{
	m_videoFlags |= eVideoFlag_Skippable;
	SkipVideo(m_queue.size() + 1);
}

//////////////////////////////////////////////////////////////////////////
