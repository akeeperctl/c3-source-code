#ifndef ___HUDMESSAGEQUEUE___
#define ___HUDMESSAGEQUEUE___

struct SMultiMessageDisplayManager;
struct IMessageData;
struct IHUDAsset;
struct IFlashVariableObject;

// A generic manager for on screen messages.
// Contains a queue of [typed] data which is queued 
// into [one of servral] display object [types]

// Init
// On initialisation the containing class needs to 
// * instantiate the display types (all that are active).
// * instantiate the data types (these are the data 
//   types that will be consumed by the display elements
//   and so should be generic enough to be understood 
//   by them).
// * pass all of these down to this class which will
//   > call Init() on each of the display objects
//   > call Clear() on eacho of the display types.

// PreDelete
// Calling PreDelete() on this class will cause
// * PreDelete() to be called on each of the display types.
// * Clear() to be called on each of the data types.
// * delete to be called for both the display types and the data types.

// New Data (aka New Messages)
// On new data the calling class will need to call
// * call SetData(IDataType* pInData); SetData() will
//   > copy (so the type represented by should have a copy ctor)
//     the data into the first availiable slot, if one is avaliable.

// Update()
//  Time or #Frame deltas...
//  Time multipliers.

class CHUDMessagesQueue
{
private : // types

	enum EState
	{
		eStateInactive=0,							// no messages are being shown
		eStateShowingMessages,				// messages are showing - tick until we're empty of messages
	};

	//-----------------------------------------------------------------------

public : // interface

	CHUDMessagesQueue();
	~CHUDMessagesQueue();


	// Summary
	//   Allocates and initialises all of the externaly created memory.
	// Description
	//   Stores the passed in display element pointer into an array
	//   Stores the passed in data elements into an array
	//   Calls Init() on the display elements.
	//   Calls Clear() on the data elements.
	void Init( IHUDAsset* pAsset, const char* rootPath, const int numberOfFrameInAnims, const int   numberSMultiDisplayItems, SMultiMessageDisplayManager** arrayOfSMultiMessageDisplayPointers, const int   numberDataItems, IMessageData** arrayOfIDataPointers );


	// Summary
	//   Calls PreDelete on all flash display items.
	// Description
	//   Calls PreDelete() on the IMessageFlash items.
	void PreDelete( );


	// Summary
	//   Returns the first free block of data (Cleared()) and increments associated counters.
	// Description
	//   Calling this function means that the data block returned will be displayed, and displays it immediately (next update) if needed.
	//   Calls SetVisible(true) on the associated display elements if hidden.
	IMessageData* GetFirstFreeDataBlock( );


	// Summary
	//   Ticks all display elements, updating them if they are complete.
	// Description
	//   
	void Update( const float dtFtime, const float standardTimeMuliplier, const float gofasterTimeMultiplier, const int   goFasterWithThisManyInQueue );

	void SetVisible(const bool show);

private :
	void UpdateQueue();
	void SetData();

private :
	SMultiMessageDisplayManager** m_multiMessageDisplays; // array
	IMessageData**         m_messageDataItems; // array

	IHUDAsset*             m_pAsset;
	IFlashVariableObject*  m_pRoot;	// controls the parent animation which just loops 0->lastFrame - each loop reset messages need shunting

	float                  m_frameAdvanceRemainder;
	int							       m_curFrame;
	int                    m_totalFrames;
	EState                 m_state;

	int                    m_maxNumberOfDisplayItems;
	int                    m_maxNumberOfDataItems;

	int                    m_activeQueueMessageIdx;
	int                    m_queueFirstFreeIdx;
	int                    m_curIdx;
	int                    m_messagesInQueue;

};


#endif //___HUDMESSAGEQUEUE___
