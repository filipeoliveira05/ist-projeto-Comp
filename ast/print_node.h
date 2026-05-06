#pragma once

#include <cdk/ast/expression_node.h>
#include <cdk/ast/sequence_node.h>

namespace p6 {

  /**
   * Class for describing print nodes.
   */
  class print_node : public cdk::basic_node {
    cdk::sequence_node *_arguments;
    bool _newline;

  public:
    // Construtor P6: múltiplas expressões + flag de newline
    print_node(int lineno, cdk::sequence_node *arguments, bool newline) :
        cdk::basic_node(lineno), _arguments(arguments), _newline(newline) {
    }

    // Construtor de compatibilidade com Simple: expressão única, sempre com newline
    print_node(int lineno, cdk::expression_node *argument) :
        cdk::basic_node(lineno), _arguments(new cdk::sequence_node(lineno, argument)), _newline(true) {
    }

    cdk::sequence_node *arguments() { return _arguments; }

    bool newline() { return _newline; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_print_node(this, level); }

  };

} // p6

