#include "Tiling.hh"


int main(int argc, char ** argv)
{
	vector<string> argvList(argv, argv+argc);
	ICE::TilingUIUC::commandLineProcessing(argvList);	
	
	SgProject * proj = frontend(argvList);
	ROSE_ASSERT(proj);

	cout << "[ICE/TilingUIUC]..." << endl;
	size_t count = ICE::TilingUIUC::tilingAll(proj);

	proj->unparse();
	cout << "[ICE/TilingUIUC] end" << endl;

	
	
	return 0;
}

ICE::TilingUIUC::Result ICE::TilingUIUC::tiling(SgPragmaDeclaration* prag) 
{
//	SageInterface::dumpInfo(s);
	SgStatement* s = AnnotParser::processPragma (prag);
	if(!s) return Result(false);	
	
	return tiling(s);
}

ICE::TilingUIUC::Result ICE::TilingUIUC::tiling(SgStatement* s) 
{
	bool r;
//	SageInterface::dumpInfo(s);

	if (SgForStatement * for_loop = isSgForStatement(s)) {
		cout << "[ICE/TilingUIUC/tiling] For loop" << endl;
		SageInterface::loopTiling(for_loop, 1, 9);		
		r = true;
	} else if (SgFortranDo * do_loop = isSgFortranDo(s)) {
		cout << "[ICE/TilingUIUC/tiling] Do loop" << endl;
		r = true;
	} else {
		cerr << "[ICE/TilingUIUC/tiling] ERROR! SgStatement not an Do loop!" << endl;	
		r = false;
	}
	
	return Result(r);
}

size_t ICE::TilingUIUC::tilingAll(SgProject * project) 
{

	size_t num_tiled = 0;	
	TargetList_t targets;
	if (SageInterface::is_Fortran_language()) 
	{
		if (AnnotParser::collectFortranTarget(project, targets))
		{
			for(TargetList_t::iterator i = targets.begin(); i != targets.end(); ++i) 
				if(tiling(*i).isValid())
					++num_tiled;
		}

	} else // Search for pragmas for C/C++
	{ 
		PragmaList_t pragmas;
		if(AnnotParser::collectPragmas(project, pragmas))
		{
			for (PragmaList_t::iterator i = pragmas.begin(); i != pragmas.end(); ++i)
				if(tiling(*i).isValid())
					++num_tiled;

		
		}
	}		

	return num_tiled;
}

void ICE::TilingUIUC::commandLineProcessing(std::vector<std::string> &argvList) {

  if (CommandlineProcessing::isOption (argvList,"-rose:tiling:","enable_debug",true))
  {
    cout<<"Enabling debugging mode for outlined functions..."<<endl;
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
  if (enable_debug) cout<<"Enabling new source file for outlined functions..."<<endl;

  // keep --help option after processing, let other modules respond also
  if ((CommandlineProcessing::isOption (argvList,"--help","",false)) ||
      (CommandlineProcessing::isOption (argvList,"-help","",false)))
  {
    cout<<"UIUC Tiling-specific options"<<endl;
    cout<<"Usage: tiling [OPTION]... FILENAME..."<<endl;
    cout<<"Main operation mode:"<<endl;
  //  cout<<"\t-rose:tiling:target_level                   Target loop n-level starting from 1."<<endl;
  //  cout<<"\t-rose:tiling:tile_size                      Tile Size of the targeted loop level."<<endl;
    cout<<"\t-rose:tiling:enable_debug                   run tiling in a debugging mode"<<endl;
    cout <<"---------------------------------------------------------------"<<endl;
  }
}

ICE::TilingUIUC::Result::Result(bool v) : valid_(v) 
{}

ICE::TilingUIUC::Result::Result(const Result& r) 
{
	valid_ = r.valid_;
}

ICE::TilingUIUC::Result::~Result() 
{}

bool ICE::TilingUIUC::Result::isValid() const 
{
	return valid_;
}


