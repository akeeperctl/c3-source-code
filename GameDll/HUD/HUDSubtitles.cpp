#include "StdAfx.h"
#include "HUDSubtitles.h"

#include "ILocalizationManager.h"
#include "StringUtils.h"
#include "CryPath.h"
#include "HUD/HUDEventDispatcher.h"
#include "Utility/CryWatch.h"
#include "HUD/HUDUtils.h"


#define SUBTITLE_PAUSE_TIME 0.5f

//////////////////////////////////////////////////////////////////////////


CHUDSubtitles::CHUDSubtitles()
{
}



CHUDSubtitles::~CHUDSubtitles()
{
}

void CHUDSubtitles::Unload()
{
	m_subtitles.clear();
	stl::free_container(m_tmpSoundKey);
}

void CHUDSubtitles::Update(const float frameTime)
{
	bool updateFlash = false;

	for (TSubtitles::iterator iter = m_subtitles.begin(); iter != m_subtitles.end(); ++iter)
	{
		SSubtitleEntry& entry = *iter;
		float elapsed = entry.m_elapsed;
		const float time = entry.m_time;

		elapsed += frameTime;

		if(elapsed>=time)
		{
			// We make sure the sound actually stopped before updating subtitles.
			/*if (entry.m_soundId != INVALID_SOUNDID)
			{
				_smart_ptr<ISound> const pSound = gEnv->pSoundSystem->GetSound(entry.m_soundId);
				updateFlash = !pSound || (pSound && !pSound->IsPlaying());
			}
			else
			{
				updateFlash = true;
			}*/

			if (updateFlash)
			{
				m_subtitles.erase(iter);
				break;
			}
		}
		else
		{
			entry.m_elapsed = elapsed;

			size_t nextChunk = entry.m_currentChunk+1;
			if(nextChunk < entry.m_chunks.size())
			{
				float nextTime = entry.m_chunks[nextChunk].m_time;
				if(nextTime<=elapsed)
				{
					entry.m_currentChunk = nextChunk;
					updateFlash = true;
				}
			}
		}
	}
	if(updateFlash)
	{
		OnSubtitlesChanged();
	}
}



//void CHUDSubtitles::ShowSubtitle(ISound *pSound, const char* speakerName, const bool show)
//{
//	assert(pSound != 0);
//	if (pSound == 0)
//		return;
//
//	const char* soundKey = GetSoundKey(pSound->GetName());
//	ShowSubtitleInternal(soundKey, pSound, speakerName, show);
//}



//void CHUDSubtitles::ShowSubtitleInternal(const char* subtitleLabel, ISound* pSound, const char* speakerName, const bool show)
//{
//	bool updateFlash = false;
//
//	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();
//	
//	if (show)
//	{
//		TSubtitles::iterator iter = std::find(m_subtitles.begin(), m_subtitles.end(), subtitleLabel);
//		if (iter == m_subtitles.end())
//		{
//			wstring localizedString;
//			const bool found = pLocMgr->GetSubtitle(subtitleLabel, localizedString);
//			if (found)
//			{
//				SSubtitleEntry entry;
//				entry.m_key = subtitleLabel;
//				float time = 0.0f;
//				if (pSound)
//				{
//					entry.m_soundId = pSound->GetId();
//					time = ((float)pSound->GetLengthMs()) * 0.001f; // msec to sec
//				}
//				else
//				{
//					entry.m_soundId = INVALID_SOUNDID;
//				}
//
//				localizedString.replace(L"\\n", L"\n");
//				entry.m_time = max(time, 2.0f); // minimum is 2.0 seconds for now
//				entry.m_elapsed = 0.0f;
//				entry.m_currentChunk = 0;
//				SubtitleCreateChunks(entry, localizedString, speakerName);
//				if(entry.m_chunks.size())
//				{
//					m_subtitles.push_back(entry);
//					updateFlash = true;
//				}
//				else
//				{
//					GameWarning("CHUDSubtitles::ShowSubtitleInternal: Localization Entry '%s' does not result in any subtitles chunks.", entry.m_key.c_str());
//				}
//			}
//		}
//	}
//	else
//	{
//		tSoundID soundId = pSound ? pSound->GetId() : INVALID_SOUNDID;
//
//		for (TSubtitles::iterator iter = m_subtitles.begin(); iter != m_subtitles.end(); )
//		{
//			const SSubtitleEntry& entry = *iter;
//			if (entry.m_key.compare(subtitleLabel) && (soundId == INVALID_SOUNDID || entry.m_soundId == soundId))
//			{
//				iter = m_subtitles.erase(iter);
//				updateFlash = true;
//			}
//			else
//			{
//				++iter;
//			}
//		}
//	}
//	if(updateFlash)
//	{
//		OnSubtitlesChanged();
//	}
//}



const char* CHUDSubtitles::GetSoundKey(const char* soundName, const bool includeAt /*= true*/)
{
	return NULL;
	//ISoundSystem_Extended* pSoundSystem = static_cast<ISoundSystem_Extended*>(gEnv->pAudioSystem);
	//const char* soundKey = pSoundSystem ? pSoundSystem->MakeDialogKey(soundName) : "";

	//string& buf = m_tmpSoundKey;

	//buf.assign("");
	//if(includeAt)
	//{
	//	buf.append("@");
	//}
	//buf.append(soundKey);
	//// check if it already starts Languages/dialog. then replace it
	//return buf.c_str();
}



void CHUDSubtitles::OnSubtitlesChanged()
{
	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnSubtitlesChanged));
}



void CHUDSubtitles::SubtitleCreateChunks(CHUDSubtitles::SSubtitleEntry& entry, const wstring& localizedString, const char* speakername) const
{
	// no time, no chunks
	if (entry.m_time <= 0.0f)
		return;

	// look for tokens
	const wchar_t token_break[] = { L"##" };
	const wchar_t token_pause[] = { L"#p#" };
	const size_t tokenLen_break = (sizeof(token_break) / sizeof(token_break[0])) - 1;
	const size_t tokenLen_pause = (sizeof(token_pause) / sizeof(token_pause[0])) - 1;

	size_t len = localizedString.length();
	size_t pos_break = localizedString.find(token_break, 0);
	size_t pos_pause = localizedString.find(token_pause, 0);
	size_t start = 0;
	size_t nChunks = 0;
	size_t size = 0;
	size_t numPauses = 0;

	wstring speakerPlusLine(L"");
	wstring speakerPrefix(L"");
	if(!gEnv->bMultiplayer && speakername && speakername[0])
	{
		CryFixedStringT<32> tmp("");
		tmp.Format("@%s", speakername);
		speakerPrefix = CHUDUtils::LocalizeStringW(tmp.c_str());
		speakerPrefix.append(L"#:#");
	}

	while (pos_break != wstring::npos || pos_pause != wstring::npos)
	{
		const bool validBreak = pos_break != wstring::npos;

		size_t pos = pos_break;
		size_t tokenLen = tokenLen_break;

		if(!validBreak || pos_pause<pos_break)
		{
			pos = pos_pause;
			tokenLen = tokenLen_pause;
			speakerPlusLine = speakerPrefix;
			speakerPlusLine.append(localizedString.substr(start, (pos-start)).c_str());
			entry.m_chunks.push_back(SSubtitleChunk(speakerPlusLine.c_str()));
			entry.m_chunks.push_back(SSubtitleChunk(L""));
			++numPauses;
			++nChunks;
		}
		else
		{
			speakerPlusLine = speakerPrefix;
			speakerPlusLine.append(localizedString.substr(start, (pos-start)).c_str());
			entry.m_chunks.push_back(SSubtitleChunk(speakerPlusLine.c_str()));
		}

		size += (pos-start);
		++nChunks;

		start = pos+tokenLen;

		// currently ignore line-breaks and spaces after token ##
		size_t found = localizedString.find_first_not_of(L"\n ", start);
		start = (found != wstring::npos) ? found : start;

		pos_break = localizedString.find(token_break, start);
		pos_pause = localizedString.find(token_pause, start);

		if (nChunks == MAX_SUBTITLE_CHUNKS-1 && (pos_break != wstring::npos || pos_pause != wstring::npos))
		{
			GameWarning("CHUDSubtitles::SubtitleCreateChunks: Localization Entry '%s' exceeds max. number of chunks [%d]", entry.m_key.c_str(), MAX_SUBTITLE_CHUNKS);
			break;
		}
	}

	if(start<len)
	{
		speakerPlusLine = speakerPrefix;
		speakerPlusLine.append(localizedString.substr(start, (len - start)).c_str());
		entry.m_chunks.push_back(SSubtitleChunk(speakerPlusLine.c_str()));
		size += (len-start);
		++nChunks;
	}

	if(size)
	{
		const float time = entry.m_time - (SUBTITLE_PAUSE_TIME * numPauses);
		float accumulatedTime = 0.0f;

		for(size_t i=0; i<nChunks; i++)
		{
			entry.m_chunks[i].m_time = accumulatedTime;
			if(entry.m_chunks[i].m_isPause)
			{
				accumulatedTime += SUBTITLE_PAUSE_TIME;
			}
			else
			{
				size_t chunkSize = entry.m_chunks[i].m_chunk.size();
				const float chunkTime = time * ((float)chunkSize * __fres((float)size));
				accumulatedTime += chunkTime;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
