#pragma once

#include "ast/function_definition_node.h"
#include <cdk/types/primitive_type.h>

namespace p6 {

  /**
   * Class for describing program nodes (begin ... end).
   * The program is the "main function" of a P6 compilation unit: it is a
   * function_definition_node with no parameters, whose return type is binary
   * int (cdk::TYPE_INT, 4 bytes) - the value returned to the OS - and whose
   * label is "_main" (mandated by the RTS). Inheriting from
   * function_definition_node allows the type_checker to use the same mechanism
   * to set the "current function" context, so that do_return_node can verify
   * return types uniformly across all functions including the program itself.
   * NOTE: this is the only function whose return type is binary int (not
   * balanced3) because _main must return a plain 32-bit int to the OS.
   */
  class program_node : public p6::function_definition_node {

  public:
    program_node(int lineno, p6::block_node *body) :
        p6::function_definition_node(lineno, 0,
            cdk::primitive_type::create(4, cdk::TYPE_INT),
            "_main",
            new cdk::sequence_node(lineno),
            body) {
    }

    void accept(basic_ast_visitor *sp, int level) override { sp->do_program_node(this, level); }

  };

} // p6

