

set(
unroll_src
LoriDepAvailable.cc
LoriDepAvailable.hh
)

include_directories(../util ../dependence ../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopLoriDepAvailable ${unroll_src})
target_sources(loopLoriDepAvailable
	PUBLIC
	../sageInterface/SageInterfaceUIUC.cc)
#if(DEPCHECK)
	#include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH} ${PIPLIB_INC_PATH})
	#	include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH})
	#	target_link_libraries(loopLoriDepAvailable candl osl )
#endif()
#add_library(loopInterchange SHARED ${unroll_src})
target_link_libraries(loopLoriDepAvailable util dependence polyopt)
target_link_libraries(loopLoriDepAvailable rose)
target_link_libraries(loopLoriDepAvailable candl scoplib cloog-isl past pluto pocc pocc-utils clasttools clastannotation uuid)
target_link_libraries(loopLoriDepAvailable  ${Boost_LIBRARIES})
install(TARGETS loopLoriDepAvailable
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
