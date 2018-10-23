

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
		 ../sageInterface/SageInterfaceUIUC.cc)
install(TARGETS loopTiling DESTINATION bin)
target_link_libraries(loopTiling util)
target_link_libraries(loopTiling rose)
#target_link_libraries(loopTiling  ${MY_Boost_LIBRARIES})
target_link_libraries(loopTiling  ${Boost_LIBRARIES})
