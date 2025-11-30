#ifndef __FRONTENDSCREENFADER_H__
#define __FRONTENDSCREENFADER_H__

//////////////////////////////////////////////////////////////////////////

class CFrontEndScreenFader
{
public:

	CFrontEndScreenFader();
	virtual ~CFrontEndScreenFader();

	void StartFade(const float fTotalFadeTime, 
		const float fStartAlpha, const float fEndAlpha);
	void Update(const float frameTime);

private:

	float m_fCurrentFadeTime;
	float m_fTotalFadeTime;
	float m_fStartAlpha;
	float m_fEndAlpha;

	bool m_bActive;
	
};


//////////////////////////////////////////////////////////////////////////

#endif // __FRONTENDSCREENFADER_H__
