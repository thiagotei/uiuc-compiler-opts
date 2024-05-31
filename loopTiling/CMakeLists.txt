

set(
tiling_src
Tiling.cc
Tiling.hh
)

include_directories(../util)
include_directories(../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopTiling ${tiling_src})
#add_library(loopTiling SHARED ${tiling_src})
target_sources(loopTiling
		PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/../sageInterface/SageInterfaceUIUC.cc)
target_link_libraries(loopTiling util)
target_link_libraries(loopTiling rose)
target_link_libraries(loopTiling  ${Boost_LIBRARIES})
if(QUADM_LIB)
	target_link_libraries(loopTiling quadmath)
endif()
install(TARGETS loopTiling 
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
