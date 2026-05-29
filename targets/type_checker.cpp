#include <string>
#include "targets/type_checker.h"
#include ".auto/all_nodes.h"  // automatically generated
#include <cdk/types/primitive_type.h>
#include <cdk/types/balanced3_type.h>
#include <cdk/types/takum3_type.h>
#include <cdk/types/reference_type.h>
#include <cdk/types/functional_type.h>

#define ASSERT_UNSPEC { if (node->type() != nullptr && !node->is_typed(cdk::TYPE_UNSPEC)) return; }

//---------------------------------------------------------------------------

void p6::type_checker::do_sequence_node(cdk::sequence_node *const node, int lvl) {
  for (size_t i = 0; i < node->size(); i++)
    if (node->node(i)) node->node(i)->accept(this, lvl);
}

//---------------------------------------------------------------------------

void p6::type_checker::do_nil_node(cdk::nil_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_data_node(cdk::data_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_double_node(cdk::double_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_balanced3_node(cdk::balanced3_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::balanced3_type::create());
}
void p6::type_checker::do_posit3_node(cdk::posit3_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_takum3_node(cdk::takum3_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::takum3_type::create());
}
void p6::type_checker::do_not_node(cdk::not_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->argument()->accept(this, lvl + 2);
  if (!node->argument()->is_typed(cdk::TYPE_BALANCED3))
    throw std::string("balanced3 expression expected for Kleene NOT (~)");
  node->type(cdk::balanced3_type::create());
}
void p6::type_checker::do_and_node(cdk::and_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  if (!node->left()->is_typed(cdk::TYPE_BALANCED3) || !node->right()->is_typed(cdk::TYPE_BALANCED3))
    throw std::string("balanced3 expressions expected for Kleene AND (&&)");
  node->type(cdk::balanced3_type::create());
}
void p6::type_checker::do_or_node(cdk::or_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  if (!node->left()->is_typed(cdk::TYPE_BALANCED3) || !node->right()->is_typed(cdk::TYPE_BALANCED3))
    throw std::string("balanced3 expressions expected for Kleene OR (||)");
  node->type(cdk::balanced3_type::create());
}

//---------------------------------------------------------------------------

void p6::type_checker::do_integer_node(cdk::integer_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(4, cdk::TYPE_INT));
}

void p6::type_checker::do_string_node(cdk::string_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(4, cdk::TYPE_STRING));
}

//---------------------------------------------------------------------------

void p6::type_checker::processUnaryExpression(cdk::unary_operation_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->argument()->accept(this, lvl + 2);
  node->type(node->argument()->type());
}

void p6::type_checker::do_unary_minus_node(cdk::unary_minus_node *const node, int lvl) {
  processUnaryExpression(node, lvl);
}

void p6::type_checker::do_unary_plus_node(cdk::unary_plus_node *const node, int lvl) {
  processUnaryExpression(node, lvl);
}

//---------------------------------------------------------------------------

void p6::type_checker::processBinaryExpression(cdk::binary_operation_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  if (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    node->type(cdk::balanced3_type::create());
  } else if (node->left()->is_typed(cdk::TYPE_TAKUM3) && node->right()->is_typed(cdk::TYPE_TAKUM3)) {
    node->type(cdk::takum3_type::create());
  } else if (node->left()->is_typed(cdk::TYPE_TAKUM3) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    node->type(cdk::takum3_type::create());
  } else if (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->right()->is_typed(cdk::TYPE_TAKUM3)) {
    node->type(cdk::takum3_type::create());
  } else {
    throw std::string("wrong types in binary expression");
  }
}

void p6::type_checker::processComparisonExpression(cdk::binary_operation_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  bool leftNum  = node->left()->is_typed(cdk::TYPE_BALANCED3)  || node->left()->is_typed(cdk::TYPE_TAKUM3);
  bool rightNum = node->right()->is_typed(cdk::TYPE_BALANCED3) || node->right()->is_typed(cdk::TYPE_TAKUM3);
  if (!leftNum || !rightNum)
    throw std::string("numeric expression expected in ordering comparison");
  node->type(cdk::balanced3_type::create());
}

void p6::type_checker::processEqualityExpression(cdk::binary_operation_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  bool bothPtr  = node->left()->is_typed(cdk::TYPE_POINTER)   && node->right()->is_typed(cdk::TYPE_POINTER);
  bool leftNum  = node->left()->is_typed(cdk::TYPE_BALANCED3)  || node->left()->is_typed(cdk::TYPE_TAKUM3);
  bool rightNum = node->right()->is_typed(cdk::TYPE_BALANCED3) || node->right()->is_typed(cdk::TYPE_TAKUM3);
  if (!bothPtr && !(leftNum && rightNum))
    throw std::string("incompatible types in equality expression");
  node->type(cdk::balanced3_type::create());
}

void p6::type_checker::do_add_node(cdk::add_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  if (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    node->type(node->left()->type());
  } else if (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->right()->is_typed(cdk::TYPE_POINTER)) {
    node->type(node->right()->type());
  } else if (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    node->type(cdk::balanced3_type::create());
  } else if (node->left()->is_typed(cdk::TYPE_TAKUM3) && node->right()->is_typed(cdk::TYPE_TAKUM3)) {
    node->type(cdk::takum3_type::create());
  } else if ((node->left()->is_typed(cdk::TYPE_TAKUM3)    && node->right()->is_typed(cdk::TYPE_BALANCED3)) ||
             (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->right()->is_typed(cdk::TYPE_TAKUM3))) {
    node->type(cdk::takum3_type::create());
  } else {
    throw std::string("wrong types in add expression");
  }
}
void p6::type_checker::do_sub_node(cdk::sub_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  if (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_POINTER)) {
    node->type(cdk::balanced3_type::create());
  } else if (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    node->type(node->left()->type());
  } else if (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    node->type(cdk::balanced3_type::create());
  } else if (node->left()->is_typed(cdk::TYPE_TAKUM3) && node->right()->is_typed(cdk::TYPE_TAKUM3)) {
    node->type(cdk::takum3_type::create());
  } else if ((node->left()->is_typed(cdk::TYPE_TAKUM3)    && node->right()->is_typed(cdk::TYPE_BALANCED3)) ||
             (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->right()->is_typed(cdk::TYPE_TAKUM3))) {
    node->type(cdk::takum3_type::create());
  } else {
    throw std::string("wrong types in sub expression");
  }
}
void p6::type_checker::do_mul_node(cdk::mul_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_div_node(cdk::div_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_mod_node(cdk::mod_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_lt_node(cdk::lt_node *const node, int lvl) {
  processComparisonExpression(node, lvl);
}
void p6::type_checker::do_le_node(cdk::le_node *const node, int lvl) {
  processComparisonExpression(node, lvl);
}
void p6::type_checker::do_ge_node(cdk::ge_node *const node, int lvl) {
  processComparisonExpression(node, lvl);
}
void p6::type_checker::do_gt_node(cdk::gt_node *const node, int lvl) {
  processComparisonExpression(node, lvl);
}
void p6::type_checker::do_ne_node(cdk::ne_node *const node, int lvl) {
  processEqualityExpression(node, lvl);
}
void p6::type_checker::do_eq_node(cdk::eq_node *const node, int lvl) {
  processEqualityExpression(node, lvl);
}

//---------------------------------------------------------------------------

void p6::type_checker::do_variable_node(cdk::variable_node *const node, int lvl) {
  ASSERT_UNSPEC;
  const std::string &id = node->name();
  std::shared_ptr<p6::symbol> symbol = _symtab.find(id);

  if (symbol != nullptr) {
    node->type(symbol->type());
  } else {
    throw std::string("undeclared variable '" + id + "'");
  }
}

void p6::type_checker::do_rvalue_node(cdk::rvalue_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->lvalue()->accept(this, lvl);
  node->type(node->lvalue()->type());
}

void p6::type_checker::do_assignment_node(cdk::assignment_node *const node, int lvl) {
  ASSERT_UNSPEC;

  // Visitar lvalue - lança excepção se variável não encontrada (NÃO criar símbolo fallback):
  node->lvalue()->accept(this, lvl);

  // Visitar rvalue:
  node->rvalue()->accept(this, lvl + 2);

  // Resolver UNSPEC (input em contexto de atribuição):
  if (node->rvalue()->is_typed(cdk::TYPE_UNSPEC)) {
    node->rvalue()->type(node->lvalue()->type());
  }

  // Propagar tipo concreto para [void] (stack_alloc ou null) → [T] do lvalue:
  if (node->lvalue()->is_typed(cdk::TYPE_POINTER) && node->rvalue()->is_typed(cdk::TYPE_POINTER)) {
    auto lref = cdk::reference_type::cast(node->lvalue()->type());
    auto rref = cdk::reference_type::cast(node->rvalue()->type());
    if (rref->referenced()->name() == cdk::TYPE_VOID && lref->referenced()->name() != cdk::TYPE_VOID) {
      node->rvalue()->type(node->lvalue()->type());
    }
  }

  // Promoção implícita balanced3 → takum3:
  if (node->lvalue()->is_typed(cdk::TYPE_TAKUM3) && node->rvalue()->is_typed(cdk::TYPE_BALANCED3)) {
    // OK: o postfix_writer emitirá B2T
  } else if (!(node->lvalue()->type() == node->rvalue()->type())) {
    throw std::string("type mismatch in assignment");
  }

  node->type(node->lvalue()->type());
}

//---------------------------------------------------------------------------

void p6::type_checker::do_program_node(p6::program_node *const node, int lvl) {
  // EMPTY
}

void p6::type_checker::do_evaluation_node(p6::evaluation_node *const node, int lvl) {
  node->argument()->accept(this, lvl + 2);
  // Resolver UNSPEC (e.g., input; standalone) → balanced3 por omissão:
  if (node->argument()->is_typed(cdk::TYPE_UNSPEC)) {
    node->argument()->type(cdk::balanced3_type::create());
  }
}

void p6::type_checker::do_print_node(p6::print_node *const node, int lvl) {
  for (size_t i = 0; i < node->arguments()->size(); i++) {
    auto arg = dynamic_cast<cdk::expression_node*>(node->arguments()->node(i));
    arg->accept(this, lvl + 2);
    // Resolver UNSPEC (input em contexto de print) → balanced3:
    if (arg->is_typed(cdk::TYPE_UNSPEC)) {
      arg->type(cdk::balanced3_type::create());
    }
  }
}

//---------------------------------------------------------------------------

//---------------------------------------------------------------------------

void p6::type_checker::do_while_node(p6::while_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
}

//---------------------------------------------------------------------------

void p6::type_checker::do_if_node(p6::if_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
}

void p6::type_checker::do_if_else_node(p6::if_else_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
}

//---------------------------------------------------------------------------
// p6 nodes (Entrega Zero)
//---------------------------------------------------------------------------

void p6::type_checker::do_block_node(p6::block_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_stop_node(p6::stop_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_next_node(p6::next_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_return_node(p6::return_node *const node, int lvl) {
  if (node->retval()) node->retval()->accept(this, lvl + 2);
}
void p6::type_checker::do_input_node(p6::input_node *const node, int lvl) {
  // Obs. B13: preservar se já foi resolvido por contexto pai (e.g., do_variable_declaration_node
  // resolveu input → takum3 ou balanced3), para não sobrescrever com UNSPEC quando o postfix_writer
  // cria um type_checker fresco via ASSERT_SAFE_EXPRESSIONS.
  if (node->type() && !node->is_typed(cdk::TYPE_UNSPEC)) return;
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(0, cdk::TYPE_UNSPEC));
}
void p6::type_checker::do_null_node(p6::null_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::reference_type::create(4, cdk::primitive_type::create(0, cdk::TYPE_VOID)));
}
void p6::type_checker::do_address_of_node(p6::address_of_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->lvalue()->accept(this, lvl + 2);
  node->type(cdk::reference_type::create(4, node->lvalue()->type()));
}
void p6::type_checker::do_sizeof_node(p6::sizeof_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->argument()->accept(this, lvl + 2);
  node->type(cdk::balanced3_type::create());
}
void p6::type_checker::do_stack_alloc_node(p6::stack_alloc_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->argument()->accept(this, lvl + 2);
  if (!node->argument()->is_typed(cdk::TYPE_BALANCED3) && !node->argument()->is_typed(cdk::TYPE_INT))
    throw std::string("integer expression expected in stack allocation");
  node->type(cdk::reference_type::create(4, cdk::primitive_type::create(0, cdk::TYPE_VOID)));
}
void p6::type_checker::do_index_node(p6::index_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->base()->accept(this, lvl + 2);
  if (!node->base()->is_typed(cdk::TYPE_POINTER))
    throw std::string("pointer expression expected in index left-value");
  auto ref = cdk::reference_type::cast(node->base()->type());
  node->index()->accept(this, lvl + 2);
  if (!node->index()->is_typed(cdk::TYPE_BALANCED3) && !node->index()->is_typed(cdk::TYPE_INT))
    throw std::string("integer expression expected in index");
  node->type(ref->referenced());
}
void p6::type_checker::do_function_call_node(p6::function_call_node *const node, int lvl) {
  ASSERT_UNSPEC;
  const std::string &id = node->name();
  auto sym = _symtab.find(id);
  if (!sym)
    throw std::string("undeclared function '" + id + "'");
  if (!sym->isFunction())
    throw std::string("symbol '" + id + "' is not a function");

  auto functype = cdk::functional_type::cast(sym->type());
  size_t nargs = node->arguments() ? node->arguments()->size() : 0;
  if (nargs != functype->input_length())
    throw std::string("wrong number of arguments for '" + id + "'");

  for (size_t i = 0; i < nargs; i++) {
    auto arg = dynamic_cast<cdk::expression_node*>(node->arguments()->node(i));
    arg->accept(this, lvl + 2);
    auto expected = functype->input(i);
    // Promoção implícita balanced3 → takum3:
    if (expected->name() == cdk::TYPE_TAKUM3 && arg->is_typed(cdk::TYPE_BALANCED3)) {
      // OK: postfix_writer emitirá B2T
    }
    // null ([void]) é compatível com qualquer tipo ponteiro:
    else if (expected->name() == cdk::TYPE_POINTER && arg->is_typed(cdk::TYPE_POINTER) &&
             cdk::reference_type::cast(arg->type())->referenced()->name() == cdk::TYPE_VOID) {
      // OK
    } else if (!(expected == arg->type())) {
      throw std::string("wrong type for argument " + std::to_string(i + 1) + " of '" + id + "'");
    }
  }
  node->type(functype->output(0));
}
void p6::type_checker::do_variable_declaration_node(p6::variable_declaration_node * const node, int lvl) {
  if (node->initializer() != nullptr) {
    node->initializer()->accept(this, lvl + 2);

    // Inferência de tipo automático (auto):
    if (node->type() == nullptr) {
      if (!node->initializer()->type() || node->initializer()->is_typed(cdk::TYPE_UNSPEC))
        node->initializer()->type(cdk::balanced3_type::create());
      node->type(node->initializer()->type());
    }
    // Promoção implícita balanced3 → takum3:
    else if (node->is_typed(cdk::TYPE_TAKUM3) && node->initializer()->is_typed(cdk::TYPE_BALANCED3)) {
      // OK: postfix_writer emitirá B2T
    }
    else if (node->is_typed(cdk::TYPE_BALANCED3)) {
      if (!node->initializer()->type() || node->initializer()->is_typed(cdk::TYPE_UNSPEC))
        node->initializer()->type(node->type());
      else if (!node->initializer()->is_typed(cdk::TYPE_BALANCED3))
        throw std::string("wrong type for initializer (int expected)");
    }
    else if (node->is_typed(cdk::TYPE_TAKUM3)) {
      if (!node->initializer()->type() || node->initializer()->is_typed(cdk::TYPE_UNSPEC))
        node->initializer()->type(node->type());
      else if (!node->initializer()->is_typed(cdk::TYPE_TAKUM3))
        throw std::string("wrong type for initializer (real expected)");
    }
    else if (node->is_typed(cdk::TYPE_STRING)) {
      if (!node->initializer()->is_typed(cdk::TYPE_STRING))
        throw std::string("wrong type for initializer (string expected)");
    }
    else if (node->is_typed(cdk::TYPE_POINTER)) {
      if (node->initializer()->is_typed(cdk::TYPE_POINTER)) {
        // Propagar tipo concreto para [void] → [T]:
        auto lref = cdk::reference_type::cast(node->type());
        auto rref = cdk::reference_type::cast(node->initializer()->type());
        if (rref->referenced()->name() == cdk::TYPE_VOID && lref->referenced()->name() != cdk::TYPE_VOID)
          node->initializer()->type(node->type());
      } else if (!node->initializer()->is_typed(cdk::TYPE_INT)) {
        throw std::string("wrong type for initializer (pointer expected)");
      }
    }
  }

  const std::string &id = node->identifier();
  auto symbol = p6::make_symbol(node->qualifier(), node->type(), id,
                                node->initializer() != nullptr, false);
  if (_symtab.insert(id, symbol)) {
    _parent->set_new_symbol(symbol);
  } else {
    _symtab.replace(id, symbol);
    _parent->set_new_symbol(symbol);
  }
}
void p6::type_checker::do_function_definition_node(p6::function_definition_node * const node, int lvl) {
  const std::string &id = node->identifier();
  auto sym = p6::make_symbol(node->qualifier(), node->type(), id, true, true);
  if (_symtab.insert(id, sym)) {
    _parent->set_new_symbol(sym);
  } else {
    _symtab.replace(id, sym);
    _parent->set_new_symbol(sym);
  }
  // NÃO push scope, NÃO visitar args ou block - feito pelo postfix_writer (modelo lazy)
}
void p6::type_checker::do_function_declaration_node(p6::function_declaration_node * const node, int lvl) {
  const std::string &id = node->identifier();
  auto sym = p6::make_symbol(node->qualifier(), node->type(), id, false, true);
  if (_symtab.insert(id, sym)) {
    _parent->set_new_symbol(sym);
  } else {
    auto existing = _symtab.find(id);
    if (existing && !(existing->type() == node->type()))
      throw std::string("'" + id + "': redeclaration with different type");
    // Tipos coincidem: manter existente
  }
}
