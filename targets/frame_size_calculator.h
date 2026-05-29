#ifndef __P6_TARGET_FRAME_SIZE_CALCULATOR_H__
#define __P6_TARGET_FRAME_SIZE_CALCULATOR_H__

#include "targets/basic_ast_visitor.h"
#include "targets/symbol.h"
#include <cdk/symbol_table.h>

namespace p6 {

  /**
   * Visitor that walks a function body and sums the sizes of all local
   * variable declarations (ignoring nested function definitions, which
   * have their own frames). Used to pre-calculate the argument to ENTER.
   */
  class frame_size_calculator: public basic_ast_visitor {
    cdk::symbol_table<p6::symbol> &_symtab;
    size_t _localsize;

  public:
    frame_size_calculator(std::shared_ptr<cdk::compiler> compiler,
                          cdk::symbol_table<p6::symbol> &symtab) :
        basic_ast_visitor(compiler), _symtab(symtab), _localsize(0) {
    }

  public:
    ~frame_size_calculator();

  public:
    size_t localsize() const { return _localsize; }

  public:
  // do not edit these lines
#define __IN_VISITOR_HEADER__
#include ".auto/visitor_decls.h"       // automatically generated
#undef __IN_VISITOR_HEADER__
  // do not edit these lines: end

  };

} // p6

#endif
