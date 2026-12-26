#include "semantic.h"

#include "ram_os.h"

#define GLOBAL "global"

static table_symb TABLE_SYMBOLES;
static char CTXT[ID_SIZE_MAX];
static const char *source;
static int nb_erreurs;
static int prochaine_adr;

static void erreur(const asa *p, const char *msg, const char *id) {
  fprintf(stderr, "%s:%d: %s%s\n", source, p->ligne, msg, id);
  nb_erreurs++;
}

static void visiter(asa *p);

/* cherche dans la fonction courante, puis parmi les variables globales */
static void resoudre(asa *p) {
  symbole *s = NULL;
  if (ts_rechercher_contexte(TABLE_SYMBOLES, CTXT) != NULL)
    s = ts_rechercher_identificateur(TABLE_SYMBOLES, p->id.id, CTXT);
  if (s == NULL) s = ts_rechercher_identificateur(TABLE_SYMBOLES, p->id.id, GLOBAL);
  if (s == NULL)
    erreur(p, "variable non déclarée : ", p->id.id);
  else
    p->memadr = s->adr;
}

static void declarer(asa *p) {
  char *id = p->decla_var.id->id.id;
  symbole *s;

  visiter(p->decla_var.decla_exp); /* avant la déclaration : x n'existe pas dans VAR x <- x */
  if (ts_rechercher_contexte(TABLE_SYMBOLES, CTXT) != NULL &&
      ts_rechercher_identificateur(TABLE_SYMBOLES, id, CTXT) != NULL) {
    erreur(p, "variable déjà déclarée : ", id);
  } else {
    s = ts_ajouter_identificateur(TABLE_SYMBOLES, CTXT, id, TYPE_ENTIER, 1);
    s->adr = prochaine_adr++;
    p->decla_var.id->memadr = s->adr;
  }
  visiter(p->decla_var.decla_suiv);
}

static void visiter(asa *p) {
  if (p == NULL) return;
  switch (p->type) {
  case typeID:
    resoudre(p);
    break;
  case typeOP:
    visiter(p->op.noeud[0]);
    visiter(p->op.noeud[1]);
    break;
  case typeCMP:
    visiter(p->op_cmp.exp1);
    visiter(p->op_cmp.exp2);
    break;
  case typeOPL:
    visiter(p->op_l.exp1);
    visiter(p->op_l.exp2);
    break;
  case typeDECLA_VAR:
    declarer(p);
    break;
  case typeAFFECTATION:
    visiter(p->affect.droite);
    visiter(p->affect.id);
    break;
  case typeECRIRE:
    visiter(p->ecrire.exp);
    break;
  case typeCOND:
    visiter(p->cond.exp);
    visiter(p->cond.cond_si);
    visiter(p->cond.cond_sinon);
    break;
  case typeBOUCLE:
    visiter(p->noeud_boucle.exp);
    visiter(p->noeud_boucle.list_insts);
    break;
  case typeLIST_INSTS:
    if (p->list_insts.inst->type == typeFCT)
      erreur(p, "les fonctions ALGO ne sont pas encore compilées : ",
             p->list_insts.inst->fct.func_name);
    else
      visiter(p->list_insts.inst);
    visiter(p->list_insts.suite);
    break;
  case typeFCT:
    snprintf(CTXT, sizeof(CTXT), "%s", p->fct.func_name);
    visiter(p->fct.decla_list);
    visiter(p->fct.inst);
    break;
  case typePROGAlgo:
    visiter(p->prog_algo.decla_list);
    visiter(p->prog_algo.fct_list);
    visiter(p->prog_algo.main);
    break;
  case typeNB:
  case typeBOOL:
  case typeLIRE:
    break;
  }
}

int semantic(asa *p, const char *srcname) {
  source = srcname;
  nb_erreurs = 0;
  prochaine_adr = RAM_OS_VAR_BASE;
  snprintf(CTXT, sizeof(CTXT), "%s", GLOBAL);
  TABLE_SYMBOLES = ts_init_table(CTXT);
  visiter(p);
  ts_free_table(TABLE_SYMBOLES);
  TABLE_SYMBOLES = NULL;
  return nb_erreurs;
}
