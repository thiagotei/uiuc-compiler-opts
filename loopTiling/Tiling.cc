#include "Tiling.hh"


int main(int argc, char ** argv)
{
	vector<string> argvList(argv, argv+argc);
	ICE::TilingUIUC::commandLineProcessing(argvList);	
	
	SgProject * proj = frontend(argvList);
	ROSE_ASSERT(proj);

	cout << "[ICE/TilingUIUC]..." << endl;
	size_t count = ICE::TilingUIUC::tilingAll(proj);

	//TODO specify the output name.
	proj->unparse();
	cout << "[ICE/TilingUIUC] end" << endl;

	
	
	return 0;
}




ICE::Result ICE::TilingUIUC::tiling(SgPragmaDeclaration* prag) 
{
//	SageInterface::dumpInfo(s);
	vector<int> pragmainfo;
	SgStatement* s = AnnotParser::processPragmaInfo (prag, PRAGMA_NAME, pragmainfo);
	if(!s) return Result(false);	

	// Expects two infos to do the tiling.
	if(pragmainfo.size() != 2) {
     		cerr<<"Error in loopTiling, not proper info on the pragma."<<endl;
		return Result(false);
	}

	if(enable_debug) {
		cout << "pragma info: ";
		for(vector<int>::iterator it = pragmainfo.begin(); it != pragmainfo.end(); ++it){
			cout << *it << " ";
		}	
		cout << endl;
	}
	
	return tiling(s, pragmainfo[0], pragmainfo[1]);
}

ICE::Result ICE::TilingUIUC::tilingFortran(SgStatement * s, vector<int>& pragmainfo) {

	if(pragmainfo.size() != 2) {
     		cerr<<"Error in loopTiling, not proper info on the pragma."<<endl;
		return Result(false);
	}

	return tiling(s, pragmainfo[0], pragmainfo[1]);
}


ICE::Result ICE::TilingUIUC::tiling(SgStatement* s, size_t targetLevel, size_t tileSize) 
{
	bool r;
//	SageInterface::dumpInfo(s);

	if (SgForStatement * for_loop = isSgForStatement(s)) {
		cout << "[ICE/TilingUIUC/tiling2] For loop" << endl;
		SageInterface::loopTiling(for_loop, targetLevel, tileSize);		
		r = true;
	} else if (SgFortranDo * do_loop = isSgFortranDo(s)) {
		cout << "[ICE/TilingUIUC/tiling2] Do loop" << endl;
		loopTiling(do_loop, targetLevel, tileSize);
		r = true;
	} else {
		cerr << "[ICE/TilingUIUC/tiling2] ERROR! SgStatement not a For neither a Do loop!" << endl;	
		r = false;
	}
	
	return Result(r);
}

size_t ICE::TilingUIUC::tilingAll(SgProject * project) 
{

	size_t num_tiled = 0;	
	TargetList_t targets;
        std::vector< std::vector<int> > pragmasinfo;
        //Rose_STL_Container< std::vector<int> > pragmasinfo;
	if (SageInterface::is_Fortran_language()) 
	{
		if (AnnotParser::collectFortranTarget(project, targets, PRAGMA_NAME, pragmasinfo))
		{
			std::vector< std::vector<int> >::iterator j = pragmasinfo.begin();
			std::vector< std::vector<int> >::iterator j_end = pragmasinfo.end();
			//Rose_STL_Container< std::vector<int> >::iterator j = pragmasinfo.begin();
			//Rose_STL_Container< std::vector<int> >::iterator j_end = pragmasinfo.end();
			for(TargetList_t::iterator i = targets.begin(); 
                            i != targets.end() && j != j_end; ++i, ++j) 
				if(tilingFortran(*i, *j).isValid())
					++num_tiled;
		}

	} else // Search for pragmas for C/C++
	{ 
		PragmaList_t pragmas;
		if(AnnotParser::collectPragmas(project, pragmas, PRAGMA_NAME))
		{
			for (PragmaList_t::iterator i = pragmas.begin(); i != pragmas.end(); ++i)
				if(tiling(*i).isValid())
					++num_tiled;

		
		}
	}		

	return num_tiled;
}

//! Tile the n-level (starting from 1) of a perfectly nested loop nest using tiling size s
/* Translation
 Before:
  for (i = 0; i < 100; i++)
    for (j = 0; j < 100; j++)
      for (k = 0; k < 100; k++)
        c[i][j]= c[i][j]+a[i][k]*b[k][j];

  After tiling i loop nest's level 3 (k-loop) with size 5, it becomes

// added a new controlling loop at the outer most level
  int _lt_var_k;
  for (_lt_var_k = 0; _lt_var_k <= 99; _lt_var_k += 1 * 5) {
    for (i = 0; i < 100; i++)
      for (j = 0; j < 100; j++)
        // rewritten loop header , normalized also
        for (k = _lt_var_k; k <= (99 < (_lt_var_k + 5 - 1))?99 : (_lt_var_k + 5 - 1); k += 1) {
          c[i][j] = c[i][j] + a[i][k] * b[k][j];
        }
  }
// finally run constant folding

 */
bool ICE::TilingUIUC::loopTiling(SgFortranDo* loopNest, size_t targetLevel, size_t tileSize)
{
  ROSE_ASSERT(loopNest != NULL);
  ROSE_ASSERT(targetLevel >0);
 // ROSE_ASSERT(tileSize>0);// 1 is allowed
 // skip tiling if tiling size is 0 (no tiling), we allow 0 to get a reference value for the original code being tuned
 // 1 (no need to tile)
  if (tileSize<=1)
    return true;
  // Locate the target loop at level n
  std::vector<SgFortranDo *> loops= SageInterface::querySubTree<SgFortranDo>(loopNest,V_SgFortranDo);
  ROSE_ASSERT(loops.size()>=targetLevel);
  SgFortranDo* target_loop = loops[targetLevel -1]; // adjust to numbering starting from 0

  // normalize the target loop first
  if (!SageInterface::doLoopNormalization(target_loop));
  {// the return value is not reliable
//    cerr<<"Error in SageInterface::loopTiling(): target loop cannot be normalized."<<endl;
//    dumpInfo(target_loop);
//    return false;
  }
   // grab the target loop's essential header information
   SgInitializedName* ivar = NULL;
   SgExpression* lb = NULL;
   SgExpression* ub = NULL;
   SgExpression* step = NULL;
   if (!SageInterface::isCanonicalDoLoop(target_loop, &ivar, &lb, &ub, &step, NULL, NULL, NULL))
   {
     cerr<<"Error in SageInterface::loopTiling(): target loop is not canonical."<<endl;
     SageInterface::dumpInfo(target_loop);
     return false;
   }
   ROSE_ASSERT(ivar&& lb && ub && step);

  // Add a controlling loop around the top loop nest
  // Ensure the parent can hold more than one children
  SgLocatedNode* parent = NULL; //SageInterface::ensureBasicBlockAsParent(loopNest)
  if (SageInterface::isBodyStatement(loopNest)) // if it is a single body statement (Already a for statement, not a basic block)
   parent = SageInterface::makeSingleStatementBodyToBlock (loopNest);
  else
    parent = isSgLocatedNode(loopNest ->get_parent());

  ROSE_ASSERT(parent!= NULL);
     // Now we can prepend a controlling loop index variable: __lt_var_originalIndex
  string ivar2_name = "_lt_var_"+ivar->get_name().getString();
  SgScopeStatement* scope = loopNest->get_scope();
  SgVariableDeclaration* loop_index_decl = SageBuilder::buildVariableDeclaration
  (ivar2_name, SageBuilder::buildIntType(),NULL, scope);
  SageInterface::insertStatementBefore(loopNest, loop_index_decl);
   // init statement of the loop header, copy the lower bound
   //SgStatement* init_stmt = SageBuilder::buildAssignStatement(SageBuilder::buildVarRefExp(ivar2_name,scope), SageInterface::copyExpression(lb));


// Thiago
// Creating lower bound and upper bound using a formula for tiling.

  int tile_offset = 0;

// lower bound
  SgExprListExp * lb_cl_arg_list = SageBuilder::buildExprListExp();
  SageInterface::appendExpression(lb_cl_arg_list,
                  SageBuilder::buildDivideOp(
                    SageBuilder::buildSubtractOp(
                      SageInterface::copyExpression(lb),
                      SageBuilder::buildIntVal(tile_offset)), 
                    SageBuilder::buildIntVal(tileSize))); 

  SgExpression* lb_cl = SageBuilder::buildAddOp(
                          SageBuilder::buildMultiplyOp(
                            SageBuilder::buildFunctionCallExp("FLOOR", SgTypeInt::createType(),lb_cl_arg_list, scope ),                            SageBuilder::buildIntVal(tileSize)), 
                          SageBuilder::buildIntVal(tile_offset)); 

   SgExpression* initialization =  SageBuilder::buildAssignOp(SageBuilder::buildVarRefExp(ivar2_name,scope), lb_cl);

// upper bound

  SgExprListExp * ub_cl_arg_list = SageBuilder::buildExprListExp();

//  ub_cl_arg_list->append_expression(
  SageInterface::appendExpression(ub_cl_arg_list,
                    SageBuilder::buildDivideOp(
                      SageBuilder::buildSubtractOp(
                        SageInterface::copyExpression(ub),
                        SageBuilder::buildIntVal(tile_offset)), 
                      SageBuilder::buildIntVal(tileSize))); 
  SgExpression* bound = SageBuilder::buildAddOp(
                          SageBuilder::buildMultiplyOp(
                            SageBuilder::buildFunctionCallExp("FLOOR", SgTypeInt::createType(),ub_cl_arg_list, scope ),                            SageBuilder::buildIntVal(tileSize)), 
                          SageBuilder::buildIntVal(tile_offset)); 
////

   //two cases <= or >= for a normalized loop
   /*SgExprStatement* cond_stmt = NULL;
   SgExpression* orig_test = target_loop->get_test_expr();
   if (isSgBinaryOp(orig_test))
   {
     if (isSgLessOrEqualOp(orig_test))
       cond_stmt = SageBuilder::buildExprStatement(SageBuilder::buildLessOrEqualOp(SageBuilder::buildVarRefExp(ivar2_name,scope),SageInterface::copyExpression(ub)));
     else if (isSgGreaterOrEqualOp(orig_test))
     {
       cond_stmt = SageBuilder::buildExprStatement(SageBuilder::buildGreaterOrEqualOp(SageBuilder::buildVarRefExp(ivar2_name,scope),SageInterface::copyExpression(ub)));
       }
     else
     {
       cerr<<"Error: illegal condition operator for a canonical loop"<<endl;
       SageInterface::dumpInfo(orig_test);
       ROSE_ASSERT(false);
     }
   }
   else
   {
     cerr<<"Error: illegal condition expression for a canonical loop"<<endl;
     SageInterface::dumpInfo(orig_test);
     ROSE_ASSERT(false);
   }
   ROSE_ASSERT(cond_stmt != NULL);
*/

   // build loop incremental  I
   // expression var+=up*tilesize or var-=upper * tilesize
   SgExpression* incr_exp = NULL;
   SgExpression* orig_incr_exp = target_loop->get_increment();
/*   if( isSgPlusAssignOp(orig_incr_exp))
   {
     incr_exp = SageBuilder::buildPlusAssignOp(SageBuilder::buildVarRefExp(ivar2_name,scope), SageBuilder::buildMultiplyOp(SageInterface::copyExpression(step), SageBuilder::buildIntVal(tileSize)));
   }
                            SageBuilder::buildFunctionCallExp("FLOOR", SgTypeInt::createType(),lb_cl_arg_list, scope ),                            SageBuilder::buildIntVal(tileSize)), 
    else if (isSgMinusAssignOp(orig_incr_exp))
    {
      incr_exp = SageBuilder::buildMinusAssignOp(SageBuilder::buildVarRefExp(ivar2_name,scope), SageBuilder::buildMultiplyOp(SageInterface::copyExpression(step),SageBuilder::buildIntVal(tileSize)));
    }
    else
    {
      cerr<<"Error: illegal increment expression for a canonical loop"<<endl;
      SageInterface::dumpInfo(orig_incr_exp);
      ROSE_ASSERT(false);
    }
*/
     incr_exp = SageBuilder::buildIntVal(tileSize);

//    SgFortranDo* control_loop = SageBuilder::buildForStatement(init_stmt, cond_stmt,incr_exp, SageBuilder::buildBasicBlock());
    SgFortranDo* control_loop = buildFortranDo(initialization, bound,incr_exp, SageBuilder::buildBasicBlock());
  SageInterface::insertStatementBefore(loopNest, control_loop);
  // move loopNest into the control loop
  SageInterface::removeStatement(loopNest);
  SageInterface::appendStatement(loopNest,isSgBasicBlock(control_loop->get_body()));

  // rewrite the lower (i=lb), upper bounds (i<=/>= ub) of the target loop
  SgAssignOp* assign_op  = isSgAssignOp(lb->get_parent());
  ROSE_ASSERT(assign_op);
  
  SgExprListExp* lb_e_list = SageBuilder::buildExprListExp();
  SageInterface::appendExpression(lb_e_list, SageBuilder::buildVarRefExp(ivar2_name,scope) );
  SageInterface::appendExpression(lb_e_list, SageInterface::copyExpression(assign_op->get_rhs_operand()) );
  assign_op->set_rhs_operand(
                            SageBuilder::buildFunctionCallExp("MAX", SgTypeInt::createType(),lb_e_list , scope )); 
//           SageBuilder::buildVarRefExp(ivar2_name,scope));

    // ub< var_i+tileSize-1? ub:var_i+tileSize-1
/*  SgBinaryOp* bin_op = isSgBinaryOp(ub->get_parent());
  if(!bin_op) {
     cerr <<"ub is not a bin_op" << endl;
     SageInterface::dumpInfo(ub->get_parent()); 
  }
  ROSE_ASSERT(bin_op);

  SgExpression* ub2 = SageBuilder::buildSubtractOp(SageBuilder::buildAddOp(SageBuilder::buildVarRefExp(ivar2_name,scope),SageBuilder:: buildIntVal(tileSize)),SageBuilder:: buildIntVal(1));
  SgExpression* test_exp = SageBuilder::buildLessThanOp(SageInterface::copyExpression(ub),ub2);
  test_exp->set_need_paren(true);
  ub->set_need_paren(true);
  ub2->set_need_paren(true);
  SgConditionalExp * triple_exp = SageBuilder::buildConditionalExp(test_exp, SageInterface::copyExpression(ub), SageInterface::copyExpression(ub2));
  bin_op->set_rhs_operand(triple_exp);
*/
 
  
//  if(SgUnaryOp* uny_op_ub = isSgUnaryOp(ub)) {
//    uny_op_ub->set_operand_i(SageBuilder::buildAddOp(SageBuilder::buildVarRefExp(ivar2_name, scope), SageBuilder::buildIntVal(tileSize)));
//  } else {
//    cerr << "Expecting ub as unary op." << endl;
//    SageInterface::dumpInfo(ub);
//    ROSE_ASSERT(false);
//  }

  SgExprListExp* ub_e_list = SageBuilder::buildExprListExp();
  SageInterface::appendExpression(ub_e_list, SageInterface::copyExpression(SageInterface::copyExpression(ub)) );
  SageInterface::appendExpression(ub_e_list,
               SageBuilder::buildSubtractOp(
                  SageBuilder::buildAddOp(   
                    SageBuilder::buildVarRefExp(ivar2_name,scope),
                    SageBuilder::buildIntVal(tileSize)),
                  SageBuilder::buildIntVal(1)));
   target_loop->set_bound(SageBuilder::buildFunctionCallExp("MIN", SgTypeInt::createType(), ub_e_list , scope )); 
//   target_loop->set_bound(SageBuilder::buildAddOp(SageBuilder::buildVarRefExp(ivar2_name, scope), SageBuilder::buildIntVal(tileSize)));
    SageInterface::deepDelete(ub);

  // constant folding
  // folding entire loop may decrease the accuracy of floating point calculation
  // we fold loop control expressions only
  //constantFolding(control_loop->get_scope());
  SageInterface::constantFolding(control_loop->get_bound());
  SageInterface::constantFolding(control_loop->get_increment());
  return true;
}

SgFortranDo* ICE::TilingUIUC::buildFortranDo(
	SgExpression* initialization, 
	SgExpression* bound, 
	SgExpression* increment, 
	SgBasicBlock* loop_body)
{
     //SgForStatement * result = new SgForStatement(test,increment, loop_body);
     SgFortranDo* result = new SgFortranDo(initialization, bound, increment, loop_body);
     ROSE_ASSERT(result);

  // DQ (11/28/2010): Added specification of case insensitivity for Fortran.
     if (SageBuilder::symbol_table_case_insensitive_semantics == true)
          result->setCaseInsensitive(true);

     SageInterface::setOneSourcePositionForTransformation(result);

     if (initialization)
          initialization->set_parent(result);
     if (bound)
	  bound->set_parent(result);
     if (loop_body)
          loop_body->set_parent(result);
     if (increment)
          increment->set_parent(result);

     return result;
}

void ICE::TilingUIUC::commandLineProcessing(std::vector<std::string> &argvList) {

  if (CommandlineProcessing::isOption (argvList,"-rose:tiling:","enable_debug",true))
  {
    cout<<"Enabling debugging mode for loopTiling functions..."<<endl;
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
    cout<<"UIUC Tiling-specific options"<<endl;
    cout<<"Usage: tiling [OPTION]... FILENAME..."<<endl;
    cout<<"Main operation mode:"<<endl;
  //  cout<<"\t-rose:tiling:target_level                   Target loop n-level starting from 1."<<endl;
  //  cout<<"\t-rose:tiling:tile_size                      Tile Size of the targeted loop level."<<endl;
    cout<<"\t-rose:tiling:enable_debug                   run tiling in a debugging mode"<<endl;
    cout <<"---------------------------------------------------------------"<<endl;
  }
}

