%option c++ prefix="p6_scanner_" outfile="p6_scanner.cpp"
%option stack noyywrap yylineno 8bit
%{
// make relevant includes before including the parser's tab file
#include <string>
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
  /* Literais reais — ANTES dos inteiros (evita 4E2 → int+id)            */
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
"0t"[+0-]+  {
  long long val = 0;
  for (const char *p = yytext + 2; *p; p++) {
    val *= 3;
    if      (*p == '+') val += 1;
    else if (*p == '-') val -= 1;
    /* '0' contribui 0 */
    if (val > 1162261467LL || val < -1162261467LL) yyerror("integer overflow");
  }
  yylval.b = new cdk::balanced3_type::value_type(val);
  return tINTEGER;
}

"0"[0-8]+  {
  try {
    yylval.b = new cdk::balanced3_type::value_type(std::stoll(yytext, nullptr, 9));
  } catch (std::out_of_range&) { yyerror("integer overflow"); }
  return tINTEGER;
}

"0"[0-9]+  { yyerror("invalid base-9 literal: digit out of range"); }

[1-9][0-9]*|"0"  {
  try {
    yylval.b = new cdk::balanced3_type::value_type(std::stoll(yytext, nullptr, 10));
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
  char ch = (char)std::stoi(std::string(yytext + 1), nullptr, 8);
  if (ch == '\0') { yy_push_state(X_STRING_IGNORE); }
  else *yylval.s += ch;
}
<X_STRING>\\.                   { *yylval.s += yytext[1]; }
<X_STRING>.                     { *yylval.s += yytext[0]; }

<X_STRING_IGNORE>"\""     { yy_pop_state(); yy_pop_state(); return tSTRING; }
<X_STRING_IGNORE>\n       { yyerror("newline in string literal"); }
<X_STRING_IGNORE><<EOF>>  { yyerror("unterminated string literal"); }
<X_STRING_IGNORE>.        { /* descartar */ }

  /* ------------------------------------------------------------------ */
  /* Identificadores — DEPOIS das palavras-chave                         */
  /* ------------------------------------------------------------------ */
[A-Za-z][A-Za-z0-9_]*  { yylval.s = new std::string(yytext); return tIDENTIFIER; }

  /* ------------------------------------------------------------------ */
  /* Operadores multi-caracter — ANTES dos single-char                   */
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
