#include <string>
#include "targets/frame_size_calculator.h"
#include "targets/type_checker.h"
#include "targets/symbol.h"
#include ".auto/all_nodes.h"

p6::frame_size_calculator::~frame_size_calculator() {
  os().flush();
}

// --- CDK nodes (EMPTY — não contêm declarações de variáveis) ---

void p6::frame_size_calculator::do_nil_node(cdk::nil_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_data_node(cdk::data_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_double_node(cdk::double_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_balanced3_node(cdk::balanced3_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_posit3_node(cdk::posit3_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_takum3_node(cdk::takum3_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_integer_node(cdk::integer_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_string_node(cdk::string_node *const node, int lvl) { /* EMPTY */ }

// --- P6 nodes (EMPTY) ---
void p6::frame_size_calculator::do_address_of_node(p6::address_of_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_null_node(p6::null_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_sizeof_node(p6::sizeof_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_stack_alloc_node(p6::stack_alloc_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_index_node(p6::index_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_stop_node(p6::stop_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_next_node(p6::next_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_print_node(p6::print_node *const node, int lvl) {
  if (node->arguments()) node->arguments()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_function_declaration_node(p6::function_declaration_node *const node, int lvl) { /* EMPTY */ }

void p6::frame_size_calculator::do_evaluation_node(p6::evaluation_node *const node, int lvl) {
  node->argument()->accept(this, lvl + 2);
}


void p6::frame_size_calculator::do_not_node(cdk::not_node *const node, int lvl) {
  node->argument()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_and_node(cdk::and_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_or_node(cdk::or_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_add_node(cdk::add_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_sub_node(cdk::sub_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_mul_node(cdk::mul_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_div_node(cdk::div_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_mod_node(cdk::mod_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_lt_node(cdk::lt_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_le_node(cdk::le_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_ge_node(cdk::ge_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_gt_node(cdk::gt_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_eq_node(cdk::eq_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_ne_node(cdk::ne_node *const node, int lvl) {
  node->left()->accept(this, lvl + 2); node->right()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_unary_minus_node(cdk::unary_minus_node *const node, int lvl) {
  node->argument()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_unary_plus_node(cdk::unary_plus_node *const node, int lvl) {
  node->argument()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_assignment_node(cdk::assignment_node *const node, int lvl) {
  node->rvalue()->accept(this, lvl + 2);
}
void p6::frame_size_calculator::do_rvalue_node(cdk::rvalue_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_variable_node(cdk::variable_node *const node, int lvl) { /* EMPTY */ }
void p6::frame_size_calculator::do_function_call_node(p6::function_call_node *const node, int lvl) {
  // Evitar node->is_typed(...) aqui (pode fazer dereference de type()==nullptr).
  // Se conseguirmos resolver a assinatura no _symtab e o retorno for takum3,
  // reservamos o scratch sret; caso contrário usamos fallback conservador.
  bool returns_takum3 = false;
  auto sym = _symtab.find(node->name());
  if (sym && sym->isFunction()) {
    auto ftype = cdk::functional_type::cast(sym->type());
    if (ftype && ftype->output_length() == 1 && ftype->output(0)->name() == cdk::TYPE_TAKUM3)
      returns_takum3 = true;
  } else {
    // Chamada ainda não resolvida no pre-pass: reservar por segurança.
    returns_takum3 = true;
  }

  if (returns_takum3) _localsize += 16;
  // Visitar argumentos para encontrar chamadas aninhadas com resultado takum3:
  if (node->arguments()) node->arguments()->accept(this, lvl + 2);
}

void p6::frame_size_calculator::do_input_node(p6::input_node *const node, int lvl) {
  // Obs. B13 (lazy model): ao tempo do FSC, o tipo do input_node ainda não foi resolvido
  // (nullptr ou TYPE_UNSPEC) porque o type_checker corre lazily via ASSERT_SAFE_EXPRESSIONS
  // no postfix_writer, APÓS o FSC ter corrido.
  // Reservar 16 bytes de forma conservadora para todos os casos não-resolvidos e takum3:
  if (!node->type() || node->is_typed(cdk::TYPE_UNSPEC) || node->is_typed(cdk::TYPE_TAKUM3))
    _localsize += 16;
}

void p6::frame_size_calculator::do_return_node(p6::return_node *const node, int lvl) {
  // Visitar o retval para encontrar calls com resultado takum3:
  if (node->retval()) node->retval()->accept(this, lvl + 2);
}

// --- Métodos que precisam de recursão ---

void p6::frame_size_calculator::do_sequence_node(cdk::sequence_node *const node, int lvl) {
  for (size_t i = 0; i < node->size(); i++) {
    cdk::basic_node *n = node->node(i);
    if (n == nullptr) break;
    n->accept(this, lvl + 2);
  }
}

void p6::frame_size_calculator::do_block_node(p6::block_node *const node, int lvl) {
  if (node->declarations()) node->declarations()->accept(this, lvl + 2);
  if (node->instructions()) node->instructions()->accept(this, lvl + 2);
}

void p6::frame_size_calculator::do_variable_declaration_node(p6::variable_declaration_node *const node, int lvl) {
  // Somar o tamanho de cada variável local ao total do frame.
  if (node->type()) {
    _localsize += node->type()->size();
  } else {
    // "auto" ainda pode não estar inferido neste pre-pass (modelo lazy).
    // Reservar de forma conservadora evita crash e under-allocation.
    _localsize += 16;
  }
  // Obs. B13: visitar o initializer para detectar input_nodes ou function_call_nodes
  // que necessitam de espaço scratch extra (e.g., takum3_read via sret).
  if (node->initializer()) node->initializer()->accept(this, lvl + 2);
}

void p6::frame_size_calculator::do_if_node(p6::if_node *const node, int lvl) {
  node->block()->accept(this, lvl + 2);
}

void p6::frame_size_calculator::do_if_else_node(p6::if_else_node *const node, int lvl) {
  node->thenblock()->accept(this, lvl + 2);
  if (node->elseblock()) node->elseblock()->accept(this, lvl + 2);
}

void p6::frame_size_calculator::do_while_node(p6::while_node *const node, int lvl) {
  node->block()->accept(this, lvl + 2);
}

void p6::frame_size_calculator::do_function_definition_node(p6::function_definition_node *const node, int lvl) {
  // Visitar o bloco da função para contar as suas variáveis locais.
  // (Em P6 não há funções aninhadas — esta implementação trata do caso normal.)
  node->block()->accept(this, lvl + 2);
}

void p6::frame_size_calculator::do_program_node(p6::program_node *const node, int lvl) {
  // _main usa function_definition_node com block(), igual a qualquer outra função.
  node->block()->accept(this, lvl + 2);
}
