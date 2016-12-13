#include "Unroll.hh"


int main(int argc, char ** argv)
{
	vector<string> argvList(argv, argv+argc);
	ICE::UnrollUIUC::commandLineProcessing(argvList);	
	
	SgProject * proj = frontend(argvList);
	ROSE_ASSERT(proj);

	cout << "[ICE/UnrollUIUC]..." << endl;
	size_t count = ICE::UnrollUIUC::unrollAll(proj);

	//TODO specify the output name.
	proj->unparse();
	cout << "[ICE/UnrollUIUC] end" << endl;

	return 0;
}

size_t ICE::UnrollUIUC::unrollAll(SgProject * project) 
{
	size_t num_unrolled = 0;	
	TargetList_t targets;
	std::vector< std::vector<int> > pragmasinfo;
	if (SageInterface::is_Fortran_language()) 
	{
		if (AnnotParser::collectFortranTarget(project, targets, PRAGMA_NAME, pragmasinfo))
		{
			std::vector< std::vector<int> >::iterator j = pragmasinfo.begin();
			std::vector< std::vector<int> >::iterator j_end = pragmasinfo.begin();
			for(TargetList_t::iterator i = targets.begin(); 
				i != targets.end() && j != j_end; ++i, ++j) 
					if(unrollFortran(*i, *j).isValid())
					++num_unrolled;
		}

	} else // Search for pragmas for C/C++
	{ 
		PragmaList_t pragmas;
		if(AnnotParser::collectPragmas(project, pragmas, PRAGMA_NAME))
		{
			for (PragmaList_t::iterator i = pragmas.begin(); i != pragmas.end(); ++i)
				if(unroll(*i).isValid())
					++num_unrolled;

		}
	}		
	return num_unrolled;
}

ICE::Result ICE::UnrollUIUC::unroll(SgPragmaDeclaration* prag) 
{
//	SageInterface::dumpInfo(s);
	vector<int> pragmainfo;
	SgStatement* s = AnnotParser::processPragmaInfo (prag, PRAGMA_NAME, pragmainfo);
	if(!s) return Result(false);	

	// Expects two infos to do the tiling.
	if(pragmainfo.size() != 2) {
     		cerr<<"Error in loopUnrolling, not proper info on the pragma."<<endl;
		return Result(false);
	}

	if(enable_debug) {
		cout << "pragma info: ";
		for(vector<int>::iterator it = pragmainfo.begin(); it != pragmainfo.end(); ++it){
			cout << *it << " ";
		}	
		cout << endl;
	}
	
	return unroll(s, pragmainfo[0], pragmainfo[1]);
}


ICE::Result ICE::UnrollUIUC::unrollFortran(SgStatement* s, vector<int>& pragmainfo) 
{
        if(pragmainfo.size() != 2) {
                cerr<<"Error in loopUnrolling, not proper info on the pragma."<<endl;
                return Result(false);
        }
	unroll(s, pragmainfo[0], pragmainfo[1]);
}


ICE::Result ICE::UnrollUIUC::unroll(SgStatement* s, size_t unrolling_factor, size_t target_level) 
{
	bool r;
//	SageInterface::dumpInfo(s);

	if (SgForStatement * for_loop = isSgForStatement(s)) {
		cout << "[ICE/UnrollUIUC/tiling2] For loop" << endl;
		//SageInterface::loopUnrolling(for_loop, unrolling_factor);		
		r = loopUnrolling(for_loop, unrolling_factor, target_level);		
	} else if (SgFortranDo * do_loop = isSgFortranDo(s)) {
		cout << "[ICE/UnrollUIUC/tiling2] Do loop" << endl;
		r = true;
	} else {
		cerr << "[ICE/UnrollUIUC/tiling2] ERROR! SgStatement not a For neither a Do loop!" << endl;	
		r = false;
	}
	
	return Result(r);
}

bool ICE::UnrollUIUC::loopUnrolling(SgForStatement* loop_nest, size_t unrolling_factor, size_t target_level) 
{

  ROSE_ASSERT(loop_nest != NULL);
  ROSE_ASSERT(target_level >0);

  if (unrolling_factor<=1)
    return true;

  // Locate the target loop at level n
  std::vector<SgForStatement* > loops= SageInterface::querySubTree<SgForStatement>(loop_nest,V_SgForStatement);
  ROSE_ASSERT(loops.size()>=target_level);
  SgForStatement* target_loop = loops[target_level -1]; // adjust to numbering starting from 0

  SageInterface::loopUnrolling(target_loop, unrolling_factor);

  return true;
}

void ICE::UnrollUIUC::commandLineProcessing(std::vector<std::string> &argvList) {

  if (CommandlineProcessing::isOption (argvList,"-rose:unroll:","enable_debug",true))
  {
    cout<<"Enabling debugging mode for unroll functions..."<<endl;
    enable_debug= true;
  }

/*  if (CommandlineProcessing::isOptionWithParameter(argvList,"-rose:tiling:","target_level", target_level, true))
  {	
    cout<<"Target level is " << target_level << endl;	
  }

  if (CommandlineProcessing::isOptionWithParameter (argvList,"-rose:tiling:","tile_size", tile_size, true))
  {	
    cout<<"Tile size is " << tile_size << endl;	
  }
*/

  // keep --help option after processing, let other modules respond also
  if ((CommandlineProcessing::isOption (argvList,"--help","",false)) ||
      (CommandlineProcessing::isOption (argvList,"-help","",false)))
  {
    cout<<"UIUC Unroll-specific options"<<endl;
    cout<<"Usage: loopUnroll [OPTION]... FILENAME..."<<endl;
    cout<<"Main operation mode:"<<endl;
    cout<<"\t-rose:unroll:enable_debug                   run tiling in a debugging mode"<<endl;
    cout <<"---------------------------------------------------------------"<<endl;
  }
}


