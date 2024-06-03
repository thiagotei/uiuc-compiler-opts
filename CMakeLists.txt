cmake_minimum_required(VERSION 3.1 FATAL_ERROR)
project(uiuc-compiler-opts)



# More info about RPATH at https://gitlab.kitware.com/cmake/community/wikis/doc/cmake/RPATH-handling
SET(CMAKE_SKIP_BUILD_RPATH  FALSE)
SET(CMAKE_BUILD_WITH_INSTALL_RPATH FALSE)
SET(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")
SET(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

#Comment this if you have Boost installed on system path.
set(Boost_NO_SYSTEM_PATHS ON)

#        set(Boost_USE_STATIC_LIBS        OFF)
#        set(Boost_USE_MULTITHREADED      ON)
#        set(Boost_USE_STATIC_RUNTIME     OFF)
#        	set(BOOST_ALL_DYN_LINK           ON)   # force dynamic linking for all libraries

find_package(Boost 1.53.0 COMPONENTS system REQUIRED)
#find_package(Boost 1.54.0 REQUIRED)

if(Boost_FOUND)
	message(STATUS "** Boost Version ${Boost_VERSION}")
	message(STATUS "** Boost Components ${Boost_LIBRARIES}")
	message(STATUS "** Boost Include ${Boost_INCLUDE_DIRS}")
	message(STATUS "** Boost Library ${Boost_LIBRARY_DIRS}")
	message(STATUS "** Boost Libraries ${Boost_LIBRARIES}")
	#include_directories(${Boost_INCLUDE_DIRS})
	#include_directories(${Boost_INCLUDE_DIRS}/boost)
	#add_definitions(-DBOOST_ALL_NO_LIB)  # tell the compiler to undefine this boost macro
elseif(NOT BOOST_ROOT)
	message(SEND_ERROR "ERROR! -DBOOST_ROOT=<...> must be defined!")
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

#add_library(quadmath SHARED IMPORTED)
#set_target_properties(quadmath PROPERTIES IMPORTED_LOCATION /usr/lib/gcc/x86_64-linux-gnu/7/libquadmath.so )
#link_directories(/usr/lib/x86_64-linux-gnu)
find_library(QUADM_LIB NAMES quadmath libquadmath HINTS "/usr/lib/gcc/x86_64-linux-gnu/7" )
if(NOT QUADM_LIB)
	message(WARNING "GNU quadmath library not found! Maybe not needed...")
else()
	message(STATUS "** GNU quadmath lib found ${QUADM_LIB}")
endif()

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

# Optional to set the JRE lib path to the RPATH. The JRE lib is necessary
# when Rose is built with the fortran frontend.
if(JRE_ROOT)
	message(STATUS "** Oracle JRE lib Path ${JRE_ROOT}")
	if(EXISTS JRE_ROOT)
		message(SEND_ERROR "JRE_ROOT ERROR! ${JRE_ROOT} does not exist!")
	endif()

	link_directories(${JRE_ROOT})
endif()

#add_subdirectory(outline)
add_subdirectory(loopTiling)
add_subdirectory(loopStripMine)
add_subdirectory(loopFullBlocking)
add_subdirectory(loopUnroll)
add_subdirectory(loopUnrollAndJam)
add_subdirectory(loopInterchange)
add_subdirectory(loopICM)
add_subdirectory(util)

# IF LORE
#set(POCC_ROOT "/shared/pocc/pocc-1.1")
if(POCC_ROOT)
	message(STATUS "** PoCC Root Path ${POCC_ROOT}")
	if(EXISTS POCC_ROOT)
		message(SEND_ERROR "POCC_ROOT ERROR! ${POCC_ROOT} does not exist!")
	endif()
	link_directories(${POCC_ROOT}/analyzers/install-candl/lib)
	link_directories(${POCC_ROOT}/generators/install-cloog/lib)
	link_directories(${POCC_ROOT}/ir/install-scoplib/lib)
	link_directories(${POCC_ROOT}/ir/install-past/lib)
	link_directories(${POCC_ROOT}/optimizers/install-pluto/lib)
	link_directories(${POCC_ROOT}/driver/install-pocc/lib)
	link_directories(${POCC_ROOT}/generators/install-clasttools/lib)
	link_directories(${POCC_ROOT}/generators/install-clastannotation/lib)
	include_directories(${POCC_ROOT}/driver/pocc/include)
	include_directories(${POCC_ROOT}/driver/pocc-utils/include)
	include_directories(${POCC_ROOT}/generators/cloog/include)
	include_directories(${POCC_ROOT}/optimizers/pluto/src/include)
	include_directories(${POCC_ROOT}/ir/scoplib/include)
	include_directories(${POCC_ROOT}/optimizers/letsee/letsee/include)
	include_directories(${POCC_ROOT}/generators/install-pragmatize/include)
	include_directories(${POCC_ROOT}/math/fm/fm/include)
	include_directories(${POCC_ROOT}/math/piplib/include)
	include_directories(${POCC_ROOT}/generators/clasttools/clasttools/include)
	include_directories(${POCC_ROOT}/analyzers/candl/include)
	include_directories(${POCC_ROOT}/ir/past/past/include)
	include_directories(${POCC_ROOT}/generators/clastannotation/clastannotation/include)
	include_directories(${POCC_ROOT}/generators/ptile/ptile/include)
	include_directories(${POCC_ROOT}/ir/irconverter/irconverter/include)

	add_subdirectory(loopLoreInterchange)
	add_subdirectory(loopLoreUnroll)
	add_subdirectory(loopLoreTiling)
	add_subdirectory(loopLoreUnrollAndJam)
	add_subdirectory(loopLoreDepAvailable)
	add_subdirectory(loopLoreDistribute)
	add_subdirectory(lorepreproc)
	add_subdirectory(dependence)
	add_subdirectory(polyopt)
endif()
# ENDIF LORE
