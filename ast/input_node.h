#pragma once

#include <cdk/ast/expression_node.h>

namespace p6 {

  /**
   * Class for describing input nodes.
   * Ex: a = input
   * Ex: func(input)
   * Ex: input!!
   */
  class input_node : public cdk::expression_node {

  public:
    input_node(int lineno) :
        cdk::expression_node(lineno) {
    }

    void accept(basic_ast_visitor *sp, int level) { sp->do_input_node(this, level); }

  };

} // p6
