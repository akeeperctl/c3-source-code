#include "StdAfx.h"
#include "HUDFSCommandHandler.h"

//////////////////////////////////////////////////////////////////////////
namespace
{
	typedef std::vector<CHUDFSCommandReceiver*>     THUDFSCommandReceivers;
	static THUDFSCommandReceivers										s_receiverVec;
}

//////////////////////////////////////////////////////////////////////////


void CHUDFSCommandHandler::FreeFSCommandListeners()
{
	THUDFSCommandReceivers::iterator it = s_receiverVec.begin();
	THUDFSCommandReceivers::const_iterator end = s_receiverVec.end();
	for(; it!=end; ++it)
	{
		CHUDFSCommandReceiver* receiver = (*it);
		SAFE_DELETE(receiver);
	}
	stl::free_container(s_receiverVec);
}



void CHUDFSCommandHandler::AddFSCommandListener(IHUDFSCommandListener* listener, IFlashPlayer* pFlashPlayer)
{
	THUDFSCommandReceivers::iterator it = s_receiverVec.begin();
	THUDFSCommandReceivers::const_iterator end = s_receiverVec.end();
	for(; it!=end; ++it)
	{
		CHUDFSCommandReceiver* receiver = (*it);
		if(receiver->m_flashPlayer != pFlashPlayer)
		{
			continue;
		}
		receiver->AddListener(listener);
		return;
	}
	
	CHUDFSCommandReceiver* pNewReceiver = new CHUDFSCommandReceiver(pFlashPlayer);
	pNewReceiver->AddListener(listener);

	pFlashPlayer->SetFSCommandHandler(pNewReceiver);

	s_receiverVec.push_back(pNewReceiver);
}



void CHUDFSCommandHandler::RemoveFSCommandListener(const IHUDFSCommandListener* listener)
{
	THUDFSCommandReceivers::iterator it = s_receiverVec.begin();
	THUDFSCommandReceivers::const_iterator end = s_receiverVec.end();
	for(; it!=end; ++it)
	{
		CHUDFSCommandReceiver* receiver = (*it);
		receiver->RemoveListener(listener);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
