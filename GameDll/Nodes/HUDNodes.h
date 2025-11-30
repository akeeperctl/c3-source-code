#ifndef _HUDFADER_H_
#define _HUDFADER_H_

#include "G2FlowBaseNode.h"
#include "HUD/HUDEventDispatcher.h"
#include "Utility/CryHash.h"

static const int NUM_FADERS = 4;
static const int MFX_FADER_OFFSET = 0;
static const int MFX_FADER_END = 3;
static const int GAME_FADER_OFFSET = 0;


enum EHUDFaderChangeType
{
	EHFCHT_Linear = 0,
	EHFCHT_Square,
	EHFCHT_CubicSquare,
	EHFCHT_SquareRoot,
	EHFCHT_Sin
};


//////////////////////////////////////////////////////////////////////////
class CHUDFader
{
public:
	typedef _smart_ptr<ITexture> TTexturePtr;

	CHUDFader();
	virtual ~CHUDFader();

	const char* GetDebugName() const;
	ColorF GetCurrentColor() const;

	void Stop();
	void Reset();

	inline bool IsActive() const { return m_bActive; }
	inline bool IsPlaying(int ticket) const { return m_iTicket > 0 && m_iTicket==ticket; }

	int FadeIn(const ColorF& targetColor, float fDuration, bool bUseCurrentColor=true, int nChangeType = EHFCHT_Linear);
	int FadeOut(const ColorF& targetColor, float fDuration, const char* textureName="", bool bUseCurrentColor=true, int nChangeType = EHFCHT_Linear);

	virtual void Update(float fDeltaTime);
	virtual void Draw();

	inline void SetPosition(float fTopLeftX, float fTopLeftY) { m_fTopLeftX = fTopLeftX; m_fTopLeftY = fTopLeftY; }
	inline void SetDimension(float fWidth, float fHeight) { m_fWidth = fWidth; m_fHeight = fHeight; }
	inline void SetRotation(float fRotation) { m_fRotation = fRotation; }
	inline void SetZLevel(int iZLevel) { m_iZLevel = iZLevel; }
	inline int GetZLevel() const { return m_iZLevel; }
	inline bool IsDrawnBeforeHUD() const { return m_bDrawBeforeHUD; }
	inline void SetDrawBeforeHUD(bool drawBeforeHUD) { m_bDrawBeforeHUD = drawBeforeHUD; }
	inline float GetAlpha() const { return m_fAlpha; }
	inline void SetAlpha(float alpha) { m_fAlpha = clamp_tpl(alpha,0.0f,1.0f); }

	void SetTexture(const char* textureName);

	inline bool IsFading() const { return m_bIsFading; }

protected:

	IRenderer	  *m_pRenderer;
	ColorF         m_currentColor;
	ColorF         m_targetColor;
	ColorF         m_drawColor;

	CRY_FIXME( 23, 09, 2009, "Store the texture ID not a pointer to it." );
	TTexturePtr    m_pTexture;
	float          m_fDuration;
	float          m_fCurTime;
	int	           m_nChangeType;
	int            m_iDirection;
	int            m_iTicket;
	bool           m_bActive;

	float		m_fTopLeftX;
	float		m_fTopLeftY;
	float		m_fWidth;
	float		m_fHeight;
	float		m_fRotation;
	float		m_fAlpha;
	int			m_iZLevel;

	bool			m_bIsFading;
	bool			m_bDrawBeforeHUD;

};

//////////////////////////////////////////////////////////////////////////

class CHUDFaderObject : public IHUDEventListener //: public CHUDObject
{
	typedef std::pair<CryHashStringId, CHUDFader::TTexturePtr> THashedNameTexturePair;

public:
	CHUDFaderObject();
	virtual ~CHUDFaderObject();

	virtual void OnHUDEvent(const SHUDEvent& event);

	CHUDFader* GetHUDFader(int iZLevel);
	virtual void Update( float fDeltaTime );
	virtual void PostHUDDraw();
	virtual void OnHUDToBeDestroyed();

	void Unload(const bool bFromSerialize);
	void Reset( bool bFreeCachedTextures = true );
	void DeleteFaders();

	void Register();
	void UnRegister();

	CHUDFader::TTexturePtr GetTexture(const char *pTextureName);
	void CacheTexture(const char *pTextureName, bool bPersistent);

	void GetMemoryUsage(ICrySizer *pSizer) const;
	bool HasFaderActive()const;

private:
	CHUDFader::TTexturePtr LoadTexture(const char* pTextureName);
	bool FindTexture(const CryHashStringId nameHash, CHUDFader::TTexturePtr* ppTexture );

private :

	std::list<CHUDFader*>               m_listHUDFader;
	std::vector<THashedNameTexturePair> m_cachedTextures;
	std::vector<THashedNameTexturePair> m_persistentTextures;
};

//////////////////////////////////////////////////////////////////////////
class CFlowNode_HandleHUDEvent : public CFlowBaseNode<eNCT_Instanced>, public IHUDEventListener
{
	enum INPUTS
	{
		EIP_Enable = 0,
		EIP_Disable,
		EIP_EventType,
	};

	enum OUTPUTS
	{
		EOP_OnEvent = 0,
	};

public:
	CFlowNode_HandleHUDEvent( SActivationInfo * pActInfo )
		: m_eventType(eHUDEvent_None)
		, m_bActive(false)
	{
	}

	~CFlowNode_HandleHUDEvent();

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_HandleHUDEvent(pActInfo);
	}

	void GetConfiguration( SFlowNodeConfig& config );
	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo );

	// IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	// ~IHUDEventListener

private:
	void Deinit();
	ILINE bool IsActive() const { return m_bActive; }

	SActivationInfo m_actInfo;
	EHUDEventType m_eventType;
	bool m_bActive;
};


#if !defined(_RELEASE)
#define TUTORIAL_FLOWNODE_DEBUGGING
#endif
//////////////////////////////////////////////////////////////////////////
class CFlowNode_Tutorial : public CFlowBaseNode<eNCT_Instanced>, public IHUDEventListener
{
	enum INPUTS
	{
		EIP_Enable,
		EIP_SectionID,
		EIP_Current,
		EIP_SectionState,
		EIP_SetSectionState,
		EIP_TriggerToCheck,
	};

	enum OUTPUTS
	{
		EOP_JumpToSection,
		EOP_ToCampaign,
		EOP_ToMenu,
	};

private:

	SActivationInfo		m_actInfo;
	int								m_sectionToJumpTo;

#if defined(TUTORIAL_FLOWNODE_DEBUGGING)
	static uint32			s_lastFrameID;
#endif

public:

	CFlowNode_Tutorial( SActivationInfo* pActInfo );

	void Serialize(SActivationInfo *, TSerialize ser);
	void GetConfiguration( SFlowNodeConfig& config );

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_Tutorial(pActInfo);
	}

	void OnHUDEvent(const SHUDEvent& event);

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo );
	virtual void GetMemoryUsage(ICrySizer * s) const;
};




#endif // _HUDFADER_H_