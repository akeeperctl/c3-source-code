#ifndef __MINIMAPHANDLER_H__
#define __MINIMAPHANDLER_H__


//////////////////////////////////////////////////////////////////////////
#include "HUD/HUDCVars.h"

class CMinimapHandler
{

public:

	typedef CryFixedStringT<128> TMinimapPath;

	struct SMinimapLevel
	{
		SMinimapLevel();
		bool LoadLevel(const XmlNodeRef paramNode, const char* path, const bool isDLCMap);
		const float GetAlpha(const float z) const;
		void SetAlpha(const CHUDCVars* hudCVars, const float z, IFlashVariableObject* m_map);

		TMinimapPath						m_path;
		_smart_ptr<ITexture>		m_texture;
		float										m_min;
		float										m_max;
		float										m_blend;
		float										m_alpha;
		bool										m_valid;
	};

	CMinimapHandler();

	const bool IsValid() const { return m_valid; }
	const bool IsGfx() const { return m_gfx; }
	const float GetScale() const;
	const float GetMapScale() const;
	const float GetFakeRotation() const { return m_fakeRotation; }
	const Vec2& GetStart() const { return m_start; }
	const Vec2& GetEnd() const { return m_end; }

	const char* GetPath() const { return m_path.c_str(); }

	bool LoadMap(const bool loadLevels);
	bool LoadMap(const XmlNodeRef paramNode, const char* path, const bool loadLevels, const bool isDLCLevel);
	void ConvertToRelativePosition(const Vec3& clientPos, Vec2& outPos) const;
	void ConvertFromRelativePosition(const Vec2& inPos, Vec3& outPos) const;

	const bool HasLevels() const { return m_hasLevels; }
	SMinimapLevel& GetLevel(int level) { return m_levels[level]; }
	void SetPositionAndScale(IFlashVariableObject* m_map, const Vec2& playerPos, const float mapObjectSize);
	void ZoomTo(const float zoomLevel = 0.0f);

	const static int k_mapLevels = 3;
private:
	static void SetPathAndPreloadTexture(_smart_ptr<ITexture> &texture, TMinimapPath &path, const char* inPath, const char* filename, const bool isDLCMap);

	SMinimapLevel						m_levels[k_mapLevels];

	TMinimapPath						m_path;
	_smart_ptr<ITexture>		m_texture;

	Vec2										m_start;
	Vec2										m_end;
	float										m_scale;
	float										m_mapScale;
	float										m_fakeRotation;
	float										m_menuMapZoom;
	float										m_targetMenuMapZoom;
	float										m_currentMenuMapZoom;

	bool										m_valid;
	bool										m_gfx;
	bool										m_hasLevels;
};


//////////////////////////////////////////////////////////////////////////

#endif //__MINIMAPHANDLER_H__

