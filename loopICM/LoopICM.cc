#include "LoopICM.hh"


int main(int argc, char ** argv)
{
	vector<string> argvList(argv, argv+argc);
	ICE::LoopICMUIUC::commandLineProcessing(argvList);	
	
	SgProject * proj = frontend(argvList);
	ROSE_ASSERT(proj);

	cout << "[ICE/LoopICMUIUC]..." << endl;
	size_t count = ICE::LoopICMUIUC::licmAll(proj);

	//TODO specify the output name.
	proj->unparse();
	cout << "[ICE/LoopICMUIUC] end" << endl;

	return 0;
}

size_t ICE::LoopICMUIUC::licmAll(SgProject * project) 
{
	size_t num_tiled = 0;	
	TargetList_t targets;

	defuse = new DefUseAnalysis(project);
	bool debug = false;
	defuse->run(false);

	std::vector< std::vector<string> > pragmasinfo;
	if (SageInterface::is_Fortran_language()) 
	{
		if (AnnotParser::collectFortranTarget(project, targets, PRAGMA_NAME, pragmasinfo))
		{
			std::vector< std::vector<string> >::iterator j = pragmasinfo.begin();
                        std::vector< std::vector<string> >::iterator j_end = pragmasinfo.end();	
			for(TargetList_t::iterator i = targets.begin();  
				i != targets.end() && j != j_end; ++i, ++j)
				if(licmFortran(*i, *j).isValid())
					++num_tiled;
		}

	} else // Search for pragmas for C/C++
	{ 
		PragmaList_t pragmas;
		if(AnnotParser::collectPragmas(project, pragmas, PRAGMA_NAME))
		{
			for (PragmaList_t::iterator i = pragmas.begin(); i != pragmas.end(); ++i)
				if(licm(*i).isValid())
					++num_tiled;

		}
	}		
	return num_tiled;
}

ICE::Result ICE::LoopICMUIUC::licmFortran(SgStatement* s, vector<string>& pragmainfo)
{
	return licm(s);
}

ICE::Result ICE::LoopICMUIUC::licm(SgPragmaDeclaration* prag) 
{
	vector<string> pragmainfo;
	SgStatement* s = AnnotParser::processPragmaInfo (prag, PRAGMA_NAME, pragmainfo);
	if(!s) return Result(false);	

	return licm(s);
}

ICE::Result ICE::LoopICMUIUC::licm(SgStatement* s) 
{
	bool r;
//	SageInterface::dumpInfo(s);

	if (SgForStatement * for_loop = isSgForStatement(s)) {
		cout << "[ICE/LoopICMUIUC/licm] For loop" << endl;
		//SageInterface::loopICM(for_loop, depth, neworder);		
		r = licm(for_loop);		
	} else if (SgFortranDo * do_loop = isSgFortranDo(s)) {
		cout << "[ICE/LoopICMUIUC/licm] Do loop" << endl;
		r = licm(do_loop);
	} else {
		cerr << "[ICE/LoopICMUIUC/licm] ERROR! SgStatement not a For neither a Do loop!" << endl;	
		r = false;
	}
	
	return Result(r);
}

bool ICE::LoopICMUIUC::licm(SgFortranDo* loop) 
{
	cout << "Not implemented yet!" << endl;
	return false;
}

bool ICE::LoopICMUIUC::licm(SgForStatement* loop)
{
	
	// Find loops
	// Find assignments in the loop bodys
	// que the def use list for each of the RHS on those assingnments
	// get higher the statment could go
	// change position of the stmt.
	
	NodeQuerySynthesizedAttributeType loopsList = NodeQuery::querySubTree(loop, V_SgForStatement);
	NodeQuerySynthesizedAttributeType::const_iterator it_loops = loopsList.begin();
	for(; it_loops != loopsList.end(); ++it_loops) {
		cout << "loop" << endl;
		SgForStatement * loop = isSgForStatement(*it_loops);
		if(!loop) { continue;}

		SgStatement * loopbody = loop->get_loop_body();
		if(!loopbody) { continue;}
		cout << "loopbody" << endl;

		//TODO implement for bodies that are not basic block
		SgBasicBlock * bodyblock = isSgBasicBlock(loopbody);
		if(!bodyblock) { continue;}

		cout << "bodyblock" << endl;
		// Get the assignments in a loop body.
//		NodeQuerySynthesizedAttributeType assoplist = NodeQuery::querySubTree(bodyblock, V_SgAssignOp);
//		NodeQuerySynthesizedAttributeType::const_iterator it_assops = assoplist.begin();
		SgStatementPtrList& stmts = bodyblock->get_statements();

		for(SgStatementPtrList::const_iterator st_it = stmts.begin(); st_it != stmts.end(); st_it++) {
			cout << " type of stmt " << (*st_it)->class_name() << endl;

			NodeQuerySynthesizedAttributeType varreflist = NodeQuery::querySubTree(*st_it, V_SgVarRefExp);
			NodeQuerySynthesizedAttributeType::const_iterator it_varref = varreflist.begin();
			for(; it_varref != varreflist.end(); ++it_varref) {
					SgVarRefExp * varRef = isSgVarRefExp(*it_varref);
                	SgInitializedName* initName = isSgInitializedName(varRef->get_symbol()->get_declaration());
                	std::string name = initName->get_qualified_name().str();

					std::cout<<"---------------------------------------------"<<std::endl;
                	std::cout << "--- Var " << varRef->unparseToString() << std::endl;
                	vector<SgNode* > vec = defuse->getDefFor(varRef, initName);
					if(vec.size() > 0) {
						std::cout << vec.size() << " definition entry/entries for " << varRef->unparseToString() <<  
							" @ line " << varRef->get_file_info()->get_line()<<":"<<varRef->get_file_info()->get_col() 
							<< std::endl;
						for (size_t j =0; j<vec.size(); j++)
						{
							cout<<vec[j]->class_name()<<" "<<vec[j]<<endl;
							SgStatement * def_stmt = SageInterface::getEnclosingStatement(vec[j]);
							ROSE_ASSERT(def_stmt);
							cout<<def_stmt->unparseToString()<<"  @ line "<<def_stmt->get_file_info()->get_line()
								<<":"<<def_stmt->get_file_info()->get_col() <<endl;
						}
					}
			}
		}

		//const SgStatementPtrList & stmts = body->generateStatementList();//this generates a copy of the list and do not change from/to any change on the AST. If I add statement to the scope it does show up on this list.

		/*Rose_STL_Container<SgNode*> assoplist = NodeQuery::querySubTree(bodyblock, V_SgExpression);
		Rose_STL_Container<SgNode*>::const_iterator it_assops = assoplist.begin();
		for(; it_assops != assoplist.end(); ++it_assops) {
			SgExpression * expr = isSgExpression(*it_assops);
			if(!expr) { continue;}

			cout << "assignops"  <<  endl;
			*//*SgExpression * rhs = IsSgExpression(*it_assops->get_rhs_operand());
			if(!rhs) { continue;}
			SgExpression * lhs = IsSgExpression(*it_assops->get_lhs_operand());
			if(!lhs) { continue;}
			cout << "rhs " << rhs->unparseToString();
			cout << "lhs " << lhs->unparseToString();
			*/
			/*
			SgAssignOp * assignop = isSgAssignOp(*it_assops);
			if(!assignop) { continue;}

			std::vector <SgVarRefExp* > usedVarRefsInRhs;
			SageInterface::collectVarRefs ( assignop->get_rhs_operand(), usedVarRefsInRhs );
			for (size_t k=0; k< usedVarRefsInRhs.size(); k++)
			{
				cout<< "found used in assignment rhs" << usedVarRefsInRhs[k]->get_symbol()-> get_name()<<endl;
			}
		}*/
	}

	return false;
}

void ICE::LoopICMUIUC::commandLineProcessing(std::vector<std::string> &argvList) {

  if (CommandlineProcessing::isOption (argvList,"-rose:licm:","enable_debug",true))
  {
    cout<<"Enabling debugging mode for licm functions..."<<endl;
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
    cout<<"Usage: loopICM [OPTION]... FILENAME..."<<endl;
    cout<<"Main operation mode:"<<endl;
    cout<<"\t-rose:licm:enable_debug                   run licm in a debugging mode"<<endl;
    cout <<"---------------------------------------------------------------"<<endl;
  }
}

