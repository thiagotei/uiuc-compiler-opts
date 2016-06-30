#ifndef TILING_UIUC
#define TILING_UIUC

#include <cstdlib>
#include <sage3basic.h>
#include <Cxx_Grammar.h>
#include <sageBuilder.h>
#include <string>
#include <vector>
#include <AnnotParser.hh>

using namespace std;

namespace ICE
{
	namespace TilingUIUC
	{

		bool enable_debug = false;
		
		class Result {
			private:
			bool valid_;
			
			public:
			Result (bool v); //! Sets all fields to 0
    			Result (const Result&); //! Copy constructor.
			~Result (); //! Shallow; does not delete fields.
			bool isValid() const;
		};

 		void commandLineProcessing(std::vector<std::string> &argvList); 
 		size_t tilingAll(SgProject * project);
		Result tiling(SgPragmaDeclaration* prag);
		Result tiling(SgStatement * s);
	}
}
#endif
