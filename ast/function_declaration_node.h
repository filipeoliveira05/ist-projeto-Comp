#pragma once

#include <string>
#include <memory>
#include <cdk/ast/basic_node.h>
#include <cdk/ast/sequence_node.h>
#include <cdk/types/basic_type.h>

namespace p6 {

  /**
   * Class for describing function declaration nodes (forward/extern).
   * Ex: forward int<int> factorial;
   * Ex: extern [void]<int> malloc;
   */
  class function_declaration_node : public cdk::basic_node {
    int _qualifier;
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;
    cdk::sequence_node *_parameters;

  public:
    function_declaration_node(int lineno, int qualifier,
                              std::shared_ptr<cdk::basic_type> type,
                              const std::string &name,
                              cdk::sequence_node *parameters = nullptr) :
        cdk::basic_node(lineno), _qualifier(qualifier), _type(type),
        _name(name), _parameters(parameters) {
    }

    int qualifier() { return _qualifier; }

    std::shared_ptr<cdk::basic_type> type() { return _type; }

    const std::string &name() { return _name; }

    cdk::sequence_node *parameters() { return _parameters; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_function_declaration_node(this, level); }

  };

} // p6
