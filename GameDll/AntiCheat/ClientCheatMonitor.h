/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Central storage and processing of all gamecode client side 
					   monitoring

-------------------------------------------------------------------------
History:
- 09:11:2011: Created by Stewart Needham

*************************************************************************/
#ifndef ___CLIENT_CHEAT_MONITOR_H___
#define ___CLIENT_CHEAT_MONITOR_H___

#include "AntiCheat/AnticheatDefines.h"
#include "Utility/MaskedVar.h"
#include "Medea.h"




#if CLIENT_CHEAT_MONITOR_ENABLED
#include <IGameFramework.h>


class CClientCheatMonitor : public IGameFrameworkListener
{
public:
	CClientCheatMonitor();
	~CClientCheatMonitor();
		
					void	Init(IGameFramework *pFramework);
					 
	// IGameFrameworkListener
	virtual void	OnPostUpdate(float fDeltaTime);
	virtual void	OnSaveGame(ISaveGame* pSaveGame);
	virtual void	OnLoadGame(ILoadGame* pLoadGame);
	virtual void	OnLevelEnd(const char* nextLevel);
	virtual void	OnActionEvent(const SActionEvent& event);
	// ~IGameFrameworkListener

	void UploadTelemetry();
	
#if MEDEA_TELEMETRY_ENABLED
	ILINE void AddMedeaRecord(const SMedeaRecord& rMedeaRecord) { m_records.push_back(rMedeaRecord); }
#endif

	ILINE void CacheMedeaPointers(float * pfConsistency, TMaskedUInt * pSecurity)
	{
		m_pMedeaMonitorConsistency			= (float*)((size_t)pfConsistency + m_MonitorAccessOffset);
		m_pMedeaMonitorSecurityTicker		= (TMaskedUInt*)((size_t)pSecurity + m_MonitorAccessOffset);
		m_nMedeaMonitorSecurityLast			= *pSecurity;
		m_fMedeaMonitorConsistencyLast	= *pfConsistency;
	}

	void CheckMedeaConsistencyUpdating();
	void MarkAimInvalidation();

private:
	void CheckMedeaRunning();

	ILINE void * GetRealMonitorPointer(void * pPtr) { return (void*)((size_t)pPtr - m_MonitorAccessOffset); }

#if MEDEA_TELEMETRY_ENABLED
	TMedeaRecords m_records;
#endif	

	size_t				m_MonitorAccessOffset;
	TMaskedUInt * m_pMedeaMonitorSecurityTicker;
	float				* m_pMedeaMonitorConsistency;

	TMaskedUInt		m_nMedeaMonitorSecurityLast;
	float					m_fMedeaMonitorConsistencyLast;



	IGameFramework* m_pFramework;
};
#else
class CClientCheatMonitor
{
public:
	ILINE void UploadTelemetry() {}
	ILINE void CacheMedeaPointers(float *, TMaskedUInt*) {}
	ILINE void MarkAimInvalidation() {}
#if MEDEA_TELEMETRY_ENABLED
	ILINE void AddMedeaRecord(const SMedeaRecord& rMedeaRecord) {}
#endif
};
#endif //CLIENT_CHEAT_MONITOR_ENABLED
#endif // ___CLIENT_CHEAT_MONITOR_H___