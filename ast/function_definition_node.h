#pragma once

#include <string>
#include <memory>
#include <vector>
#include <cdk/ast/basic_node.h>
#include <cdk/ast/sequence_node.h>
#include <cdk/types/functional_type.h>
#include "ast/variable_declaration_node.h"

namespace p6 {

  /**
   * Class for describing function definition nodes.
   * _type is a cdk::functional_type encoding the full function signature
   * (parameter types → return type), following the same pattern as TIL's
   * function_node. Unlike TIL, P6 functions are always named (never anonymous)
   * and are not expressions - the name is the function's direct address/label.
   */
  class function_definition_node : public cdk::basic_node {
    int _qualifier;
    std::shared_ptr<cdk::basic_type> _type;  // cdk::functional_type
    std::string _name;
    cdk::sequence_node *_parameters;
    cdk::basic_node *_body;

  public:
    function_definition_node(int lineno, int qualifier,
                             std::shared_ptr<cdk::basic_type> ret_type,
                             const std::string &name,
                             cdk::sequence_node *parameters,
                             cdk::basic_node *body) :
        cdk::basic_node(lineno), _qualifier(qualifier),
        _name(name), _parameters(parameters), _body(body) {
      std::vector<std::shared_ptr<cdk::basic_type>> inputs;
      if (_parameters) {
        for (size_t i = 0; i < _parameters->size(); i++)
          inputs.push_back(dynamic_cast<p6::variable_declaration_node *>(_parameters->node(i))->type());
      }
      _type = cdk::functional_type::create(inputs, ret_type);
    }

    int qualifier() { return _qualifier; }

    std::shared_ptr<cdk::basic_type> type() { return _type; }

    std::shared_ptr<cdk::basic_type> return_type() {
      return std::dynamic_pointer_cast<cdk::functional_type>(_type)->output(0);
    }

    const std::string &name() { return _name; }

    cdk::sequence_node *parameters() { return _parameters; }

    cdk::basic_node *body() { return _body; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_function_definition_node(this, level); }

  };

} // p6
