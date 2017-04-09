#ifndef SAGEINTERFACE_UIUC
#define SAGEINTERFACE_UIUC

#include <sageBuilder.h>
#include <sage3basic.h>
#include <iostream>
#include <string>

using namespace std;

namespace SB = SageBuilder;
namespace SI = SageInterface;

namespace ICE
{
	namespace SageInterfaceUIUC
	{
		SgFortranDo* buildFortranDo(SgExpression* initialization, SgExpression* bound, SgExpression* increment, SgBasicBlock* loop_body, bool hasEndStatement=true);
		bool loopBlocking(SgForStatement* loopNest, size_t targetLevel, size_t blockSize, size_t controlLoopPos);
		bool loopBlocking(SgFortranDo* loopNest, size_t targetLevel, size_t blockSize, size_t controlLoopPos);
                string findAvailVarName(const string& var_base_name, SgScopeStatement * cscope);
	}
}


#endif

