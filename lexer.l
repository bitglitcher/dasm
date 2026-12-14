%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "y.tab.h"
#include "internals.h"

char* identifier_name;
extern void yyerror(const char* str);
%}

%option nounput 
%option yylineno
%option noyywrap

%%
    
"struct"                    return STRUCT;
"byte"                      return BYTE;

[A-Za-z_][A-Za-z_0-9]*      { yylval.id = strdup(yytext); return IDENTIFIER; }
[0-9]+                      { yylval.val = (int)strtol(yytext, NULL, 10); return NUMBER; }
0[xX][A-Fa-f0-9]+           { yylval.val = (int)strtol(yytext, NULL, 0); return NUMBER; }

":"                         return ':';
"("                         return '(';
")"                         return ')';
"["                         return '[';
"]"                         return ']';
","                         return ',';
";"                         return ';';
"{"                         return '{';
"}"                         return '}';
"."                         return '.';

[ \t\r\n]+                  ;
.                           yyerror("unexpected character");

%%
