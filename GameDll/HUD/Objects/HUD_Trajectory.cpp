#include "StdAfx.h"
#include "HUD/Objects/HUD_Trajectory.h"

#include "HUD/HUDUtils.h"

#include "GameCVars.h"
#include "FireMode.h"
#include "Throw.h"
#include "LTagSingle.h"

#if !defined(_RELEASE)
#include "ISystem.h"
#endif

IMPLEMENT_TYPE(CHUD_Trajectory);

#define PATH_HALF_WIDTH 0.02f

#if !defined(_RELEASE)
int CHUD_Trajectory::s_debugOutput = -1;
CryFixedStringT<128> CHUD_Trajectory::s_debugOutputPath = "";
#endif

//////////////////////////////////////////////////////////////////////////


CHUD_Trajectory::CHUD_Trajectory()
: m_dirty(eDF_None)
, m_showTrajectory(false)
, m_pMaterial(NULL)
, m_trajectoryTime(0.0f)
, m_projectileLifeTime(3.0f)
, m_pFireMode(NULL)
{
	m_pMaterial = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial("objects/hud/hud_navpath");
	if(m_pMaterial)
	{
		m_pMaterial->AddRef();
	}

	m_iVertexBufferSize = MAX_TRAJECTORY_SAMPLES * 2;

	// resize buffers
	m_pVertexBuffer = new SVF_P3F_C4B_T2F[m_iVertexBufferSize];
	m_pTangentBuffer = new SPipTangents[m_iVertexBufferSize];
	m_pIndexBuffer = new uint16[m_iVertexBufferSize*3];
	m_currentNumVertices = 0;
	m_currentNumIndices = 0;

	g_pGame->AddRenderSceneListener(this);
#if !defined(_RELEASE)
	REGISTER_COMMAND("i_grenade_trajectory_debugoutput", CmdDebugOutput, 0, "Outputs geometry frame information files in <path>");
	s_debugOutput = -1;
	s_debugOutputPath = "";
#endif

}



CHUD_Trajectory::~CHUD_Trajectory()
{
#if !defined(_RELEASE)
	if(gEnv->pConsole)
	{
		gEnv->pConsole->RemoveCommand("i_grenade_trajectory_debugoutput");
	}
#endif
	if(m_pMaterial)
	{
		m_pMaterial->Release();
	}

	delete [] m_pVertexBuffer;
	delete [] m_pTangentBuffer;
	delete [] m_pIndexBuffer;

	g_pGame->RemoveRenderSceneListener(this);
}



void CHUD_Trajectory::Init()
{
}



void CHUD_Trajectory::PreDelete()
{
}



void CHUD_Trajectory::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnTrajectoryTimeChanged:
		{
			m_trajectoryTime = event.GetData(0).GetFloat();
		}
		break;
	case eHUDEvent_DisplayTrajectory :
		{
			m_showTrajectory = event.GetData(0).GetBool();
			m_projectileLifeTime = event.GetData(1).GetFloat();
		}
		break;
	case eHUDEvent_OnFireModeChanged:
		{
			m_pFireMode = NULL;

			IWeapon* pIWeapon = (IWeapon*)event.GetData(0).GetPtr();
			if (!pIWeapon)
				return;

			CWeapon* pWeapon = (CWeapon*)(pIWeapon);
			if (!pWeapon)
				return;

			const int currentFireMode = event.GetData(1).GetInt();

			m_pFireMode = crygti_cast<CThrow*>(pWeapon->GetCFireMode(currentFireMode));
		}
		break;
	}
}
 


void CHUD_Trajectory::Update(float frameTime)
{
	if(g_pGameCVars->i_grenade_showTrajectory==0 || m_showTrajectory==false || g_pGameCVars->i_grenade_trajectory_useGeometry==0)
		return;

	if(!m_pFireMode)
		return;

	const Vec3* trajectory = m_pFireMode->GetTrajectory();

	const float timeStep = g_pGameCVars->i_grenade_trajectory_resolution;
	const float invTimeStep = timeStep>0.0f ? __fres(timeStep) : 1.0f;

	const size_t trajectoryLength = min(m_pFireMode->GetTrajectoryLength(), (uint32)int_round(m_trajectoryTime * invTimeStep));

	if(trajectoryLength>0)
	{
		ColorF color(CHUDUtils::GetHUDColor());
		const float colorRatio = m_projectileLifeTime>0.0f ? (m_trajectoryTime * __fres(m_projectileLifeTime)) : 1.0f;

		color.g *= colorRatio;
		color.b *= colorRatio;
		color.r +=  (1.0f-color.r) * (1.0f - colorRatio);
		color.a = 1.0f;
		const uint32 uiColor = color.pack_argb8888();

		// Construct triangle strip
		const int iNumVerts = trajectoryLength * 2;
		const float fNumVerts = (float)iNumVerts;

		float f = 0.0f;

		Vec3 normal(0.0f, 0.0f, 0.05f);
		Vec3 invClientDir = CHUDUtils::GetClientDir() * -1.0f;		
		Vec3 prevPoint(0.0f, 0.0f, 0.0f);

		Vec4sf tangent(1, 0, 0, -1);
		Vec4sf binormal(0, 1, 0, -1);

		for (int i=0; (i+1)<iNumVerts;)
		{
			const Vec3& point = trajectory[(i/2)];

			if(i>0)
			{
				Vec3 dir = prevPoint-point;
				const float angleDiff = (invClientDir.Dot(dir));
				Vec3 normalCalc = (dir+invClientDir).Cross(dir).GetNormalizedSafe() * PATH_HALF_WIDTH;
				Vec3 normalPre = Vec3(0.0f, 0.0f, PATH_HALF_WIDTH);
				normal = normalCalc*(1.0f-angleDiff) + normalPre*angleDiff;
			}
			prevPoint = point;

			// 'left' point
			m_pVertexBuffer[i].color.dcolor = uiColor;
			m_pVertexBuffer[i].xyz = point - normal;
			m_pVertexBuffer[i].st = Vec2(0, f * __fres(fNumVerts));
			m_pTangentBuffer[i].Tangent = tangent;
			m_pTangentBuffer[i].Binormal = binormal;
			++i;
			f += 1.0f;

			// 'right' point
			m_pVertexBuffer[i].color.dcolor = uiColor;
			m_pVertexBuffer[i].xyz = point + normal;
			m_pVertexBuffer[i].st = Vec2(1, f * __fres(fNumVerts));
			m_pTangentBuffer[i].Tangent = tangent;
			m_pTangentBuffer[i].Binormal = binormal;
			++i;	
			f += 1.0f;
		}

		assert(trajectoryLength > 0);
		for (size_t i=0, j=0; i<trajectoryLength-1; ++i, j+=6)
		{
			m_pIndexBuffer[j+0] = i * 2 + 0;
			m_pIndexBuffer[j+1] = i * 2 + 1;
			m_pIndexBuffer[j+2] = (i+1) * 2 + 1;

			m_pIndexBuffer[j+3] = i * 2 + 0;
			m_pIndexBuffer[j+4] = (i+1) * 2 + 1;
			m_pIndexBuffer[j+5] = (i+1) * 2 + 0;
		}

		m_currentNumVertices = iNumVerts;
		m_currentNumIndices = (trajectoryLength - 1) * 6;
	}

	m_dirty = eDF_None;
}



void CHUD_Trajectory::OnRenderScene(const SRenderingPassInfo &passInfo)
{
	if(	g_pGameCVars->i_grenade_showTrajectory==1 &&
			g_pGameCVars->i_grenade_trajectory_useGeometry==1 &&
			m_showTrajectory==true &&
			m_pMaterial!=NULL &&
			m_currentNumVertices > 2)
	{
		if(CRenderObject* pObj = gEnv->pRenderer->EF_GetObject_Temp(passInfo.ThreadID()))
		{

#if !defined(_RELEASE)
			if(s_debugOutput!=-1)
			{
				CryFixedStringT<128> path("");
				path.Format("%s_vertices/trajectory_frame%.05d.txt", s_debugOutputPath.c_str(), s_debugOutput);

				CCryFile file;
				if( false != file.Open(path.c_str() , "wb" ) )
				{
					const char* cLine = "================== Vertices ==================\n";
					file.Write(cLine, strlen(cLine));
					cLine = "#\t{x;y;z}\t{dcolor}\t{s;t}\n";
					file.Write(cLine, strlen(cLine));

					CryFixedStringT<128> sLine("");
					for(int i=0; i<m_currentNumVertices; ++i)
					{
						const Vec3 xyz = m_pVertexBuffer[i].xyz;
						const Vec2 st = m_pVertexBuffer[i].st;
						const uint32 dcolor = m_pVertexBuffer[i].color.dcolor;

						sLine.Format("%03d\t{%f;%f;%f}\t{%d}\t{%f;%f}\n", i, xyz.x, xyz.y, xyz.z, dcolor, st.x, st.y);

						file.Write(sLine.c_str(), sLine.length());
					}
					file.Close();
				}
				path.Format("%s_indices/trajectory_frame%.05d.txt", s_debugOutputPath.c_str(), s_debugOutput);

				if( false != file.Open(path.c_str() , "wb" ) )
				{
					const char* cLine = "================== Indices ==================\n";
					file.Write(cLine, strlen(cLine));

					CryFixedStringT<128> sLine("");
					for(int i=0; i<m_currentNumIndices; i+=3)
					{
						const Vec3 xyz = m_pVertexBuffer[i].xyz;
						const Vec2 st = m_pVertexBuffer[i].st;
						const uint32 dcolor = m_pVertexBuffer[i].color.dcolor;

						sLine.Format("%03d\t%d\t%d\t%d\n", i, m_pIndexBuffer[i], m_pIndexBuffer[i+1], m_pIndexBuffer[i+2]);

						file.Write(sLine.c_str(), sLine.length());
					}
					file.Close();
				}
				s_debugOutput++;
			}
#endif
			pObj->m_II.m_Matrix.SetIdentity();
			SRendItemSorter rendItemSorter = SRendItemSorter::CreateRendItemSorter(passInfo);
			gEnv->pRenderer->EF_AddPolygonToScene(m_pMaterial->GetShaderItem(), m_currentNumVertices, m_pVertexBuffer, m_pTangentBuffer, pObj, passInfo, m_pIndexBuffer, m_currentNumIndices, 1, rendItemSorter);
		}
	}
}



#if !defined(_RELEASE)
void CHUD_Trajectory::CmdDebugOutput(IConsoleCmdArgs *pArgs)
{
	if(pArgs->GetArgCount()>=2)
	{
		const char* path = pArgs->GetArg(1);
		s_debugOutputPath = path;
		s_debugOutput = 0;
		CryLogAlways("Starting geometry data log to C3/%s_vertices/* and C3/%s_indices/*.", path, path);
		return;
	}
	s_debugOutputPath = "";
	s_debugOutput = -1;
	CryLogAlways("Stopped geometry data log.");
}
#endif

//////////////////////////////////////////////////////////////////////////
