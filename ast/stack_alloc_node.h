#pragma once

#include <cdk/ast/expression_node.h>

namespace p6 {

  /**
   * Class for describing stack allocation nodes ([expr]).
   * Ex: [real] p = [5]
   */
  class stack_alloc_node : public cdk::expression_node {
    cdk::expression_node *_argument;

  public:
    stack_alloc_node(int lineno, cdk::expression_node *argument) :
        cdk::expression_node(lineno), _argument(argument) {
    }

    cdk::expression_node *argument() { return _argument; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_stack_alloc_node(this, level); }

  };

} // p6
