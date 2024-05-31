

set(
unroll_src
Unroll.cc
Unroll.hh
)

include_directories(../util)
include_directories(../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopUnroll ${unroll_src})
target_sources(loopUnroll
	PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/../sageInterface/SageInterfaceUIUC.cc)
target_link_libraries(loopUnroll util)
target_link_libraries(loopUnroll rose)
target_link_libraries(loopUnroll  ${Boost_LIBRARIES})
if(QUADM_LIB)
target_link_libraries(loopUnroll quadmath)
endif()
install(TARGETS loopUnroll
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
