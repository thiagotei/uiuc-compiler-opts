

set(
interchange_src
DepInterchange.cc
DepInterchange.hh
)

include_directories(../util ../dependence ../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopDepInterchange ${interchange_src})
target_sources(loopDepInterchange
	PUBLIC
	../sageInterface/SageInterfaceUIUC.cc)
#if(DEPCHECK)
	#include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH} ${PIPLIB_INC_PATH})
	#	include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH})
	#	target_link_libraries(loopDepInterchange candl osl )
#endif()
#add_library(loopInterchange SHARED ${interchange_src})
target_link_libraries(loopDepInterchange util dependence polyopt)
target_link_libraries(loopDepInterchange rose)
target_link_libraries(loopDepInterchange candl scoplib cloog-isl past pluto pocc pocc-utils clasttools clastannotation uuid)
target_link_libraries(loopDepInterchange  ${Boost_LIBRARIES})

