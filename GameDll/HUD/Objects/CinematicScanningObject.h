#ifndef __HUD_CINEMATICSCANNINGOBJECT_H__
#define __HUD_CINEMATICSCANNINGOBJECT_H__

//////////////////////////////////////////////////////////////////////////

struct IHUDAsset;
struct IFlashVariableObject;

class CCinematicScanningAnimation;

//////////////////////////////////////////////////////////////////////////


class CCinematicScanningObject
{

public:

	CCinematicScanningObject();
	virtual ~CCinematicScanningObject();

	bool InitXML(const XmlNodeRef& objectNode);
	void InitFlash(IHUDAsset* pAsset);
	void ClearFlash();

	void Update(const float frameTime);

	void Start(const EntityId source, const Vec2& screenPos, const float introTime);
	void Stop();

	void UpdateResolutionData();

	ILINE const CryFixedStringT<64>& GetName() const { return m_name; }
	ILINE const bool IsPlaying() const { return m_playing; }

private:

	typedef std::vector<CCinematicScanningAnimation*> TAnimations;
	
	CryFixedStringT<64>		m_name;
	CryFixedStringT<64>		m_centerText;

	TAnimations						m_animations;

	Vec2									m_screenPos;

	Vec2									m_assetSize;
	Vec2									m_renderSize;

	IFlashVariableObject*	m_root;
	IFlashVariableObject*	m_tag;
	IFlashVariableObject* m_center;
	IFlashVariableObject* m_stretch;

	EntityId							m_source;

	float									m_timeIntro;
	float									m_timer;
	float									m_xOffset;

	bool									m_playing;
	bool									m_update2DPosition;

};

#endif //__HUD_CINEMATICSCANNINGOBJECT_H__

