#ifndef __HUDFSCOMMANDHANDLER_H__
#define __HUDFSCOMMANDHANDLER_H__


//////////////////////////////////////////////////////////////////////////

#include "IFlashPlayer.h"
#include "TypeLibrary.h"

struct IHUDFSCommandListener
{
	virtual ~IHUDFSCommandListener(){}
	virtual void OnFSCommand(const char* command, const char* param) = 0;
};


class CHUDFSCommandReceiver : public IFSCommandHandler
{
private:

	typedef std::vector<IHUDFSCommandListener*>     THUDFSCommandListeners;

public:

	CHUDFSCommandReceiver(IFlashPlayer* pFlashPlayer) : m_flashPlayer(pFlashPlayer) {}
	virtual ~CHUDFSCommandReceiver()
	{
		stl::free_container(m_listeners);
	}

	virtual void HandleFSCommand(const char* pCommand, const char* pArgs, void* pUserData = 0)
	{
		THUDFSCommandListeners::iterator it = m_listeners.begin();
		THUDFSCommandListeners::const_iterator end = m_listeners.end();
		for(; it!=end; ++it)
		{
			SOFTCODE_RETRY((*it), (*it)->OnFSCommand(pCommand, pArgs));
		}
	}

	void AddListener(IHUDFSCommandListener* listener)
	{
		stl::push_back_unique(m_listeners, listener);
	}

	void RemoveListener(const IHUDFSCommandListener* listener)
	{
		stl::find_and_erase(m_listeners, listener);
	}

private:

	THUDFSCommandListeners	m_listeners;

public:

	IFlashPlayer*						m_flashPlayer;

};

//////////////////////////////////////////////////////////////////////////

// These are static as there are time when the HUD itself may not be instantiated
// when registering unregistering listeners.
namespace CHUDFSCommandHandler
{
	void					FreeFSCommandListeners();
	SC_API void		AddFSCommandListener(IHUDFSCommandListener* listener, IFlashPlayer* pFlashPlayer);
	SC_API void		RemoveFSCommandListener(const IHUDFSCommandListener* listener);
}


//////////////////////////////////////////////////////////////////////////

#endif

