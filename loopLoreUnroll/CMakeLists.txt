

set(
unroll_src
LoreUnroll.cc
LoreUnroll.hh
)

include_directories(../util ../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopLoreUnroll ${unroll_src})
target_sources(loopLoreUnroll
	PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/../sageInterface/SageInterfaceUIUC.cc)
#if(DEPCHECK)
	#include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH} ${PIPLIB_INC_PATH})
	#	include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH})
	#	target_link_libraries(loopLoreUnroll candl osl )
#endif()
#add_library(loopInterchange SHARED ${unroll_src})
#target_link_libraries(loopLoreUnroll util dependence polyopt)
target_link_libraries(loopLoreUnroll util)
target_link_libraries(loopLoreUnroll rose)
#target_link_libraries(loopLoreUnroll candl scoplib cloog-isl past pluto pocc pocc-utils clasttools clastannotation uuid)
target_link_libraries(loopLoreUnroll  ${Boost_LIBRARIES})
if(QUADM_LIB)
	target_link_libraries(loopLoreUnroll quadmath)
endif()
install(TARGETS loopLoreUnroll
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)

