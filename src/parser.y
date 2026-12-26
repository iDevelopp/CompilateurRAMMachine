%require "3.6"

%code requires {
  #include "asa.h"
}

%{
  #include <stdio.h>
  #include <string.h>

  #include "asa.h"
  #include "codegen.h"
  #include "semantic.h"

  extern int yylex(void);
  extern int yylex_destroy(void);
  extern FILE *yyin;

  void yyerror(const char *s);

  static asa *ARBRE_ABSTRAIT = NULL;
  static const char *srcname;
%}

/* associe les différents types pour construire l'arbre syntaxique */
%union{
  int nb;
  char id[ASA_ID_MAX];
  struct asa *arbre;
}

%define parse.error verbose
%locations

/* Tokens associés aux lexèmes de l'analyseur lexical (flex) */
%token <nb> NB "nombre"
%token <id> ID "identificateur"
%token DEBUT FIN VAR
%token SI ALORS SINON FSI TQ FAIRE FTQ
%token FLECHE "<-"
%token ALGO PROGRAMME
%token INF_EQ "<=" SUP_EQ ">=" DIFT "!="
%token B_TRUE "VRAI" B_FALSE "FAUX"
%token LIRE ECRIRE
%token ET OU NON
%token '\n' "fin de ligne"

%type <arbre> PROG EXP DECLA_VAR LIST_DECLA_VAR LIST_ID ITEM_ID LIST_INSTS
%type <arbre> L_PARAM LIST_PARAM AFFECTATION DECLA_FCT LIST_FCT INST COND BOUCLE

/* libère les sous-arbres abandonnés après une erreur de syntaxe */
%destructor { free_asa($$); } <arbre>

/* Priorités, de la plus faible à la plus forte */
%left OU
%left ET
%precedence NON
%nonassoc '<' '>' '=' "<=" ">=" "!="
%left '+' '-'
%left '*' '/' '%'

%start PROGRAMME_ALGO

%%

PROGRAMME_ALGO:
  EOP LIST_DECLA_VAR LIST_FCT PROG { ARBRE_ABSTRAIT = creer_noeudPROGAlgo($2, $3, $4); }
;

PROG:
  PROGRAMME '(' ')' SEP
  LIST_DECLA_VAR
  DEBUT SEP
  LIST_INSTS
  FIN EOP                 { $$ = creer_noeudFCT("PROGRAMME", NULL, $5, $8, @1.first_line); }
;

/* Une ou plusieurs fins de ligne */
SEP: '\n'
| SEP '\n'
;

/* Fins de ligne facultatives */
EOP: %empty
| SEP
;

LIST_FCT: %empty          { $$ = NULL; }
| DECLA_FCT LIST_FCT      { $$ = creer_noeudLIST_INSTS($1, $2, @1.first_line); }
;

DECLA_FCT:
  ALGO ID '(' L_PARAM ')' SEP
  LIST_DECLA_VAR
  DEBUT SEP
  LIST_INSTS
  FIN SEP                 { $$ = creer_noeudFCT($2, $4, $7, $10, @1.first_line); }
;

L_PARAM: %empty           { $$ = NULL; }
| LIST_PARAM
;

LIST_PARAM: ID            { $$ = creer_noeudDECLA_VAR(creer_feuilleID($1, @1.first_line), NULL, NULL, @1.first_line); }
| ID ',' LIST_PARAM       { $$ = creer_noeudDECLA_VAR(creer_feuilleID($1, @1.first_line), NULL, $3, @1.first_line); }
;

LIST_DECLA_VAR: %empty    { $$ = NULL; }
| DECLA_VAR LIST_DECLA_VAR { $$ = concat_DECLA_VAR($1, $2); }
;

DECLA_VAR: VAR LIST_ID SEP { $$ = $2; }
;

/* Une déclaration (ex : VAR toto, titi <- 3, tutu) */
LIST_ID: ITEM_ID
| ITEM_ID ',' LIST_ID     { $$ = concat_DECLA_VAR($1, $3); }
;

ITEM_ID: ID               { $$ = creer_noeudDECLA_VAR(creer_feuilleID($1, @1.first_line), NULL, NULL, @1.first_line); }
| ID "<-" EXP             { $$ = creer_noeudDECLA_VAR(creer_feuilleID($1, @1.first_line), $3, NULL, @1.first_line); }
;

/* La récursivité permet d'imbriquer conditions et boucles */
LIST_INSTS: INST SEP      { $$ = creer_noeudLIST_INSTS($1, NULL, @1.first_line); }
| INST SEP LIST_INSTS     { $$ = creer_noeudLIST_INSTS($1, $3, @1.first_line); }
;

INST: EXP
| BOUCLE
| COND
| AFFECTATION
| ECRIRE '(' EXP ')'      { $$ = creer_noeudECRIRE($3, @1.first_line); }
;

BOUCLE:
  TQ EXP FAIRE EOP LIST_INSTS FTQ { $$ = creer_noeudBOUCLE($2, $5, @1.first_line); }
;

COND:
  SI EXP ALORS EOP LIST_INSTS FSI { $$ = creer_noeudCOND($2, $5, NULL, @1.first_line); }
| SI EXP ALORS EOP LIST_INSTS SINON EOP LIST_INSTS FSI
                          { $$ = creer_noeudCOND($2, $5, $8, @1.first_line); }
;

/* a <- b <- 3 affecte 3 à b puis à a */
AFFECTATION:
  ID "<-" EXP             { $$ = creer_noeudAFFEC(creer_feuilleID($1, @1.first_line), $3, @1.first_line); }
| ID "<-" AFFECTATION     { $$ = creer_noeudAFFEC(creer_feuilleID($1, @1.first_line), $3, @1.first_line); }
;

EXP: NB                   { $$ = creer_feuilleNB($1, @1.first_line); }
| B_TRUE                  { $$ = creer_feuilleBOOL(1, @1.first_line); }
| B_FALSE                 { $$ = creer_feuilleBOOL(0, @1.first_line); }
| ID                      { $$ = creer_feuilleID($1, @1.first_line); }
| LIRE '(' ')'            { $$ = creer_feuilleLIRE(@1.first_line); }
| '(' EXP ')'             { $$ = $2; }
| EXP '+' EXP             { $$ = creer_noeudOP('+', $1, $3, @2.first_line); }
| EXP '-' EXP             { $$ = creer_noeudOP('-', $1, $3, @2.first_line); }
| EXP '*' EXP             { $$ = creer_noeudOP('*', $1, $3, @2.first_line); }
| EXP '/' EXP             { $$ = creer_noeudOP('/', $1, $3, @2.first_line); }
| EXP '%' EXP             { $$ = creer_noeudOP('%', $1, $3, @2.first_line); }
| EXP '<' EXP             { $$ = creer_noeudCMP(typeINF, $1, $3, @2.first_line); }
| EXP '>' EXP             { $$ = creer_noeudCMP(typeSUP, $1, $3, @2.first_line); }
| EXP '=' EXP             { $$ = creer_noeudCMP(typeEGAL, $1, $3, @2.first_line); }
| EXP "<=" EXP            { $$ = creer_noeudCMP(typeINF_EQ, $1, $3, @2.first_line); }
| EXP ">=" EXP            { $$ = creer_noeudCMP(typeSUP_EQ, $1, $3, @2.first_line); }
| EXP "!=" EXP            { $$ = creer_noeudCMP(typeDIFT, $1, $3, @2.first_line); }
| EXP ET EXP              { $$ = creer_noeudOPL(typeET, $1, $3, @2.first_line); }
| EXP OU EXP              { $$ = creer_noeudOPL(typeOU, $1, $3, @2.first_line); }
| NON EXP                 { $$ = creer_noeudOPL(typeNON, $2, NULL, @1.first_line); }
;

%%

void yyerror(const char *s) {
  fprintf(stderr, "%s:%d:%d: %s\n", srcname, yylloc.first_line, yylloc.first_column, s);
}

static int usage(const char *prog) {
  fprintf(stderr, "usage : %s [--asa] source.algo [sortie.ram]\n", prog);
  return EXIT_FAILURE;
}

/* analyse, vérifie puis génère : rien n'est écrit en cas d'erreur */
static int compiler(const char *exename, int afficher_asa) {
  int ok = 0;
  FILE *sortie;

  if (yyparse() != 0) return 0;
  if (afficher_asa) print_asa(ARBRE_ABSTRAIT, 0);
  if (semantic(ARBRE_ABSTRAIT, srcname) != 0) return 0;
  if (codegen(ARBRE_ABSTRAIT, srcname) != 0) return 0;

  sortie = fopen(exename, "w");
  if (sortie == NULL) {
    perror(exename);
    return 0;
  }
  ecrire_code(sortie);
  ok = ferror(sortie) == 0;
  if (fclose(sortie) != 0) ok = 0;
  return ok;
}

int main(int argc, char *argv[]) {
  const char *exename = "a.ram";
  int arg = 1, afficher_asa = 0, ok;

  if (arg < argc && strcmp(argv[arg], "--asa") == 0) {
    afficher_asa = 1;
    arg++;
  }
  if (argc - arg < 1 || argc - arg > 2) return usage(argv[0]);
  srcname = argv[arg];
  if (argc - arg == 2) exename = argv[arg + 1];

  yyin = fopen(srcname, "r");
  if (yyin == NULL) {
    perror(srcname);
    return EXIT_FAILURE;
  }
  ok = compiler(exename, afficher_asa);

  fclose(yyin);
  yylex_destroy();
  free_asa(ARBRE_ABSTRAIT);
  liberer_code();
  return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
