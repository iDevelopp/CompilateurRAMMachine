#include "asa.h"

static asa *nouveau_noeud(typeNoeud type, int ligne) {
  asa *p = calloc(1, sizeof(asa));
  if (p == NULL) error_asa("échec allocation mémoire");
  p->type = type;
  p->ligne = ligne;
  return p;
}

asa *creer_feuilleNB(int val, int ligne) {
  asa *p = nouveau_noeud(typeNB, ligne);
  p->nb.val = val;
  return p;
}

asa *creer_feuilleBOOL(int bv, int ligne) {
  asa *p = nouveau_noeud(typeBOOL, ligne);
  p->bool_value.booleen = bv;
  return p;
}

asa *creer_feuilleID(const char *s, int ligne) {
  asa *p = nouveau_noeud(typeID, ligne);
  snprintf(p->id.id, sizeof(p->id.id), "%s", s);
  return p;
}

asa *creer_feuilleLIRE(int ligne) {
  return nouveau_noeud(typeLIRE, ligne);
}

asa *creer_noeudOP(int ope, asa *p1, asa *p2, int ligne) {
  asa *p = nouveau_noeud(typeOP, ligne);
  p->op.ope = ope;
  p->op.noeud[0] = p1;
  p->op.noeud[1] = p2;
  return p;
}

asa *creer_noeudCMP(type_cmp type, asa *p1, asa *p2, int ligne) {
  asa *p = nouveau_noeud(typeCMP, ligne);
  p->op_cmp.type = type;
  p->op_cmp.exp1 = p1;
  p->op_cmp.exp2 = p2;
  return p;
}

asa *creer_noeudOPL(type_opl type, asa *p1, asa *p2, int ligne) {
  asa *p = nouveau_noeud(typeOPL, ligne);
  p->op_l.type = type;
  p->op_l.exp1 = p1;
  p->op_l.exp2 = p2;
  return p;
}

asa *creer_noeudDECLA_VAR(asa *id, asa *exp, asa *suiv, int ligne) {
  asa *p = nouveau_noeud(typeDECLA_VAR, ligne);
  p->decla_var.id = id;
  p->decla_var.decla_exp = exp;
  p->decla_var.decla_suiv = suiv;
  return p;
}

asa *creer_noeudAFFEC(asa *id, asa *droite, int ligne) {
  asa *p = nouveau_noeud(typeAFFECTATION, ligne);
  p->affect.id = id;
  p->affect.droite = droite;
  return p;
}

asa *creer_noeudECRIRE(asa *exp, int ligne) {
  asa *p = nouveau_noeud(typeECRIRE, ligne);
  p->ecrire.exp = exp;
  return p;
}

asa *creer_noeudCOND(asa *exp, asa *si, asa *sinon, int ligne) {
  asa *p = nouveau_noeud(typeCOND, ligne);
  p->cond.exp = exp;
  p->cond.cond_si = si;
  p->cond.cond_sinon = sinon;
  return p;
}

asa *creer_noeudBOUCLE(asa *exp, asa *insts, int ligne) {
  asa *p = nouveau_noeud(typeBOUCLE, ligne);
  p->noeud_boucle.exp = exp;
  p->noeud_boucle.list_insts = insts;
  return p;
}

asa *creer_noeudLIST_INSTS(asa *inst, asa *suite, int ligne) {
  asa *p = nouveau_noeud(typeLIST_INSTS, ligne);
  p->list_insts.inst = inst;
  p->list_insts.suite = suite;
  return p;
}

asa *creer_noeudFCT(const char *name, asa *param, asa *decla_list, asa *inst, int ligne) {
  asa *p = nouveau_noeud(typeFCT, ligne);
  snprintf(p->fct.func_name, sizeof(p->fct.func_name), "%s", name);
  p->fct.param = param;
  p->fct.decla_list = decla_list;
  p->fct.inst = inst;
  return p;
}

asa *creer_noeudPROGAlgo(asa *decla_list, asa *fct_list, asa *main) {
  asa *p = nouveau_noeud(typePROGAlgo, 0);
  p->prog_algo.decla_list = decla_list;
  p->prog_algo.fct_list = fct_list;
  p->prog_algo.main = main;
  return p;
}

asa *concat_DECLA_VAR(asa *a, asa *b) {
  asa *fin = a;
  if (a == NULL) return b;
  while (fin->decla_var.decla_suiv != NULL) fin = fin->decla_var.decla_suiv;
  fin->decla_var.decla_suiv = b;
  return a;
}

void free_asa(asa *p) {
  if (p == NULL) return;
  switch (p->type) {
  case typeOP:
    free_asa(p->op.noeud[0]);
    free_asa(p->op.noeud[1]);
    break;
  case typeCMP:
    free_asa(p->op_cmp.exp1);
    free_asa(p->op_cmp.exp2);
    break;
  case typeOPL:
    free_asa(p->op_l.exp1);
    free_asa(p->op_l.exp2);
    break;
  case typeDECLA_VAR:
    free_asa(p->decla_var.id);
    free_asa(p->decla_var.decla_exp);
    free_asa(p->decla_var.decla_suiv);
    break;
  case typeAFFECTATION:
    free_asa(p->affect.id);
    free_asa(p->affect.droite);
    break;
  case typeECRIRE:
    free_asa(p->ecrire.exp);
    break;
  case typeCOND:
    free_asa(p->cond.exp);
    free_asa(p->cond.cond_si);
    free_asa(p->cond.cond_sinon);
    break;
  case typeBOUCLE:
    free_asa(p->noeud_boucle.exp);
    free_asa(p->noeud_boucle.list_insts);
    break;
  case typeLIST_INSTS:
    free_asa(p->list_insts.inst);
    free_asa(p->list_insts.suite);
    break;
  case typeFCT:
    free_asa(p->fct.param);
    free_asa(p->fct.decla_list);
    free_asa(p->fct.inst);
    break;
  case typePROGAlgo:
    free_asa(p->prog_algo.decla_list);
    free_asa(p->prog_algo.fct_list);
    free_asa(p->prog_algo.main);
    break;
  case typeNB:
  case typeBOOL:
  case typeID:
  case typeLIRE:
    break;
  }
  free(p);
}

const char *str_cmp(type_cmp type) {
  static const char *const noms[] = {"<", ">", "<=", ">=", "=", "!="};
  return noms[type];
}

/* affiche un noeud par ligne, les fils étant indentés sous leur père */
void print_asa(const asa *p, int indent) {
  static const char *const opl[] = {"ET", "OU", "NON"};
  if (p == NULL) return;
  if (p->type != typeLIST_INSTS) printf("%*s", 2 * indent, "");

  switch (p->type) {
  case typeNB:
    printf("NB %d\n", p->nb.val);
    break;
  case typeBOOL:
    printf("BOOL %s\n", p->bool_value.booleen ? "VRAI" : "FAUX");
    break;
  case typeID:
    printf("ID %s\n", p->id.id);
    break;
  case typeLIRE:
    printf("LIRE\n");
    break;
  case typeOP:
    printf("OP %c\n", p->op.ope);
    print_asa(p->op.noeud[0], indent + 1);
    print_asa(p->op.noeud[1], indent + 1);
    break;
  case typeCMP:
    printf("CMP %s\n", str_cmp(p->op_cmp.type));
    print_asa(p->op_cmp.exp1, indent + 1);
    print_asa(p->op_cmp.exp2, indent + 1);
    break;
  case typeOPL:
    printf("OPL %s\n", opl[p->op_l.type]);
    print_asa(p->op_l.exp1, indent + 1);
    print_asa(p->op_l.exp2, indent + 1);
    break;
  case typeDECLA_VAR:
    printf("DECLA_VAR %s\n", p->decla_var.id->id.id);
    print_asa(p->decla_var.decla_exp, indent + 1);
    print_asa(p->decla_var.decla_suiv, indent);
    break;
  case typeAFFECTATION:
    printf("AFFECTATION %s\n", p->affect.id->id.id);
    print_asa(p->affect.droite, indent + 1);
    break;
  case typeECRIRE:
    printf("ECRIRE\n");
    print_asa(p->ecrire.exp, indent + 1);
    break;
  case typeCOND:
    printf("SI\n");
    print_asa(p->cond.exp, indent + 1);
    printf("%*sALORS\n", 2 * indent, "");
    print_asa(p->cond.cond_si, indent + 1);
    if (p->cond.cond_sinon != NULL) {
      printf("%*sSINON\n", 2 * indent, "");
      print_asa(p->cond.cond_sinon, indent + 1);
    }
    break;
  case typeBOUCLE:
    printf("TQ\n");
    print_asa(p->noeud_boucle.exp, indent + 1);
    printf("%*sFAIRE\n", 2 * indent, "");
    print_asa(p->noeud_boucle.list_insts, indent + 1);
    break;
  case typeLIST_INSTS:
    print_asa(p->list_insts.inst, indent);
    print_asa(p->list_insts.suite, indent);
    break;
  case typeFCT:
    printf("FCT %s\n", p->fct.func_name);
    print_asa(p->fct.param, indent + 1);
    print_asa(p->fct.decla_list, indent + 1);
    print_asa(p->fct.inst, indent + 1);
    break;
  case typePROGAlgo:
    printf("PROG_ALGO\n");
    print_asa(p->prog_algo.decla_list, indent + 1);
    print_asa(p->prog_algo.fct_list, indent + 1);
    print_asa(p->prog_algo.main, indent + 1);
    break;
  }
}

void error_asa(const char *s) {
  fprintf(stderr, "\x1b[1m\x1b[31m[erreur ASA]\x1b[0m %s\n", s);
  exit(EXIT_FAILURE);
}
