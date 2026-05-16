#pragma once

#include <string>
#include <memory>
#include <cdk/ast/typed_node.h>
#include <cdk/types/basic_type.h>

namespace p6 {

  /**
   * Class for describing function declaration nodes (forward/extern).
   * Ex: forward int<int> factorial;
   * The full function type (return type + parameter types) is encoded
   * in a cdk::functional_type passed as funType. No separate _parameters
   * field is needed - functions are always global and identified by name.
   */
  class function_declaration_node : public cdk::typed_node {
    int _qualifier;
    std::string _identifier;

  public:
    function_declaration_node(int lineno, int qualifier,
                              std::shared_ptr<cdk::basic_type> funType,
                              const std::string &identifier) :
        cdk::typed_node(lineno), _qualifier(qualifier), _identifier(identifier) {
      type(funType);
    }

    int qualifier() { return _qualifier; }

    const std::string &identifier() const { return _identifier; }

    void accept(basic_ast_visitor *sp, int level) override { sp->do_function_declaration_node(this, level); }

  };

} // p6
