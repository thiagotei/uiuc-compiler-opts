#include "Interchange.hh"


int main(int argc, char ** argv)
{
	vector<string> argvList(argv, argv+argc);
	ICE::InterchangeUIUC::commandLineProcessing(argvList);	
	
	SgProject * proj = frontend(argvList);
	ROSE_ASSERT(proj);

	cout << "[ICE/InterchangeUIUC]..." << endl;
	size_t count = ICE::InterchangeUIUC::interchangeAll(proj);

	//TODO specify the output name.
	proj->unparse();
	cout << "[ICE/InterchangeUIUC] end" << endl;

	return 0;
}

size_t ICE::InterchangeUIUC::interchangeAll(SgProject * project) 
{
	size_t num_tiled = 0;	
	TargetList_t targets;
	std::vector< std::vector<int> > pragmasinfo;
	if (SageInterface::is_Fortran_language()) 
	{
		if (AnnotParser::collectFortranTarget(project, targets, PRAGMA_NAME, pragmasinfo))
		{
			std::vector< std::vector<int> >::iterator j = pragmasinfo.begin();
                        std::vector< std::vector<int> >::iterator j_end = pragmasinfo.end();	
			for(TargetList_t::iterator i = targets.begin();  
				i != targets.end() && j != j_end; ++i, ++j)
				if(interchangeFortran(*i, *j).isValid())
					++num_tiled;
		}

	} else // Search for pragmas for C/C++
	{ 
		PragmaList_t pragmas;
		if(AnnotParser::collectPragmas(project, pragmas, PRAGMA_NAME))
		{
			for (PragmaList_t::iterator i = pragmas.begin(); i != pragmas.end(); ++i)
				if(interchange(*i).isValid())
					++num_tiled;

		}
	}		
	return num_tiled;
}

ICE::Result ICE::InterchangeUIUC::interchange(SgPragmaDeclaration* prag) 
{
//	SageInterface::dumpInfo(s);
	vector<int> pragmainfo;
	SgStatement* s = AnnotParser::processPragmaInfo (prag, PRAGMA_NAME, pragmainfo);
	if(!s) return Result(false);	

	// Expects two infos to do the tiling.
	if(pragmainfo.size() != 2) {
     		cerr<<"Error in loopInterchange, not proper info on the pragma."<<endl;
		return Result(false);
	}

	if(enable_debug) {
		cout << "pragma info: ";
		for(vector<int>::iterator it = pragmainfo.begin(); it != pragmainfo.end(); ++it){
			cout << *it << " ";
		}	
		cout << endl;
	}
	
	return interchange(s, pragmainfo[0], pragmainfo[1]);
}

ICE::Result ICE::InterchangeUIUC::interchangeFortran(SgStatement * s, vector<int>& pragmainfo) {

        if(pragmainfo.size() != 2) {
                cerr<<"Error in loopInterchange, not proper info on the pragma."<<endl;
                return Result(false);
        }

        return interchange(s, pragmainfo[0], pragmainfo[1]);
}


ICE::Result ICE::InterchangeUIUC::interchange(SgStatement* s,  size_t depth, size_t lexicoOrde) 
{
	bool r;
//	SageInterface::dumpInfo(s);

	if (SgForStatement * for_loop = isSgForStatement(s)) {
		cout << "[ICE/InterchangeUIUC/interchange] For loop" << endl;
		SageInterface::loopInterchange(for_loop, depth, lexicoOrde);		
		r = true;
	} else if (SgFortranDo * do_loop = isSgFortranDo(s)) {
		cout << "[ICE/InterchangeUIUC/interchange] Do loop" << endl;
		loopInterchange(do_loop, depth, lexicoOrde);
		r = true;
	} else {
		cerr << "[ICE/InterchangeUIUC/interchange] ERROR! SgStatement not a For neither a Do loop!" << endl;	
		r = false;
	}
	
	return Result(r);
}

bool ICE::InterchangeUIUC::loopInterchange(SgFortranDo* loop, size_t depth, size_t lexicoOrder) 
{
  if (lexicoOrder == 0) // allow 0 to mean no interchange at all
    return true;
  // parameter verification
  ROSE_ASSERT(loop != NULL);
  //must have at least two levels
  ROSE_ASSERT (depth >1);
  ROSE_ASSERT(lexicoOrder<myfactorial(depth));
  //TODO need to verify the input loop has n perfectly-nested children loops inside
  // save the loop nest's headers: init, test, and increment  
  std::vector<SgFortranDo* > loopNest = SageInterface::querySubTree<SgFortranDo>(loop,V_SgFortranDo);
  ROSE_ASSERT(loopNest.size()>=depth);
  std::vector<std::vector<SgNode*> > loopHeads;
  for (std::vector<SgFortranDo* > ::iterator i = loopNest.begin(); i!= loopNest.end(); i++)
  {
    SgFortranDo* cur_loop = *i;
    std::vector<SgNode*> head;
    head.push_back(cur_loop->get_initialization());
    head.push_back(cur_loop->get_bound());
    head.push_back(cur_loop->get_increment());
    loopHeads.push_back(head);
  }

  // convert the lexicographical number to a permutation order array permutation[depth]
  std::vector<size_t> changedOrder = getPermutationOrder (depth, lexicoOrder);
  if (enable_debug) {
	cout << "[loopInterchange] new order for "<<lexicoOrder <<" : ";
        for (std::vector<size_t> ::iterator i = changedOrder.begin(); i!= changedOrder.end(); i++)
	{
		cout << *i << " ";		
	}
	cout << endl;
  }

  // rewrite the loop nest to reflect the permutation
  // set the header to the new header based on the permutation array
  for (size_t i=0; i<depth; i++)
  {
    // only rewrite if necessary
    if (i != changedOrder[i])
    {
      SgFortranDo* cur_loop = loopNest[i];
      std::vector<SgNode*> newhead = loopHeads[changedOrder[i]];

      SgExpression* init = isSgExpression(newhead[0]);
      //ROSE_ASSERT(init != NULL) // could be NULL?
      ROSE_ASSERT(init != cur_loop->get_initialization());
      cur_loop->set_initialization(init);
      if (init)
      {
        init->set_parent(cur_loop);
        SageInterface::setSourcePositionForTransformation(init);
      }

      SgExpression* bound = isSgExpression(newhead[1]);
      cur_loop->set_bound(bound);
      if (bound)
      {
        bound->set_parent(cur_loop);
        SageInterface::setSourcePositionForTransformation(bound);
      }

      SgExpression* incr = isSgExpression(newhead[2]);
      cur_loop->set_increment(incr);
      if (incr)
      {
        incr->set_parent(cur_loop);
        SageInterface::setSourcePositionForTransformation(incr);
      }
    }
  }
  return true;
}


void ICE::InterchangeUIUC::commandLineProcessing(std::vector<std::string> &argvList) {

  if (CommandlineProcessing::isOption (argvList,"-rose:interchange:","enable_debug",true))
  {
    cout<<"Enabling debugging mode for interchange functions..."<<endl;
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
    cout<<"UIUC Interchange-specific options"<<endl;
    cout<<"Usage: loopInterchange [OPTION]... FILENAME..."<<endl;
    cout<<"Main operation mode:"<<endl;
    cout<<"\t-rose:interchange:enable_debug                   run interchange in a debugging mode"<<endl;
    cout <<"---------------------------------------------------------------"<<endl;
  }
}


