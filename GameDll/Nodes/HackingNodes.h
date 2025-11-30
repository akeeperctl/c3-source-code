#ifndef _HACKINGNODES_H_
#define _HACKINGNODES_H_

#include "G2FlowBaseNode.h"
#include "HUD/HUDEventDispatcher.h"
#include <ICustomActions.h>

//////////////////////////////////////////////////////////////////////////
// Hacking:TimedHackingDisplay node.
// Shows hacking display based on time
//////////////////////////////////////////////////////////////////////////
class CFlowNode_TimedHackingDisplay : public CFlowBaseNode<eNCT_Instanced>, public IHUDEventListener
{
	enum INPUTS
	{
		EIP_Start = 0,
		EIP_Stop,
		EIP_UseTimeFromEncryption,
		EIP_Time,
		EIP_ObjectMovieFile,
		EIP_AnimName,
	};

	enum OUTPUTS
	{
		EOP_Started = 0,
		EOP_Done,
		EOP_HexagonMovieStart,
	};

public:
	CFlowNode_TimedHackingDisplay( SActivationInfo * pActInfo )
	: m_fDuration(0.0f)
	, m_fStartedTime(0.0f)
	, m_bActive(false)
	, m_bNeedsCleanup(false)
	{
	}

	~CFlowNode_TimedHackingDisplay();

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_TimedHackingDisplay(pActInfo);
	}

	void GetConfiguration( SFlowNodeConfig& config );
	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo );

	virtual void Update();

	// IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	// ~IHUDEventListener

private:
	void SetActive(const bool bActive);
	ILINE bool IsActive() const { return m_bActive; }

	SActivationInfo m_actInfo;

	float m_fDuration;
	float m_fStartedTime;

	bool m_bActive;
	bool m_bNeedsCleanup;
};

//////////////////////////////////////////////////////////////////////////
// Hacking:GameHackingDisplay node.
// Shows hacking display based on a game
//////////////////////////////////////////////////////////////////////////
class CFlowNode_GameHackingDisplay : public CFlowBaseNode<eNCT_Instanced>, public IHUDEventListener
{
	enum INPUTS
	{
		EIP_GameId = 0,
		EIP_DifficultyKey,
		EIP_Start,
		EIP_Stop,
		EIP_IsAlien,
	};

	enum OUTPUTS
	{
		EOP_Started = 0,
		EOP_Won,
		EOP_Lost,
	};

public:
	CFlowNode_GameHackingDisplay( SActivationInfo * pActInfo )
		: m_bActive(false)
		, m_bNeedsCleanup(false)
	{
	}

	~CFlowNode_GameHackingDisplay();

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void GetConfiguration( SFlowNodeConfig& config );
	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo );

	virtual void Update();

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_GameHackingDisplay(pActInfo);
	}

	// IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	// ~IHUDEventListener

private:
	void SetActive(const bool bActive);
	ILINE bool IsActive() const { return m_bActive; }

	SActivationInfo m_actInfo;

	bool m_bActive;
	bool m_bNeedsCleanup;
};

//////////////////////////////////////////////////////////////////////////
// Hacking:ControlHacking node.
// This node is used to control a specific hacking instance
//////////////////////////////////////////////////////////////////////////
class CFlowNode_ControlHacking : public CFlowBaseNode<eNCT_Instanced>, ICustomActionListener
{
public:
	enum INPUTS
	{
		EIP_Start = 0,
		EIP_Succeed,
		EIP_SucceedWait,
		EIP_SucceedWaitComplete,
		EIP_Abort,
		EIP_EndSuccess,
		EIP_EndFailure,
	};

	enum OUTPUTS
	{
		EOP_Started = 0,
		EOP_Succeeded,
		EOP_SucceededWait,
		EOP_SucceededWaitComplete,
		EOP_Aborted,
		EOP_EndedSuccess,
		EOP_EndedFailure,
	};

	CFlowNode_ControlHacking( SActivationInfo * pActInfo )
	{
	}

	~CFlowNode_ControlHacking();

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void GetConfiguration( SFlowNodeConfig& config );
	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo );

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_ControlHacking(pActInfo);
	}

	// ICustomActionListener
	virtual void OnCustomActionEvent( ECustomActionEvent event, ICustomAction& customAction );
	// ~ICustomActionListener

	void RegisterListener();
	void UnregisterListener();

private:
	SActivationInfo m_actInfo;
};
#endif // _HACKINGNODES_H_