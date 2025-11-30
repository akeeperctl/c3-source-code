
#ifndef __PERSISTANT_STATS_DEBUG_SCREEN_H__
#define __PERSISTANT_STATS_DEBUG_SCREEN_H__

#include "FrontEnd/Multiplayer/PersistantStatsDebugScreenDefines.h"

#if PERSISTANTS_STATS_DEBUG_SCREEN

#include "FrontEnd/MenuData.h"
#include <IInput.h>

class CPersistantStatsDebugScreen : public CMenuObject
{
public:
	CPersistantStatsDebugScreen();
	virtual ~CPersistantStatsDebugScreen();

	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Update(float frameTime);
	virtual void Close();
	virtual bool OnInputEvent( const SInputEvent &event );

protected:
	enum EDebugDrawMode
	{
		eDDM_Random,
		eDDM_Sequential,
		eDDM_SequentialChanged,

		eDDM_NumModes			// Must stay last
	};

	bool ShouldDrawStat(int& counter, bool bChanged);
	void IncrementDraw();
	void DecrementDraw();

	void DrawMessageInternal(ColorF colorF, const char* pMessage);
	ColorF GetColor(int value);
	ColorF GetColor(float value);

	const static int kStatsDrawCount;

	const static float kDrawStartX;
	const static float kDrawStartY;
	const static float kDrawStepY;
	const static float kDrawTextSize;

	std::vector<int> m_statsToDraw;

	int m_statsDrawStart;
	int m_mapStatsCount;
	int m_statsCount;

	float m_drawY;

	EDebugDrawMode m_drawMode;
};

#endif //#if PERSISTANTS_STATS_DEBUG_SCREEN
#endif //#ifndef __PERSISTANT_STATS_DEBUG_SCREEN_H__
