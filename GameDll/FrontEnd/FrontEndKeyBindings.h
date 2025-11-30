#ifndef __FRONTENDKEYBINDINGS_H__
#define __FRONTENDKEYBINDINGS_H__

#include "FrontEnd/MenuData.h"
#include "WarningsManager.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;

//////////////////////////////////////////////////////////////////////////


struct IFrontEndKeyBindingsListener
{
	virtual	~IFrontEndKeyBindingsListener(){}
	virtual void OnKeyBindingsChanged() = 0;
};


class CFrontEndKeyBindings : public IGameWarningsListener
{

public:

	typedef CryFixedStringT<32> KeyBindString;
	typedef CryFixedStringT<64> KeyBindCaption;
	typedef CryFixedStringT<16> KeyBindGroupName;
	
	struct SAdditionalBinding
	{
		SAdditionalBinding()
			: m_action("")
			, m_actionmap("")
		{

		}

		KeyBindString				m_action;
		KeyBindString				m_actionmap;
	};

	typedef std::vector<SAdditionalBinding> TAdditionalBindings;

	struct SKeyBinding
	{
		SKeyBinding()
			: m_action("")
			, m_actionmap("")
			, m_caption("")
			, m_key("")
			, m_changedkey("")
			, m_bHasChangedKey(false)
			, m_isRequired(false)
		{

		}

		TAdditionalBindings m_additionalBindings;

		KeyBindCaption m_caption;

		KeyBindString				m_action;
		KeyBindString				m_actionmap;
		TActionInputString	m_key;
		TActionInputString	m_changedkey;
		bool								m_bHasChangedKey;
		bool								m_isRequired;
	};

	CFrontEndKeyBindings();
	~CFrontEndKeyBindings();

	// IGameWarningsListener
	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue);
	virtual void OnWarningRemoved(THUDWarningId id) {};
	// ~IGameWarningsListener

	void AddListener(IFrontEndKeyBindingsListener* pListener);
	void RemoveListener(IFrontEndKeyBindingsListener* pListener);

	int NumKeyBindGroups() const;
	const char* GetKeyBindGroupCaptionName(const int groupindex) const;
	const char* GetKeyBindGroupName(const int groupindex) const;
	const char* GetKeyBindGroupNameFromAction(const char* actionmap, const char* action) const;

	int NumKeyBindings(const int groupindex) const;
	CFrontEndKeyBindings::SKeyBinding* GetKeyBinding(const int groupindex, const int index);
	const CFrontEndKeyBindings::SKeyBinding* GetKeyBinding(const int groupindex, const int index) const;

	bool OnInputEvent(const SInputEvent &rInputEvent);

	void CatchNextInput(const char* actionmap, const char* action);
	void ChangeKey(const char* groupName, const char* actionmap, const char* action, const char* key);

	bool HasChangedActions() const;
	void FlushChanges(const bool applyChanges);

	bool HasUnboundRequiredKeybinds() const;

	void Refresh();
	void ResetToDefault(); // First shows a confirm then calls SetToDefault
	void UpdateFromActions();

private:

	typedef std::vector<SKeyBinding> KeyBindGroup;

	struct SKeyBindGroup
	{
		KeyBindCaption m_groupcaption;
		KeyBindGroup m_group;
		KeyBindGroupName m_name;
	};

	typedef std::vector<SKeyBindGroup> KeyBindGroups;

	typedef std::vector<IFrontEndKeyBindingsListener*> KeyBindListeners;

	void ReadFromXML();
	void ReadAdditionalBindDataFromXML(const IItemParamsNode* pNode, SKeyBinding& binding);
	bool IsAllowedDuplicate(const char* group1,
													const char* actionmap1,
													const char* action1,
													const char* group2,
													const char* actionmap2,
													const char* action2) const;
	void SetToDefault();

	KeyBindGroups					m_data;
	KeyBindListeners			m_listeners;

	KeyBindGroupName			m_groupToCatch;
	CryFixedStringT<32>		m_actionMapToCatch;
	CryFixedStringT<32>		m_actionToCatch;
	CryFixedStringT<32>		m_inputToCatch;

	bool									m_catchNextAction;
	bool									m_bIgnoreNavigationTillRelease;
	bool									m_hasChangedActions;
};


//////////////////////////////////////////////////////////////////////////

#endif //__FRONTENDKEYBINDINGS_H__
