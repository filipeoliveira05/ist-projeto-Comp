#pragma once

#include "ast/block_node.h"
#include <cdk/ast/basic_node.h>

namespace p6 {

  /**
   * Class for describing program nodes (begin ... end).
   * The body is a block_node containing all declarations and instructions.
   * The implicit return type is binary int (32-bit, returned to the OS).
   */
  class program_node : public cdk::basic_node {
    block_node *_body;

  public:
    program_node(int lineno, block_node *body) :
        cdk::basic_node(lineno), _body(body) {
    }

    block_node *body() { return _body; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_program_node(this, level); }

  };

} // p6

