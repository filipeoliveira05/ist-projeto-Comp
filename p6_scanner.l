%option c++ prefix="p6_scanner_" outfile="p6_scanner.cpp"
%option stack noyywrap yylineno 8bit
%{
// make relevant includes before including the parser's tab file
#include <string>
#include <climits>
#include <cdk/ast/sequence_node.h>
#include <cdk/ast/expression_node.h>
#include <cdk/ast/lvalue_node.h>
#include <cdk/types/types.h>
#include <cdk/types/balanced3_type.h>
#include <cdk/types/takum3_type.h>
#include "p6_parser.tab.h"

// don't change this
#define yyerror LexerError
%}
%x X_STRING X_STRING_IGNORE X_COMMENT
%%

  /* ------------------------------------------------------------------ */
  /* Comentário de linha                                                  */
  /* ------------------------------------------------------------------ */
"//".*$                  { /* ignorar */ }

  /* ------------------------------------------------------------------ */
  /* Comentário de bloco (aninhado com push/pop)                         */
  /* ------------------------------------------------------------------ */
"/*"                      { yy_push_state(X_COMMENT); }
<X_COMMENT>"/*"           { yy_push_state(X_COMMENT); }
<X_COMMENT>"*/"           { yy_pop_state(); }
<X_COMMENT>\n             { /* ignorar */ }
<X_COMMENT>.              { /* ignorar */ }
<X_COMMENT><<EOF>>        { yyerror("unterminated block comment"); }

  /* ------------------------------------------------------------------ */
  /* Espaços brancos                                                      */
  /* ------------------------------------------------------------------ */
[ \t\n\r]+               { /* ignorar */ }

  /* ------------------------------------------------------------------ */
  /* Palavras-chave                                                       */
  /* ------------------------------------------------------------------ */
"int"                     return tINT_TYPE;
"real"                    return tREAL_TYPE;
"string"                  return tSTRING_TYPE;
"void"                    return tVOID_TYPE;
"public"                  return tPUBLIC;
"extern"                  return tEXTERN;
"forward"                 return tFORWARD;
"auto"                    return tAUTO;
"while"                   return tWHILE;
"if"                      return tIF;
"elif"                    return tELIF;
"else"                    return tELSE;
"stop"                    return tSTOP;
"next"                    return tNEXT;
"return"                  return tRETURN;
"input"                   return tINPUT;
"null"                    return tNULL;
"sizeof"                  return tSIZEOF;
"begin"                   return tBEGIN;
"end"                     return tEND;

  /* ------------------------------------------------------------------ */
  /* Literais reais - ANTES dos inteiros (evita 4E2 → int+id)            */
  /* ------------------------------------------------------------------ */
[0-9]+[Ee][+-]?[0-9]+  {
  yylval.t = new cdk::takum3_type::value_type(yytext);
  return tREAL;
}

([0-9]*\.[0-9]+|[0-9]+\.[0-9]*)([Ee][+-]?[0-9]+)?  {
  yylval.t = new cdk::takum3_type::value_type(yytext);
  return tREAL;
}

  /* ------------------------------------------------------------------ */
  /* Literais inteiros (ternário balanceado > base-9 > decimal)          */
  /* ------------------------------------------------------------------ */

  /* Limite de 40 trits: (3^40 - 1) / 2 = 6078832729528464400          */
  /* Pre-guard: B3MAX/3 = 2026277576509488133 garante que val*3 nunca   */
  /* excede B3MAX dentro do loop, sem UB de overflow de long long.      */

"0t"[+0-]+  {
  static const long long B3MAX = 6078832729528464400LL;
  long long val = 0;
  for (const char *p = yytext + 2; *p; p++) {
    if (val > B3MAX / 3 || val < -(B3MAX / 3))
      yyerror("integer overflow");
    val *= 3;
    if      (*p == '+') val += 1;
    else if (*p == '-') val -= 1;
  }
  yylval.b = new cdk::balanced3_type::value_type(val);
  return tINTEGER;
}

"0"[0-8]+  {
  static const long long B3MAX = 6078832729528464400LL;
  try {
    long long v = std::stoll(yytext, nullptr, 9);
    if (v > B3MAX) yyerror("integer overflow");
    yylval.b = new cdk::balanced3_type::value_type(v);
  } catch (std::out_of_range&) { yyerror("integer overflow"); }
  return tINTEGER;
}

"0"[0-9]+  { yyerror("invalid base-9 literal: digit out of range"); }

[1-9][0-9]*|"0"  {
  static const long long B3MAX = 6078832729528464400LL;
  try {
    long long v = std::stoll(yytext, nullptr, 10);
    if (v > B3MAX) yyerror("integer overflow");
    yylval.b = new cdk::balanced3_type::value_type(v);
  } catch (std::out_of_range&) { yyerror("integer overflow"); }
  return tINTEGER;
}

  /* ------------------------------------------------------------------ */
  /* Strings com sequências de escape                                    */
  /* ------------------------------------------------------------------ */
"\""  { yy_push_state(X_STRING); yylval.s = new std::string(""); }

<X_STRING>"\""                  { yy_pop_state(); return tSTRING; }
<X_STRING>\n                    { yyerror("newline in string literal"); }
<X_STRING><<EOF>>               { yyerror("unterminated string literal"); }
<X_STRING>\\\\                  { *yylval.s += '\\'; }
<X_STRING>\\\"                  { *yylval.s += '"'; }
<X_STRING>\\n                   { *yylval.s += '\n'; }
<X_STRING>\\t                   { *yylval.s += '\t'; }
<X_STRING>\\r                   { *yylval.s += '\r'; }
<X_STRING>\\[0-7]{1,3}  {
  int oval = std::stoi(std::string(yytext + 1), nullptr, 8);
  if (oval > 255) yyerror("octal escape sequence out of range");
  else if (oval == 0) { yy_push_state(X_STRING_IGNORE); }
  else *yylval.s += (char)oval;
}
<X_STRING>\\.                   { *yylval.s += yytext[1]; }
<X_STRING>.                     { *yylval.s += yytext[0]; }

<X_STRING_IGNORE>"\""     { yy_pop_state(); yy_pop_state(); return tSTRING; }
<X_STRING_IGNORE>\n       { yyerror("newline in string literal"); }
<X_STRING_IGNORE><<EOF>>  { yyerror("unterminated string literal"); }
<X_STRING_IGNORE>.        { /* descartar */ }

  /* ------------------------------------------------------------------ */
  /* Identificadores - DEPOIS das palavras-chave                         */
  /* ------------------------------------------------------------------ */
[A-Za-z][A-Za-z0-9]*  { yylval.s = new std::string(yytext); return tIDENTIFIER; }

  /* ------------------------------------------------------------------ */
  /* Operadores multi-caracter - ANTES dos single-char                   */
  /* ------------------------------------------------------------------ */
"->"    return tARROW;
"!!"    return tPRINTLN;
"!"     return tPRINT;
">="    return tGE;
"<="    return tLE;
"=="    return tEQ;
"!="    return tNE;
"&&"    return tAND;
"||"    return tOR;

  /* ------------------------------------------------------------------ */
  /* Operadores e pontuação single-char                                  */
  /* ------------------------------------------------------------------ */
[-+*/%<>=(){}\[\],;?~]    { return yytext[0]; }

  /* ------------------------------------------------------------------ */
  /* Caracteres desconhecidos                                            */
  /* ------------------------------------------------------------------ */
.   { yyerror("unknown character"); }

%%
