
set(
polyopt_src
AffineConverter.cpp
ClastToSage.cpp
PastToSage.cpp
PoCCOptimize.cpp
PolyDDV.cpp
PolyOpt.cpp
PolyoptModule.cpp
PolyRoseOptions.cpp
SageNodeAnnotation.cpp
SageTools.cpp
ScopExtractor.cpp
ScopExtractorVisitor.cpp
ScopParser.cpp
AffineConverter.hpp
ClastToSage.hpp
PastToSage.hpp
PoCCOptimize.hpp
PolyDDV.hpp
PolyOpt.hpp
PolyoptModule.hpp
PolyRoseOptions.hpp
SageNodeAnnotation.hpp
SageTools.hpp
ScopExtractor.hpp
ScopExtractorVisitor.hpp
ScopParser.hpp
)

include_directories(../dependence)
include_directories(${ROSE_INC_PATH} ${Boost_INCLUDE_DIR})
include_directories(${OSL_INC_PATH})
include_directories(${POCC_INC_PATH})
include_directories(${PLUTO_INC_PATH})
include_directories(${LETSEE_INC_PATH})
include_directories(${FM_INC_PATH})
#add_library(util STATIC ${util_src})
add_library(polyopt SHARED ${polyopt_src})
install(TARGETS polyopt
	ARCHIVE DESTINATION lib
	LIBRARY DESTINATION lib
	RUNTIME DESTINATION bin)
