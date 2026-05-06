#pragma once

#include <string>
#include <memory>
#include <cdk/types/basic_type.h>

namespace p6 {

  class symbol {
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;
    long _value; // hack!
    bool _is_public;
    bool _is_extern;
    bool _is_forward;
    int _offset;       // frame offset for local variables (used in final delivery)
    bool _is_function; // true if this symbol represents a function

  public:
    symbol(std::shared_ptr<cdk::basic_type> type, const std::string &name, long value) :
        _type(type), _name(name), _value(value),
        _is_public(false), _is_extern(false), _is_forward(false),
        _offset(0), _is_function(false) {
    }

    virtual ~symbol() {
      // EMPTY
    }

    std::shared_ptr<cdk::basic_type> type() const {
      return _type;
    }
    bool is_typed(cdk::typename_type name) const {
      return _type->name() == name;
    }
    const std::string &name() const {
      return _name;
    }
    long value() const {
      return _value;
    }
    long value(long v) {
      return _value = v;
    }
    bool is_public() const { 
      return _is_public;
    }
    void is_public(bool v) {
      _is_public = v;
    }
    bool is_extern() const {
      return _is_extern;
    }
    void is_extern(bool v) {
      _is_extern = v;
    }
    bool is_forward() const {
      return _is_forward;
    }
    void is_forward(bool v) {
      _is_forward = v;
    }
    int offset() const {
      return _offset;
    }
    void offset(int v) {
      _offset = v;
    }
    bool is_function() const {
      return _is_function;
    }
    void is_function(bool v) {
      _is_function = v;
    }
  };

} // p6

