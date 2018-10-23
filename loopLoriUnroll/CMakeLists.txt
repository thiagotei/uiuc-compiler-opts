

set(
unroll_src
LoriUnroll.cc
LoriUnroll.hh
)

include_directories(../util ../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopLoriUnroll ${unroll_src})
target_sources(loopLoriUnroll
	PUBLIC
	../sageInterface/SageInterfaceUIUC.cc)
#if(DEPCHECK)
	#include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH} ${PIPLIB_INC_PATH})
	#	include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH})
	#	target_link_libraries(loopLoriUnroll candl osl )
#endif()
#add_library(loopInterchange SHARED ${unroll_src})
#target_link_libraries(loopLoriUnroll util dependence polyopt)
target_link_libraries(loopLoriUnroll util)
target_link_libraries(loopLoriUnroll rose)
#target_link_libraries(loopLoriUnroll candl scoplib cloog-isl past pluto pocc pocc-utils clasttools clastannotation uuid)
target_link_libraries(loopLoriUnroll  ${Boost_LIBRARIES})
install(TARGETS loopLoriUnroll
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)

