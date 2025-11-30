#ifndef __FLASHGAMEUTILS_H__
#define __FLASHGAMEUTILS_H__

#if !defined(PROFILE) && !defined(_RELEASE)
#define FLASHUTILS_TRACKALLOCS 1
#else
#define FLASHUTILS_TRACKALLOCS 0
#endif //!defined(_RELEASE)

//-----------------------------------------

struct IFlashVariableObject;
struct IHUDAsset;

//-----------------------------------------

// Utility define for unregistering a non-tracked FlashVariableObject 
//                        IFlashVariableObject*
#define FLASHVAROBJ_SAFERELEASE( flashObj )                                \
	FlashUtils::SafeReleaseFlashObj(this, flashObj, NULL, #flashObj);  

// Utility for registering a non-tracked FlashVariableObject from an IFlashPlayer*r
//                           IFlashPlayer*, char*, IFlashVariableObject*
#define FLASHVAROBJ_REG(  pFlashPlayer, path, flashObj )                \
	FlashUtils::RegisterFlashObj(this, pFlashPlayer, path, flashObj, true, NULL, #flashObj); 

//-----------------------------------------

namespace FlashUtils 
{

	class CScopedFlashVariableObjectRef
	{
	private :
		CScopedFlashVariableObjectRef():m_pFlashObject(NULL){};
		
	public :
		explicit CScopedFlashVariableObjectRef(IFlashPlayer* pPlayer, const char* path );
		~CScopedFlashVariableObjectRef();

		ILINE IFlashVariableObject* Get() { assert(m_pFlashObject); return m_pFlashObject; }
		
	private :
		IFlashVariableObject* m_pFlashObject;
	};

#if FLASHUTILS_TRACKALLOCS

	/////////////////////////////////////////////////////////

	struct THUDFlashInfo {
		IFlashVariableObject* pFlashObject;
		string path;
		string varname;
	};
	typedef std::vector<THUDFlashInfo> TFlashInfos;
	typedef std::map<void*,TFlashInfos> TRegInfos;

	/////////////////////////////////////////////////////////

#endif //FLASHUTILS_TRACKALLOCS

	struct SFlashAllocTracker 
	{
		SFlashAllocTracker(){}
		~SFlashAllocTracker()
		{
#if FLASHUTILS_TRACKALLOCS
			ReportUnreleasedVars();
#endif
		}

#if FLASHUTILS_TRACKALLOCS
		void LogDataRegistration(void* pObject, IFlashVariableObject* pFlashObject, const char* path, const char* variableName);
		void LogDataRelease(void* pObject, IFlashVariableObject* pFlashObject, const char* variableName);
		void ReportUnreleasedVars();
		void Watch() const;

		std::vector<string> s_errorMsgs;
		TRegInfos s_reginfos;
#endif //FLASHUTILS_TRACKALLOCS
	};

	void SafeReleaseFlashObj(void *pThis, IFlashVariableObject* &pOutFlashVarObj, SFlashAllocTracker *pAllocTracker, const char *pFlashVarName);
	void RegisterFlashObj(void *pThis, IFlashPlayer *pFlashPlayer, const char* pPath, IFlashVariableObject* &pOutFlashVarObj, const bool bUseNullObj, SFlashAllocTracker *pAllocTracker, const char *pFlashVarName);

	bool DoesPathExist(IFlashPlayer *pPlayer, const char *szPath);
	void CheckPath(IFlashPlayer* pAsset, const char* msg);

	IFlashVariableObject* GetNullFlashVariableObject();
}



#endif // __FLASHGAMEUTILS_H__