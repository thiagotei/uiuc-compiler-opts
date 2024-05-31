

set(
stripmine_src
StripMine.cc
StripMine.hh
)

include_directories(../util)
include_directories(../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopStripMine ${stripmine_src})
target_sources(loopStripMine 
	PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/../sageInterface/SageInterfaceUIUC.cc)
target_link_libraries(loopStripMine util)
target_link_libraries(loopStripMine rose)
target_link_libraries(loopStripMine  ${Boost_LIBRARIES})
if(QUADM_LIB)
target_link_libraries(loopStripMine quadmath)
endif()
install(TARGETS loopStripMine
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)

