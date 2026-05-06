#pragma once

#include <string>
#include <memory>
#include <cdk/ast/basic_node.h>
#include <cdk/ast/sequence_node.h>
#include <cdk/types/basic_type.h>

namespace p6 {

  /**
   * Class for describing function definition nodes.
   */
  class function_definition_node : public cdk::basic_node {
    int _qualifier;
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;
    cdk::sequence_node *_parameters;
    cdk::basic_node *_body;

  public:
    function_definition_node(int lineno, int qualifier,
                             std::shared_ptr<cdk::basic_type> type,
                             const std::string &name,
                             cdk::sequence_node *parameters,
                             cdk::basic_node *body) :
        cdk::basic_node(lineno), _qualifier(qualifier), _type(type),
        _name(name), _parameters(parameters), _body(body) {
    }

    int qualifier() { return _qualifier; }

    std::shared_ptr<cdk::basic_type> type() { return _type; }

    const std::string &name() { return _name; }

    cdk::sequence_node *parameters() { return _parameters; }

    cdk::basic_node *body() { return _body; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_function_definition_node(this, level); }

  };

} // p6
