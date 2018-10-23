
set(
util_src
AnnotParser.cc
AnnotParser.hh
Result.cc
Result.hh
Misc.cc
Misc.hh
)

include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
#add_library(util STATIC ${util_src})
add_library(util SHARED ${util_src})
target_link_libraries(util rose)
install(TARGETS util
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
