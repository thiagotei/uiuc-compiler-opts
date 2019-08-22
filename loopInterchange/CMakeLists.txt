

set(
interchange_src
Interchange.cc
Interchange.hh
)

include_directories(../util)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
add_executable(loopInterchange ${interchange_src})
#add_library(loopInterchange SHARED ${interchange_src})
target_link_libraries(loopInterchange util)
target_link_libraries(loopInterchange rose)
target_link_libraries(loopInterchange  ${Boost_LIBRARIES})
if(QUADM_LIB)
	target_link_libraries(loopInterchange quadmath)
endif()
install(TARGETS loopInterchange
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
