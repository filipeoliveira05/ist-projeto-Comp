#pragma once

#include <string>
#include <memory>
#include <cdk/ast/expression_node.h>
#include <cdk/types/basic_type.h>

namespace p6 {

  /**
   * Class for describing variable declaration nodes.
   */
  class variable_declaration_node : public cdk::basic_node {
    int _qualifier;
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;
    cdk::expression_node *_initializer;

  public:
    variable_declaration_node(int lineno, int qualifier,
                              std::shared_ptr<cdk::basic_type> type,
                              const std::string &name,
                              cdk::expression_node *initializer = nullptr) :
        cdk::basic_node(lineno), _qualifier(qualifier), _type(type),
        _name(name), _initializer(initializer) {
    }

    int qualifier() { return _qualifier; }

    std::shared_ptr<cdk::basic_type> type() { return _type; }

    const std::string &name() { return _name; }

    cdk::expression_node *initializer() { return _initializer; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_variable_declaration_node(this, level); }

  };

} // p6
