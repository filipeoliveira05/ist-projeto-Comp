#pragma once

#include <string>
#include <memory>
#include <cdk/types/basic_type.h>

namespace p6 {

  class symbol {
    std::string _name;
    int _value;

    int _qualifier;                          // tPUBLIC, tFORWARD, tEXTERN, or 0 (private)
    std::shared_ptr<cdk::basic_type> _type;
    bool _initialized;
    int _offset = 0;                         // 0 means global variable/function
    bool _function;                          // false for variables

  public:
    symbol(int qualifier, std::shared_ptr<cdk::basic_type> type, const std::string &name,
           bool initialized, bool function) :
        _name(name), _value(0), _qualifier(qualifier), _type(type),
        _initialized(initialized), _function(function) {
    }

    virtual ~symbol() {
      // EMPTY
    }

    const std::string &name() const {
      return _name;
    }
    int value() const {
      return _value;
    }
    int value(int v) {
      return _value = v;
    }

    int qualifier() const {
      return _qualifier;
    }

    std::shared_ptr<cdk::basic_type> type() const {
      return _type;
    }
    void set_type(std::shared_ptr<cdk::basic_type> t) {
      _type = t;
    }
    bool is_typed(cdk::typename_type name) const {
      return _type->name() == name;
    }

    const std::string &identifier() const {
      return name();
    }

    bool initialized() const {
      return _initialized;
    }
    void initialized(bool b) {
      _initialized = b;
    }

    int offset() const {
      return _offset;
    }
    void set_offset(int offset) {
      _offset = offset;
    }

    bool isFunction() const {
      return _function;
    }
    bool isVariable() const {
      return !_function;
    }
    bool global() const {
      return _offset == 0;
    }
  };

  inline auto make_symbol(int qualifier, std::shared_ptr<cdk::basic_type> type, const std::string &name,
                          bool initialized, bool function) {
    return std::make_shared<symbol>(qualifier, type, name, initialized, function);
  }

} // p6

