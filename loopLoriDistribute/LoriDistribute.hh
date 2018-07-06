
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
#include <Misc.hh>
#include <dependence.hh>
#include <SageInterfaceUIUC.hh>

using namespace std;
using namespace restructurer;

namespace SI = SageInterface;
namespace SIUI = ICE::SageInterfaceUIUC;

namespace ICE
{
	namespace LoriDistributeUIUC
	{
		bool enable_debug = false;
		static const std::string PRAGMA_NAME("uiuc_loridistribute");
		//Delimiter to the new order string in the annotation  
		static const std::string PRAGMA_DELIMITER(",");

 		void commandLineProcessing(std::vector<std::string> &argvList); 
		Result distribute(SgPragmaDeclaration* prag);
		Result distribute(SgStatement* s, size_t targetLevel, vector<set<int> > &disjoint_sets,
			const DependenceGraph &dep_graph);
		bool distribute(SgForStatement* s, size_t targetLevel, vector<set<int> > &disjoint_sets,
			const DependenceGraph &dep_graph);
		size_t distributeAll(SgProject * project);
	}
}	

#endif
