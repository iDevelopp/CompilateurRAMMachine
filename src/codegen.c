#include "codegen.h"

#include "ram_os.h"

/* Le résultat de chaque expression est laissé dans l'accumulateur (ACC). */

typedef struct {
  const char *nom;
  char mode; /* '#' immédiat, '@' indirect, ' ' direct, 0 sans opérande */
  int arg;
} instruction;

static instruction *code;
static int taille, capacite;
static int hauteur_pile;
static int debordement;

/* ajoute une instruction et retourne son numéro */
static int emettre(const char *nom, char mode, int arg) {
  if (taille == capacite) {
    int nouvelle = capacite == 0 ? 64 : 2 * capacite;
    instruction *tmp = realloc(code, (size_t)nouvelle * sizeof(*code));
    if (tmp == NULL) error_asa("échec allocation mémoire");
    code = tmp;
    capacite = nouvelle;
  }
  code[taille].nom = nom;
  code[taille].mode = mode;
  code[taille].arg = arg;
  return taille++;
}

/* émet un saut dont la cible sera fixée par `cibler_ici` */
static int saut(const char *nom) {
  return emettre(nom, ' ', -1);
}

/* fait pointer un saut sur la prochaine instruction émise */
static void cibler_ici(int numero) {
  code[numero].arg = taille;
}

static void generer(const asa *p);

static int est_simple(const asa *p) {
  return p->type == typeNB || p->type == typeBOOL || p->type == typeID;
}

/* ACC <- gauche `nom` droite, les opérandes étant évalués de gauche à droite */
static void operation(const char *nom, const asa *gauche, const asa *droite) {
  generer(gauche);
  if (droite->type == typeNB) {
    emettre(nom, '#', droite->nb.val);
  } else if (droite->type == typeBOOL) {
    emettre(nom, '#', droite->bool_value.booleen);
  } else if (est_simple(droite)) {
    emettre(nom, ' ', droite->memadr);
  } else {
    if (++hauteur_pile > RAM_OS_STK_MAX) debordement = 1;
    emettre("INC", ' ', RAM_OS_STK_REG);
    emettre("STORE", '@', RAM_OS_STK_REG);
    generer(droite);
    emettre("STORE", ' ', RAM_OS_TMP_REG);
    emettre("LOAD", '@', RAM_OS_STK_REG);
    emettre("DEC", ' ', RAM_OS_STK_REG);
    emettre(nom, ' ', RAM_OS_TMP_REG);
    hauteur_pile--;
  }
}

static void codeOP(const asa *p) {
  const char *nom = "MOD";
  switch (p->op.ope) {
  case '+': nom = "ADD"; break;
  case '-': nom = "SUB"; break;
  case '*': nom = "MUL"; break;
  case '/': nom = "DIV"; break;
  default: break;
  }
  operation(nom, p->op.noeud[0], p->op.noeud[1]);
}

/* ACC <- si_saut quand le saut `nom` est pris, 1 - si_saut sinon */
static void booleen(const char *nom, int si_saut) {
  int pris = saut(nom), fin;
  emettre("LOAD", '#', 1 - si_saut);
  fin = saut("JUMP");
  cibler_ici(pris);
  emettre("LOAD", '#', si_saut);
  cibler_ici(fin);
}

/* on compare à 0 la différence des deux opérandes */
static void codeCMP(const asa *p) {
  operation("SUB", p->op_cmp.exp1, p->op_cmp.exp2);
  switch (p->op_cmp.type) {
  case typeINF:    booleen("JUML", 1); break;
  case typeSUP:    booleen("JUMG", 1); break;
  case typeEGAL:   booleen("JUMZ", 1); break;
  case typeINF_EQ: booleen("JUMG", 0); break;
  case typeSUP_EQ: booleen("JUML", 0); break;
  case typeDIFT:   booleen("JUMZ", 0); break;
  }
}

/* ET et OU n'évaluent le second opérande que s'il est utile */
static void codeOPL(const asa *p) {
  int faux, suite, fin;
  generer(p->op_l.exp1);
  switch (p->op_l.type) {
  case typeNON:
    booleen("JUMZ", 1);
    break;
  case typeET:
    faux = saut("JUMZ");
    generer(p->op_l.exp2);
    cibler_ici(faux);
    booleen("JUMZ", 0);
    break;
  case typeOU:
    suite = saut("JUMZ");
    emettre("LOAD", '#', 1);
    fin = saut("JUMP");
    cibler_ici(suite);
    generer(p->op_l.exp2);
    booleen("JUMZ", 0);
    cibler_ici(fin);
    break;
  }
}

static void codeCOND(const asa *p) {
  int faux, fin;
  generer(p->cond.exp);
  faux = saut("JUMZ");
  generer(p->cond.cond_si);
  if (p->cond.cond_sinon == NULL) {
    cibler_ici(faux);
    return;
  }
  fin = saut("JUMP");
  cibler_ici(faux);
  generer(p->cond.cond_sinon);
  cibler_ici(fin);
}

static void codeBOUCLE(const asa *p) {
  int debut = taille, fin;
  generer(p->noeud_boucle.exp);
  fin = saut("JUMZ");
  generer(p->noeud_boucle.list_insts);
  emettre("JUMP", ' ', debut);
  cibler_ici(fin);
}

static void generer(const asa *p) {
  if (p == NULL) return;
  switch (p->type) {
  case typeNB:
    emettre("LOAD", '#', p->nb.val);
    break;
  case typeBOOL:
    emettre("LOAD", '#', p->bool_value.booleen);
    break;
  case typeID:
    emettre("LOAD", ' ', p->memadr);
    break;
  case typeLIRE:
    emettre("READ", 0, 0);
    break;
  case typeOP:
    codeOP(p);
    break;
  case typeCMP:
    codeCMP(p);
    break;
  case typeOPL:
    codeOPL(p);
    break;
  case typeDECLA_VAR:
    if (p->decla_var.decla_exp != NULL) {
      generer(p->decla_var.decla_exp);
      emettre("STORE", ' ', p->decla_var.id->memadr);
    }
    generer(p->decla_var.decla_suiv);
    break;
  case typeAFFECTATION:
    generer(p->affect.droite);
    emettre("STORE", ' ', p->affect.id->memadr);
    break;
  case typeECRIRE:
    generer(p->ecrire.exp);
    emettre("WRITE", 0, 0);
    break;
  case typeCOND:
    codeCOND(p);
    break;
  case typeBOUCLE:
    codeBOUCLE(p);
    break;
  case typeLIST_INSTS:
    generer(p->list_insts.inst);
    generer(p->list_insts.suite);
    break;
  case typeFCT:
    generer(p->fct.decla_list);
    generer(p->fct.inst);
    break;
  case typePROGAlgo:
    emettre("LOAD", '#', RAM_OS_STK_BASE);
    emettre("STORE", ' ', RAM_OS_STK_REG);
    generer(p->prog_algo.decla_list);
    generer(p->prog_algo.main);
    emettre("STOP", 0, 0);
    break;
  }
}

int codegen(const asa *p, const char *srcname) {
  taille = 0;
  hauteur_pile = 0;
  debordement = 0;
  generer(p);
  if (debordement)
    fprintf(stderr, "%s: expression trop imbriquée (pile de %d cases)\n", srcname, RAM_OS_STK_MAX);
  return debordement;
}

void ecrire_code(FILE *sortie) {
  for (int i = 0; i < taille; i++) {
    const instruction *ins = &code[i];
    if (ins->mode == 0)
      fprintf(sortie, "%-14s; %d\n", ins->nom, i);
    else if (ins->mode == ' ')
      fprintf(sortie, "%-6s%-8d; %d\n", ins->nom, ins->arg, i);
    else
      fprintf(sortie, "%-6s%c%-7d; %d\n", ins->nom, ins->mode, ins->arg, i);
  }
}

void liberer_code(void) {
  free(code);
  code = NULL;
  taille = capacite = 0;
}
