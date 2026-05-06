#pragma once

#include <cdk/ast/basic_node.h>
#include <cdk/ast/sequence_node.h>

namespace p6 {

  /**
   * Class for describing program nodes.
   */
  class program_node : public cdk::basic_node {
    cdk::sequence_node *_declarations;
    cdk::basic_node *_statements;

  public:
    // Construtor P6: declarações + instruções
    program_node(int lineno, cdk::sequence_node *declarations, cdk::basic_node *statements) :
        cdk::basic_node(lineno), _declarations(declarations), _statements(statements) {
    }

    // Construtor Simple (compatibilidade retroativa)
    program_node(int lineno, cdk::basic_node *statements) :
        cdk::basic_node(lineno), _declarations(nullptr), _statements(statements) {
    }

    cdk::sequence_node *declarations() { return _declarations; }

    cdk::basic_node *statements() { return _statements; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_program_node(this, level); }

  };

} // p6

