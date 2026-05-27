%{
//-- don't change *any* of these: if you do, you'll break the compiler.
#include <algorithm>
#include <memory>
#include <cstring>
#include <cdk/compiler.h>
#include <cdk/types/types.h>
#include ".auto/all_nodes.h"
#define LINE                         compiler->scanner()->lineno()
#define yylex()                      compiler->scanner()->scan()
#define yyerror(compiler, s)         compiler->scanner()->error(s)
//-- don't change *any* of these --- END!
#define EMPTY (new cdk::sequence_node(LINE))
%}

%parse-param {std::shared_ptr<cdk::compiler> compiler}

%union {
  //--- don't change *any* of these: if you do, you'll break the compiler.
  YYSTYPE() : type(cdk::primitive_type::create(0, cdk::TYPE_VOID)) {}
  ~YYSTYPE() {}
  YYSTYPE(const YYSTYPE &other) { *this = other; }
  YYSTYPE& operator=(const YYSTYPE &other) { type = other.type; return *this; }
  std::shared_ptr<cdk::basic_type> type;
  //-- don't change *any* of these --- END!

  cdk::balanced3_type::value_type  *b;  /* balanced3 integer literal */
  cdk::takum3_type::value_type     *t;  /* takum3 real literal */
  std::string *s;                       /* identifier or string literal */

  cdk::basic_node      *node;
  cdk::sequence_node   *sequence;
  cdk::expression_node *expression;
  cdk::lvalue_node     *lvalue;
  p6::block_node       *block;

  std::vector<std::shared_ptr<cdk::basic_type>> *types;
};

%token tBEGIN tEND tWHILE tIF tELSE tELIF
%token tSTOP tNEXT tRETURN
%token tPRINT tPRINTLN
%token tINPUT tNULL tSIZEOF tAUTO
%token tINT_TYPE tREAL_TYPE tSTRING_TYPE tVOID_TYPE
%token tPUBLIC tEXTERN tFORWARD
%token tAND tOR tARROW tEQ tNE tLE tGE

%token<b> tINTEGER
%token<t> tREAL
%token<s> tSTRING tIDENTIFIER

%type<node>       decl var_decl instruction iffalse program parameter
%type<sequence>   file decls var_decls instructions opt_var_decls opt_instructions
%type<sequence>   expressions opt_expressions parameters opt_parameters
%type<expression> expression
%type<s>          string
%type<lvalue>     lvalue
%type<block>      block
%type<type>       type func_type void_type void_ptr_type ret_type
%type<types>      type_list

%nonassoc tLOWER_THAN_ASSIGN
%nonassoc tIF
%right tELIF
%nonassoc tELSE

%right '='
%left tOR
%left tAND
%left tEQ tNE
%left '<' '>' tLE tGE
%left '+' '-'
%left '*' '/' '%'
%nonassoc '~'
%nonassoc tUNARY '?'
%nonassoc '[' tSIZEOF

%{
//-- The rules below will be included in yyparse, the main parsing function.
%}
%%

file
    : /* empty */        { compiler->ast($$ = EMPTY); }
    | decls              { compiler->ast($$ = $1); }
    | decls program      { compiler->ast($$ = new cdk::sequence_node(LINE, $2, $1)); }
    |       program      { compiler->ast($$ = new cdk::sequence_node(LINE, $1)); }
    ;

program
    : tBEGIN opt_var_decls opt_instructions tEND
      { $$ = new p6::program_node(LINE, new p6::block_node(LINE, $2, $3)); }
    ;

/* ------------------------------------------------------------------ */
/* Declarações                                                          */
/* ------------------------------------------------------------------ */

decl
    : type tIDENTIFIER ';'
      { $$ = new p6::variable_declaration_node(LINE, 0, $1, *$2, nullptr); delete $2; }
    | type tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, 0, $1, *$2, $4); delete $2; }
    | tPUBLIC type tIDENTIFIER ';'
      { $$ = new p6::variable_declaration_node(LINE, tPUBLIC, $2, *$3, nullptr); delete $3; }
    | tPUBLIC type tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, tPUBLIC, $2, *$3, $5); delete $3; }
    | tEXTERN type tIDENTIFIER ';'
      { $$ = new p6::variable_declaration_node(LINE, tEXTERN, $2, *$3, nullptr); delete $3; }
    | tFORWARD type tIDENTIFIER ';'
      { $$ = new p6::variable_declaration_node(LINE, tFORWARD, $2, *$3, nullptr); delete $3; }
    | tAUTO tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, 0, nullptr, *$2, $4); delete $2; }
    | tPUBLIC tAUTO tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, tPUBLIC, nullptr, *$3, $5); delete $3; }
    | tPUBLIC tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, tPUBLIC, nullptr, *$2, $4); delete $2; }
    | tFORWARD func_type tIDENTIFIER ';'
      { $$ = new p6::function_declaration_node(LINE, tFORWARD, $2, *$3); delete $3; }
    | tEXTERN func_type tIDENTIFIER ';'
      { $$ = new p6::function_declaration_node(LINE, tEXTERN, $2, *$3); delete $3; }
    | tIDENTIFIER '(' opt_parameters ')' tARROW ret_type block
      { $$ = new p6::function_definition_node(LINE, 0, $6, *$1, $3, $7); delete $1; }
    | tIDENTIFIER '(' opt_parameters ')' tARROW ret_type block ';'
      { $$ = new p6::function_definition_node(LINE, 0, $6, *$1, $3, $7); delete $1; }
    | tPUBLIC tIDENTIFIER '(' opt_parameters ')' tARROW ret_type block
      { $$ = new p6::function_definition_node(LINE, tPUBLIC, $7, *$2, $4, $8); delete $2; }
    | tPUBLIC tIDENTIFIER '(' opt_parameters ')' tARROW ret_type block ';'
      { $$ = new p6::function_definition_node(LINE, tPUBLIC, $7, *$2, $4, $8); delete $2; }
    ;

decls
    : decl              { $$ = new cdk::sequence_node(LINE, $1); }
    | decls decl        { $$ = new cdk::sequence_node(LINE, $2, $1); }
    ;

/* var_decl: only variable declarations (no function definitions).
   Used inside blocks/program where function definitions are not allowed syntactically
   to resolve the LALR(1) conflict with expression statements starting with tIDENTIFIER. */
var_decl
    : type tIDENTIFIER ';'
      { $$ = new p6::variable_declaration_node(LINE, 0, $1, *$2, nullptr); delete $2; }
    | type tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, 0, $1, *$2, $4); delete $2; }
    | tPUBLIC type tIDENTIFIER ';'
      { $$ = new p6::variable_declaration_node(LINE, tPUBLIC, $2, *$3, nullptr); delete $3; }
    | tPUBLIC type tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, tPUBLIC, $2, *$3, $5); delete $3; }
    | tEXTERN type tIDENTIFIER ';'
      { $$ = new p6::variable_declaration_node(LINE, tEXTERN, $2, *$3, nullptr); delete $3; }
    | tFORWARD type tIDENTIFIER ';'
      { $$ = new p6::variable_declaration_node(LINE, tFORWARD, $2, *$3, nullptr); delete $3; }
    | tAUTO tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, 0, nullptr, *$2, $4); delete $2; }
    | tPUBLIC tAUTO tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, tPUBLIC, nullptr, *$3, $5); delete $3; }
    | tPUBLIC tIDENTIFIER '=' expression ';'
      { $$ = new p6::variable_declaration_node(LINE, tPUBLIC, nullptr, *$2, $4); delete $2; }
    ;

var_decls
    : var_decl              { $$ = new cdk::sequence_node(LINE, $1); }
    | var_decls var_decl    { $$ = new cdk::sequence_node(LINE, $2, $1); }
    ;

opt_var_decls
    : /* empty */   { $$ = nullptr; }
    | var_decls     { $$ = $1; }
    ;

/* ------------------------------------------------------------------ */
/* Tipos                                                                */
/* ------------------------------------------------------------------ */

type
    : tINT_TYPE        { $$ = cdk::balanced3_type::create(); }
    | tREAL_TYPE       { $$ = cdk::takum3_type::create(); }
    | tSTRING_TYPE     { $$ = cdk::primitive_type::create(4, cdk::TYPE_STRING); }
    | '[' type ']'     { $$ = cdk::reference_type::create(4, $2); }
    | void_ptr_type    { $$ = $1; }
    | func_type        { $$ = $1; }
    ;

void_type
    : tVOID_TYPE { $$ = cdk::primitive_type::create(0, cdk::TYPE_VOID); }
    ;

void_ptr_type
    : '[' void_type     ']' { $$ = cdk::reference_type::create(4, $2); }
    | '[' void_ptr_type ']' { $$ = cdk::reference_type::create(4, $2); }
    ;

ret_type
    : type      { $$ = $1; }
    | void_type { $$ = $1; }
    ;

func_type
    : ret_type '<' type_list '>'  { $$ = cdk::functional_type::create(*$3, $1); delete $3; }
    | ret_type '<' '>'            { $$ = cdk::functional_type::create($1); }
    ;

type_list
    : type                { $$ = new std::vector<std::shared_ptr<cdk::basic_type>>(); $$->push_back($1); }
    | type_list ',' type  { $$ = $1; $$->push_back($3); }
    ;

/* ------------------------------------------------------------------ */
/* Blocos e instruções                                                  */
/* ------------------------------------------------------------------ */

block
    : '{' opt_var_decls opt_instructions '}'
      { $$ = new p6::block_node(LINE, $2, $3); }
    ;

instruction
    : expression ';'
      { $$ = new p6::evaluation_node(LINE, $1); }
    | expressions tPRINT
      { $$ = new p6::print_node(LINE, $1, false); }
    | expressions tPRINTLN
      { $$ = new p6::print_node(LINE, $1, true); }
    | tSTOP ';'
      { $$ = new p6::stop_node(LINE); }
    | tSTOP tINTEGER ';'
      { $$ = new p6::stop_node(LINE, $2->to_int()); delete $2; }
    | tNEXT ';'
      { $$ = new p6::next_node(LINE); }
    | tNEXT tINTEGER ';'
      { $$ = new p6::next_node(LINE, $2->to_int()); delete $2; }
    | tRETURN ';'
      { $$ = new p6::return_node(LINE); }
    | tRETURN expression ';'
      { $$ = new p6::return_node(LINE, $2); }
    | tIF '(' expression ')' instruction %prec tIF
      { $$ = new p6::if_node(LINE, $3, $5); }
    | tIF '(' expression ')' instruction iffalse
      { $$ = new p6::if_else_node(LINE, $3, $5, $6); }
    | tWHILE '(' expression ')' instruction
      { $$ = new p6::while_node(LINE, $3, $5); }
    | block
      { $$ = $1; }
    ;

iffalse
    : tELSE instruction
      { $$ = $2; }
    | tELIF '(' expression ')' instruction %prec tELIF
      { $$ = new p6::if_node(LINE, $3, $5); }
    | tELIF '(' expression ')' instruction iffalse
      { $$ = new p6::if_else_node(LINE, $3, $5, $6); }
    ;

instructions
    : instruction               { $$ = new cdk::sequence_node(LINE, $1); }
    | instructions instruction  { $$ = new cdk::sequence_node(LINE, $2, $1); }
    ;

opt_instructions
    : /* empty */    { $$ = nullptr; }
    | instructions   { $$ = $1; }
    ;

/* ------------------------------------------------------------------ */
/* Expressões                                                           */
/* ------------------------------------------------------------------ */

expressions
    : expression                   { $$ = new cdk::sequence_node(LINE, $1); }
    | expressions ',' expression   { $$ = new cdk::sequence_node(LINE, $3, $1); }
    ;

opt_expressions
    : /* empty */   { $$ = new cdk::sequence_node(LINE); }
    | expressions   { $$ = $1; }
    ;

string
    : tSTRING              { $$ = $1; }
    | string tSTRING       { $$ = $1; *$1 += *$2; delete $2; }
    ;

expression
    : tINTEGER
      { $$ = new cdk::balanced3_node(LINE, *$1); delete $1; }
    | tREAL
      { $$ = new cdk::takum3_node(LINE, *$1); delete $1; }
    | string
      { $$ = new cdk::string_node(LINE, *$1); delete $1; }
    | tNULL
      { $$ = new p6::null_node(LINE); }
    | tINPUT
      { $$ = new p6::input_node(LINE); }
    | tSIZEOF '(' expression ')'
      { $$ = new p6::sizeof_node(LINE, $3); }
    | '[' expression ']'
      { $$ = new p6::stack_alloc_node(LINE, $2); }
    | lvalue %prec tLOWER_THAN_ASSIGN
      { $$ = new cdk::rvalue_node(LINE, $1); }
    | lvalue '=' expression
      { $$ = new cdk::assignment_node(LINE, $1, $3); }
    | lvalue '?'
      { $$ = new p6::address_of_node(LINE, $1); }
    | '+' expression %prec tUNARY
      { $$ = new cdk::unary_plus_node(LINE, $2); }
    | '-' expression %prec tUNARY
      { $$ = new cdk::unary_minus_node(LINE, $2); }
    | '~' expression
      { $$ = new cdk::not_node(LINE, $2); }
    | expression '+' expression
      { $$ = new cdk::add_node(LINE, $1, $3); }
    | expression '-' expression
      { $$ = new cdk::sub_node(LINE, $1, $3); }
    | expression '*' expression
      { $$ = new cdk::mul_node(LINE, $1, $3); }
    | expression '/' expression
      { $$ = new cdk::div_node(LINE, $1, $3); }
    | expression '%' expression
      { $$ = new cdk::mod_node(LINE, $1, $3); }
    | expression '<' expression
      { $$ = new cdk::lt_node(LINE, $1, $3); }
    | expression '>' expression
      { $$ = new cdk::gt_node(LINE, $1, $3); }
    | expression tLE expression
      { $$ = new cdk::le_node(LINE, $1, $3); }
    | expression tGE expression
      { $$ = new cdk::ge_node(LINE, $1, $3); }
    | expression tEQ expression
      { $$ = new cdk::eq_node(LINE, $1, $3); }
    | expression tNE expression
      { $$ = new cdk::ne_node(LINE, $1, $3); }
    | expression tAND expression
      { $$ = new cdk::and_node(LINE, $1, $3); }
    | expression tOR expression
      { $$ = new cdk::or_node(LINE, $1, $3); }
    | tIDENTIFIER '(' opt_expressions ')'
      { $$ = new p6::function_call_node(LINE, *$1, $3); delete $1; }
    | '(' expression ')'
      { $$ = $2; }
    ;

lvalue
    : tIDENTIFIER
      { $$ = new cdk::variable_node(LINE, *$1); delete $1; }
    | expression '[' expression ']'
      { $$ = new p6::index_node(LINE, $1, $3); }
    ;

/* ------------------------------------------------------------------ */
/* Parâmetros de funções                                                */
/* ------------------------------------------------------------------ */

parameter
    : type tIDENTIFIER
      { $$ = new p6::variable_declaration_node(LINE, 0, $1, *$2, nullptr); delete $2; }
    ;

parameters
    : parameter                  { $$ = new cdk::sequence_node(LINE, $1); }
    | parameters ',' parameter   { $$ = new cdk::sequence_node(LINE, $3, $1); }
    ;

opt_parameters
    : /* empty */   { $$ = new cdk::sequence_node(LINE); }
    | parameters    { $$ = $1; }
    ;

%%
