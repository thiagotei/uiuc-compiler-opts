

set(
interchange_src
LoriInterchange.cc
LoriInterchange.hh
)

include_directories(../util ../dependence ../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopLoriInterchange ${interchange_src})
target_sources(loopLoriInterchange
	PUBLIC
	../sageInterface/SageInterfaceUIUC.cc)
#if(DEPCHECK)
	#include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH} ${PIPLIB_INC_PATH})
	#	include_directories(${CANDL_INC_PATH} ${OSL_INC_PATH})
	#	target_link_libraries(loopLoriInterchange candl osl )
#endif()
#add_library(loopInterchange SHARED ${interchange_src})
target_link_libraries(loopLoriInterchange util dependence polyopt)
target_link_libraries(loopLoriInterchange rose)
target_link_libraries(loopLoriInterchange candl scoplib cloog-isl past pluto pocc pocc-utils clasttools clastannotation uuid)
target_link_libraries(loopLoriInterchange  ${Boost_LIBRARIES})
install(TARGETS loopLoriInterchange
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
