

set(
unroll_src
LoriDistribute.cc
LoriDistribute.hh
)

include_directories(../util ../dependence ../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopLoriDistribute ${unroll_src})
target_sources(loopLoriDistribute
	PUBLIC
	../sageInterface/SageInterfaceUIUC.cc)
#if(DEPCHECK)
	#include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH} ${PIPLIB_INC_PATH})
	#	include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH})
	#	target_link_libraries(loopLoriDistribute candl osl )
#endif()
#add_library(loopInterchange SHARED ${unroll_src})
target_link_libraries(loopLoriDistribute util dependence polyopt)
target_link_libraries(loopLoriDistribute rose)
target_link_libraries(loopLoriDistribute candl scoplib cloog-isl past pluto pocc pocc-utils clasttools clastannotation uuid)
target_link_libraries(loopLoriDistribute  ${Boost_LIBRARIES})
install(TARGETS loopLoriDistribute
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
