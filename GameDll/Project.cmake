#############################################################################
## Crytek Source File
## Copyright (C) 2013, Crytek Studios
##
## Creator: Leander Beernaert
## Date: March 21, 2013
## Description: CMake based build system
#############################################################################

set(PROJECT_TYPE module)
set(PROJECT_VCPROJ GameDllCrysis3.vcproj)

include(${PROJECT_CODE}/Project_override.cmake OPTIONAL)


list(APPEND PROJECT_INCLUDE  
    ${CRY_CODE_ROOT}/CryEngine/CryCommon 
    ${CRY_CODE_ROOT}/CryEngine/CryAction 
    ${CRY_CODE_ROOT}/Game03/GameDll
    ${CRY_CODE_ROOT}/SDKs/boost
)

list(APPEND PROJECT_SOURCES_CPP_REMOVE 
	StdAfx.cpp
	OrganicMotion/%
)
