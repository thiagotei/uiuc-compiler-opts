#ifndef SAGEINTERFACE_UIUC
#define SAGEINTERFACE_UIUC

#include <sageBuilder.h>
#include <sage3basic.h>

using namespace std;

namespace SB = SageBuilder;
namespace SI = SageInterface;

namespace ICE
{
	namespace SageInterfaceUIUC
	{
		SgFortranDo* buildFortranDo(SgExpression* initialization, SgExpression* bound, SgExpression* increment, SgBasicBlock* loop_body, bool hasEndStatement=true);

	}
}


#endif

