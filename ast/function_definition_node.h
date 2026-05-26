#pragma once

#include <memory>
#include <vector>
#include <string>
#include <cdk/ast/typed_node.h>
#include <cdk/ast/sequence_node.h>
#include <cdk/types/basic_type.h>
#include <cdk/types/functional_type.h>
#include "ast/block_node.h"

namespace p6 {

  /**
   * Class for describing function definition nodes.
   * _type is a cdk::functional_type encoding the full function signature
   * (parameter types → return type), following the same pattern as TIL's
   * function_node. Unlike TIL, P6 functions are always named (never anonymous)
   * and are not expressions - the name is the function's direct address/label.
   */
  class function_definition_node : public cdk::typed_node {
    int _qualifier;
    std::string _identifier;
    cdk::sequence_node *_arguments;
    p6::block_node *_block;

  public:
    function_definition_node(int lineno, int qualifier,
                             std::shared_ptr<cdk::basic_type> ret_type,
                             const std::string &identifier,
                             cdk::sequence_node *arguments,
                             p6::block_node *block) :
        cdk::typed_node(lineno), _qualifier(qualifier),
        _identifier(identifier), _arguments(arguments), _block(block) {
      std::vector<std::shared_ptr<cdk::basic_type>> inputs;
      for (size_t i = 0; i < _arguments->size(); i++) {
        auto arg = dynamic_cast<cdk::typed_node *>(_arguments->node(i));
        inputs.push_back(arg->type());
      }
      type(cdk::functional_type::create(inputs, ret_type));
    }

    int qualifier() { return _qualifier; }

    const std::string &identifier() const { return _identifier; }

    cdk::sequence_node *arguments() { return _arguments; }

    cdk::typed_node *argument(size_t ax) {
      return dynamic_cast<cdk::typed_node *>(_arguments->node(ax));
    }

    p6::block_node *block() { return _block; }

    void accept(basic_ast_visitor *sp, int level) override { sp->do_function_definition_node(this, level); }

  };

} // p6
