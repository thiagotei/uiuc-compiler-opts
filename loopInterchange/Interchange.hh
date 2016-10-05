
#ifndef INTERCHANGE_UIUC
#define INTERCHANGE_UIUC

#include <cstdlib>
#include <sage3basic.h>
#include <Cxx_Grammar.h>
#include <sageBuilder.h>
#include <string>
#include <vector>
#include <AnnotParser.hh>
#include <Result.hh>

using namespace std;

namespace ICE
{
	namespace InterchangeUIUC
	{
		bool enable_debug = false;
		static const std::string PRAGMA_NAME("uiuc_interchange");

 		void commandLineProcessing(std::vector<std::string> &argvList); 
		Result interchange(SgPragmaDeclaration* prag);
		Result interchange(SgStatement * s);
		Result interchange(SgStatement* s,  size_t depth, size_t lexicoOrde);
		size_t interchangeAll(SgProject * project);

		//bool loopUnrolling(SgForStatement * target_loop, size_t unrolling_factor);	

	}
}	

#endif
