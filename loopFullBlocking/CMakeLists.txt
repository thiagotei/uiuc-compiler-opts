

set(
fullblocking_src
FullBlocking.cc
FullBlocking.hh
)

include_directories(../util)
include_directories(../sageInterface)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopFullBlocking ${fullblocking_src})
#add_library(loopFullBlocking SHARED ${fullblocking_src})
target_sources(loopFullBlocking
		PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/../sageInterface/SageInterfaceUIUC.cc)
target_link_libraries(loopFullBlocking util)
target_link_libraries(loopFullBlocking rose)
target_link_libraries(loopFullBlocking ${Boost_LIBRARIES})
if(QUADM_LIB)
	target_link_libraries(loopFullBlocking quadmath)
endif()
install(TARGETS loopFullBlocking 
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
