#ifndef __MENUDATALOADSAVE_H__
#define __MENUDATALOADSAVE_H__

#include "FrontEnd/MenuData.h"
#include "WarningsManager.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;

//////////////////////////////////////////////////////////////////////////


class CMenuLoad	: public CMenuObject
									, public IGameWarningsListener
{
public:

	struct SSaveGameRepresentation
	{
		SSaveGameRepresentation(time_t time, int index) : timeSaved(time), savegameIndex(index) {}

		bool operator ==( const SSaveGameRepresentation& compare ) const
		{
			return timeSaved == compare.timeSaved;
		}

		bool operator <( const SSaveGameRepresentation& compare ) const
		{
			return (timeSaved - compare.timeSaved) > 0;
		}

		time_t	timeSaved;
		int			savegameIndex;

	};

	CMenuLoad();
	virtual ~CMenuLoad();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void OnCommand(const char* command, const char* param);

private:

	IFlashVariableObject* m_object;

};


//////////////////////////////////////////////////////////////////////////

#endif //__MENUDATALOADSAVE_H__
