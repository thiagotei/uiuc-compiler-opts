cmake_minimum_required(VERSION 2.8 FATAL_ERROR)
project(ice-rose)


SET(GCC_COVERAGE_COMPILE_FLAGS '-std=c++0x')
SET( CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} ${GCC_COVERAGE_COMPILE_FLAGS}" )

#if(NOT BOOST_ROOT)
#	message(SEND_ERROR "ERROR! -DBOOST_ROOT=<...> must be defined!")
#endif()

#SET(CMAKE_SKIP_BUILD_RPATH  FALSE)
#SET(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)

set(Boost_LIBRARY_DIRS "/usr/local/lib/boost")
set(Boost_INCLUDE_DIRS "/usr/local/include/boost")
set(Boost_LIBRARIES boost_system boost_thread boost_filesystem boost_regex boost_wave boost_iostreams)
include_directories(${Boost_INCLUDE_DIRS})
foreach(lib IN ITEMS ${Boost_LIBRARIES})
	add_library(${lib} SHARED IMPORTED)
	set_target_properties(${lib} PROPERTIES IMPORTED_LOCATION ${Boost_LIBRARY_DIRS}/lib${lib}.so.1.53.0)
endforeach(lib)
#link_directories(${Boost_LIBRARY_DIRS})
#set(Boost_NO_SYSTEM_PATHS ON)

#        set(Boost_USE_STATIC_LIBS        OFF)
#        set(Boost_USE_MULTITHREADED      ON)
#        set(Boost_USE_STATIC_RUNTIME     OFF)
#        	set(BOOST_ALL_DYN_LINK           ON)   # force dynamic linking for all libraries

#find_package(Boost 1.53.0 COMPONENTS system thread filesystem regex wave iostreams REQUIRED)
#find_package(Boost 1.54.0 REQUIRED)

if(Boost_FOUND)
	message(STATUS "** Boost Version ${Boost_VERSION}")
	message(STATUS "** Boost Components ${Boost_LIBRARIES}")
	message(STATUS "** Boost Include ${Boost_INCLUDE_DIRS}")
	message(STATUS "** Boost Library ${Boost_LIBRARY_DIRS}")
	message(STATUS "** Boost Libraries ${Boost_LIBRARIES}")
#	include_directories(${Boost_INCLUDE_DIRS})
#	link_directories(${Boost_LIBRARY_DIRS})
	#add_definitions(-DBOOST_ALL_NO_LIB)  # tell the compiler to undefine this boost macro
endif()

set(ROSE_PATH "" CACHE PATH "Path to Rose installation")

if(NOT ROSE_PATH)
	message(SEND_ERROR "ERROR! -DROSE_PATH=<...> must be defined!")
endif()

if(EXISTS ROSE_PATH/include/rose )
	message(SEND_ERROR "ERROR! Could not find ${ROSE_PATH}/include/rose !")
else()
	set(ROSE_INC_PATH "${ROSE_PATH}/include/rose" CACHE PATH "Path to Rose include installation")
endif()

if(EXISTS ROSE_PATH/lib )
	message(SEND_ERROR "ERROR! Could not find ${ROSE_PATH}/lib !")
else()
	set(ROSE_LIB_PATH "${ROSE_PATH}/lib" CACHE PATH "Path to Rose lib installation")
endif()


message(STATUS "** Rose Path ${ROSE_PATH}")
message(STATUS "** Rose Inc Path ${ROSE_INC_PATH}")
message(STATUS "** Rose Lib Path ${ROSE_LIB_PATH}")

#set(DEPCHECK TRUE)

link_directories("/usr/local/lib")
#if(DEPCHECK)
#	if(NOT CANDL_PATH)
#		message(SEND_ERROR "ERROR! -DCANDL_PATH=<...> must be defined!")
#	endif()
#	if(EXISTS CANDL_PATH/include)
#		message(SEND_ERROR "ERROR! Could not find ${CANDL_PATH}/include !")
#	else()
#		set(CANDL_INC_PATH "${CANDL_PATH}/include" CACHE PATH "Path to CANDL include installation")
#	endif()
#
#	if(EXISTS CANDL_PATH/lib )
#		message(SEND_ERROR "ERROR! Could not find ${CANDL_PATH}/lib !")
#	else()
#		set(CANDL_LIB_PATH "${CANDL_PATH}/lib" CACHE PATH "Path to CANDL lib installation")
#	endif()

#	message(STATUS "** CANDL Path ${CANDL_PATH}")
#	message(STATUS "** CANDL Inc Path ${CANDL_INC_PATH}")
#	message(STATUS "** CANDL Lib Path ${CANDL_LIB_PATH}")

#	add_library(candl SHARED IMPORTED)
#	set_target_properties(candl PROPERTIES IMPORTED_LOCATION ${CANDL_LIB_PATH}/libcandl.so )

#	OpenScop
#	if(NOT OSL_PATH)
#		message(SEND_ERROR "ERROR! -DOSL_PATH=<...> must be defined!")
#	endif()
#	if(EXISTS OSL_PATH/include)
#		message(SEND_ERROR "ERROR! Could not find ${OSL_PATH}/include !")
#	else()
#		set(OSL_INC_PATH "${OSL_PATH}/include" CACHE PATH "Path to OSL include installation")
#	endif()
#
#	if(EXISTS OSL_PATH/lib )
#		message(SEND_ERROR "ERROR! Could not find ${OSL_PATH}/lib !")
#	else()
#		set(OSL_LIB_PATH "${OSL_PATH}/lib" CACHE PATH "Path to OSL lib installation")
#	endif()

#	message(STATUS "** OSL Path ${OSL_PATH}")
#	message(STATUS "** OSL Inc Path ${OSL_INC_PATH}")
#	message(STATUS "** OSL Lib Path ${OSL_LIB_PATH}")

#	add_library(osl SHARED IMPORTED)
#	set_target_properties(osl PROPERTIES IMPORTED_LOCATION ${OSL_LIB_PATH}/libosl.so )

#	PipLib
#	if(NOT PIPLIB_PATH)
#		message(SEND_ERROR "ERROR! -DPIPLIB_PATH=<...> must be defined!")
#	endif()
#	if(EXISTS PIPLIB_PATH/include)
#		message(SEND_ERROR "ERROR! Could not find ${PIPLIB_PATH}/include !")
#	else()
#		set(PIPLIB_INC_PATH "${PIPLIB_PATH}/include" CACHE PATH "Path to PIPLIB include installation")
#	endif()
#
#	if(EXISTS PIPLIB_PATH/lib )
#		message(SEND_ERROR "ERROR! Could not find ${PIPLIB_PATH}/lib !")
#	else()
#		set(PIPLIB_LIB_PATH "${PIPLIB_PATH}/lib" CACHE PATH "Path to PIPLIB lib installation")
#	endif()

#	message(STATUS "** PIPLIB Path ${PIPLIB_PATH}")
#	message(STATUS "** PIPLIB Inc Path ${PIPLIB_INC_PATH}")
#	message(STATUS "** PIPLIB Lib Path ${PIPLIB_LIB_PATH}")

#	add_library(piplib SHARED IMPORTED)
#	set_target_properties(piplib PROPERTIES IMPORTED_LOCATION ${PIPLIB_LIB_PATH}/libpiplib_gmp.so )

#	POCC
#	if(NOT POCC_PATH)
#		message(SEND_ERROR "ERROR! -DPOCC_PATH=<...> must be defined!")
#	endif()
#	if(EXISTS POCC_PATH/include)
#		message(SEND_ERROR "ERROR! Could not find ${POCC_PATH}/include !")
#	else()
#		set(POCC_INC_PATH "${POCC_PATH}/include" CACHE PATH "Path to POCC include installation")
#	endif()
#
#	if(EXISTS POCC_PATH/lib )
#		message(SEND_ERROR "ERROR! Could not find ${POCC_PATH}/lib !")
#	else()
#		set(POCC_LIB_PATH "${POCC_PATH}/lib" CACHE PATH "Path to POCC lib installation")
#	endif()

#	message(STATUS "** POCC Path ${POCC_PATH}")
#	message(STATUS "** POCC Inc Path ${POCC_INC_PATH}")
#	message(STATUS "** POCC Lib Path ${POCC_LIB_PATH}")

#	add_library(pocc SHARED IMPORTED)
#	set_target_properties(pocc PROPERTIES IMPORTED_LOCATION ${POCC_LIB_PATH}/libpocc.so )

#	PLUTO
#	if(NOT PLUTO_PATH)
#		message(SEND_ERROR "ERROR! -DPLUTO_PATH=<...> must be defined!")
#	endif()
#	if(EXISTS PLUTO_PATH/include)
#		message(SEND_ERROR "ERROR! Could not find ${PLUTO_PATH}/include !")
#	else()
#		set(PLUTO_INC_PATH "${PLUTO_PATH}/include" CACHE PATH "Path to PLUTO include installation")
#	endif()
#
#	if(EXISTS PLUTO_PATH/lib )
#		message(SEND_ERROR "ERROR! Could not find ${PLUTO_PATH}/lib !")
#	else()
#		set(PLUTO_LIB_PATH "${PLUTO_PATH}/lib" CACHE PATH "Path to PLUTO lib installation")
#	endif()

#	message(STATUS "** PLUTO Path ${PLUTO_PATH}")
#	message(STATUS "** PLUTO Inc Path ${PLUTO_INC_PATH}")
#	message(STATUS "** PLUTO Lib Path ${PLUTO_LIB_PATH}")

#	add_library(pluto SHARED IMPORTED)
#	set_target_properties(pluto PROPERTIES IMPORTED_LOCATION ${PLUTO_LIB_PATH}/libpluto.so )

#	LETSEE
#	if(NOT LETSEE_PATH)
#		message(SEND_ERROR "ERROR! -DLETSEE_PATH=<...> must be defined!")
#	endif()
#	if(EXISTS LETSEE_PATH/include)
#		message(SEND_ERROR "ERROR! Could not find ${LETSEE_PATH}/include !")
#	else()
#		set(LETSEE_INC_PATH "${LETSEE_PATH}/include" CACHE PATH "Path to LETSEE include installation")
#	endif()
#
#	if(EXISTS LETSEE_PATH/lib )
#		message(SEND_ERROR "ERROR! Could not find ${LETSEE_PATH}/lib !")
#	else()
#		set(LETSEE_LIB_PATH "${LETSEE_PATH}/lib" CACHE PATH "Path to LETSEE lib installation")
#	endif()

#	message(STATUS "** LETSEE Path ${LETSEE_PATH}")
#	message(STATUS "** LETSEE Inc Path ${LETSEE_INC_PATH}")
#	message(STATUS "** LETSEE Lib Path ${LETSEE_LIB_PATH}")

#	add_library(letsee SHARED IMPORTED)
#	set_target_properties(pluto PROPERTIES IMPORTED_LOCATION ${LETSEE_LIB_PATH}/libpluto.so )

#	FM
#	if(NOT FM_PATH)
#		message(SEND_ERROR "ERROR! -DFM_PATH=<...> must be defined!")
#	endif()
#	if(EXISTS FM_PATH/include)
#		message(SEND_ERROR "ERROR! Could not find ${FM_PATH}/include !")
#	else()
#		set(FM_INC_PATH "${FM_PATH}/include" CACHE PATH "Path to FM include installation")
#	endif()
#
#	if(EXISTS FM_PATH/lib )
#		message(SEND_ERROR "ERROR! Could not find ${FM_PATH}/lib !")
#	else()
#		set(FM_LIB_PATH "${FM_PATH}/lib" CACHE PATH "Path to FM lib installation")
#	endif()

#	message(STATUS "** FM Path ${FM_PATH}")
#	message(STATUS "** FM Inc Path ${FM_INC_PATH}")
#	message(STATUS "** FM Lib Path ${FM_LIB_PATH}")

#	add_library(fm SHARED IMPORTED)
#	set_target_properties(pluto PROPERTIES IMPORTED_LOCATION ${FM_LIB_PATH}/libpluto.so )

#endif()

add_library(rose SHARED IMPORTED)
set_target_properties(rose PROPERTIES IMPORTED_LOCATION ${ROSE_LIB_PATH}/librose.so )
message(STATUS "Boost ${Boost_LIBRARIES}")

#foreach(boost_id ${Boost_LIBRARIES})
#        get_filename_component(b_comp ${boost_id} NAME_WE)
#        add_library(my_${b_comp} SHARED IMPORTED)
#        set_target_properties(my_${b_comp} PROPERTIES IMPORTED_LOCATION  ${boost_id})
#        set(MY_Boost_LIBRARIES ${MY_Boost_LIBRARIES} my_${b_comp} )
#        message(STATUS "Targeting properties for (my_${b_comp}) ${b_comp}: ${boost_id}")
#endforeach(boost_id) 
#message(STATUS "FULL my boost lib: ${MY_Boost_LIBRARIES}")

# Use to add fPIC to static libraries, i.e. util
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

#add_subdirectory(outline)
add_subdirectory(loopTiling)
add_subdirectory(loopStripMine)
add_subdirectory(loopUnroll)
add_subdirectory(loopUnrollAndJam)
add_subdirectory(loopInterchange)
add_subdirectory(loopDepInterchange)
add_subdirectory(loopLoriInterchange)
add_subdirectory(loopLoriUnroll)
add_subdirectory(loopLoriTiling)
add_subdirectory(loopLoriUnrollAndJam)
add_subdirectory(loopLoriDepAvailable)
add_subdirectory(loopLoriDistribute)
add_subdirectory(loripreproc)
add_subdirectory(util)
add_subdirectory(dependence)
add_subdirectory(polyopt)


