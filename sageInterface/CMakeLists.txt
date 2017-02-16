
set(
SageInterfaceUIUC.hh
SageInterfaceUIUC.cc
)

include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
#add_library(util STATIC ${util_src})
add_library(util SHARED ${util_src})

