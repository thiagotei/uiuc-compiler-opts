

set(
unroll_src
LoriTiling.cc
LoriTiling.hh
)

include_directories(../util ../dependence ../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopLoriTiling ${unroll_src})
target_sources(loopLoriTiling
	PUBLIC
	../sageInterface/SageInterfaceUIUC.cc)
#if(DEPCHECK)
	#include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH} ${PIPLIB_INC_PATH})
	#	include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH})
	#	target_link_libraries(loopLoriTiling candl osl )
#endif()
#add_library(loopInterchange SHARED ${unroll_src})
target_link_libraries(loopLoriTiling util dependence polyopt)
target_link_libraries(loopLoriTiling rose)
target_link_libraries(loopLoriTiling candl scoplib cloog-isl past pluto pocc pocc-utils clasttools clastannotation uuid)
target_link_libraries(loopLoriTiling  ${Boost_LIBRARIES})
install(TARGETS loopLoriTiling
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
