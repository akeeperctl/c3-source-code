#ifndef __HUD_CINEMATICSCANNINGANIMATION_H__
#define __HUD_CINEMATICSCANNINGANIMATION_H__

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;

struct IHUDAsset;

//////////////////////////////////////////////////////////////////////////


class CCinematicScanningAnimation
{

public:

	CCinematicScanningAnimation();
	virtual ~CCinematicScanningAnimation();

	virtual bool InitXML(const XmlNodeRef& animNode);
	virtual void InitFlash(IHUDAsset* pAsset);
	virtual void ClearFlash();
	virtual void ResetTimer();

	virtual void Update(const float frameTime);

protected:

	virtual void Start();
	virtual void Stop();

	CryFixedStringT<128>	m_file;

	IFlashVariableObject*	m_player;

	float									m_timeStart;
	float									m_timeEnd;
	float									m_timer;

	uint32								m_pos;
};


//////////////////////////////////////////////////////////////////////////


class CCinematicScanningText : public CCinematicScanningAnimation
{

public:

	CCinematicScanningText();
	virtual ~CCinematicScanningText();

	virtual bool InitXML(const XmlNodeRef& animNode);
	virtual void InitFlash(IHUDAsset* pAsset);
	virtual void ClearFlash();

protected:

	virtual void Start();

	CryFixedStringT<64> m_sourceText;

	IFlashVariableObject* m_pTextArray;
};


//////////////////////////////////////////////////////////////////////////


class CCinematicScanningVideo : public CCinematicScanningAnimation
{

public:

	CCinematicScanningVideo();
	virtual ~CCinematicScanningVideo();

	virtual bool InitXML(const XmlNodeRef& animNode);

protected:

	virtual void Start();

	CryFixedStringT<128> m_sourcePath;
};


#endif //__HUD_CINEMATICSCANNINGANIMATION_H__

