cmake_minimum_required(VERSION 2.8 FATAL_ERROR)
project(ice-rose)

if(NOT BOOST_ROOT)
	message(SEND_ERROR "ERROR! -DBOOST_ROOT=<...> must be defined!")
endif()

set(Boost_NO_SYSTEM_PATHS ON)

find_package(Boost 1.54.0 COMPONENTS system REQUIRED)
#find_package(Boost 1.54.0 REQUIRED)

if(Boost_FOUND)
	message(STATUS "** Boost Version ${Boost_VERSION}")
	message(STATUS "** Boost Components ${Boost_LIBRARIES}")
	message(STATUS "** Boost Include ${Boost_INCLUDE_DIRS}")
	message(STATUS "** Boost Library ${Boost_LIBRARY_DIRS}")
	message(STATUS "** Boost Libraries ${Boost_LIBRARIES}")
	include_directories(${Boost_INCLUDE_DIRS})
	set(Boost_USE_STATIC_LIBS        OFF)
	set(Boost_USE_MULTITHREADED      ON)
	set(Boost_USE_STATIC_RUNTIME     OFF)
	set(BOOST_ALL_DYN_LINK           ON)   # force dynamic linking for all libraries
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

add_library(rose SHARED IMPORTED)
set_target_properties(rose PROPERTIES IMPORTED_LOCATION ${ROSE_LIB_PATH}/librose.so )

# Use to add fPIC to static libraries, i.e. util
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

#add_subdirectory(outline)
add_subdirectory(loopTiling)
add_subdirectory(loopStripMine)
add_subdirectory(loopUnroll)
add_subdirectory(loopInterchange)
add_subdirectory(util)


