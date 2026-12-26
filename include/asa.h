#ifndef ASA_H
#define ASA_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ASA_ID_MAX 32

typedef enum {
  typeNB, typeBOOL, typeID, typeLIRE,
  typeOP, typeCMP, typeOPL,
  typeDECLA_VAR, typeAFFECTATION, typeECRIRE,
  typeCOND, typeBOUCLE, typeLIST_INSTS,
  typeFCT, typePROGAlgo
} typeNoeud;

typedef enum {typeINF, typeSUP, typeINF_EQ, typeSUP_EQ, typeEGAL, typeDIFT} type_cmp;
typedef enum {typeET, typeOU, typeNON} type_opl;

typedef struct asa asa;

typedef struct { int val; } feuilleNb;
typedef struct { int booleen; } feuilleBOOL;
typedef struct { char id[ASA_ID_MAX]; } feuilleID;

typedef struct { int ope; asa *noeud[2]; } noeudOp;
typedef struct { type_cmp type; asa *exp1, *exp2; } noeudCMP;
typedef struct { type_opl type; asa *exp1, *exp2; } noeudOPL; /* exp2 NULL pour NON */

/* une variable déclarée : decla_exp est la valeur initiale ou NULL */
typedef struct { asa *id, *decla_exp, *decla_suiv; } noeudDECLA_VAR;
typedef struct { asa *id, *droite; } noeudAFFECTATION;
typedef struct { asa *exp; } noeudECRIRE;
typedef struct { asa *exp, *cond_si, *cond_sinon; } noeudCOND;
typedef struct { asa *exp, *list_insts; } noeudBOUCLE;
typedef struct { asa *inst, *suite; } noeudLIST_INSTS;
typedef struct { char func_name[ASA_ID_MAX]; asa *param, *decla_list, *inst; } noeudFCT;
/* fct_list : fonctions ALGO, chaînées avec typeLIST_INSTS */
typedef struct { asa *decla_list, *fct_list, *main; } noeudPROGAlgo;

struct asa {
  typeNoeud type;
  int ligne;   /* ligne du source, pour les messages d'erreur */
  int memadr;  /* adresse de la variable, calculée par l'analyse sémantique */
  union {
    feuilleNb nb;
    feuilleBOOL bool_value;
    feuilleID id;
    noeudOp op;
    noeudCMP op_cmp;
    noeudOPL op_l;
    noeudDECLA_VAR decla_var;
    noeudAFFECTATION affect;
    noeudECRIRE ecrire;
    noeudCOND cond;
    noeudBOUCLE noeud_boucle;
    noeudLIST_INSTS list_insts;
    noeudFCT fct;
    noeudPROGAlgo prog_algo;
  };
};

asa *creer_feuilleNB(int val, int ligne);
asa *creer_feuilleBOOL(int bv, int ligne);
asa *creer_feuilleID(const char *s, int ligne);
asa *creer_feuilleLIRE(int ligne);
asa *creer_noeudOP(int ope, asa *p1, asa *p2, int ligne);
asa *creer_noeudCMP(type_cmp type, asa *p1, asa *p2, int ligne);
asa *creer_noeudOPL(type_opl type, asa *p1, asa *p2, int ligne);
asa *creer_noeudDECLA_VAR(asa *id, asa *exp, asa *suiv, int ligne);
asa *creer_noeudAFFEC(asa *id, asa *droite, int ligne);
asa *creer_noeudECRIRE(asa *exp, int ligne);
asa *creer_noeudCOND(asa *exp, asa *si, asa *sinon, int ligne);
asa *creer_noeudBOUCLE(asa *exp, asa *insts, int ligne);
asa *creer_noeudLIST_INSTS(asa *inst, asa *suite, int ligne);
asa *creer_noeudFCT(const char *name, asa *param, asa *decla_list, asa *inst, int ligne);
asa *creer_noeudPROGAlgo(asa *decla_list, asa *fct_list, asa *main);

/* ajoute la liste de déclarations b à la fin de a */
asa *concat_DECLA_VAR(asa *a, asa *b);

void free_asa(asa *p);
void print_asa(const asa *p, int indent);
const char *str_cmp(type_cmp type);
_Noreturn void error_asa(const char *s);

#endif
