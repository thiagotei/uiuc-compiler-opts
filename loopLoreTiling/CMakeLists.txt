

set(
unroll_src
LoreTiling.cc
LoreTiling.hh
)

include_directories(../util ../dependence ../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopLoreTiling ${unroll_src})
target_sources(loopLoreTiling
	PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/../sageInterface/SageInterfaceUIUC.cc)
#if(DEPCHECK)
	#include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH} ${PIPLIB_INC_PATH})
	#	include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH})
	#	target_link_libraries(loopLoreTiling candl osl )
#endif()
#add_library(loopInterchange SHARED ${unroll_src})
target_link_libraries(loopLoreTiling util dependence polyopt)
target_link_libraries(loopLoreTiling rose)
target_link_libraries(loopLoreTiling candl scoplib cloog-isl past pluto pocc pocc-utils clasttools clastannotation uuid)
target_link_libraries(loopLoreTiling  ${Boost_LIBRARIES})
if(QUADM_LIB)
	target_link_libraries(loopLoreTiling quadmath)
endif()
install(TARGETS loopLoreTiling
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
