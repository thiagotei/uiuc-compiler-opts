

set(
unrollandjam_src
UnrollAndJam.cc
UnrollAndJam.hh
)

include_directories(../util)
include_directories(../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopUnrollAndJam ${unrollandjam_src})
target_sources(loopUnrollAndJam
	PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/../sageInterface/SageInterfaceUIUC.cc)
target_link_libraries(loopUnrollAndJam util)
target_link_libraries(loopUnrollAndJam rose)
target_link_libraries(loopUnrollAndJam ${Boost_LIBRARIES})
if(QUADM_LIB)
	target_link_libraries(loopUnrollAndJam quadmath)
endif()
install(TARGETS loopUnrollAndJam
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)

