#ifndef __HUDOBJECTFACTORY_H__
#define __HUDOBJECTFACTORY_H__


//////////////////////////////////////////////////////////////////////////

class CHUDObject;
struct IHUDObject;


//////////////////////////////////////////////////////////////////////////


class CHUDObjectFactory
{
private :

	typedef uint32 THUDHash;
	typedef std::map<THUDHash, CHUDObject*(*)()> THUDObjectRegistry;

public:

	CHUDObjectFactory();
	virtual ~CHUDObjectFactory();

	void RegisterHUDObject(const char *name, CHUDObject *(*)());
	IHUDObject* GetClassInstance(const char* name);

	void GetMemoryUsage(ICrySizer *pSizer) const
	{
		pSizer->AddObject(this, sizeof(*this));
		pSizer->AddContainer(m_objectRegistry);
	}

private :

	THUDObjectRegistry m_objectRegistry;
};


//////////////////////////////////////////////////////////////////////////

#endif

