#include "StripMine.hh"


int main(int argc, char ** argv)
{
	vector<string> argvList(argv, argv+argc);
	ICE::StripMineUIUC::commandLineProcessing(argvList);	
	
	SgProject * proj = frontend(argvList);
	ROSE_ASSERT(proj);

	cout << "[ICE/StripMineUIUC]..." << endl;
	size_t count = ICE::StripMineUIUC::stripmineAll(proj);

	//TODO specify the output name.
	proj->unparse();
	cout << "[ICE/StripMineUIUC] end" << endl;

	
	
	return 0;
}




ICE::Result ICE::StripMineUIUC::stripmine(SgPragmaDeclaration* prag) 
{
//	SI::dumpInfo(s);
	vector<int> pragmainfo;
	SgStatement* s = AnnotParser::processPragmaInfo (prag, PRAGMA_NAME, pragmainfo);
	if(!s) return Result(false);	

	// Expects two infos to do the stripmine.
	if(pragmainfo.size() != 2) {
     		cerr<<"Error in loopStripMine, not proper info on the pragma."<<endl;
		return Result(false);
	}

	if(enable_debug) {
		cout << "pragma info: ";
		for(vector<int>::iterator it = pragmainfo.begin(); it != pragmainfo.end(); ++it){
			cout << *it << " ";
		}	
		cout << endl;
	}
	
	return stripmine(s, pragmainfo[0], pragmainfo[1]);
}

ICE::Result ICE::StripMineUIUC::stripmineFortran(SgStatement * s, vector<int>& pragmainfo) {

	if(pragmainfo.size() != 2) {
     		cerr<<"Error in loopStripMine, not proper info on the pragma."<<endl;
		return Result(false);
	}

	return stripmine(s, pragmainfo[0], pragmainfo[1]);
}


ICE::Result ICE::StripMineUIUC::stripmine(SgStatement* s, size_t targetLevel, size_t tileSize) 
{
	bool r;
//	SI::dumpInfo(s);

	if (SgForStatement * for_loop = isSgForStatement(s)) {
		cout << "[ICE/StripMineUIUC/stripmine2] For loop" << endl;
		loopStripMine(for_loop, targetLevel, tileSize);		
		r = true;
	} else if (SgFortranDo * do_loop = isSgFortranDo(s)) {
		cout << "[ICE/StripMineUIUC/stripmine2] Do loop" << endl;
		loopStripMine(do_loop, targetLevel, tileSize);
		r = true;
	} else {
		cerr << "[ICE/StripMineUIUC/stripmine2] ERROR! SgStatement not a For neither a Do loop!" << endl;	
		r = false;
	}
	
	return Result(r);
}

size_t ICE::StripMineUIUC::stripmineAll(SgProject * project) 
{

	size_t num_tiled = 0;	
	TargetList_t targets;
        std::vector< std::vector<int> > pragmasinfo;
        //Rose_STL_Container< std::vector<int> > pragmasinfo;
	if (SI::is_Fortran_language()) 
	{
		if (AnnotParser::collectFortranTarget(project, targets, PRAGMA_NAME, pragmasinfo))
		{
			std::vector< std::vector<int> >::iterator j = pragmasinfo.begin();
			std::vector< std::vector<int> >::iterator j_end = pragmasinfo.end();
			//Rose_STL_Container< std::vector<int> >::iterator j = pragmasinfo.begin();
			//Rose_STL_Container< std::vector<int> >::iterator j_end = pragmasinfo.end();
			for(TargetList_t::iterator i = targets.begin(); 
                            i != targets.end() && j != j_end; ++i, ++j) 
				if(stripmineFortran(*i, *j).isValid())
					++num_tiled;
		}

	} else // Search for pragmas for C/C++
	{ 
		PragmaList_t pragmas;
		if(AnnotParser::collectPragmas(project, pragmas, PRAGMA_NAME))
		{
			for (PragmaList_t::iterator i = pragmas.begin(); i != pragmas.end(); ++i)
				if(stripmine(*i).isValid())
					++num_tiled;

		
		}
	}		

	return num_tiled;
}

bool ICE::StripMineUIUC::loopStripMine(SgForStatement* loopNest, size_t targetLevel, size_t tileSize)
{
  ROSE_ASSERT(loopNest != NULL);
  ROSE_ASSERT(targetLevel >0);
 // ROSE_ASSERT(tileSize>0);// 1 is allowed
 // skip tiling if tiling size is 0 (no tiling), we allow 0 to get a reference value for the original code being tuned
 // 1 (no need to tile)
  if (tileSize<=1)
    return true;
  // Locate the target loop at level n
  std::vector<SgForStatement* > loops= SI::querySubTree<SgForStatement>(loopNest,V_SgForStatement);
  ROSE_ASSERT(loops.size()>=targetLevel);
  SgForStatement* target_loop = loops[targetLevel -1]; // adjust to numbering starting from 0

  // normalize the target loop first
  if (!SI::forLoopNormalization(target_loop));
  {// the return value is not reliable
//    cerr<<"Error in SI::loopTiling(): target loop cannot be normalized."<<endl;
//    dumpInfo(target_loop);
//    return false;
  }
   // grab the target loop's essential header information
   SgInitializedName* ivar = NULL;
   SgExpression* lb = NULL;
   SgExpression* ub = NULL;
   SgExpression* step = NULL;
   if (!SI::isCanonicalForLoop(target_loop, &ivar, &lb, &ub, &step, NULL))
   {
     cerr<<"Error in SI::loopTiling(): target loop is not canonical."<<endl;
     SI::dumpInfo(target_loop);
     return false;
   }
   ROSE_ASSERT(ivar&& lb && ub && step);

  // Add a controlling loop around the top loop nest
  // Ensure the parent can hold more than one children
  SgLocatedNode* parent = NULL; //SI::ensureBasicBlockAsParent(loopNest)
  if (SI::isBodyStatement(loopNest)) // if it is a single body statement (Already a for statement, not a basic block)
   parent = SI::makeSingleStatementBodyToBlock (loopNest);
  else
    parent = isSgLocatedNode(loopNest ->get_parent());

  ROSE_ASSERT(parent!= NULL);
     // Now we can prepend a controlling loop index variable: __lt_var_originalIndex
  string ivar2_name = "_lt_var_"+ivar->get_name().getString();
  SgScopeStatement* scope = loopNest->get_scope();
  SgVariableDeclaration* loop_index_decl = SB::buildVariableDeclaration
  (ivar2_name, SB::buildIntType(),NULL, scope);
  SI::insertStatementBefore(loopNest, loop_index_decl);
   // init statement of the loop header, copy the lower bound
   SgStatement* init_stmt = SB::buildAssignStatement(SB::buildVarRefExp(ivar2_name,scope), SI::copyExpression(lb));
   //two cases <= or >= for a normalized loop
   SgExprStatement* cond_stmt = NULL;
   SgExpression* orig_test = target_loop->get_test_expr();
   if (isSgBinaryOp(orig_test))
   {
     if (isSgLessOrEqualOp(orig_test))
       cond_stmt = SB::buildExprStatement(SB::buildLessOrEqualOp(SB::buildVarRefExp(ivar2_name,scope),SI::copyExpression(ub)));
     else if (isSgGreaterOrEqualOp(orig_test))
     {
       cond_stmt = SB::buildExprStatement(SB::buildGreaterOrEqualOp(SB::buildVarRefExp(ivar2_name,scope),SI::copyExpression(ub)));
       }
     else
     {
       cerr<<"Error: illegal condition operator for a canonical loop"<<endl;
       SI::dumpInfo(orig_test);
       ROSE_ASSERT(false);
     }
   }
   else
   {
     cerr<<"Error: illegal condition expression for a canonical loop"<<endl;
     SI::dumpInfo(orig_test);
     ROSE_ASSERT(false);
   }
   ROSE_ASSERT(cond_stmt != NULL);

   // build loop incremental  I
   // expression var+=up*tilesize or var-=upper * tilesize
   SgExpression* incr_exp = NULL;
   SgExpression* orig_incr_exp = target_loop->get_increment();
   if( isSgPlusAssignOp(orig_incr_exp))
   {
     incr_exp = SB::buildPlusAssignOp(SB::buildVarRefExp(ivar2_name,scope), SB::buildMultiplyOp(SI::copyExpression(step), SB::buildIntVal(tileSize)));
   }
    else if (isSgMinusAssignOp(orig_incr_exp))
    {
      incr_exp = SB::buildMinusAssignOp(SB::buildVarRefExp(ivar2_name,scope), SB::buildMultiplyOp(SI::copyExpression(step), SB::buildIntVal(tileSize)));
    }
    else
    {
      cerr<<"Error: illegal increment expression for a canonical loop"<<endl;
      SI::dumpInfo(orig_incr_exp);
      ROSE_ASSERT(false);
    }
    SgForStatement* control_loop = SB::buildForStatement(init_stmt, cond_stmt,incr_exp, SB::buildBasicBlock());
    SI::insertStatementBefore(target_loop, control_loop);
  // move loopNest into the control loop
    SI::removeStatement(target_loop);
    SI::appendStatement(target_loop,isSgBasicBlock(control_loop->get_loop_body()));

  // rewrite the lower (i=lb), upper bounds (i<=/>= ub) of the target loop
  SgAssignOp* assign_op  = isSgAssignOp(lb->get_parent());
  ROSE_ASSERT(assign_op);
  assign_op->set_rhs_operand(SB::buildVarRefExp(ivar2_name,scope));
    // ub< var_i+tileSize-1? ub:var_i+tileSize-1
  SgBinaryOp* bin_op = isSgBinaryOp(ub->get_parent());
  ROSE_ASSERT(bin_op);
  SgExpression* ub2 = SB::buildSubtractOp(SB::buildAddOp(SB::buildVarRefExp(ivar2_name,scope), SB::buildIntVal(tileSize)), SB::buildIntVal(1));
  SgExpression* test_exp = SB::buildLessThanOp(SI::copyExpression(ub),ub2);
  test_exp->set_need_paren(true);
  ub->set_need_paren(true);
  ub2->set_need_paren(true);
  SgConditionalExp * triple_exp = SB::buildConditionalExp(test_exp,SI::copyExpression(ub), SI::copyExpression(ub2));
  bin_op->set_rhs_operand(triple_exp);
  // constant folding
  // folding entire loop may decrease the accuracy of floating point calculation
  // we fold loop control expressions only
  //constantFolding(control_loop->get_scope());
  SI::constantFolding(control_loop->get_test());
  SI::constantFolding(control_loop->get_increment());
  return true;
}


//! Tile the n-level (starting from 1) of a perfectly nested loop nest using stripmine size s
/* Translation
 Before:
  for (i = 0; i < 100; i++)
    for (j = 0; j < 100; j++)
      for (k = 0; k < 100; k++)
        c[i][j]= c[i][j]+a[i][k]*b[k][j];

  After stripmine i loop nest's level 3 (k-loop) with size 5, it becomes

// added a new controlling loop at the previous level
  int _lt_var_k;
    for (i = 0; i < 100; i++)
      for (j = 0; j < 100; j++)
       for (_lt_var_k = 0; _lt_var_k <= 99; _lt_var_k += 1 * 5) {
        // rewritten loop header , normalized also
        for (k = _lt_var_k; k <= (99 < (_lt_var_k + 5 - 1))?99 : (_lt_var_k + 5 - 1); k += 1) {
          c[i][j] = c[i][j] + a[i][k] * b[k][j];
        }
  }
// finally run constant folding

 */
bool ICE::StripMineUIUC::loopStripMine(SgFortranDo* loopNest, size_t targetLevel, size_t tileSize)
{
  ROSE_ASSERT(loopNest != NULL);
  ROSE_ASSERT(targetLevel >0);
 // ROSE_ASSERT(tileSize>0);// 1 is allowed
 // skip stripmine if stripmine size is 0 (no stripmine), we allow 0 to get a reference value for the original code being tuned
 // 1 (no need to tile)
  if (tileSize<=1)
    return true;
  // Locate the target loop at level n
  std::vector<SgFortranDo *> loops= SI::querySubTree<SgFortranDo>(loopNest,V_SgFortranDo);
  ROSE_ASSERT(loops.size()>=targetLevel);
  SgFortranDo* target_loop = loops[targetLevel -1]; // adjust to numbering starting from 0

  // normalize the target loop first
  if (!SI::doLoopNormalization(target_loop));
  {// the return value is not reliable
//    cerr<<"Error in SI::loopStripMine(): target loop cannot be normalized."<<endl;
//    dumpInfo(target_loop);
//    return false;
  }
   // grab the target loop's essential header information
   SgInitializedName* ivar = NULL;
   SgExpression* lb = NULL;
   SgExpression* ub = NULL;
   SgExpression* step = NULL;
   if (!SI::isCanonicalDoLoop(target_loop, &ivar, &lb, &ub, &step, NULL, NULL, NULL))
   {
     cerr<<"Error in SI::loopStripMine(): target loop is not canonical."<<endl;
     SI::dumpInfo(target_loop);
     return false;
   }
   ROSE_ASSERT(ivar&& lb && ub && step);

  // Add a controlling loop around the top loop nest
  // Ensure the parent can hold more than one children
  SgLocatedNode* parent = NULL; //SI::ensureBasicBlockAsParent(loopNest)
  if (SI::isBodyStatement(loopNest)) // if it is a single body statement (Already a for statement, not a basic block)
   parent = SI::makeSingleStatementBodyToBlock (loopNest);
  else
    parent = isSgLocatedNode(loopNest ->get_parent());

  ROSE_ASSERT(parent!= NULL);
     // Now we can prepend a controlling loop index variable: __lt_var_originalIndex
  string ivar2_name = "lt_var_"+ivar->get_name().getString();
  SgScopeStatement* scope = loopNest->get_scope();

  SgFunctionDefinition* funcDef = SI::getEnclosingFunctionDefinition(loopNest);
  ROSE_ASSERT(funcDef!=NULL);
  SgBasicBlock* funcBody = funcDef->get_body();
  ROSE_ASSERT(funcBody!=NULL);

  // keep the original variable name if possible
  SgSymbol * visibleSym = NULL;
  visibleSym = SI::lookupVariableSymbolInParentScopes(ivar2_name, funcBody);
  if (visibleSym != NULL) // if there is a name collision, add suffix to the variable name
  {
    ivar2_name.append("_nom_");
    ivar2_name.append(rose::StringUtility::numberToString(SI::gensym_counter++));
  }

  SgVariableDeclaration* ndecl = SB::buildVariableDeclaration(ivar2_name,ivar->get_type(), NULL, funcBody);

  //It needs to be after the Implicit None statement.
  // if there is a SgImplicitStatement, put it afterwards.
  SgStatement * insert_target =  SI::findLastDeclarationStatement(funcBody->get_scope(), false);
  if (insert_target) {
     insert_target = SI::getNextStatement(insert_target); 
  } else {
     insert_target = SI::getFirstStatement(funcBody->get_scope());
  }
  SI::insertStatementBefore(insert_target, ndecl);

// Creating lower bound and upper bound using a formula for stripmine.

  int tile_offset = 0;

// lower bound
  SgExprListExp * lb_cl_arg_list = SB::buildExprListExp();
  SI::appendExpression(lb_cl_arg_list,
                  SB::buildDivideOp(
	//Cast the operation to real, otherwise the FLOOR wont compile	
	            SB::buildFunctionCallExp("REAL", SgTypeFloat::createType(),
		      SB::buildExprListExp(
                        SB::buildSubtractOp(
                          SI::copyExpression(lb),
                          SB::buildIntVal(tile_offset))),
		      scope), 
                    SB::buildIntVal(tileSize))); 

  SgExpression* lb_cl = SB::buildAddOp(
                          SB::buildMultiplyOp(
                            SB::buildFunctionCallExp("FLOOR", SgTypeInt::createType(),lb_cl_arg_list, scope ),                            SB::buildIntVal(tileSize)), 
                          SB::buildIntVal(tile_offset)); 

   SgExpression* initialization =  SB::buildAssignOp(SB::buildVarRefExp(ivar2_name,scope), lb_cl);

// upper bound

  SgExprListExp * ub_cl_arg_list = SB::buildExprListExp();

//  ub_cl_arg_list->append_expression(
  SI::appendExpression(ub_cl_arg_list,
                    SB::buildDivideOp(
		      SB::buildFunctionCallExp("REAL", SgTypeFloat::createType(),    
			SB::buildExprListExp(
                          SB::buildSubtractOp(
                            SI::copyExpression(ub),
                            SB::buildIntVal(tile_offset))), 
			scope),
                        SB::buildIntVal(tileSize))); 
  SgExpression* bound = SB::buildAddOp(
                          SB::buildMultiplyOp(
                            SB::buildFunctionCallExp("FLOOR", SgTypeInt::createType(),ub_cl_arg_list, scope ),                            SB::buildIntVal(tileSize)), 
                          SB::buildIntVal(tile_offset)); 
////

   // SB::build loop incremental  I
   // expression var+=up*tilesize or var-=upper * tilesize
   SgExpression* incr_exp = NULL;
   SgExpression* orig_incr_exp = target_loop->get_increment();

   incr_exp = SB::buildIntVal(tileSize);

  SgFortranDo* control_loop = buildFortranDo(initialization, bound,incr_exp, SB::buildBasicBlock());
  //REMOVE SI::insertStatementBefore(loopNest, control_loop);

  //Inserting before the loop created.
  SI::insertStatementBefore(target_loop, control_loop);
  // move loopNest into the control loop
  SI::removeStatement(target_loop);
  SI::appendStatement(target_loop,isSgBasicBlock(control_loop->get_body()));


  // rewrite the lower (i=lb), upper bounds (i<=/>= ub) of the target loop
  SgAssignOp* assign_op  = isSgAssignOp(lb->get_parent());
  ROSE_ASSERT(assign_op);
  
  SgExprListExp* lb_e_list = SB::buildExprListExp();
  SI::appendExpression(lb_e_list, SB::buildVarRefExp(ivar2_name,scope) );
  SI::appendExpression(lb_e_list, SI::copyExpression(assign_op->get_rhs_operand()) );
  assign_op->set_rhs_operand(
                            SB::buildFunctionCallExp("MAX", SgTypeInt::createType(),lb_e_list , scope )); 

  SgExprListExp* ub_e_list = SB::buildExprListExp();
  SI::appendExpression(ub_e_list, SI::copyExpression(SI::copyExpression(ub)) );
  SI::appendExpression(ub_e_list,
               SB::buildSubtractOp(
                  SB::buildAddOp(   
                    SB::buildVarRefExp(ivar2_name,scope),
                    SB::buildIntVal(tileSize)),
                  SB::buildIntVal(1)));
   target_loop->set_bound(SB::buildFunctionCallExp("MIN", SgTypeInt::createType(), ub_e_list , scope )); 
   SI::deepDelete(ub);

  // constant folding
  // folding entire loop may decrease the accuracy of floating point calculation
  // we fold loop control expressions only
  //constantFolding(control_loop->get_scope());
  SI::constantFolding(control_loop->get_bound());
  SI::constantFolding(control_loop->get_increment());
  return true;
}

SgFortranDo* ICE::StripMineUIUC::buildFortranDo(
	SgExpression* initialization, 
	SgExpression* bound, 
	SgExpression* increment, 
	SgBasicBlock* loop_body,
	bool hasEndStatement)
{
     //SgForStatement * result = new SgForStatement(test,increment, loop_body);
     SgFortranDo* result = new SgFortranDo(initialization, bound, increment, loop_body);
     ROSE_ASSERT(result);

  // DQ (11/28/2010): Added specification of case insensitivity for Fortran.
     if (SB::symbol_table_case_insensitive_semantics == true)
          result->setCaseInsensitive(true);

     SI::setOneSourcePositionForTransformation(result);

     if (initialization)
          initialization->set_parent(result);
     if (bound)
	  bound->set_parent(result);
     if (loop_body)
          loop_body->set_parent(result);
     if (increment)
          increment->set_parent(result);

     result->set_has_end_statement(hasEndStatement);
     return result;
}

void ICE::StripMineUIUC::commandLineProcessing(std::vector<std::string> &argvList) {

  if (CommandlineProcessing::isOption (argvList,"-rose:stripmine:","enable_debug",true))
  {
    cout<<"Enabling debugging mode for loopStripMine functions..."<<endl;
    enable_debug= true;
  }

/*  if (CommandlineProcessing::isOptionWithParameter(argvList,"-rose:stripmine:","target_level", target_level, true))
  {	
    cout<<"Target level is " << target_level << endl;	
  }

  if (CommandlineProcessing::isOptionWithParameter (argvList,"-rose:stripmine:","tile_size", tile_size, true))
  {	
    cout<<"Tile size is " << tile_size << endl;	
  }
*/
  // keep --help option after processing, let other modules respond also
  if ((CommandlineProcessing::isOption (argvList,"--help","",false)) ||
      (CommandlineProcessing::isOption (argvList,"-help","",false)))
  {
    cout<<"UIUC StripMine-specific options"<<endl;
    cout<<"Usage: stripmine [OPTION]... FILENAME..."<<endl;
    cout<<"Main operation mode:"<<endl;
  //  cout<<"\t-rose:stripmine:target_level                   Target loop n-level starting from 1."<<endl;
  //  cout<<"\t-rose:stripmine:tile_size                      Tile Size of the targeted loop level."<<endl;
    cout<<"\t-rose:stripmine:enable_debug                   run stripmine in a debugging mode"<<endl;
    cout <<"---------------------------------------------------------------"<<endl;
  }
}

