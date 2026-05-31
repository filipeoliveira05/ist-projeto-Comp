#include <string>
#include <sstream>
#include "targets/type_checker.h"
#include "targets/postfix_writer.h"
#include ".auto/all_nodes.h"  // all_nodes.h is automatically generated
#include <cdk/types/balanced3_type.h>
#include <cdk/types/takum3_type.h>
#include <cdk/types/reference_type.h>
#include <cdk/types/functional_type.h>
// must come after other #includes (defines tPUBLIC, tEXTERN, tFORWARD, etc.)
#include "p6_parser.tab.h"

//---------------------------------------------------------------------------

void p6::postfix_writer::do_nil_node(cdk::nil_node * const node, int lvl) {
  // EMPTY
}
void p6::postfix_writer::do_data_node(cdk::data_node * const node, int lvl) {
  // EMPTY
}
void p6::postfix_writer::do_double_node(cdk::double_node * const node, int lvl) {
  // EMPTY
}
void p6::postfix_writer::do_balanced3_node(cdk::balanced3_node * const node, int lvl) {
  if (_inFunctionBody || _inFunctionArgs)
    _pf.BALANCED3(node->value());  // push 8-byte balanced3 literal (TEXT)
  else
    _pf.SBALANCED3(node->value()); // emit raw balanced3 value (DATA)
}
void p6::postfix_writer::do_posit3_node(cdk::posit3_node * const node, int lvl) {
  // EMPTY
}
void p6::postfix_writer::do_takum3_node(cdk::takum3_node * const node, int lvl) {
  if (_inFunctionBody || _inFunctionArgs)
    _pf.TAKUM3(node->value());  // push 16-byte takum3 literal (TEXT)
  else
    _pf.STAKUM3(node->value()); // emit raw takum3 value (DATA)
}
void p6::postfix_writer::do_not_node(cdk::not_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl);
  _pf.KNOT();
}
void p6::postfix_writer::do_and_node(cdk::and_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  int lbl_sc = ++_lbl, lbl_end = ++_lbl;
  node->left()->accept(this, lvl);   // push 8-byte balanced3
  _pf.DUP64();                        // [L8, L8]
  _pf.B2I();                          // [L8, L_i32]
  _pf.INT(0);                         // [L8, L_i32, 0]
  _pf.JLT(mklbl(lbl_sc));            // se L_i32 < 0 (False): short-circuit; stack: [L8]
  node->right()->accept(this, lvl);  // [L8, R8] (só se não saltou)
  _pf.KAND();                         // [min(L8,R8)]
  _pf.JMP(mklbl(lbl_end));
  _pf.LABEL(mklbl(lbl_sc));          // short-circuit: resultado é left (False)
  _pf.LABEL(mklbl(lbl_end));
}
void p6::postfix_writer::do_or_node(cdk::or_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  int lbl_sc = ++_lbl, lbl_end = ++_lbl;
  node->left()->accept(this, lvl);   // push 8-byte balanced3
  _pf.DUP64();                        // [L8, L8]
  _pf.B2I();                          // [L8, L_i32]
  _pf.INT(0);                         // [L8, L_i32, 0]
  _pf.JGT(mklbl(lbl_sc));            // se L_i32 > 0 (True): short-circuit; stack: [L8]
  node->right()->accept(this, lvl);  // [L8, R8]
  _pf.KOR();                          // [max(L8,R8)]
  _pf.JMP(mklbl(lbl_end));
  _pf.LABEL(mklbl(lbl_sc));          // short-circuit: resultado é left (True)
  _pf.LABEL(mklbl(lbl_end));
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_sequence_node(cdk::sequence_node * const node, int lvl) {
  for (size_t i = 0; i < node->size(); i++) {
    node->node(i)->accept(this, lvl);
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_integer_node(cdk::integer_node * const node, int lvl) {
  _pf.INT(node->value()); // push an integer
}

void p6::postfix_writer::do_string_node(cdk::string_node * const node, int lvl) {
  int lbl1;

  /* generate the string */
  _pf.RODATA(); // strings are DATA readonly
  _pf.ALIGN(); // make sure we are aligned
  _pf.LABEL(mklbl(lbl1 = ++_lbl)); // give the string a name
  _pf.SSTRING(node->value()); // output string characters

  /* leave the address on the stack */
  _pf.TEXT(); // return to the TEXT segment
  _pf.ADDR(mklbl(lbl1)); // the string to be printed
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_unary_minus_node(cdk::unary_minus_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl + 2); // determine the value
  if (node->is_typed(cdk::TYPE_BALANCED3))
    _pf.BNEG();
  else if (node->is_typed(cdk::TYPE_TAKUM3))
    _pf.TNEG();
  else
    _pf.NEG();  // binary int32 (raramente usado em P6)
}

void p6::postfix_writer::do_unary_plus_node(cdk::unary_plus_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl); // determine the value
}

//---------------------------------------------------------------------------

// Helper: tamanho do tipo apontado (para aritmética de ponteiros).
// Ponteiro para void → 1 (incrementa/decrementa em uma unidade de byte).
static int ptr_elem_size(cdk::typed_node *const ptr_node) {
  auto ref = cdk::reference_type::cast(ptr_node->type());
  if (ref->referenced()->name() == cdk::TYPE_VOID) return 1;
  return (int)ref->referenced()->size();
}

// Helper para chamadas às funções RTS de comparação (balanced3_XX ou takum3_XX):
static void emit_cmp(cdk::binary_operation_node *const node, const std::string &op,
                     p6::postfix_writer *const writer, cdk::basic_postfix_emitter &pf, int lvl) {
  bool wide = node->left()->is_typed(cdk::TYPE_TAKUM3) || node->right()->is_typed(cdk::TYPE_TAKUM3);
  std::string prefix = wide ? "takum3_" : "balanced3_";
  int arg_size = wide ? 16 : 8;

  node->right()->accept(writer, lvl + 2);
  if (wide && node->right()->is_typed(cdk::TYPE_BALANCED3)) pf.B2T();
  node->left()->accept(writer, lvl + 2);
  if (wide && node->left()->is_typed(cdk::TYPE_BALANCED3)) pf.B2T();
  pf.CALL(prefix + op);
  pf.TRASH(arg_size * 2);   // 16 para balanced3 (2×8) ou 32 para takum3 (2×16)
  pf.LDFVAL64I();            // resultado balanced3 via registo de retorno 64-bit
}

static std::string cmp_func(cdk::binary_operation_node *const node, const std::string &op) {
  bool wide = node->left()->is_typed(cdk::TYPE_TAKUM3) || node->right()->is_typed(cdk::TYPE_TAKUM3);
  return (wide ? "takum3_" : "balanced3_") + op;
}

void p6::postfix_writer::do_add_node(cdk::add_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (node->is_typed(cdk::TYPE_POINTER)) {
    // Aritmética de ponteiros: ptr + balanced3 ou balanced3 + ptr
    if (node->left()->is_typed(cdk::TYPE_POINTER)) {
      node->left()->accept(this, lvl + 2);           // ptr (4B)
      node->right()->accept(this, lvl + 2);          // balanced3 (8B)
      _pf.B2I();                                     // → int32 (4B)
      _pf.INT(ptr_elem_size(node->left()));
      _pf.MUL();                                     // offset em bytes (4B)
      _pf.ADD();                                     // ptr + offset (4B)
    } else {
      node->right()->accept(this, lvl + 2);          // ptr (4B)
      node->left()->accept(this, lvl + 2);           // balanced3 (8B)
      _pf.B2I();                                     // → int32 (4B)
      _pf.INT(ptr_elem_size(node->right()));
      _pf.MUL();                                     // offset em bytes (4B)
      _pf.ADD();                                     // ptr + offset (4B)
    }
    return;
  }

  node->left()->accept(this, lvl + 2);
  if (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->is_typed(cdk::TYPE_TAKUM3)) _pf.B2T();
  node->right()->accept(this, lvl + 2);
  if (node->right()->is_typed(cdk::TYPE_BALANCED3) && node->is_typed(cdk::TYPE_TAKUM3)) _pf.B2T();
  if (node->is_typed(cdk::TYPE_BALANCED3))      _pf.BADD();
  else if (node->is_typed(cdk::TYPE_TAKUM3))    _pf.TADD();
  else                                           _pf.ADD();
}
void p6::postfix_writer::do_sub_node(cdk::sub_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_POINTER)) {
    // ptr - ptr → balanced3 (número de elementos entre eles)
    int elem = ptr_elem_size(node->left());
    node->left()->accept(this, lvl + 2);   // left ptr (4B)
    node->right()->accept(this, lvl + 2);  // right ptr (4B)
    _pf.SUB();                              // diferença em bytes (int32, 4B)
    _pf.INT(elem);
    _pf.DIV();                              // número de elementos (int32, 4B)
    _pf.I2B();                              // → balanced3 (8B)
    return;
  }

  if (node->is_typed(cdk::TYPE_POINTER)) {
    // ptr - balanced3 → ptr
    node->left()->accept(this, lvl + 2);           // ptr (4B)
    node->right()->accept(this, lvl + 2);          // balanced3 (8B)
    _pf.B2I();                                     // → int32 (4B)
    _pf.INT(ptr_elem_size(node->left()));
    _pf.MUL();                                     // offset em bytes (4B)
    _pf.SUB();                                     // ptr - offset (4B)
    return;
  }

  node->left()->accept(this, lvl + 2);
  if (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->is_typed(cdk::TYPE_TAKUM3)) _pf.B2T();
  node->right()->accept(this, lvl + 2);
  if (node->right()->is_typed(cdk::TYPE_BALANCED3) && node->is_typed(cdk::TYPE_TAKUM3)) _pf.B2T();
  if (node->is_typed(cdk::TYPE_BALANCED3))      _pf.BSUB();
  else if (node->is_typed(cdk::TYPE_TAKUM3))    _pf.TSUB();
  else                                           _pf.SUB();
}
void p6::postfix_writer::do_mul_node(cdk::mul_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl + 2);
  if (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->is_typed(cdk::TYPE_TAKUM3)) _pf.B2T();
  node->right()->accept(this, lvl + 2);
  if (node->right()->is_typed(cdk::TYPE_BALANCED3) && node->is_typed(cdk::TYPE_TAKUM3)) _pf.B2T();
  if (node->is_typed(cdk::TYPE_BALANCED3))      _pf.BMUL();
  else if (node->is_typed(cdk::TYPE_TAKUM3))    _pf.TMUL();
  else                                           _pf.MUL();
}
void p6::postfix_writer::do_div_node(cdk::div_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl + 2);
  if (node->left()->is_typed(cdk::TYPE_BALANCED3) && node->is_typed(cdk::TYPE_TAKUM3)) _pf.B2T();
  node->right()->accept(this, lvl + 2);
  if (node->right()->is_typed(cdk::TYPE_BALANCED3) && node->is_typed(cdk::TYPE_TAKUM3)) _pf.B2T();
  if (node->is_typed(cdk::TYPE_BALANCED3))      _pf.BDIV();
  else if (node->is_typed(cdk::TYPE_TAKUM3))    _pf.TDIV();
  else                                           _pf.DIV();
}
void p6::postfix_writer::do_mod_node(cdk::mod_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  if (node->is_typed(cdk::TYPE_BALANCED3))      _pf.BMOD();
  else                                           _pf.MOD();
}
void p6::postfix_writer::do_lt_node(cdk::lt_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  _functions_to_declare.insert(cmp_func(node, "lt"));
  emit_cmp(node, "lt", this, _pf, lvl);
}
void p6::postfix_writer::do_le_node(cdk::le_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  _functions_to_declare.insert(cmp_func(node, "le"));
  emit_cmp(node, "le", this, _pf, lvl);
}
void p6::postfix_writer::do_ge_node(cdk::ge_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  _functions_to_declare.insert(cmp_func(node, "ge"));
  emit_cmp(node, "ge", this, _pf, lvl);
}
void p6::postfix_writer::do_gt_node(cdk::gt_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  _functions_to_declare.insert(cmp_func(node, "gt"));
  emit_cmp(node, "gt", this, _pf, lvl);
}
void p6::postfix_writer::do_ne_node(cdk::ne_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (node->left()->is_typed(cdk::TYPE_POINTER)) {
    _functions_to_declare.insert("balanced3_ne");
    node->right()->accept(this, lvl + 2);  // right ptr (4B)
    _pf.I2B();                              // → balanced3 (8B)
    node->left()->accept(this, lvl + 2);   // left ptr (4B)
    _pf.I2B();                              // → balanced3 (8B)
    _pf.CALL("balanced3_ne");
    _pf.TRASH(16);
    _pf.LDFVAL64I();
  } else {
    _functions_to_declare.insert(cmp_func(node, "ne"));
    emit_cmp(node, "ne", this, _pf, lvl);
  }
}
void p6::postfix_writer::do_eq_node(cdk::eq_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (node->left()->is_typed(cdk::TYPE_POINTER)) {
    _functions_to_declare.insert("balanced3_eq");
    node->right()->accept(this, lvl + 2);  // right ptr (4B)
    _pf.I2B();                              // → balanced3 (8B)
    node->left()->accept(this, lvl + 2);   // left ptr (4B)
    _pf.I2B();                              // → balanced3 (8B)
    _pf.CALL("balanced3_eq");
    _pf.TRASH(16);
    _pf.LDFVAL64I();
  } else {
    _functions_to_declare.insert(cmp_func(node, "eq"));
    emit_cmp(node, "eq", this, _pf, lvl);
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_variable_node(cdk::variable_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  const std::string &name = node->name();
  auto symbol = _symtab.find(name);
  if (symbol->global()) {
    // Variável global ou extern: usar ADDR(name)
    if (symbol->qualifier() == tEXTERN) {
      if (_functions_to_declare.find(name) == _functions_to_declare.end()) {
        _functions_to_declare.insert(name);
      }
    }
    _pf.ADDR(name);
  } else {
    // Variável local (argumento ou local no frame): usar LOCAL(offset)
    _pf.LOCAL(symbol->offset());
  }
}

void p6::postfix_writer::do_rvalue_node(cdk::rvalue_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->lvalue()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_BALANCED3))
    _pf.LDBALANCED3();
  else if (node->is_typed(cdk::TYPE_TAKUM3))
    _pf.LDTAKUM3();
  else
    _pf.LDINT();  // string, pointer, binary int32
}

void p6::postfix_writer::do_assignment_node(cdk::assignment_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->rvalue()->accept(this, lvl + 2);
  // B2T implícita se o rvalue é balanced3 mas a atribuição (lvalue) é takum3:
  if (node->is_typed(cdk::TYPE_TAKUM3) && node->rvalue()->is_typed(cdk::TYPE_BALANCED3))
    _pf.B2T();
  // DUP para manter o valor na pilha como resultado da expressão de atribuição:
  if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.DUP64();
  } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.DUP128();
  } else {
    _pf.DUP32();   // string, pointer, binary int32
  }
  node->lvalue()->accept(this, lvl);  // endereço do lvalue
  if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.STBALANCED3();
  } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.STTAKUM3();
  } else {
    _pf.STINT();   // string, pointer, binary int32
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_program_node(p6::program_node * const node, int lvl) {
  // The program node acts as the main function. P6 programs must start
  // in _main (mandated by RTS). The implicit return type is binary int
  // (cdk::TYPE_INT, 32 bits) - not balanced3 - since _main returns to the OS.

  _currentBodyRetLabel = mklbl(++_lbl);

  _pf.TEXT();
  _pf.ALIGN();
  _pf.GLOBAL("_main", _pf.FUNC());
  _pf.LABEL("_main");

  // Pré-calcular o tamanho das variáveis locais com frame_size_calculator:
  frame_size_calculator lsc(_compiler, _symtab);
  node->accept(&lsc, lvl);
  _pf.ENTER(lsc.localsize());

  // Criar símbolo temporário para _main (para do_return_node saber o tipo de retorno):
  _function = p6::make_symbol(0, node->type(), "_main", true, true);

  _offset = 0;          // offset das variáveis locais (começa em 0, decrementa)
  _inFunctionBody = true;
  node->block()->accept(this, lvl + 4);
  _inFunctionBody = false;
  _function = nullptr;

  // Retorno implícito com exit code 0:
  _pf.INT(0);
  _pf.STFVAL32I();

  _pf.LABEL(_currentBodyRetLabel);
  _pf.LEAVE();
  _pf.RET();

  // Declarar todas as funções RTS e extern usadas no programa (Obs. B15):
  for (const auto &name : _functions_to_declare) {
    _pf.EXTERN(name);
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_evaluation_node(p6::evaluation_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl);
  // Descartar o valor produzido pela expressão (cleanup da pilha):
  if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.TRASH(8);
  } else if (node->argument()->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.TRASH(16);
  } else if (node->argument()->type() != nullptr && !node->argument()->is_typed(cdk::TYPE_VOID)) {
    _pf.TRASH(4);  // string, pointer, binary int32
  }
  // void: nada a descartar
}

void p6::postfix_writer::do_print_node(p6::print_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  for (size_t i = 0; i < node->arguments()->size(); i++) {
    auto arg_node = dynamic_cast<cdk::expression_node*>(node->arguments()->node(i));
    arg_node->accept(this, lvl);
    if (arg_node->is_typed(cdk::TYPE_BALANCED3)) {
      _functions_to_declare.insert("balanced3_print");
      _pf.CALL("balanced3_print");
      _pf.TRASH(8);
    } else if (arg_node->is_typed(cdk::TYPE_TAKUM3)) {
      _functions_to_declare.insert("takum3_print");
      _pf.CALL("takum3_print");
      _pf.TRASH(16);
    } else if (arg_node->is_typed(cdk::TYPE_STRING)) {
      _functions_to_declare.insert("prints");
      _pf.CALL("prints");
      _pf.TRASH(4);
    } else {
      // fallback para int32 (raramente usado em P6):
      _functions_to_declare.insert("printi");
      _pf.CALL("printi");
      _pf.TRASH(4);
    }
  }
  if (node->newline()) {
    _functions_to_declare.insert("println");
    _pf.CALL("println");
  }
}

//---------------------------------------------------------------------------

//---------------------------------------------------------------------------

void p6::postfix_writer::do_while_node(p6::while_node * const node, int lvl) {
  int lbl_test = ++_lbl, lbl_end = ++_lbl;
  _loopLabels.push_back({lbl_test, lbl_end});

  _pf.LABEL(mklbl(lbl_test));
  node->condition()->accept(this, lvl);
  _pf.B2I();
  _pf.INT(0);
  _pf.JLE(mklbl(lbl_end));      // sair se condição <= 0 (False ou Unknown em Kleene)

  node->block()->accept(this, lvl + 4);
  _pf.JMP(mklbl(lbl_test));     // voltar ao teste

  _pf.LABEL(mklbl(lbl_end));
  _loopLabels.pop_back();
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_if_node(p6::if_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  int lbl_end = ++_lbl;
  node->condition()->accept(this, lvl + 4);
  _pf.B2I();                          // converte balanced3 (8B) → int32 (4B)
  _pf.INT(0);
  _pf.JLE(mklbl(lbl_end));            // sair se condição <= 0 (False ou Unknown)
  node->block()->accept(this, lvl + 4);
  _pf.LABEL(mklbl(lbl_end));
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_if_else_node(p6::if_else_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  int lbl_else = ++_lbl, lbl_end = ++_lbl;
  node->condition()->accept(this, lvl + 4);
  _pf.B2I();
  _pf.INT(0);
  _pf.JLE(mklbl(lbl_else));           // sair para else se condição <= 0
  node->thenblock()->accept(this, lvl + 4);
  _pf.JMP(mklbl(lbl_end));
  _pf.LABEL(mklbl(lbl_else));
  node->elseblock()->accept(this, lvl + 4);
  _pf.LABEL(mklbl(lbl_end));
}

//---------------------------------------------------------------------------
// p6 nodes (Entrega Zero)
//---------------------------------------------------------------------------

void p6::postfix_writer::do_block_node(p6::block_node * const node, int lvl) {
  _symtab.push();
  if (node->declarations()) node->declarations()->accept(this, lvl + 2);
  if (node->instructions()) node->instructions()->accept(this, lvl + 2);
  _symtab.pop();
}
void p6::postfix_writer::do_stop_node(p6::stop_node * const node, int lvl) {
  // stop N: saltar para o end_label do N-ésimo loop envolvente (second = end_label)
  int idx = (int)_loopLabels.size() - node->level();
  _pf.JMP(mklbl(_loopLabels[idx].second));
}
void p6::postfix_writer::do_next_node(p6::next_node * const node, int lvl) {
  // next N: saltar para o test_label do N-ésimo loop envolvente (first = test_label)
  int idx = (int)_loopLabels.size() - node->level();
  _pf.JMP(mklbl(_loopLabels[idx].first));
}
void p6::postfix_writer::do_return_node(p6::return_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (node->retval()) {
    node->retval()->accept(this, lvl + 2);  // avaliar UMA VEZ
    auto functype = cdk::functional_type::cast(_function->type());
    auto rettype = functype->output(0);
    // B2T implícita se retval é balanced3 mas o retorno esperado é takum3:
    if (rettype->name() == cdk::TYPE_TAKUM3 && node->retval()->is_typed(cdk::TYPE_BALANCED3))
      _pf.B2T();
    if (rettype->name() == cdk::TYPE_INT && node->retval()->is_typed(cdk::TYPE_BALANCED3))
      _pf.B2I();
    if (rettype->name() == cdk::TYPE_BALANCED3) {
      _pf.STFVAL64I();
    } else if (rettype->name() == cdk::TYPE_TAKUM3) {
      // Convenção sret: hidden ptr está em [EBP+8].
      // LOCAL(8) empurra EBP+8 (endereço do slot), LDINT desreferencia para
      // obter o ponteiro real para o buffer de resultado no caller.
      _pf.LOCAL(8);
      _pf.LDINT();
      _pf.STTAKUM3();
    } else if (rettype->name() == cdk::TYPE_INT || rettype->name() == cdk::TYPE_POINTER ||
               rettype->name() == cdk::TYPE_STRING) {
      _pf.STFVAL32I();
    }
    // void: nada
  }
  _pf.JMP(_currentBodyRetLabel);
}
void p6::postfix_writer::do_input_node(p6::input_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _functions_to_declare.insert("balanced3_read");
    _pf.CALL("balanced3_read");
    _pf.LDFVAL64I();  // resultado via registo de retorno 64-bit
  } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
    // takum3_read(takum3_t *result): convenção sret
    _functions_to_declare.insert("takum3_read");
    _offset -= 16;   // reservar 16 bytes para o resultado no frame
    int tmp = _offset;
    _pf.LOCAL(tmp);  // push ponteiro para o espaço reservado
    _pf.CALL("takum3_read");
    _pf.TRASH(4);    // limpar o argumento ponteiro
    _pf.LOCAL(tmp);  // recarregar o endereço
    _pf.LDTAKUM3();  // carregar os 16 bytes
  }
}
void p6::postfix_writer::do_null_node(p6::null_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (_inFunctionBody || _inFunctionArgs)
    _pf.INT(0);   // ponteiro nulo = endereço 0 (4 bytes, TEXT)
  else
    _pf.SINT(0);  // ponteiro nulo em DATA segment
}
void p6::postfix_writer::do_address_of_node(p6::address_of_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  // do_variable_node já deixa o endereço na pilha (ADDR ou LOCAL).
  // Para address_of, apenas propagar - não fazer LDINT.
  node->lvalue()->accept(this, lvl);
}
void p6::postfix_writer::do_sizeof_node(p6::sizeof_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  // sizeof NÃO avalia a expressão - usa apenas o tipo resolvido pelo type_checker.
  _pf.BALANCED3(cdk::balanced3_type::value_type((long long)node->argument()->type()->size()));
}
void p6::postfix_writer::do_stack_alloc_node(p6::stack_alloc_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl);  // N (número de elementos), tipo balanced3 (8B)
  _pf.B2I();                             // converter balanced3 → int32 (necessário para ALLOC)
  // Calcular tamanho de cada elemento (pode ter sido propagado em do_assignment_node):
  auto ref_type = cdk::reference_type::cast(node->type());
  if (ref_type && ref_type->referenced()) {
    size_t elem_size = ref_type->referenced()->size();
    if (elem_size == 0) elem_size = 1;  // salvaguarda: [void]* → 1 byte/elem
    if (elem_size > 1) {
      _pf.INT((int)elem_size);
      _pf.MUL();
    }
  }
  _pf.ALLOC();
  _pf.SP();
}
void p6::postfix_writer::do_index_node(p6::index_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  auto elem_type = cdk::reference_type::cast(node->base()->type())->referenced();
  size_t elem_size = elem_type->size();
  if (elem_size == 0) elem_size = 1;   // [void]* → aritmética em bytes
  node->base()->accept(this, lvl);     // endereço base (4 bytes - ponteiro)
  node->index()->accept(this, lvl);    // índice (balanced3, 8 bytes)
  _pf.B2I();                           // converte balanced3 → int32 (obrigatório pelo manual)
  _pf.INT((int)elem_size);             // tamanho do elemento em bytes
  _pf.MUL();                           // índice * elem_size (int32)
  _pf.ADD();                           // base + deslocamento (aritmética de ponteiros 32-bit)
}
void p6::postfix_writer::do_function_call_node(p6::function_call_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  size_t argsSize = 0;

  // Para funções que retornam takum3: reservar resultado no frame do caller (sret).
  int result_offset = 0;
  bool returns_takum3 = node->is_typed(cdk::TYPE_TAKUM3);
  if (returns_takum3) {
    _offset -= 16;
    result_offset = _offset;
  }

  // Emitir argumentos da direita para a esquerda (convenção cdecl):
  if (node->arguments()) {
    auto sym = _symtab.find(node->name());
    auto functype = sym ? cdk::functional_type::cast(sym->type()) : nullptr;
    for (int ax = (int)node->arguments()->size() - 1; ax >= 0; ax--) {
      auto arg = dynamic_cast<cdk::expression_node*>(node->arguments()->node(ax));
      arg->accept(this, lvl + 2);
      // B2T implícita se o arg é balanced3 mas o param esperado é takum3:
      if (functype) {
        auto expected = functype->input(ax);
        if (expected->name() == cdk::TYPE_TAKUM3 && arg->is_typed(cdk::TYPE_BALANCED3))
          _pf.B2T();
        argsSize += expected->size();
      } else {
        argsSize += arg->type()->size();
      }
    }
  }

  // Para funções sret: empurrar hidden ptr como último argumento:
  if (returns_takum3) {
    _pf.LOCAL(result_offset);
    argsSize += 4;
  }

  // Registar como extern se necessário:
  auto callee = _symtab.find(node->name());
  if (!callee || callee->qualifier() == tFORWARD || callee->qualifier() == tEXTERN)
    _functions_to_declare.insert(node->name());

  _pf.CALL(node->name());
  if (argsSize != 0) _pf.TRASH((int)argsSize);

  // Carregar valor de retorno:
  if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.LDFVAL64I();
  } else if (returns_takum3) {
    _pf.LOCAL(result_offset);
    _pf.LDTAKUM3();
  } else if (node->is_typed(cdk::TYPE_INT) || node->is_typed(cdk::TYPE_STRING) ||
             node->is_typed(cdk::TYPE_POINTER)) {
    _pf.LDFVAL32I();
  }
  // void: nada
}
void p6::postfix_writer::do_variable_declaration_node(p6::variable_declaration_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  const std::string &id = node->identifier();
  int typesize = node->type()->size();
  int offset = 0;

  if (_inFunctionBody) {
    // Variável local: alocar espaço no frame (ENTER já reservou o espaço)
    _offset -= typesize;
    offset = _offset;
  } else if (_inFunctionArgs) {
    // Argumento formal: offset positivo
    offset = _offset;
    _offset += typesize;
  }
  // else: global - offset = 0

  // Registar o offset no símbolo (para do_variable_node saber usar LOCAL vs ADDR):
  auto symbol = new_symbol();
  if (symbol) {
    symbol->set_offset(offset);
    reset_new_symbol();
  }

  if (_inFunctionBody) {
    // Local com initializer: avaliar e guardar
    if (node->initializer() && symbol) {
      node->initializer()->accept(this, lvl);
      // B2T implícita se o initializer é balanced3 mas a variável é takum3:
      if (node->is_typed(cdk::TYPE_TAKUM3) && node->initializer()->is_typed(cdk::TYPE_BALANCED3))
        _pf.B2T();
      _pf.LOCAL(symbol->offset());
      if (node->is_typed(cdk::TYPE_BALANCED3))
        _pf.STBALANCED3();
      else if (node->is_typed(cdk::TYPE_TAKUM3))
        _pf.STTAKUM3();
      else
        _pf.STINT();   // string, pointer, binary int32
    }
  } else if (!_inFunctionArgs) {
    // Global: emitir em DATA/BSS
    if (!node->initializer()) {
      // Sem inicializador: reservar espaço em BSS
      _pf.BSS();
      _pf.ALIGN();
      if (node->qualifier() == tPUBLIC) _pf.GLOBAL(id, _pf.OBJ());
      _pf.LABEL(id);
      _pf.SALLOC(typesize);
    } else {
      // Com inicializador literal
      if (node->is_typed(cdk::TYPE_STRING)) {
        // String: emitir o literal em RODATA, depois o ponteiro em DATA
        int strlbl = ++_lbl;
        _pf.RODATA();
        _pf.ALIGN();
        _pf.LABEL(mklbl(strlbl));
        auto strNode = dynamic_cast<cdk::string_node*>(node->initializer());
        _pf.SSTRING(strNode->value());
        _pf.DATA();
        _pf.ALIGN();
        if (node->qualifier() == tPUBLIC) _pf.GLOBAL(id, _pf.OBJ());
        _pf.LABEL(id);
        _pf.SADDR(mklbl(strlbl));
      } else {
        _pf.DATA();
        _pf.ALIGN();
        if (node->qualifier() == tPUBLIC) _pf.GLOBAL(id, _pf.OBJ());
        _pf.LABEL(id);
        node->initializer()->accept(this, lvl);  // literal é context-aware: emite SBALANCED3/STAKUM3/etc.
      }
    }
  }
  // _inFunctionArgs: apenas registar offset; não emitir código
}
void p6::postfix_writer::do_function_definition_node(p6::function_definition_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  // Uma definição local invalida qualquer EXTERN previamente registado.
  _functions_to_declare.erase(node->identifier());

  _function = new_symbol();
  reset_new_symbol();

  _currentBodyRetLabel = mklbl(++_lbl);

  // Se a função retorna takum3: convenção sret - args começam em +12; senão +8.
  auto functype = cdk::functional_type::cast(node->type());
  bool returns_takum3 = functype->output(0)->name() == cdk::TYPE_TAKUM3;
  _offset = returns_takum3 ? 12 : 8;

  _symtab.push();  // scope para os argumentos formais

  _inFunctionArgs = true;
  if (node->arguments()) {
    for (size_t ix = 0; ix < node->arguments()->size(); ix++)
      node->arguments()->node(ix)->accept(this, 0);
  }
  _inFunctionArgs = false;

  _pf.TEXT();
  _pf.ALIGN();
  if (node->qualifier() == tPUBLIC)
    _pf.GLOBAL(node->identifier(), _pf.FUNC());
  _pf.LABEL(node->identifier());

  // Pré-calcular o tamanho das variáveis locais (frame_size_calculator recursivo):
  frame_size_calculator lsc(_compiler, _symtab);
  node->accept(&lsc, lvl);
  _pf.ENTER(lsc.localsize());

  // Visitar o corpo; offset começa em 0 e decrementa para cada local:
  _offset = 0;
  _inFunctionBody = true;
  node->block()->accept(this, lvl + 4);
  _inFunctionBody = false;

  _pf.LABEL(_currentBodyRetLabel);
  _pf.LEAVE();
  _pf.RET();

  _symtab.pop();  // fechar scope dos argumentos
  _function = nullptr;
}
void p6::postfix_writer::do_function_declaration_node(p6::function_declaration_node * const node, int lvl) {
  // tFORWARD = "definida noutro módulo" → EXTERN, não GLOBAL.
  // tPUBLIC numa declaração sem corpo: tratar igual a forward/extern.
  // ASSERT_SAFE_EXPRESSIONS insere o símbolo no symtab via type checker,
  // garantindo que o símbolo é encontrado quando referenciado mais tarde.
  ASSERT_SAFE_EXPRESSIONS;
  _functions_to_declare.insert(node->identifier());
}
