#include "UnrollAndJam.hh"


int main(int argc, char ** argv)
{
	vector<string> argvList(argv, argv+argc);
	ICE::UnrollAndJamUIUC::commandLineProcessing(argvList);	
	
	SgProject * proj = frontend(argvList);
	ROSE_ASSERT(proj);

	cout << "[ICE/UnrollAndJamUIUC]..." << endl;
	size_t count = ICE::UnrollAndJamUIUC::unrollandjamAll(proj);

	//TODO specify the output name.
	proj->unparse();
	cout << "[ICE/UnrollAndJamUIUC] end" << endl;

	return 0;
}

size_t ICE::UnrollAndJamUIUC::unrollandjamAll(SgProject * project) 
{
	size_t num_unrollandjamed = 0;	
	TargetList_t targets;
	std::vector< std::vector<int> > pragmasinfo;
	if (SI::is_Fortran_language()) 
	{
		if (AnnotParser::collectFortranTarget(project, targets, PRAGMA_NAME, pragmasinfo))
		{
			if(enable_debug) {
				cout << "collectFortranTarget " << targets.size() << endl;
			}
			std::vector< std::vector<int> >::iterator j = pragmasinfo.begin();
			std::vector< std::vector<int> >::iterator j_end = pragmasinfo.end();
			for(TargetList_t::iterator i = targets.begin(); 
				i != targets.end() && j != j_end; ++i, ++j) 
					if(unrollandjamFortran(*i, *j).isValid())
						++num_unrollandjamed;
		}

	} else // Search for pragmas for C/C++
	{ 
		PragmaList_t pragmas;
		if(AnnotParser::collectPragmas(project, pragmas, PRAGMA_NAME))
		{
			for (PragmaList_t::iterator i = pragmas.begin(); i != pragmas.end(); ++i)
				if(unrollandjam(*i).isValid())
					++num_unrollandjamed;

		}
	}		
	return num_unrollandjamed;
}

ICE::Result ICE::UnrollAndJamUIUC::unrollandjam(SgPragmaDeclaration* prag) 
{
//	SI::dumpInfo(s);
	vector<int> pragmainfo;
	SgStatement* s = AnnotParser::processPragmaInfo (prag, PRAGMA_NAME, pragmainfo);
	if(!s) return Result(false);	

	// Expects two infos to do the tiling.
	if(pragmainfo.size() != 2) {
     		cerr<<"Error in loopUnrollAndJaming, not proper info on the pragma."<<endl;
		return Result(false);
	}

	if(enable_debug) {
		cout << "pragma info: ";
		for(vector<int>::iterator it = pragmainfo.begin(); it != pragmainfo.end(); ++it){
			cout << *it << " ";
		}	
		cout << endl;
	}
	
	return unrollandjam(s, pragmainfo[0], pragmainfo[1]);
}


ICE::Result ICE::UnrollAndJamUIUC::unrollandjamFortran(SgStatement* s, vector<int>& pragmainfo) 
{
	if(enable_debug) {
		cout << "pragma info: ";
		for(vector<int>::iterator it = pragmainfo.begin(); it != pragmainfo.end(); ++it){
			cout << *it << " ";
		}	
		cout << endl;
	}

        if(pragmainfo.size() != 2) {
                cerr<<"Error in loopUnrollAndJaming, not proper info on the pragma."<<endl;
                return Result(false);
        }
	return unrollandjam(s, pragmainfo[0], pragmainfo[1]);
}


ICE::Result ICE::UnrollAndJamUIUC::unrollandjam(SgStatement* s, size_t target_level, size_t unrollandjaming_factor) 
{
	bool r;
//	SI::dumpInfo(s);

	if (SgForStatement * for_loop = isSgForStatement(s)) {
		cout << "[ICE/UnrollAndJamUIUC/tiling2] For loop" << endl;
		//SI::loopUnrollAndJaming(for_loop, unrollandjaming_factor);		
		r = loopUnrollAndJaming(for_loop, target_level, unrollandjaming_factor);		
	} else if (SgFortranDo * do_loop = isSgFortranDo(s)) {
		cout << "[ICE/UnrollAndJamUIUC/tiling2] Do loop" << endl;

		r = loopUnrollAndJaming(do_loop, target_level, unrollandjaming_factor);

	} else {
		cerr << "[ICE/UnrollAndJamUIUC/tiling2] ERROR! SgStatement not a For neither a Do loop!" << endl;	
		r = false;
	}
	
	return Result(r);
}

bool ICE::UnrollAndJamUIUC::loopUnrollAndJaming(SgForStatement* loop_nest, size_t target_level, size_t unrollandjaming_factor) 
{

  ROSE_ASSERT(loop_nest != NULL);
  ROSE_ASSERT(target_level >0);

  if (unrollandjaming_factor<=1)
    return true;

  // Locate the target loop at level n
  std::vector<SgForStatement* > loops= SI::querySubTree<SgForStatement>(loop_nest,V_SgForStatement);
  ROSE_ASSERT(loops.size()>=target_level);
  SgForStatement* target_loop = loops[target_level -1]; // adjust to numbering starting from 0

  loopUnrollAndJaming(target_loop, unrollandjaming_factor);

  return true;
}

bool ICE::UnrollAndJamUIUC::loopUnrollAndJaming(SgFortranDo* loop_nest, size_t target_level, size_t unrollandjaming_factor) 
{

  ROSE_ASSERT(loop_nest != NULL);
  ROSE_ASSERT(target_level >0);

  if (unrollandjaming_factor<=1)
    return true;

  // Locate the target loop at level n
  std::vector<SgFortranDo* > loops= SI::querySubTree<SgFortranDo>(loop_nest,V_SgFortranDo);
  ROSE_ASSERT(loops.size()>=target_level);
  SgFortranDo* target_loop = loops[target_level -1]; // adjust to numbering starting from 0

  loopUnrollAndJaming(target_loop, unrollandjaming_factor);

  return true;
}

bool ICE::UnrollAndJamUIUC::loopUnrollAndJaming(SgForStatement* target_loop, size_t unrollandjaming_factor)
{
  //Handle 0 and 1, which means no unrolling at all
  if (unrollandjaming_factor <= 1)
    return true;
  // normalize the target loop first
  if (!SI::forLoopNormalization(target_loop));
  {// the return value is not reliable
    //    cerr<<"Error in SageInterface::loopUnrolling(): target loop cannot be normalized."<<endl;
    //    dumpInfo(target_loop);
    //    return false;
  }
  // grab the target loop's essential header information
  SgInitializedName* ivar = NULL;
  SgExpression* lb = NULL;
  SgExpression* ub = NULL;
  SgExpression* step = NULL;
  SgStatement* orig_body = NULL;
  if (!SI::isCanonicalForLoop(target_loop, &ivar, &lb, &ub, &step, &orig_body))
  {
    cerr<<"Error in SageInterface::loopUnrolling(): target loop is not canonical."<<endl;
    SI::dumpInfo(target_loop);
    return false;
  }
  ROSE_ASSERT(ivar&& lb && ub && step);
  ROSE_ASSERT(isSgBasicBlock(orig_body));

   // generate the fringe loop
   //bool needFringe = true;
   SgForStatement* fringe_loop = SI::deepCopy<SgForStatement>(target_loop);
   SgBinaryOp* ub_bin_op = isSgBinaryOp(ub->get_parent());
   ROSE_ASSERT(ub_bin_op);
   SgScopeStatement* scope = target_loop->get_scope();
   ROSE_ASSERT(scope != NULL);

   if(needFringe) {
       SI::insertStatementAfter(target_loop,fringe_loop);
       SI::removeStatement(fringe_loop->get_for_init_stmt());
       fringe_loop->set_for_init_stmt(NULL);

       // _lu_iter_count = (ub-lb+1)%step ==0?(ub-lb+1)/step: (ub-lb+1)/step+1;
       SgExpression* raw_range_exp = SB::buildSubtractOp( SB::buildAddOp(SI::copyExpression(ub),SB::buildIntVal(1)),
               SI::copyExpression(lb));
       raw_range_exp->set_need_paren(true);
       SgExpression* range_d_step_exp = SB::buildDivideOp(raw_range_exp,SI::copyExpression(step));//(ub-lb+1)/step
       SgExpression* condition_1 = SB::buildEqualityOp(SB::buildModOp(SI::copyExpression(raw_range_exp),SI::copyExpression(step)),SB::buildIntVal(0)); //(ub-lb+1)%step ==0

       SgExpression* iter_count_exp = SB::buildConditionalExp(condition_1,range_d_step_exp, SB::buildAddOp(SI::copyExpression(range_d_step_exp),SB::buildIntVal(1)));
       // fringe = iteration_count%unrollandjam_factor==0 ? 0:unrollandjam_factor*step
       SgExpression* condition_2 = SB::buildEqualityOp(SB::buildModOp(iter_count_exp, SB::buildIntVal(unrollandjaming_factor)), SB::buildIntVal(0));
       SgExpression* initor = SB::buildConditionalExp(condition_2, SB::buildIntVal(0), SB::buildMultiplyOp(SB::buildIntVal(unrollandjaming_factor),SI::copyExpression(step)));

       //TODO use findAvailVarName if multiple operations are performed sequentially. Reference the fortran version.
       string fringe_name = "_lu_fringe_"+ rose::StringUtility::numberToString(++SI::gensym_counter);
       SgVariableDeclaration* fringe_decl = SB::buildVariableDeclaration(fringe_name, SB::buildIntType(),SB::buildAssignInitializer(initor), scope);
       SI::insertStatementBefore(target_loop, fringe_decl);
       SI::attachComment(fringe_decl, "iter_count = (ub-lb+1)%step ==0?(ub-lb+1)/step: (ub-lb+1)/step+1;");
       SI::attachComment(fringe_decl, "fringe = iter_count%unrollandjam_factor==0 ? 0:unrollandjam_factor*step");

       // compile-time evaluate to see if index is a constant of value 0
       // if so, the iteration count can be divided even by the unrollandjaming factor
       // and no fringe loop is needed
       // WE have to fold on its parent node to get a possible constant since
       // constant folding only folds children nodes, not the current node to a constant
       ConstantFolding::constantFoldingOptimization(fringe_decl,false);
       SgInitializedName * ivarname = fringe_decl->get_variables().front();
       ROSE_ASSERT(ivarname != NULL);
       // points to a new address if constant folding happens
       SgAssignInitializer * init1 = isSgAssignInitializer(ivarname->get_initializer());
       if (init1)
           if (isSgIntVal(init1->get_operand_i()))
               if (isSgIntVal(init1->get_operand_i())->get_value() == 0)
                   needFringe = false;
       // rewrite loop header ub --> ub -fringe; step --> step *unrollandjaming_factor
       ub_bin_op->set_rhs_operand(SB::buildSubtractOp(SI::copyExpression(ub),SB::buildVarRefExp(fringe_name,scope)));
   }   
   else //no fringe
   {
     ub_bin_op->set_rhs_operand(SI::copyExpression(ub));
//     SI::removeStatement(fringe_decl);
   }

   SgBinaryOp* step_bin_op = isSgBinaryOp(step->get_parent());
   ROSE_ASSERT(step_bin_op != NULL);
   step_bin_op->set_rhs_operand(SB::buildMultiplyOp(SI::copyExpression(step),SB::buildIntVal(unrollandjaming_factor)));

   bool isPlus = false;
   if (isSgPlusAssignOp(step_bin_op))
     isPlus = true;
    else if (isSgMinusAssignOp(step_bin_op))
      isPlus = false;
    else
    {
      cerr<<"Error in SageInterface::loopUnrolling(): illegal incremental exp of a canonical loop"<<endl;
      SI::dumpInfo(step_bin_op);
      ROSE_ASSERT(false);
    }

   // copy loop body factor -1 times, and replace reference to ivar  with ivar +/- step*[1 to factor-1]
   for (size_t i =1; i<unrollandjaming_factor; i++)
   {
     SgBasicBlock* body = isSgBasicBlock(SI::deepCopy(fringe_loop->get_loop_body())); // normalized loop has a BB body
     ROSE_ASSERT(body);
     std::vector<SgVarRefExp*> refs = SI::querySubTree<SgVarRefExp> (body, V_SgVarRefExp);
     for (std::vector<SgVarRefExp*>::iterator iter = refs.begin(); iter !=refs.end(); iter++)
     {
       SgVarRefExp* refexp = *iter;
       if (refexp->get_symbol()==ivar->get_symbol_from_symbol_table())
       {
         // replace reference to ivar with ivar +/- step*i
         SgExpression* new_exp = NULL;
         //build replacement  expression for every appearance 
         if (isPlus) //ivar +/- step * i
         new_exp = SB::buildAddOp(SB::buildVarRefExp(ivar,scope),SB::buildMultiplyOp(SI::copyExpression(step),SB::buildIntVal(i)));
         else
         new_exp = SB::buildSubtractOp(SB::buildVarRefExp(ivar,scope),SB::buildMultiplyOp(SI::copyExpression(step),SB::buildIntVal(i)));

         // replace it with the right one
         SI::replaceExpression(refexp, new_exp);
       }
     }
     // copy body to loop body, this should be a better choice
     // to avoid redefinition of variables after unrolling (new scope is introduced to avoid this)
     jamming(body, isSgBasicBlock(orig_body), i); 
   }

   // remove the fringe loop if not needed finally
   // it is used to buffering the original loop body before in either cases
   if (!needFringe)
     SI::removeStatement(fringe_loop);

   // constant folding for the transformed AST
   ConstantFolding::constantFoldingOptimization(scope,false);
   //ConstantFolding::constantFoldingOptimization(getProject(),false);

  return true;
}


// a brand new serious implementation for loop unrollandjaming, Liao, 6/25/2009
/* Handle left-over iterations if iteration_count%unrollandjaming_factor != 0
 * Handle stride (step) >1
 * Assuming loop is normalized to [lb,ub,step], ub is inclusive (<=, >=)
 *
 *  iteration_count = (ub-lb+1)%step ==0?(ub-lb+1)/step: (ub-lb+1)/step+1
 *  fringe = iteration_count%unrollandjam_factor==0 ? 0:unrollandjam_factor*step;
 *    fringe ==0 if no leftover iterations
 *    otherwise adjust ub so the leftover iterations will put into the last fringe loop
 *  unrollandjamed loop's header: for (i=lb;i<=ub - fringe; i+= step*unrollandjam_factor)
 *  loop body: copy body n times from 0 to factor -1
 *     stmt(i+ 0*step); ...; stmt (i+ (factor-1)*step);
 *  fringe loop: the same as the original loop, except for no init statement
 *
 * e.g:
 * // unrollandjaming 3 times for the following loop with stride !=1
 *       for (i=0; i<=9; i+=3)
 *       {
 *         a[i]=i;
 *       }
 * // it becomes
 *     // iteration count = 10%3=1 -> 10/3+1 = 4
 *     // fringe = 4%3 =1 --> 3*3
 *     // ub-fringe = 9-3*3
 *        for (i=0; i<=9-3*3; i+=3*3)
 *     {
 *       a[i+3*0]=i;
 *       a[i+3*1]=i;
 *       a[i+3*2]=i;
 *     }
 *     // i=9 is the leftover iteration
 *     for (; i<=9; i+=3)
 *     {
 *       a[i]=i;
 *     }
 *
 */
bool ICE::UnrollAndJamUIUC::loopUnrollAndJaming(SgFortranDo* target_loop, size_t unrollandjaming_factor)
{
  //Handle 0 and 1, which means no unrollandjaming at all
  if (unrollandjaming_factor <= 1)
    return true;
  // normalize the target loop first
  if (!SI::doLoopNormalization(target_loop));
  {// the return value is not reliable
    //    cerr<<"Error in SI::loopUnrollAndJaming(): target loop cannot be normalized."<<endl;
    //    dumpInfo(target_loop);
    //    return false;
  }
  // grab the target loop's essential header information
  SgInitializedName* ivar = NULL;
  SgExpression* lb = NULL;
  SgExpression* ub = NULL;
  SgExpression* step = NULL;
  SgStatement* orig_body = NULL;
  if (!SI::isCanonicalDoLoop(target_loop, &ivar, &lb, &ub, &step, &orig_body, NULL, NULL))
  {
    cerr<<"Error in loopUnrollAndJaming(): target loop is not canonical."<<endl;
    SI::dumpInfo(target_loop);
    return false;
  }
  ROSE_ASSERT(ivar&& lb && ub && step);
  ROSE_ASSERT(isSgBasicBlock(orig_body));

//  string iter_var_name = "iter_count_";//+ rose::StringUtility::numberToString(++SI::gensym_counter);
//  string fringe_var_name = "fringe_";//+ rose::StringUtility::numberToString(++SI::gensym_counter);

  // Declaring variable begining of the enclosing function
  SgFunctionDefinition* funcDef = SI::getEnclosingFunctionDefinition(target_loop);
  ROSE_ASSERT(funcDef);
  SgBasicBlock* funcBody = funcDef->get_body();
  ROSE_ASSERT(funcBody);

  //funcBody->print_symboltable("[UnrollAndJam] funcBody scope");

  string iter_var_name =  SIUI::findAvailVarName(string("iter_count_"), funcBody);
  string fringe_var_name = SIUI::findAvailVarName(string("fringe_"), funcBody);

  SgVariableDeclaration* iter_var_decl = SB::buildVariableDeclaration(iter_var_name, SB::buildIntType(), NULL, funcBody);

  SgVariableDeclaration* fringe_var_decl = SB::buildVariableDeclaration(fringe_var_name, SB::buildIntType(), NULL, funcBody);

  SI::insertStatementAfterLastDeclaration(iter_var_decl, funcBody->get_scope());
  SI::insertStatementAfterLastDeclaration(fringe_var_decl, funcBody->get_scope());


   SgScopeStatement* scope = target_loop->get_scope();
   ROSE_ASSERT(scope);

   // generate the fringe loop
//   bool needFringe = true;
   SgFortranDo* fringe_loop = SI::deepCopy<SgFortranDo>(target_loop);
   if(needFringe) {
   SI::insertStatementAfter(target_loop,fringe_loop);

 ////  SI::replaceExpression(fringe_loop->get_initialization(), NULL, false);
// In C the initialization of the fringe loop would be empty, but in Fortran this cannot happen.
// So the loop variable is assigned to itself.
   SgAssignOp * fringe_init = isSgAssignOp(fringe_loop->get_initialization());
   fringe_init->set_rhs_operand(SI::deepCopy<SgVarRefExp>(isSgVarRefExp(fringe_init->get_lhs_operand())));
 
   // (ub - lb + 1)
   SgExpression* raw_range_exp = SB::buildSubtractOp(
				  SB::buildAddOp(
				    SI::copyExpression(ub),
				    SB::buildIntVal(1)),
            			  SI::copyExpression(lb));
  
   //if MOD((ub - lb + 1),step) .eq. 0
   SgExprListExp* mod_1_e_list = SB::buildExprListExp(); 
   SI::appendExpression(mod_1_e_list,  raw_range_exp);
   SI::appendExpression(mod_1_e_list,  SI::copyExpression(step));
 
   SgExprStatement* condition_1 = SB::buildExprStatement(
				      SB::buildEqualityOp(
				        SB::buildFunctionCallExp("MOD", SgTypeInt::createType(), mod_1_e_list, scope),
				        SB::buildIntVal(0)));  

   SgExprStatement* true_1 = SB::buildAssignStatement(
			       SB::buildVarRefExp(iter_var_name, scope),
        		       SB::buildDivideOp(
			         SI::copyExpression(raw_range_exp),
 				 SI::copyExpression(step)
			     ));

   SgExprStatement* false_1 = SB::buildAssignStatement(
				SB::buildVarRefExp(iter_var_name, scope),
				SB::buildAddOp(
        		          SB::buildDivideOp(
			 	    SI::copyExpression(raw_range_exp),
				    SI::copyExpression(step)),
   				  SB::buildIntVal(1)
				));

   SgIfStmt* if_iter_count = SB::buildIfStmt(
			      condition_1,
			      SB::buildBasicBlock(
				true_1
                              ),
			      SB::buildBasicBlock(
				false_1
			      ));

   SI::insertStatementBefore(target_loop, if_iter_count);
   SI::attachComment(if_iter_count, "iter_count = (ub-lb+1)%step ==0?(ub-lb+1)/step: (ub-lb+1)/step+1;");

  // fringe = iteration_count%unrollandjam_factor==0 ? 0:unrollandjam_factor*step
   SgExprListExp* mod_2_e_list = SB::buildExprListExp(); 
   SI::appendExpression(mod_2_e_list, SB::buildVarRefExp(iter_var_name, funcDef->get_scope()) );
   SI::appendExpression(mod_2_e_list, SB::buildIntVal(unrollandjaming_factor)); 
 
   SgExprStatement* condition_2 = SB::buildExprStatement(
				      SB::buildEqualityOp(
				        SB::buildFunctionCallExp("MOD", SgTypeInt::createType(), mod_2_e_list, scope),
				        SB::buildIntVal(0)));  


  SgExprStatement* true_2 = SB::buildAssignStatement(
			      SB::buildVarRefExp(fringe_var_name, scope),
			      SB::buildIntVal(0) 
                            );

  SgExprStatement* false_2 = SB::buildAssignStatement(
			       SB::buildVarRefExp(fringe_var_name, scope),
			       SB::buildMultiplyOp(
				 SB::buildIntVal(unrollandjaming_factor),
				 SI::copyExpression(step)));

  SgIfStmt* if_fringe = SB::buildIfStmt(
			      condition_2,
			      SB::buildBasicBlock(
				true_2
                              ),
			      SB::buildBasicBlock(
				false_2
			      ));

   SI::insertStatementBefore(target_loop, if_fringe);
   SI::attachComment(if_fringe, "fringe = iter_count%unrollandjam_factor==0 ? 0:unrollandjam_factor*step");
   }

//////////////
   // Declare iter_cout var
/*   SgVariableDeclaration* fringe_decl = SB::buildVariableDeclaration(fringe_name, SB::buildIntType(),SB::buildAssignInitializer(initor), scope);
   SI::insertStatementBefore(target_loop, fringe_decl);
 */
  // _lu_iter_count = (ub-lb+1)%step ==0?(ub-lb+1)/step: (ub-lb+1)/step+1;
/*  SgExpression* raw_range_exp = SB::buildSubtractOp(
				  SB::buildAddOp(
				    SI::copyExpression(ub),
				    SB::buildIntVal(1)),
            			  SI::copyExpression(lb));

  raw_range_exp->set_need_paren(true);

  SgExpression* range_d_step_exp = SB::buildDivideOp(raw_range_exp,SI::copyExpression(step));//(ub-lb+1)/step

  SgExpression* condition_1 = SB::buildEqualityOp(
				SB::buildModOp(
				  SI::copyExpression(raw_range_exp),
				  SI::copyExpression(step)), 
				SB::buildIntVal(0)); //(ub-lb+1)%step ==0

  SgExpression* iter_count_exp = SB::buildConditionalExp(
				   condition_1, range_d_step_exp, SB::buildAddOp(
								    SI::copyExpression(range_d_step_exp),
								    SB::buildIntVal(1)));
*/
  // fringe = iteration_count%unrollandjam_factor==0 ? 0:unrollandjam_factor*step
/*  SgExpression* condition_2 = SB::buildEqualityOp(
				SB::buildModOp(
				  iter_count_exp, 
				  SB::buildIntVal(unrollandjaming_factor)), 
				SB::buildIntVal(0));

  SgExpression* initor = SB::buildConditionalExp(condition_2, SB::buildIntVal(0), SB::buildMultiplyOp(
												      SB::buildIntVal(unrollandjaming_factor),
												      SI::copyExpression(step)));

   SgScopeStatement* scope = target_loop->get_scope();
   ROSE_ASSERT(scope != NULL);
   string fringe_name = "_lu_fringe_"+ rose::StringUtility::numberToString(++SI::gensym_counter);
   SgVariableDeclaration* fringe_decl = SB::buildVariableDeclaration(fringe_name, SB::buildIntType(),SB::buildAssignInitializer(initor), scope);
   SI::insertStatementBefore(target_loop, fringe_decl);
   SI::attachComment(fringe_decl, "iter_count = (ub-lb+1)%step ==0?(ub-lb+1)/step: (ub-lb+1)/step+1;");
   SI::attachComment(fringe_decl, "fringe = iter_count%unrollandjam_factor==0 ? 0:unrollandjam_factor*step");
*/
  // compile-time evaluate to see if index is a constant of value 0
  // if so, the iteration count can be divided even by the unrollandjaming factor
  // and no fringe loop is needed
  // WE have to fold on its parent node to get a possible constant since
  // constant folding only folds children nodes, not the current node to a constant
/*   ConstantFolding::constantFoldingOptimization(fringe_decl,false);
   SgInitializedName * ivarname = fringe_decl->get_variables().front();
   ROSE_ASSERT(ivarname != NULL);
   // points to a new address if constant folding happens
   SgAssignInitializer * init1 = isSgAssignInitializer(ivarname->get_initializer());
   if (init1)
    if (isSgIntVal(init1->get_operand_i()))
     if (isSgIntVal(init1->get_operand_i())->get_value() == 0)
       needFringe = false;
*/
  // rewrite loop header ub --> ub -fringe; step --> step *unrollandjaming_factor
 //del  SgBinaryOp* ub_bin_op = isSgBinaryOp(ub->get_parent());
 //del  ROSE_ASSERT(ub_bin_op);

   if (needFringe) {
     //del ub_bin_op->set_rhs_operand(SB::buildSubtractOp(SI::copyExpression(ub),SB::buildVarRefExp(fringe_name,scope)));
     SI::replaceExpression(ub,SB::buildSubtractOp(SI::copyExpression(ub),SB::buildVarRefExp(fringe_var_name,scope)));
   }
   else
   {
     //del ub_bin_op->set_rhs_operand(SI::copyExpression(ub));
     SI::removeStatement(fringe_var_decl);
   }

   //del SgBinaryOp* step_bin_op = isSgBinaryOp(step->get_parent());
   //del ROSE_ASSERT(step_bin_op != NULL);
   //del step_bin_op->set_rhs_operand(SB::buildMultiplyOp(SI::copyExpression(step),SB::buildIntVal(unrollandjaming_factor)));
  
/*   bool isPlus = false;
   if (isSgPlusAssignOp(step_bin_op))
     isPlus = true;
    else if (isSgMinusAssignOp(step_bin_op))
      isPlus = false;
    else
    {
      cerr<<"Error in SI::loopUnrollAndJaming(): illegal incremental exp of a canonical loop"<<endl;
      SI::dumpInfo(step_bin_op);
      ROSE_ASSERT(false);
    }
*/
   bool isPlus = false;
   if ( isSgIntVal(step) && isSgIntVal(step)->get_value() > 0 )
     isPlus = true;
    else if (isSgIntVal(step) && isSgIntVal(step)->get_value() < 0)
      isPlus = false;
    else
    {
      cerr<<"Error in SI::loopUnrollAndJaming(): illegal incremental exp of a canonical loop"<<endl;
      SI::dumpInfo(step);
      ROSE_ASSERT(false);
    }


   SgIntVal * val_step =isSgIntVal(step);   
   if(val_step)
   {
         if(SgProject::get_verbose() >= 1)  
                cout << "[UnrollAndJam] step value: " << val_step->get_value() << endl;
   }

   // copy loop body factor -1 times, and replace reference to ivar  with ivar +/- step*[1 to factor-1]
   for (size_t i =1; i<unrollandjaming_factor; i++)
   {
     SgBasicBlock* body = isSgBasicBlock(SI::deepCopy(fringe_loop->get_body())); // normalized loop has a BB body
     ROSE_ASSERT(body);


     std::vector<SgVarRefExp*> refs = SI::querySubTree<SgVarRefExp> (body, V_SgVarRefExp);
     for (std::vector<SgVarRefExp*>::iterator iter = refs.begin(); iter !=refs.end(); iter++)
     {
       SgVarRefExp* refexp = *iter;
       if (refexp->get_symbol()==ivar->get_symbol_from_symbol_table())
       {
         // replace reference to ivar with ivar +/- step*i
         SgExpression* new_exp = NULL;
         //build replacement  expression for every appearance 
         if (isPlus) //ivar +/- step * i
         new_exp = SB::buildAddOp(SB::buildVarRefExp(ivar,scope),SB::buildMultiplyOp(SI::copyExpression(step),SB::buildIntVal(i)));
         else
         new_exp = SB::buildSubtractOp(SB::buildVarRefExp(ivar,scope),SB::buildMultiplyOp(SI::copyExpression(step),SB::buildIntVal(i)));

         // replace it with the right one
         SI::replaceExpression(refexp, new_exp);
       }
     }
     // copy body to loop body, this should be a better choice
     // to avoid redefinition of variables after unrollandjaming (new scope is introduced to avoid this)
     //
     // Thiago 10/19/2017 Jam algorithm.
     // Assuming that we only add the SgExprStatments unrolled to BasicBlocks. 
     // Go through the basic blocks. And compare the two ASTs. Ast one  is a copy of the original (this is case is a copy of the fringe loop)
     // but with the variables changed accordingly to the unroll factor.
     // Ast two is the one that is being added the new statements copies. They must have 
     // the same number of basic blocks. As both are traversed the new statements are added to Ast 2. 
     //
     typedef Rose_STL_Container<SgNode *> NodeList_t;
     NodeList_t raw_list_fring = NodeQuery::querySubTree (body, V_SgBasicBlock);
     NodeList_t raw_list_orig = NodeQuery::querySubTree (orig_body, V_SgBasicBlock);
     for (NodeList_t::iterator it = raw_list_fring.begin(),  it_o = raw_list_orig.begin();
             it != raw_list_fring.end() && it_o != raw_list_orig.end(); ++it , ++it_o)
     {

         SgBasicBlock * bb = isSgBasicBlock(*it);
         SgBasicBlock * bb_o = isSgBasicBlock(*it_o);
//         cout << "== i " << i << " " << (*it)->class_name() << " " << (*it_o)->class_name() << endl;
         //SgStatementPtrList & stmts = bb->get_statements();    
         const SgStatementPtrList & stmts = bb->generateStatementList();//this generates a copy of the list and do not change from/to any change on the AST. If I add statement to the scope it does show up on this list.
         const SgStatementPtrList & stmts_out = bb_o->generateStatementList();    
/*
         for(SgStatementPtrList::const_iterator st_it = stmts.begin(); st_it != stmts.end(); st_it++) {
                cout << " ast in " << *st_it << " "<< (*st_it)->class_name() << " " << endl;
         }
             
         for(SgStatementPtrList::const_iterator st_it = stmts_out.begin(); st_it != stmts_out.end(); st_it++) {
                cout << " ast out " << *st_it << " "<< (*st_it)->class_name() << " " << endl;
         }
        SgStatement * last_out = bb_o->lastStatement();
        cout << " last out " << last_out << " "<< last_out->class_name() << " " << endl;
*/
         SgStatementPtrList::const_iterator st_it_out = stmts_out.begin(); 

         for(SgStatementPtrList::const_iterator st_it = stmts.begin(); st_it != stmts.end(); st_it++) {

             if(st_it_out == stmts_out.end())
             {     		
                cerr<<"Error in loopUnrollAndJaming, the corresponding stmt on the dest AST does not exist. Something is weird!"<<endl;
		return false;
             }

             if(isSgExprStatement(*st_it)) {
                cout << " copy out " << *st_it << " "<< (*st_it)->class_name() << " " << endl;
                 st_it_out += i;
                 SI::removeStatement(isSgStatement(*st_it));
                 //SI::insertStatementAfter(last_out, *st_it);
                 SI::insertStatementAfter(*(st_it_out-1), *st_it);
             }
             else 
             {
                 st_it_out++; 
             }
             cout << " end list" << endl;
         }
     }

     SI::deepDelete(body);
   }

    SI::replaceExpression( step, SB::buildMultiplyOp(SI::copyExpression(step),SB::buildIntVal(unrollandjaming_factor)));

   // remove the fringe loop if not needed finally
   // it is used to buffering the original loop body before in either cases
   if (!needFringe)
     SI::removeStatement(fringe_loop);

   // constant folding for the transformed AST
   ConstantFolding::constantFoldingOptimization(scope,false);
   //ConstantFolding::constantFoldingOptimization(getProject(),false);

  return true;
}

bool ICE::UnrollAndJamUIUC::jamming(SgBasicBlock *& body, SgBasicBlock * orig_body, size_t unroll_factor) 
{
     // copy body to loop body, this should be a better choice
     // to avoid redefinition of variables after unrollandjaming (new scope is introduced to avoid this)
     //
     // Thiago 10/19/2017 Jam algorithm.
     // Assuming that we only add the SgExprStatments unrolled to BasicBlocks. 
     // Go through the basic blocks. And compare the two ASTs. Ast one  is a copy of the original (this is case is a copy of the fringe loop)
     // but with the variables changed accordingly to the unroll factor.
     // Ast two is the one that is being added the new statements copies. They must have 
     // the same number of basic blocks. As both are traversed the new statements are added to Ast 2. 
     //
     typedef Rose_STL_Container<SgNode *> NodeList_t;
     NodeList_t raw_list_fring = NodeQuery::querySubTree (body, V_SgBasicBlock);
     NodeList_t raw_list_orig = NodeQuery::querySubTree (orig_body, V_SgBasicBlock);
     for (NodeList_t::iterator it = raw_list_fring.begin(),  it_o = raw_list_orig.begin();
             it != raw_list_fring.end() && it_o != raw_list_orig.end(); ++it , ++it_o)
     {

         SgBasicBlock * bb = isSgBasicBlock(*it);
         SgBasicBlock * bb_o = isSgBasicBlock(*it_o);
//         cout << "== i " << i << " " << (*it)->class_name() << " " << (*it_o)->class_name() << endl;
         //SgStatementPtrList & stmts = bb->get_statements();    
         const SgStatementPtrList & stmts = bb->generateStatementList();//this generates a copy of the list and do not change from/to any change on the AST. If I add statement to the scope it does show up on this list.
         const SgStatementPtrList & stmts_out = bb_o->generateStatementList();    
/*
         for(SgStatementPtrList::const_iterator st_it = stmts.begin(); st_it != stmts.end(); st_it++) {
                cout << " ast in " << *st_it << " "<< (*st_it)->class_name() << " " << endl;
         }
             
         for(SgStatementPtrList::const_iterator st_it = stmts_out.begin(); st_it != stmts_out.end(); st_it++) {
                cout << " ast out " << *st_it << " "<< (*st_it)->class_name() << " " << endl;
         }
        SgStatement * last_out = bb_o->lastStatement();
        cout << " last out " << last_out << " "<< last_out->class_name() << " " << endl;
*/
         SgStatementPtrList::const_iterator st_it_out = stmts_out.begin(); 

         for(SgStatementPtrList::const_iterator st_it = stmts.begin(); st_it != stmts.end(); st_it++) {

             if(st_it_out == stmts_out.end())
             {     		
                cerr<<"Error in loopUnrollAndJaming, the corresponding stmt on the dest AST does not exist. Something is weird!"<<endl;
		return false;
             }

             if(isSgExprStatement(*st_it)) {
                cout << " copy out " << *st_it << " "<< (*st_it)->class_name() << " " << endl;
                 st_it_out += unroll_factor;
                 SI::removeStatement(isSgStatement(*st_it));
                 //SI::insertStatementAfter(last_out, *st_it);
                 SI::insertStatementAfter(*(st_it_out-1), *st_it);
             }
             else 
             {
                 st_it_out++; 
             }
             cout << " end list" << endl;
         }
     }

     SI::deepDelete(body);
}

void ICE::UnrollAndJamUIUC::commandLineProcessing(std::vector<std::string> &argvList) {

  if (CommandlineProcessing::isOption (argvList,"-rose:unrollandjam:","enable_debug",true))
  {
    cout<<"Enabling debugging mode for unrollandjam functions..."<<endl;
    enable_debug= true;
  }

  if (CommandlineProcessing::isOption (argvList,"-rose:unrollandjam:","no_fringe",true))
  {
    cout<<"No generating fringe code...! Dangerous!"<<endl;
    needFringe = false;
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
    cout<<"UIUC UnrollAndJam-specific options"<<endl;
    cout<<"Usage: loopUnrollAndJam [OPTION]... FILENAME..."<<endl;
    cout<<"Main operation mode:"<<endl;
    cout<<"\t-rose:unrollandjam:enable_debug                   run tiling in a debugging mode"<<endl;
    cout<<"\t-rose:unrollandjam:no_fringe                      no fringe"<<endl;
    cout <<"---------------------------------------------------------------"<<endl;
  }
}


