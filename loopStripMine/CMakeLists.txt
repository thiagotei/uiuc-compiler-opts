

set(
tiling_src
StripMine.cc
StripMine.hh
)

include_directories(../util)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopStripMine ${tiling_src})
#add_library(loopStripMine SHARED ${tiling_src})
target_link_libraries(loopStripMine util)
target_link_libraries(loopStripMine rose)
target_link_libraries(loopStripMine  ${Boost_LIBRARIES})

