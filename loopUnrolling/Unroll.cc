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
	size_t num_tiled = 0;	
	TargetList_t targets;
	if (SageInterface::is_Fortran_language()) 
	{
		if (AnnotParser::collectFortranTarget(project, targets))
		{
			for(TargetList_t::iterator i = targets.begin(); i != targets.end(); ++i) 
				if(unroll(*i).isValid())
					++num_tiled;
		}

	} else // Search for pragmas for C/C++
	{ 
		PragmaList_t pragmas;
		if(AnnotParser::collectPragmas(project, pragmas, PRAGMA_NAME))
		{
			for (PragmaList_t::iterator i = pragmas.begin(); i != pragmas.end(); ++i)
				if(unroll(*i).isValid())
					++num_tiled;

		}
	}		
	return num_tiled;
}

ICE::Result ICE::UnrollUIUC::unroll(SgPragmaDeclaration* prag) 
{
//	SageInterface::dumpInfo(s);
	vector<int> pragmainfo;
	SgStatement* s = AnnotParser::processPragmaInfo (prag, PRAGMA_NAME, pragmainfo);
	if(!s) return Result(false);	

	// Expects two infos to do the tiling.
	if(pragmainfo.size() != 1) {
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
	
	return unroll(s, pragmainfo[0]);
}


ICE::Result ICE::UnrollUIUC::unroll(SgStatement* s) 
{
	unroll(s, 10);
}


ICE::Result ICE::UnrollUIUC::unroll(SgStatement* s, size_t unrolling_factor) 
{
	bool r;
//	SageInterface::dumpInfo(s);

	if (SgForStatement * for_loop = isSgForStatement(s)) {
		cout << "[ICE/UnrollUIUC/tiling2] For loop" << endl;
		SageInterface::loopUnrolling(for_loop, unrolling_factor);		
		r = true;
	} else if (SgFortranDo * do_loop = isSgFortranDo(s)) {
		cout << "[ICE/UnrollUIUC/tiling2] Do loop" << endl;
		r = true;
	} else {
		cerr << "[ICE/UnrollUIUC/tiling2] ERROR! SgStatement not a For neither a Do loop!" << endl;	
		r = false;
	}
	
	return Result(r);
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


