

set(
unroll_src
LoreDistribute.cc
LoreDistribute.hh
)

include_directories(../util ../dependence ../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopLoreDistribute ${unroll_src})
target_sources(loopLoreDistribute
	PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/../sageInterface/SageInterfaceUIUC.cc)
#if(DEPCHECK)
	#include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH} ${PIPLIB_INC_PATH})
	#	include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH})
	#	target_link_libraries(loopLoreDistribute candl osl )
#endif()
#add_library(loopInterchange SHARED ${unroll_src})
target_link_libraries(loopLoreDistribute util dependence polyopt)
target_link_libraries(loopLoreDistribute rose)
target_link_libraries(loopLoreDistribute candl scoplib cloog-isl past pluto pocc pocc-utils clasttools clastannotation uuid)
target_link_libraries(loopLoreDistribute  ${Boost_LIBRARIES})
if(QUADM_LIB)
	target_link_libraries(loopLoreDistribute quadmath)
endif()
install(TARGETS loopLoreDistribute
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
