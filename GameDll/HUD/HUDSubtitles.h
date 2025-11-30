#ifndef __HUDSUBTITLES_H__
#define __HUDSUBTITLES_H__

#include "CryFixedArray.h"

//////////////////////////////////////////////////////////////////////////

#define MAX_SUBTITLE_CHUNKS 20


class CHUDSubtitles
{

public:

	struct SSubtitleChunk
	{
		SSubtitleChunk(const wchar_t* chunk)
		{
			m_chunk = chunk;
			m_time = 0.0f;
			m_isPause = !m_chunk.size();
		}

		CryFixedWStringT<256>		m_chunk;
		float										m_time;
		bool										m_isPause;
	};

	typedef CryFixedArray<SSubtitleChunk, MAX_SUBTITLE_CHUNKS> TSubtitleChunks;

	struct SSubtitleEntry
	{
		CryFixedStringT<128>		m_key;
		float										m_elapsed;
		float										m_time;
		//tSoundID								m_soundId;
		size_t									m_currentChunk;
		
		TSubtitleChunks					m_chunks;

		bool operator==(const char* otherKey) const
		{
			return m_key.compare(otherKey) == 0;
		}
	};

	typedef std::list<SSubtitleEntry>	TSubtitles;

	CHUDSubtitles();
	virtual ~CHUDSubtitles();

	void					Unload();

	void					Update(const float frameTime);
	//void					ShowSubtitle(ISound *pSound, const char* speakerName, const bool show);

	const TSubtitles&	GetSubtitleList() const { return m_subtitles; }
	const char*		GetSoundKey(const char* soundName, const bool includeAt = true);

private:

	void					OnSubtitlesChanged();
	//void					ShowSubtitleInternal(const char* soundKey, ISound *pSound, const char* speakerName, const bool show);
	void					SubtitleCreateChunks(CHUDSubtitles::SSubtitleEntry& entry, const wstring& localizedString, const char* speakername) const;

	TSubtitles		m_subtitles;
	string				m_tmpSoundKey;
};


//////////////////////////////////////////////////////////////////////////


#endif

