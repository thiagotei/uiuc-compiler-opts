
#ifndef UTIL_UIUC
#define UTIL_UIUC

#include <sage3basic.h>
#include <Cxx_Grammar.h> 
#include <boost/algorithm/string/trim.hpp>

using namespace std;

namespace ICE
{
	static const std::string PRAGMA_OUTLINE ("rose_outline");
	//! Stores a list of valid outlining pragma directives.
	typedef Rose_STL_Container<SgPragmaDeclaration *> PragmaList_t;
	//! Stores a list of valid outlining targets, used only for Fortran for now
	typedef Rose_STL_Container<SgStatement*> TargetList_t;

	class AnnotParser {
		private:

		public:
		AnnotParser() {}
		~AnnotParser() {}		
		AnnotParser(const AnnotParser&);
		
		/*Process Fortran pragmas*/				
		static size_t collectFortranTarget (SgProject * proj, TargetList_t & targets) ;	
		static SgStatement * processFortranComment(SgLocatedNode* node) ;

		/*Process C/C++ pragmas*/
		static size_t collectPragmas (SgProject* proj, PragmaList_t& pragmas) ;
		static SgStatement * processPragma (SgPragmaDeclaration* decl) ;
	};
}

#endif
