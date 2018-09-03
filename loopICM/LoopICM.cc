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
	if (count > 0) {
		proj->unparse();
	}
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
		if(enable_debug){cout << "loop" << endl;}
		SgForStatement * loop = isSgForStatement(*it_loops);
		if(!loop) { continue;}

		SgStatement * loopbody = loop->get_loop_body();
		if(!loopbody) { continue;}
		if(enable_debug){cout << "loopbody" << endl;}

		//TODO implement for bodies that are not basic block
		SgBasicBlock * bodyblock = isSgBasicBlock(loopbody);
		if(!bodyblock) { continue;}

		if(enable_debug){cout << "bodyblock" << endl;}
		// Get the assignments in a loop body.
//		NodeQuerySynthesizedAttributeType assoplist = NodeQuery::querySubTree(bodyblock, V_SgAssignOp);
//		NodeQuerySynthesizedAttributeType::const_iterator it_assops = assoplist.begin();
		SgStatementPtrList& stmts = bodyblock->get_statements();
		vector<SgStatement* > rmstmts;

		for(SgStatementPtrList::const_iterator st_it = stmts.begin(); st_it != stmts.end(); st_it++) {
			if(enable_debug){cout << endl << "### type of stmt " << (*st_it)->class_name() << endl;}
			if((*st_it)->variantT() == V_SgVariableDeclaration || (*st_it)->variantT() == V_SgExprStatement ) {

				NodeQuerySynthesizedAttributeType varreflist = NodeQuery::querySubTree(*st_it, V_SgVarRefExp);
				NodeQuerySynthesizedAttributeType::const_iterator it_varref = varreflist.begin();
				vector<SgNode*> alldefs;
				for(; it_varref != varreflist.end(); ++it_varref) {
					SgVarRefExp * varRef = isSgVarRefExp(*it_varref);
					SgInitializedName* initName = isSgInitializedName(varRef->get_symbol()->get_declaration());
					std::string name = initName->get_qualified_name().str();

					if(enable_debug) {
						std::cout<<"---------------------------------------------"<<std::endl;
						std::cout << "--- Var " << varRef->unparseToString() << std::endl;
					}
					vector<SgNode* > vec = defuse->getDefFor(varRef, initName);
					if(vec.size() > 0) {
						size_t j =0;
						if(enable_debug) {
							std::cout << vec.size() << " definition entry/entries for " << varRef->unparseToString() <<  
								" @ line " << varRef->get_file_info()->get_line()<<":"<<varRef->get_file_info()->get_col() 
							<< std::endl;
							cout<<vec[j]->class_name()<<" "<<vec[j]<<endl;
						}
						SgStatement * def_stmt = SageInterface::getEnclosingStatement(vec[j]);
						ROSE_ASSERT(def_stmt);
						if(enable_debug) {
							cout<<def_stmt->unparseToString()<<"  @ line "<<def_stmt->get_file_info()->get_line()
								<<":"<<def_stmt->get_file_info()->get_col() <<endl;
						}

						SgNode * commonancestor = SIUI::leastCommonAncestor(vec[j], (*st_it));
						if(!commonancestor){ cerr<< "Error looking for common ancestor!"<<endl; return false;}
						if(enable_debug){cout << endl << "least common ancestor " << commonancestor->class_name() << endl << commonancestor->unparseToString() << endl;}
			
						alldefs.push_back(commonancestor);

						/*for (size_t j =0; j<vec.size(); j++)
						{
							cout<<vec[j]->class_name()<<" "<<vec[j]<<endl;
							SgStatement * def_stmt = SageInterface::getEnclosingStatement(vec[j]);
							ROSE_ASSERT(def_stmt);
							cout<<def_stmt->unparseToString()<<"  @ line "<<def_stmt->get_file_info()->get_line()
								<<":"<<def_stmt->get_file_info()->get_col() <<endl;
							if(j>1) {
								if(SI::isAncestor(younger, vec[j])) {
									younger = vec[j];
									cout << "new younger !" << def_stmt->unparseToString() << endl;
								}
							}
						}*/
					} else {
						cerr << "Aborting LICM for current loop nest!"<< varRef->unparseToString() << " @ line " 
							<< varRef->get_file_info()->get_line() <<":"<<
						     varRef->get_file_info()->get_col() << " could not be found at least one definition!" <<endl;
						return false;
					}
				}
				
				if (alldefs.size() > 0) {
					if(enable_debug){cout << "Starting loop is ancestor: len " << alldefs.size() << endl;}
					SgNode * commonancestor = alldefs[0];
					for (size_t j =1; j<alldefs.size(); j++) {
						if(enable_debug){cout << "_______________" << endl;}
						if(SI::isAncestor(commonancestor, alldefs[j])) {
							commonancestor = alldefs[j];
							if(enable_debug){cout << endl <<"Cur ancestor " << commonancestor->unparseToString() << endl;}
						} else {
							if(enable_debug){cout << endl << "Nothing change" << endl;}
						}
						if(enable_debug){cout << endl << "current ancestor " << commonancestor->class_name() << endl << commonancestor->unparseToString() << endl;}
					}
					if(enable_debug) {
						cout << endl << "Common ancestor " << commonancestor->class_name() << endl << commonancestor->unparseToString() << endl;
						cout << "&&&&&&&&" << endl;
					}
					if (commonancestor) {
						if(isSgForStatement(commonancestor)) {
							SgForStatement * fordest = isSgForStatement(commonancestor);
							SgBasicBlock * bodydest = isSgBasicBlock(fordest->get_loop_body());
							if(!bodydest) {cerr << "Error, expecting BasicBlock as loop body!" <<endl; return false;}
							
							if(bodyblock == bodydest) { cout << "Body dest is the same!" << endl; continue;}

							//SgStatementPtrList& stmtsdest = bodydest->get_statements();
							//if(stmtsdest.begin() != stmtsdest.end()) {
								//SI::removeStatement(*st_it);
								//SI::insertStatementBefore(*(stmtsdest.begin()),*st_it);
								SgStatement* new_stmt = SI::copyStatement(*st_it);
								SI::insertStatementBeforeFirstNonDeclaration(new_stmt, bodydest, true);
								rmstmts.push_back(*st_it);
								cout << "Moved the stmt up!" << endl;
							//}
						}
					}
				} else {
					cerr << "No defs found for the RHS!" << endl;
				}
			}
		}
		vector<SgStatement*>::iterator it_rm= rmstmts.begin();
		for(; it_rm != rmstmts.end(); ++it_rm) {
			SI::removeStatement(*it_rm);
			if(enable_debug){cout << "Removed stmt" << endl;}
		}
/*
				cout << "Stage 1" << endl << std::flush;
				Get all defs from RHS of the stmt and get their leastCommonAncestor
				if (alldefs.size() > 0) {
					SgNode* posstmt = NULL;

					cout << "Stage 180" << endl << std::flush;
					SgStatement * def_stmt = SageInterface::getEnclosingStatement(alldefs[0]);
					ROSE_ASSERT(def_stmt);
					Find where to put the statement
					if(alldefs.size() > 1) {
						cout << "Stage 185" << endl << std::flush;
						SgNode* commonancestor = def_stmt;
						if (def_stmt->variantT() == V_SgForStatement) {
							SgForStatement * def_for = isSgForStatement(def_stmt);
							ROSE_ASSERT(def_for);
							commonancestor = def_for->get_loop_body();
						}
						for (size_t j =1; j<alldefs.size(); j++) {
							SgStatement * def_stmt_tmp = SageInterface::getEnclosingStatement(alldefs[j]);
							SgNode * curr_def = def_stmt_tmp;
							cout << "Stage 195" << endl << std::flush;
							if (def_stmt_tmp->variantT() == V_SgForStatement) {
								SgForStatement * def_for = isSgForStatement(def_stmt_tmp);
								ROSE_ASSERT(def_for);
								cout << "Stage 199" << endl << std::flush;
								curr_def = def_for->get_loop_body();
								cout << "Stage 200" << endl << std::flush;
							}
							cout << "def "<< j << " " << commonancestor->class_name() << " " << curr_def->class_name() << " " << curr_def->unparseToString() << endl << std::flush;
							bool aAnsb = SI::isAncestor(commonancestor, curr_def);
							if (aAnsb) {
								cout << "1st is enclosing is ancestor of the second enclosing" << endl;
								commonancestor = curr_def;
							} else {
								cout << "1st is NOT enclosing is ancestor of the second enclosing" << endl;
							}
							commonancestor = SIUI::leastCommonAncestor(commonancestor, curr_def);
							if(!commonancestor){ cerr<< "Error looking for common ancestor!"<<endl; return false;}
							cout << endl <<"Cur ancestor " << commonancestor->unparseToString() << endl;
						}
						cout << endl << "Common ancestor " << commonancestor->class_name() << endl << commonancestor->unparseToString() << endl;
						cout << "&&&&&&&&" << endl;
					} else{
						posstmt = alldefs[0];
					}
					move stmt just after the definition!
					SI::insertStatementAfter(*(st_it_out-1), *st_it);
				} else {
					cerr << "No defs found for the RHS!" << endl;
				}
			}
		}
*/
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

	return true;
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

