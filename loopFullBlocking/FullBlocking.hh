#ifndef STRIPMINE_UIUC
#define STRIPMINE_UIUC

#include <cstdlib>
#include <sage3basic.h>
#include <Cxx_Grammar.h>
#include <sageBuilder.h>
#include <Rose/StringUtility.h>
#include <string>
#include <vector>
#include <AnnotParser.hh>
#include <Result.hh>
#include <SageInterfaceUIUC.hh>

using namespace std;

namespace SB = SageBuilder;
namespace SI = SageInterface;
namespace SIUI = ICE::SageInterfaceUIUC;

namespace ICE
{
	namespace FullBlockingUIUC
	{

		bool enable_debug = false;
		static const std::string PRAGMA_NAME("uiuc_fullblocking");
 		void commandLineProcessing(std::vector<std::string> &argvList); 
 		size_t fullblockingAll(SgProject * project);
		Result fullblocking(SgPragmaDeclaration* prag);
		Result fullblockingFortran(SgStatement * s, std::vector<int>& pragmainfo);
		Result fullblocking(SgStatement * s, size_t targetLevel, size_t tileSize);
		bool loopFullBlocking(SgFortranDo* loopNest, size_t targetLevel, size_t tileSize);
		bool loopFullBlocking(SgForStatement* loopNest, size_t targetLevel, size_t tileSize);

	}
}
#endif
