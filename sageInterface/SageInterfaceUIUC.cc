#include "SageInterfaceUIUC.hh"

SgFortranDo* ICE::SageInterfaceUIUC::buildFortranDo(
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

