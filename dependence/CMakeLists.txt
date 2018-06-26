
set(
dependence_src
dependence.cc
dependence.hh
utils.cc
utils.hh
config.cc
config.hh
)

include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
include_directories(${OSL_INC_PATH})
include_directories(../polyopt)
#add_library(util STATIC ${util_src})
add_library(dependence SHARED ${dependence_src})

