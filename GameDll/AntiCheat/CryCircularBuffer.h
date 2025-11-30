/*******************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
--------------------------------------------------------------------------------
$Id$
$DateTime$
Description: Templated circular buffer wrapper. Loosely conforms to
						 an STL like interface.

--------------------------------------------------------------------------------
History:
- 15:11:2012: Created by Stewart Needham

*******************************************************************************/ 
//==============================================================================
// Usage:
//
// Desc: The classes in this file add generic circular buffer functionality 
// around a standard array-like container. The standard container is supplied
// as a template parameter. It is generally expected that the user will 
// utilise one of the two supplied classes provided at the bottom of this file...
//
// CryFixedCircularBuffer - Useful for when the size of the circular buffer is
//                          known at compile time. This type does not support
//													resizing itself. Internally this uses a CryFixedArray as
//												  it's storage container (See CryFixedArray.h for further details).
//													
//
//													Example:
//													typedef CryFixedCircularBuffer<uint32,30> intCircularBuffer;
//
//													intCircularBuffer  intBuffer;
//													
//													// Add values to the circular buffer. Deliberately add more than it can hold
//                          for(uint32 i=0;i<60;i++ )
//													{
//															intBuffer.push_back(i);
//													}
//
//													// Forward Iterate the circular buffer - Will print out 59,58,57...31,30
//													intCircularBuffer::iterator intBufStart(intBuffer.begin());
//													intCircularBuffer::iterator intBufEnd(intBuffer.end());
//													for(intCircularBuffer::iterator itr = intBufStart; itr!=intBufEnd; itr++)
//													{
//														uint32 val = *itr;
//														printf("val: %d",val);
//														idx++;
//													}
//
//													// Do some random access
//													uint32 item0 = intBuffer[0];								// Will return 59
//													uint32 item1 = intBuffer[1];								// Will return 58
//													uint32 itemFront = intBuffer.front();				// Will return 59
//													uint32 itemBack = intBuffer.back();					// Will return 30
//
// CryCircularBuffer			- Useful for when you want to create a circular buffer with a size
//													determined at runtime. Size if specified at construction so once 
//													created, the CryCiruclarBuffer instance can	not be resized. Internally 
//													uses a std::vedtor as it's storage container.
//
//													Example:
//												  typedef CryCircularBuffer<uint32> intCircularBuffer;
//
//													const uint32 elements = 30;
//
//													//Create a circular buffer which takes its size from a runtime variable
//													intCircularBuffer* intBuffer = new intCircularBuffer(elements);
// 
// CryCirculatBufferbase -  Defines shared functionality and should not be 
//                          directly instantiated
//==============================================================================
#ifndef ___CRY_CIRCULAR_BUFFER_H___
#define ___CRY_CIRCULAR_BUFFER_H___

#include <CryFixedArray.h>
//==============================================================================
// CryCircularBufferBase
//==============================================================================
template <typename T, typename CONTAINER>
class CryCircularBufferBase
{
public:

	typedef T                                            value_type;
	typedef T&                                           reference;
	typedef T*																					 pointer;
	typedef const T&                                     const_reference;
	typedef const T*																		 const_pointer;

	//----------------------------------------------------------------------------
	// CryCircularBufferBase::iterator
	//----------------------------------------------------------------------------
	class iterator
	{
	public:
		typedef CryCircularBufferBase<T,CONTAINER> parent_type;
		typedef typename parent_type::iterator self_type;

		iterator(parent_type &parent, size_t index)
			: parent(parent), index(index) {}

		self_type &operator++()
		{
			++index;
			return *this;
		}
		self_type operator++(int) // postincrement
		{
			self_type old(*this);
			operator++();
			return old;
		}
		self_type &operator--()
		{
			--index;
			return *this;
		}
		self_type operator--(int) // postdecrement
		{
			self_type old(*this);
			operator--();
			return old;
		}

		reference operator*() { return parent[index]; }
		pointer operator->()  { return &(parent[index]); }

		bool operator==(const self_type &other) const
		{ return &parent == &other.parent && index == other.index; }
		bool operator!=(const self_type &other) const
		{ return !(other == *this); }

	private:
		parent_type &parent;
		size_t    index;
	};

	//----------------------------------------------------------------------------
	// CryCircularBufferBase::const_iterator
	//----------------------------------------------------------------------------
	class const_iterator
	{
	public:
		typedef CryCircularBufferBase<T,CONTAINER> parent_type;
		typedef typename parent_type::const_iterator self_type;

		const_iterator(const parent_type &parent, size_t index)
			: parent(parent), index(index) {}

		self_type &operator++()
		{
			++index;
			return *this;
		}
		self_type operator++(int) // postincrement
		{
			self_type old(*this);
			operator++();
			return old;
		}
		self_type &operator--()
		{
			--index;
			return *this;
		}
		self_type operator--(int) // postdecrement
		{
			self_type old(*this);
			operator--();
			return old;
		}

		const_reference operator*() { return parent[index]; }
		const_pointer operator->()  { return &(parent[index]); }

		bool operator==(const self_type &other) const
		{ return &parent == &other.parent && index == other.index; }
		bool operator!=(const self_type &other) const
		{ return !(other == *this); }

	private:
		const parent_type &parent;
		size_t    index;
	};
public:
	

	CryCircularBufferBase(size_t bufferSize);

	size_t		size() const;
	bool      empty() const;
	size_t		capacity() const;

	reference       front();
	const_reference front() const;
	reference       back();
	const_reference back() const;
	reference       operator[](size_t n);
	const_reference operator[](size_t n) const;


	iterator begin();
	iterator end();

	const_iterator begin() const;
	const_iterator end() const;

	iterator push_back(const value_type &);
	iterator pop_front();
	void clear();

protected:
								 CryCircularBufferBase();
					
	size_t				 incrementIdx(size_t idx, size_t by=1) const;
	size_t				 decrementIdx(size_t idx, size_t by=1) const;

	CONTAINER      m_buffer;
	size_t         m_front;
	size_t         m_back; // points to next unused item
	size_t         m_next;

};

//==============================================================================
// constructor
//==============================================================================
template <typename T, typename CONTAINER>
ILINE CryCircularBufferBase<T,CONTAINER>::CryCircularBufferBase()
	: 
  m_back(0),
	m_front(0),
	m_next(0)
{
}

template <typename T, typename CONTAINER>
ILINE CryCircularBufferBase<T,CONTAINER>::CryCircularBufferBase(size_t bufferSize)
	: 
	m_back(0),
	m_front(0),
	m_next(0)
{
	// Pre-allocate all elements of the array.
	m_buffer.reserve(bufferSize);
	T temp;
	for(size_t i=0;i<bufferSize;i++)
	{
		m_buffer.push_back(temp);
	}
}

//==============================================================================
// empty
//==============================================================================
template <typename T, typename CONTAINER>
ILINE	size_t CryCircularBufferBase<T,CONTAINER>::capacity() const
{
	// Our capacity is fixed at construction
	// where we reserve enough elements to 
	// satisfy the user specified size
	return m_buffer.size();
}

//==============================================================================
// empty
//==============================================================================
template <typename T, typename CONTAINER>
ILINE	bool CryCircularBufferBase<T,CONTAINER>::empty() const
{
	return m_back==m_next;
}

//==============================================================================
// size
//==============================================================================
template <typename T, typename CONTAINER>
ILINE
size_t CryCircularBufferBase<T,CONTAINER>::size() const
{
	if(m_next==m_back)
		return 0;

	return m_front > m_back ?m_buffer.size() - (m_front - m_back) + 1:(m_back - m_front)+1;
}

//==============================================================================
// push_back
//==============================================================================
template <typename T, typename CONTAINER>
typename CryCircularBufferBase<T,CONTAINER>::iterator CryCircularBufferBase<T,CONTAINER>::push_back(const value_type &value)
{

	m_buffer[m_next] = value;

	if (m_back == m_next)
	{
		m_next = incrementIdx(m_next);
	}
	else
	{
		if(m_next==m_front)
		{
			m_front = incrementIdx(m_front);
		}
		m_next = incrementIdx(m_next);
		m_back = incrementIdx(m_back);
	}
	return iterator(*this,0);
}

//==============================================================================
// front
//==============================================================================
template <typename T, typename CONTAINER>
ILINE
typename CryCircularBufferBase<T,CONTAINER>::reference CryCircularBufferBase<T,CONTAINER>::front()
{
	CRY_ASSERT(!empty());
	return m_buffer[m_front];
}

//==============================================================================
// front
//==============================================================================
template <typename T, typename CONTAINER>
ILINE
typename CryCircularBufferBase<T,CONTAINER>::const_reference CryCircularBufferBase<T,CONTAINER>::front() const
{
	CRY_ASSERT(!empty());
	return m_buffer[m_front];
}

//==============================================================================
// back
//==============================================================================
template <typename T, typename CONTAINER>
ILINE
typename CryCircularBufferBase<T,CONTAINER>::reference CryCircularBufferBase<T,CONTAINER>::back()
{
	CRY_ASSERT(!empty());
	return m_buffer[m_back];
}

//==============================================================================
// back
//==============================================================================
template <typename T, typename CONTAINER>
ILINE
typename CryCircularBufferBase<T,CONTAINER>::const_reference CryCircularBufferBase<T,CONTAINER>::back() const
{
  CRY_ASSERT(!empty());
	return m_buffer[m_back];
}

//==============================================================================
// pop_front
//==============================================================================
template <typename T, typename CONTAINER>
ILINE	
typename CryCircularBufferBase<T,CONTAINER>::iterator CryCircularBufferBase<T,CONTAINER>::pop_front()
{
	if (!empty())
	{
		if(size()==1)
		{
			clear();
			return end();
		}
		else
		{
			m_front = incrementIdx(m_front);
		}
	}
	return iterator(*this,0);
}

//==============================================================================
// clear
//==============================================================================
template <typename T, typename CONTAINER>
ILINE	void CryCircularBufferBase<T,CONTAINER>::clear()
{
		// Don't clear the container. We use its valid data for our elements.
		m_back=0;
		m_front=0;
		m_next=0;
}

//==============================================================================
// operator[]
//==============================================================================
template <typename T, typename CONTAINER>
ILINE	typename CryCircularBufferBase<T,CONTAINER>::reference CryCircularBufferBase<T,CONTAINER>::operator[](size_t n)
{
	CRY_ASSERT(n>=0 && n<size());
	size_t idx = incrementIdx(m_front,n);
	return m_buffer[idx];
}

//==============================================================================
// operator[] const
//==============================================================================
template <typename T, typename CONTAINER>
ILINE
	typename CryCircularBufferBase<T,CONTAINER>::const_reference CryCircularBufferBase<T,CONTAINER>::operator[](size_t n) const
{
	CRY_ASSERT(n>=0 && n<size());
	size_t idx = incrementIdx(m_front,n);
	return m_buffer[idx];
}

//==============================================================================
// begin
//==============================================================================
template <typename T, typename CONTAINER>
typename CryCircularBufferBase<T,CONTAINER>::iterator CryCircularBufferBase<T,CONTAINER>::begin()
{
	return iterator(*this, 0);
}

//==============================================================================
// end
//==============================================================================
template <typename T, typename CONTAINER>
typename CryCircularBufferBase<T,CONTAINER>::const_iterator CryCircularBufferBase<T,CONTAINER>::end() const
{
	return const_iterator(*this, size());
}

//==============================================================================
// begin
//==============================================================================
template <typename T, typename CONTAINER>
typename CryCircularBufferBase<T,CONTAINER>::const_iterator CryCircularBufferBase<T,CONTAINER>::begin() const
{
	return const_iterator(*this, 0);
}

//==============================================================================
// end
//==============================================================================
template <typename T, typename CONTAINER>
typename CryCircularBufferBase<T,CONTAINER>::iterator CryCircularBufferBase<T,CONTAINER>::end()
{
	return iterator(*this, size());
}

//==============================================================================
// incrementIdx
//==============================================================================
template <typename T, typename CONTAINER>
size_t CryCircularBufferBase<T,CONTAINER>::incrementIdx(size_t idx, size_t by) const
{
	idx += by;
	idx %= m_buffer.size();
	return idx;
}

//==============================================================================
// decrementIdx
//==============================================================================
template <typename T, typename CONTAINER>
size_t CryCircularBufferBase<T,CONTAINER>::decrementIdx(size_t idx, size_t by) const 
{
	idx -= by%m_buffer.size();
	idx = idx<0?m_buffer.size()+idx:idx;
	return idx;
}

//==============================================================================
// Type Definitions
//==============================================================================
//==============================================================================
// CryFixedCircularBuffer
//==============================================================================
template <typename T, size_t SIZE>
class CryFixedCircularBuffer : public CryCircularBufferBase<T, CryFixedArray<T,SIZE> > 
{
public:
	
	CryFixedCircularBuffer() 
	{
		for(size_t i=0;i<SIZE;i++)
		{
			this->m_buffer.push_back();
		}
	}
	
	CryFixedCircularBuffer(size_t bufferSize) 
	{
		// We do not call through to the base class constructor in
		// this case as the base class constructor calls reserve
		// on the container which is not defined for a CryFixedArray
		for(size_t i=0;i<bufferSize;i++)
		{
			this->m_buffer.push_back(T());
		}
	}
};

//==============================================================================
// CryCircularBuffer
//==============================================================================
template <typename T>
class CryCircularBuffer : public CryCircularBufferBase<T,std::vector<T> > 
{
public:
	
	CryCircularBuffer(size_t bufferSize) 
		: CryCircularBufferBase<T,std::vector<T> >(bufferSize)
	{
	}
};


#endif // ___CRY_FIXED_CIRCULAR_BUFFER_H___
