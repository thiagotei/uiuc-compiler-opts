#include "FullBlocking.hh"

int main(int argc, char ** argv)
{
	vector<string> argvList(argv, argv+argc);
	ICE::FullBlockingUIUC::commandLineProcessing(argvList);	
	
	SgProject * proj = frontend(argvList);
	ROSE_ASSERT(proj);

	cout << "[ICE/FullBlockingUIUC]..." << endl;
	size_t count = ICE::FullBlockingUIUC::fullblockingAll(proj);

	//TODO specify the output name.
	proj->unparse();
	cout << "[ICE/FullBlockingUIUC] end" << endl;

	
	
	return 0;
}

ICE::Result ICE::FullBlockingUIUC::fullblocking(SgPragmaDeclaration* prag) 
{
//	SI::dumpInfo(s);
	vector<int> pragmainfo;
	SgStatement* s = AnnotParser::processPragmaInfo (prag, PRAGMA_NAME, pragmainfo);
	if(!s) return Result(false);	

	// Expects two infos to do the fullblocking.
	if(pragmainfo.size() != 2) {
     		cerr<<"Error in loopFullBlocking, not proper info on the pragma."<<endl;
		return Result(false);
	}

	if(enable_debug) {
		cout << "pragma info: ";
		for(vector<int>::iterator it = pragmainfo.begin(); it != pragmainfo.end(); ++it){
			cout << *it << " ";
		}	
		cout << endl;
	}
	
	return fullblocking(s, pragmainfo[0], pragmainfo[1]);
}

ICE::Result ICE::FullBlockingUIUC::fullblockingFortran(SgStatement * s, vector<int>& pragmainfo) {

	if(pragmainfo.size() != 2) {
     		cerr<<"Error in loopFullBlocking, not proper info on the pragma."<<endl;
		return Result(false);
	}

	return fullblocking(s, pragmainfo[0], pragmainfo[1]);
}


ICE::Result ICE::FullBlockingUIUC::fullblocking(SgStatement* s, size_t targetLevel, size_t tileSize) 
{
	bool r;
//	SI::dumpInfo(s);

	if (SgForStatement * for_loop = isSgForStatement(s)) {
		cout << "[ICE/FullBlockingUIUC/fullblocking2] For loop" << endl;
		loopFullBlocking(for_loop, targetLevel, tileSize);		
		r = true;
	} else if (SgFortranDo * do_loop = isSgFortranDo(s)) {
		cout << "[ICE/FullBlockingUIUC/fullblocking2] Do loop" << endl;
		loopFullBlocking(do_loop, targetLevel, tileSize);
		r = true;
	} else {
		cerr << "[ICE/FullBlockingUIUC/fullblocking2] ERROR! SgStatement not a For neither a Do loop!" << endl;	
		r = false;
	}
	
	return Result(r);
}

size_t ICE::FullBlockingUIUC::fullblockingAll(SgProject * project) 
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
				if(fullblockingFortran(*i, *j).isValid())
					++num_tiled;
		}

	} else // Search for pragmas for C/C++
	{ 
		PragmaList_t pragmas;
		if(AnnotParser::collectPragmas(project, pragmas, PRAGMA_NAME))
		{
			for (PragmaList_t::iterator i = pragmas.begin(); i != pragmas.end(); ++i)
				if(fullblocking(*i).isValid())
					++num_tiled;

		
		}
	}		

	return num_tiled;
}


//! FullBlocking
//! The loop nest is fullblocked at level n, with a block size of b.
//! The iteration count must be a multiple of b. Otherwise, the code will not run!
//! A checked will be added before the loop.
/* Translation
 Before:
  for (i = 0; i < 100; i++)
    for (j = 0; j < 100; j++)
      for (k = 0; k < 100; k++)
        c[i][j]= c[i][j]+a[i][k]*b[k][j];

  After fullblocking i loop nest's level 3 (k-loop) with size b, it becomes

// added a new controlling loop at the previous level
  int block_size = 5;
  if (100 % block_size != 0) {fprintf(stderr, "Warning: block size is not a factor of the loop size\n"); exit(1);}
  int _lt_var_k;
    for (i = 0; i < 100; i++)
      for (j = 0; j < 100; j++)
	  	for (_lt_var_k = 0; _lt_var_k < 100 / block_size; ++_lt_var_k)
        	// rewritten loop header , normalized also
        	for (k = 0; k < block_size; ++k) {
          c[i][j] = c[i][j] + a[i][((_lt_var_k * block_size) + k)] * b[((_lt_var_k * block_size) + k)][j];
        }
  }
// finally run constant folding

 */
bool ICE::FullBlockingUIUC::loopFullBlocking(SgForStatement* loopNest, size_t targetLevel, size_t blockSize)
{
  //return SIUI::loopBlocking(loopNest, targetLevel, tileSize, targetLevel -1);
  size_t controlLoopPos = targetLevel -1;
  ROSE_ASSERT(loopNest != NULL);
  ROSE_ASSERT(targetLevel >0);
  ROSE_ASSERT(controlLoopPos < targetLevel);
  // ROSE_ASSERT(blockSize>0);// 1 is allowed
  // skip tiling if tiling size is 0 (no tiling), we allow 0 to get a reference value for the original code being tuned
  // 1 (no need to tile)
  if (blockSize<=1)
    return true;

  // Locate the target loop at level n
  std::vector<SgForStatement* > loops= SI::querySubTree<SgForStatement>(loopNest,V_SgForStatement);
  ROSE_ASSERT(loops.size()>=targetLevel);
  SgForStatement* target_loop = loops[targetLevel -1]; // adjust to numbering starting from 0
  SgForStatement* target_control_loop = loops[controlLoopPos];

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
  ROSE_ASSERT(ivar && lb && ub && step);

  SgType* lb_type = lb->get_type();
  if (enable_debug) {
    cout << "Loop lb: " << lb->unparseToString() << endl;
    cout << "         " << lb->class_name() << " " << lb->get_type()->unparseToString() << endl;
    cout << "Loop ub: " << ub->unparseToString() << endl;
    cout << "         " << lb->class_name() << " " << ub->get_type()->unparseToString() << endl;
    if (isSgTypeUnsignedInt(lb_type)) {
      cout << "unsigned int" << endl;
    } else if (isSgTypeInt(lb_type)) {
      cout << "int" << endl;
    } else if (isSgTypeUnsignedLong(lb_type)) {
      cout << "Unsigned long" << endl;
    } else if (isSgTypeLong(lb_type)) {
      cout << "long" << endl;
    } else if (isSgTypeUnsignedLongLong(lb_type)) {
      cout << "unsigned long long int" << endl;
    } else if (isSgTypeLongLong(lb_type)) {
      cout << "long long int" << endl;
    } else if (isSgNamedType(lb_type)) {
      cout << "named ";
      if (isSgTypedefType(lb_type)) {
        cout << " typedef";
      }
      cout << "type" << endl;
    } else if (isSgTypeUnknown(lb_type)) {
      cout << "type unknown" << endl;
    } else {
      cout << "other" << endl;
    }
  }  
  
  // Add a controlling loop around the top loop nest
  // Ensure the parent can hold more than one children
  SgLocatedNode* parent = NULL; //SI::ensureBasicBlockAsParent(loopNest)
  if (SI::isBodyStatement(loopNest)) // if it is a single body statement (Already a for statement, not a basic block)
    parent = SI::makeSingleStatementBodyToBlock (loopNest);
  else
    parent = isSgLocatedNode(loopNest ->get_parent());

  ROSE_ASSERT(parent != NULL);

  SgScopeStatement* scope = loopNest->get_scope();

  // Now we can prepend a controlling loop index variable: __lt_var_originalIndex
  string ivar2_name = SIUI::findAvailVarName("_lt_var_"+ivar->get_name().getString()+"_", scope);

  SgVariableDeclaration* loop_index_decl = SB::buildVariableDeclaration(ivar2_name, lb_type, NULL, scope);
  
  //Insert it before the previous statement
  SI::insertStatementBefore(SI::getPreviousStatement(loopNest), loop_index_decl);

  // init statement of the loop header, copy the lower bound
  //SgStatement* init_stmt = SB::buildAssignStatement(SB::buildVarRefExp(ivar2_name,scope), SI::copyExpression(lb));
  SgStatement* init_stmt = SB::buildAssignStatement(SB::buildVarRefExp(ivar2_name,scope), SB::buildIntVal(0));
  //
  // FIXME: to loops with iteration space do not start from zero! 
  //
  //two cases <= or >= for a normalized loop
  SgExprStatement* cond_stmt = NULL;
  SgExpression* orig_test = target_loop->get_test_expr();
  if (isSgBinaryOp(orig_test)) {
    if (isSgLessOrEqualOp(orig_test)) {
      //cond_stmt = SB::buildExprStatement(SB::buildLessOrEqualOp(SB::buildVarRefExp(ivar2_name,scope),SI::copyExpression(ub)));
      cond_stmt = SB::buildExprStatement(SB::buildLessOrEqualOp(SB::buildVarRefExp(ivar2_name,scope), 
                                                                SB::buildDivideOp(SI::copyExpression(ub),SB::buildIntVal(blockSize))));
    } else if (isSgGreaterOrEqualOp(orig_test)) {
      //cond_stmt = SB::buildExprStatement(SB::buildGreaterOrEqualOp(SB::buildVarRefExp(ivar2_name,scope),SI::copyExpression(ub)));
      cond_stmt = SB::buildExprStatement(SB::buildGreaterOrEqualOp(SB::buildVarRefExp(ivar2_name,scope), 
                                                                   SB::buildDivideOp(SI::copyExpression(ub),SB::buildIntVal(blockSize))));
    } else {
      cerr<<"Error: illegal condition operator for a canonical loop"<<endl;
      SI::dumpInfo(orig_test);
      ROSE_ASSERT(false);
    }
  } else {
    cerr<<"Error: illegal condition expression for a canonical loop"<<endl;
    SI::dumpInfo(orig_test);
    ROSE_ASSERT(false);
  }
  ROSE_ASSERT(cond_stmt != NULL);

  // build loop incremental  I
  // expression var+=up*tilesize or var-=upper * tilesize
  SgExpression* incr_exp = NULL;
  SgExpression* orig_incr_exp = target_loop->get_increment();
  bool isPlus = true;
  //
  //FIXME: This check is not working because a loop with "k--" in the step expression results in "k += -1" after going through the loop normalization.
  //
  if( isSgPlusAssignOp(orig_incr_exp) ) {
    //incr_exp = SB::buildPlusAssignOp(SB::buildVarRefExp(ivar2_name,scope), SB::buildMultiplyOp(SI::copyExpression(step), SB::buildIntVal(blockSize)));
    incr_exp = SB::buildPlusAssignOp(SB::buildVarRefExp(ivar2_name,scope), SB::buildIntVal(1));
    isPlus = true;
    if (enable_debug) {cout << "Target loop incr expresion is a += ! " << orig_incr_exp->unparseToString()  << endl;}
  } else if ( isSgMinusAssignOp(orig_incr_exp) ) {
    incr_exp = SB::buildMinusAssignOp(SB::buildVarRefExp(ivar2_name,scope), SB::buildIntVal(1));
    isPlus = false;
    if (enable_debug) {cout << "Target loop incr expresion is a -= ! " << orig_incr_exp->unparseToString()  << endl;}
  } else {
    cerr<<"Error: illegal increment expression for a canonical loop"<<endl;
    SI::dumpInfo(orig_incr_exp);
    ROSE_ASSERT(false);
  }
  SgForStatement* control_loop = SB::buildForStatement(init_stmt, cond_stmt, incr_exp, SB::buildBasicBlock());

  //Inserting before the loop created.
  SI::insertStatementBefore(target_control_loop, control_loop);
  // move loopNest into the control loop
  SI::removeStatement(target_control_loop);
  SI::appendStatement(target_control_loop, isSgBasicBlock(control_loop->get_loop_body()));

  //
  // Generate check that the (up - lb + 1) % block size == 0
  //
  // Surround the check code by ifdefs just in case
  string ifdef_block_check = "#ifdef LOCUS_CHECK_BLOCK_SIZE\n";
  //PreprocessingInfo* ifdef_block_check_info = new PreprocessingInfo(PreprocessingInfo::CpreprocessorDirectiveDeclaration,
  //                                                                  ifdef_block_check, "", 0, 0, 0, 0);
  //SgCppDirectiveStatement* ifdef_block_check_stmt = SB::buildCppDirectiveStatement(ifdef_block_check);
  string endif_block_check = "#endif\n";
  //SgCppDirectiveStatement* endif_block_check_stmt = SB::buildCppDirectiveStatement(endif_block_check);
/*  
SgExprListExp* fprintf_args = SageBuilder::buildExprListExp();
SageInterface::appendExpression(fprintf_args, SageBuilder::buildVarRefExp("stderr"));
SageInterface::appendExpression(fprintf_args, SageBuilder::buildStringVal("Warning: block size is not a factor of the loop size\n"));

SgExprListExp* exit_args = SageBuilder::buildExprListExp();
SageInterface::appendExpression(exit_args, SageBuilder::buildIntVal(1));

SgIfStmt* check_block_size = SageBuilder::buildIfStmt(
    SageBuilder::buildNotEqualOp(
        SageBuilder::buildModOp(
            SageBuilder::buildSubtractOp(SageInterface::copyExpression(ub), SageInterface::copyExpression(lb)),
            SageBuilder::buildIntVal(blockSize)),
        SageBuilder::buildIntVal(0)),
    SageBuilder::buildBasicBlock(
        SageBuilder::buildExprStatement(
            SageBuilder::buildFunctionCallExp(
                "fprintf",
                SageBuilder::buildPointerType(SageBuilder::buildVoidType()),
                fprintf_args)),
        SageBuilder::buildExprStatement(
            SageBuilder::buildFunctionCallExp(
                "exit",
                SageBuilder::buildPointerType(SageBuilder::buildVoidType()),
                exit_args)),
        NULL),
    NULL);
*/
  //check_block_size->get_file_info()->attachPreprocessingInfo(buildCppDirectiveStatement);
  //SI::insertStatementBefore(SI::getPreviousStatement(loopNest), check_block_size);
  //SI::prependStatement(ifdef_block_check_stmt, check_block_size);
  //SI::insertStatementAfter(check_block_size, endif_block_check_stmt);

  // rewrite the lower (i=lb), upper bounds (i<=/>= ub) of the target loop
  SgAssignOp* assign_op  = isSgAssignOp(lb->get_parent());
  ROSE_ASSERT(assign_op);
  SgBinaryOp* bin_op = isSgBinaryOp(ub->get_parent());
  ROSE_ASSERT(bin_op);

  if (isPlus) {
    assign_op->set_rhs_operand(SB::buildIntVal(0));
    // Because it changed the target's loop up to <=, we need to subtract one from the block size.
    bin_op->set_rhs_operand(SB::buildSubtractOp(SB::buildIntVal(blockSize),SB::buildIntVal(1)));
  } else {
    //FIXME: needs to fix th isPlus earlier before fixing this.
    if(enable_debug) cout << "target_control_loop:" << endl << target_control_loop->unparseToString() << endl;
    assign_op->set_rhs_operand(SB::buildIntVal(blockSize));
    bin_op->set_rhs_operand(SB::buildIntVal(0));
    SgBinaryOp* parent_incr_op = isSgBinaryOp(orig_incr_exp->get_parent());
    // Decrement counter  
    SgExpression* new_step = SB::buildMinusAssignOp(SI::deepCopy<SgExpression>(assign_op->get_lhs_operand()), SB::buildIntVal(1));
    SgForStatement* newForStmt = SB::buildForStatement(
                      SI::copyStatement(target_control_loop->get_for_init_stmt()),
                      //SI::copyStatement(assign_op),
                      SI::copyStatement(target_control_loop->get_test()),
                      //SI::copyStatement(bin_op),
                      new_step,
                      SI::copyStatement(target_control_loop->get_loop_body()));
    SI::replaceStatement(target_control_loop, newForStmt);
  }

  // Change the all the statements in which loop iterator variable is used.
  std::vector<SgVarRefExp*> refs = SI::querySubTree<SgVarRefExp> (target_control_loop->get_loop_body(), V_SgVarRefExp);
  for (std::vector<SgVarRefExp*>::iterator i = refs.begin(); i != refs.end(); ++i)
  {
    SgVarRefExp* refexp = *i;
    if ( refexp->get_symbol() == ivar->get_symbol_from_symbol_table() )
    {
      SgExpression* block_iter = SB::buildMultiplyOp(SB::buildVarRefExp(ivar2_name,scope), SB::buildIntVal(blockSize));
      block_iter->set_need_paren(true);
      SgExpression* new_exp = SB::buildAddOp(block_iter, SI::copyExpression((*i)));
      new_exp->set_need_paren(true);
      SI::replaceExpression(refexp, new_exp);
    }
  }

  // constant folding
  // folding entire loop may decrease the accuracy of floating point calculation
  // we fold loop control expressions only
  //constantFolding(control_loop->get_scope());
  SI::constantFolding(control_loop->get_test());
  SI::constantFolding(control_loop->get_increment());
  SI::constantFolding(target_control_loop->get_test());
  SI::constantFolding(target_control_loop->get_increment());
  return true;
}

bool ICE::FullBlockingUIUC::loopFullBlocking(SgFortranDo* loopNest, size_t targetLevel, size_t tileSize)
{
	cerr << "[ICE/FullBlockingUIUC/loopFullBlocking] ERROR! Fortran loops not supported yet!" << endl;
	return false; 
}

void ICE::FullBlockingUIUC::commandLineProcessing(std::vector<std::string> &argvList) {

  if (CommandlineProcessing::isOption (argvList,"-rose:fullblocking:","enable_debug",true))
  {
    cout<<"Enabling debugging mode for loopFullBlocking functions..."<<endl;
    enable_debug= true;
  }

/*  if (CommandlineProcessing::isOptionWithParameter(argvList,"-rose:fullblocking:","target_level", target_level, true))
  {	
    cout<<"Target level is " << target_level << endl;	
  }

  if (CommandlineProcessing::isOptionWithParameter (argvList,"-rose:fullblocking:","tile_size", tile_size, true))
  {	
    cout<<"Tile size is " << tile_size << endl;	
  }
*/
  // keep --help option after processing, let other modules respond also
  if ((CommandlineProcessing::isOption (argvList,"--help","",false)) ||
      (CommandlineProcessing::isOption (argvList,"-help","",false)))
  {
    cout<<"UIUC FullBlocking-specific options"<<endl;
    cout<<"Usage: fullblocking [OPTION]... FILENAME..."<<endl;
    cout<<"Main operation mode:"<<endl;
  //  cout<<"\t-rose:fullblocking:target_level                   Target loop n-level starting from 1."<<endl;
  //  cout<<"\t-rose:fullblocking:tile_size                      Tile Size of the targeted loop level."<<endl;
    cout<<"\t-rose:fullblocking:enable_debug                   run fullblocking in a debugging mode"<<endl;
    cout <<"---------------------------------------------------------------"<<endl;
  }
}

