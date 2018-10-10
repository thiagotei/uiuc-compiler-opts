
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
add_library(util STATIC ${util_src})
#add_library(util SHARED ${util_src})
#set_target_properties(util PROPERTIES INSTALL_RPATH_USE_LINK_PATH TRUE)
#install(TARGETS util LIBRARY DESTINATION lib)
#install(TARGETS util ARCHIVE DESTINATION lib)

