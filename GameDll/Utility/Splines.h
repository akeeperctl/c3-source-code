#ifndef _SPLINES_H_
#define _SPLINES_H_

#include <ISplines.h>

#pragma once

class CBSplineVec3 : public spline::CBaseSplineInterpolator<Vec3,spline::BezierSpline<Vec3> >
{
public:
	virtual int GetNumDimensions() { return 3; };

	void SerializeSpline( XmlNodeRef &node,bool bLoading )
	{		
	}
};

class CZipLineSpline : public CBSplineVec3
{
	
public:
	
	const static int SAMPLE_POINT_COUNT = 3;
	const static int MAX_NUMBER_OF_SEGMENTS = 20;

	struct SmoothLine
	{
		SmoothLine()
			: numberOfPoints(0)
		{

		}

		void AddPoint(const Vec3& point)
		{
			CRY_ASSERT(numberOfPoints < (MAX_NUMBER_OF_SEGMENTS + 1));
			points[numberOfPoints] = point;
			numberOfPoints++;
		}

		Vec3   points[MAX_NUMBER_OF_SEGMENTS + 1];
		uint32 numberOfPoints;
	};

	CZipLineSpline()
		: m_zipLineLength(0.0f)
	{
		memset(m_samplePoints, 0, sizeof(Vec3) *SAMPLE_POINT_COUNT);
		memset(m_usableSplineRanges, 0, sizeof(float) * 2);
	}
	
	void SetupSpline( const Vec3 samplePoints[SAMPLE_POINT_COUNT], const float startOffset, const float endOffset )
	{
		clear();
		reserve_keys(SAMPLE_POINT_COUNT);

		float fTime = 0.0f;
		for (int i = 0; i < SAMPLE_POINT_COUNT; ++i)
		{
			float fThisStepProgress = 0.0f;
			if(i > 0)
			{
				const Vec3 from = samplePoints[i-1];
				const Vec3 to = samplePoints[i];
				fThisStepProgress = (from-to).GetLength();
			}
			fTime += fThisStepProgress;
			ISplineInterpolator::ValueType vals = {samplePoints[i].x, samplePoints[i].y, samplePoints[i].z};
			InsertKey(fTime, vals);
		}

		memcpy(m_samplePoints, samplePoints, sizeof(Vec3)*SAMPLE_POINT_COUNT);
		m_zipLineLength = fTime;

		m_usableSplineRanges[0] = fabs(startOffset);
		m_usableSplineRanges[1] = max( startOffset + 0.01f, (float)(fTime - fabs(endOffset)) ); // Making sure the end is always after the start
	}

	void GenerateSmoothLine( SmoothLine& smoothLine )
	{
		smoothLine.numberOfPoints = 0;

		const float requiredSegmentLength = m_zipLineLength / (float)MAX_NUMBER_OF_SEGMENTS; 

		const float segmentsPerMeter = min( 1.0f / requiredSegmentLength, 0.25f);
		const float segmentsPerMeterInv = 1.0f / segmentsPerMeter;

		const int iTotalPoints = CLAMP((int)int_round(m_zipLineLength * segmentsPerMeter), 0, (MAX_NUMBER_OF_SEGMENTS + 1));

		ISplineInterpolator::ValueType vals;
		float fCurrentTime = 0.0f;
		for (int i = 0; i < (iTotalPoints - 1); ++i)
		{
			Interpolate(fCurrentTime, vals);
			smoothLine.AddPoint( Vec3(vals[0], vals[1], vals[2]) );
			fCurrentTime += segmentsPerMeterInv;
		}

		Interpolate(m_zipLineLength, vals);
		smoothLine.AddPoint( Vec3(vals[0], vals[1], vals[2]) );
	}

	const Vec3& GetStartSamplePoint() const
	{
		return m_samplePoints[0];
	}

	const Vec3& GetControlSamplePoint() const 
	{
		return m_samplePoints[1];
	}

	const Vec3& GetEndSamplePoint() const
	{
		return m_samplePoints[2];
	}

	Vec3 GetUsableSplineStart()
	{
		ISplineInterpolator::ValueType vals;
		Interpolate( m_usableSplineRanges[0], vals );
		return Vec3( vals[0], vals[1], vals[2] );
	}

	Vec3 GetUsableSplineEnd()
	{
		ISplineInterpolator::ValueType vals;
		Interpolate( m_usableSplineRanges[1], vals );
		return Vec3( vals[0], vals[1], vals[2] );
	}

	Vec3 GetUsablePositionAtLenght( float length ) 
	{
		CRY_ASSERT( (length >= 0.0f) && (length <= m_zipLineLength) );

		ISplineInterpolator::ValueType vals;
		Interpolate( m_usableSplineRanges[0] + length, vals );
		return Vec3( vals[0], vals[1], vals[2] );
	}

	float GetStartOffset() const
	{
		return m_usableSplineRanges[0];
	}

	float GetEndOffset() const
	{
		return (m_zipLineLength - m_usableSplineRanges[1]);
	}
private:

	Vec3  m_samplePoints[SAMPLE_POINT_COUNT];
	float m_usableSplineRanges[2];
	float m_zipLineLength;
};
#endif