

set(
unroll_src
Unroll.cc
Unroll.hh
)

include_directories(../util)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopUnroll ${unroll_src})
#add_library(loopUnroll SHARED ${unroll_src})
target_link_libraries(loopUnroll util)
target_link_libraries(loopUnroll rose)
target_link_libraries(loopUnroll  ${Boost_LIBRARIES})

