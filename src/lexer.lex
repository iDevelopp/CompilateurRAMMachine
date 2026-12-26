%{
  #include <errno.h>
  #include <string.h>

  #include "asa.h"
  #include "parser.h"

  extern void yyerror(const char *s);

  /* Exécutée avant chaque action : remplit `yylloc` avec la position du token */
#define YY_USER_ACTION                                             \
  yylloc.first_line = yylloc.last_line;                            \
  yylloc.first_column = yylloc.last_column;                        \
  if (yylloc.last_line == yylineno)                                \
    yylloc.last_column += (int)yyleng;                             \
  else {                                                           \
    yylloc.last_line = yylineno;                                   \
    yylloc.last_column = 1;                                        \
  }

  /* entiers sur 16 bits signés */
  enum { ENTIER_MAX = 32767 };
%}

%option nounput
%option noinput
%option noyywrap
%option yylineno

IDENT    [a-zA-Z][a-zA-Z0-9]*
NOMBRE   [0-9]+

%%

"//".*            { /* ignorer les commentaires */ }
[ \t\r]+          { /* ignorer les blancs */ }

{NOMBRE}          {
                    long val;
                    errno = 0;
                    val = strtol(yytext, NULL, 10);
                    if (errno != 0 || val > ENTIER_MAX) {
                      yyerror("nombre trop grand (maximum 32767)");
                      return YYerror;
                    }
                    yylval.nb = (int)val;
                    return NB;
                  }
[-*+/=%<>,\n()]   { return *yytext; }
"PROGRAMME"       { return PROGRAMME; }
"VAR"             { return VAR; }
"DEBUT"           { return DEBUT; }
"FIN"             { return FIN; }
"<-"              { return FLECHE; }
"ALGO"            { return ALGO; }
"<="              { return INF_EQ; }
">="              { return SUP_EQ; }
"!="              { return DIFT; }
"SI"              { return SI; }
"ALORS"           { return ALORS; }
"SINON"           { return SINON; }
"FSI"             { return FSI; }
"TQ"              { return TQ; }
"FAIRE"           { return FAIRE; }
"FTQ"             { return FTQ; }
"VRAI"            { return B_TRUE; }
"FAUX"            { return B_FALSE; }
"LIRE"            { return LIRE; }
"ECRIRE"          { return ECRIRE; }
"ET"              { return ET; }
"OU"              { return OU; }
"NON"             { return NON; }
{IDENT}           {
                    if (yyleng >= ASA_ID_MAX) {
                      yyerror("identificateur trop long (31 caractères maximum)");
                      return YYerror;
                    }
                    strcpy(yylval.id, yytext);
                    return ID;
                  }

.                 {
                    char msg[64];
                    snprintf(msg, sizeof(msg), "caractère '%c' inattendu", yytext[0]);
                    yyerror(msg);
                    return YYerror;
                  }

%%
