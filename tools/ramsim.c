/* Simulateur de la machine RAM : exécute un fichier .ram.
 *
 * Les entiers de READ sont lus sur stdin, ceux de WRITE affichés sur stdout.
 * Référence : https://zanotti.univ-tln.fr/ALGO/I31/MachineRAM.html */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { NB_REGISTRES = 1024, NB_INSTRUCTIONS = 65536, PAS_MAX = 10000000 };

typedef enum {
  LOAD, STORE, ADD, SUB, MUL, DIV, MOD, INC, DEC,
  JUMP, JUMZ, JUML, JUMG, READ, WRITE, STOP, NOP, NB_OPS
} operation;

static const char *const noms[NB_OPS] = {
  "LOAD", "STORE", "ADD", "SUB", "MUL", "DIV", "MOD", "INC", "DEC",
  "JUMP", "JUMZ", "JUML", "JUMG", "READ", "WRITE", "STOP", "NOP"
};

typedef struct { operation op; char mode; long arg; } instruction;

static instruction prog[NB_INSTRUCTIONS];
static long R[NB_REGISTRES]; /* R[0] est l'accumulateur */
static int taille, co;

static void erreur(const char *msg) {
  fprintf(stderr, "ramsim: instruction %d: %s\n", co, msg);
  exit(EXIT_FAILURE);
}

static void charger(FILE *f) {
  char ligne[256], nom[16], operande[32];
  while (fgets(ligne, sizeof(ligne), f) != NULL) {
    instruction ins = {NOP, ' ', 0};
    char *fin, *val = operande;
    int n, op;
    char *commentaire = strchr(ligne, ';');
    if (commentaire != NULL) *commentaire = '\0';
    n = sscanf(ligne, "%15s %31s", nom, operande);
    if (n < 1) continue;
    co = taille;
    for (op = 0; op < NB_OPS && strcmp(nom, noms[op]) != 0; op++) {}
    if (op == NB_OPS) erreur("instruction inconnue");
    if ((n == 2) != (op < READ)) erreur("nombre d'opérandes incorrect");
    if (taille == NB_INSTRUCTIONS) erreur("programme trop long");
    ins.op = (operation)op;
    if (n == 2) {
      if (*val == '#' || *val == '@') ins.mode = *val++;
      ins.arg = strtol(val, &fin, 10);
      if (fin == val || *fin != '\0') erreur("opérande invalide");
    }
    prog[taille++] = ins;
  }
}

static long *registre(long adr) {
  if (adr < 0 || adr >= NB_REGISTRES) erreur("adresse hors de la mémoire");
  return &R[adr];
}

/* registre désigné par un opérande direct ou indirect */
static long *cible(const instruction *ins) {
  if (ins->mode == '#') erreur("opérande immédiat interdit");
  return registre(ins->mode == '@' ? *registre(ins->arg) : ins->arg);
}

static long valeur(const instruction *ins) {
  return ins->mode == '#' ? ins->arg : *cible(ins);
}

static void sauter(const instruction *ins) {
  long n = ins->mode == '@' ? *registre(ins->arg) : ins->arg;
  if (n < 0 || n >= taille) erreur("saut hors du programme");
  co = (int)n - 1; /* co est incrémenté après l'instruction */
}

static void calculer(operation op, long v) {
  int trop_grand = 0;
  switch (op) {
  case ADD: trop_grand = __builtin_add_overflow(R[0], v, &R[0]); break;
  case SUB: trop_grand = __builtin_sub_overflow(R[0], v, &R[0]); break;
  case MUL: trop_grand = __builtin_mul_overflow(R[0], v, &R[0]); break;
  default: /* DIV et MOD */
    if (v == 0) erreur("division par zéro");
    if (v == -1 && R[0] == LONG_MIN) trop_grand = 1;
    else R[0] = op == DIV ? R[0] / v : R[0] % v;
    break;
  }
  if (trop_grand) erreur("dépassement de capacité");
}

static long lire_entier(void) {
  char mot[32], *fin;
  long v;
  if (scanf("%31s", mot) != 1) erreur("entrée épuisée");
  errno = 0;
  v = strtol(mot, &fin, 10);
  if (fin == mot || *fin != '\0' || errno != 0) erreur("entrée invalide");
  return v;
}

static void executer(void) {
  for (long pas = 0; pas < PAS_MAX; pas++, co++) {
    const instruction *ins;
    if (co >= taille) erreur("fin du programme sans STOP");
    ins = &prog[co];
    switch (ins->op) {
    case LOAD: R[0] = valeur(ins); break;
    case STORE: *cible(ins) = R[0]; break;
    case ADD: case SUB: case MUL: case DIV: case MOD:
      calculer(ins->op, valeur(ins));
      break;
    case INC: ++*cible(ins); break;
    case DEC: --*cible(ins); break;
    case JUMP: sauter(ins); break;
    case JUMZ: if (R[0] == 0) sauter(ins); break;
    case JUML: if (R[0] < 0) sauter(ins); break;
    case JUMG: if (R[0] > 0) sauter(ins); break;
    case READ: R[0] = lire_entier(); break;
    case WRITE: printf("%ld\n", R[0]); break;
    case NOP: break;
    case STOP: return;
    case NB_OPS: break;
    }
  }
  erreur("nombre maximal d'instructions atteint");
}

int main(int argc, char *argv[]) {
  FILE *f;
  if (argc != 2) {
    fprintf(stderr, "usage : %s programme.ram < entrees\n", argv[0]);
    return EXIT_FAILURE;
  }
  f = fopen(argv[1], "r");
  if (f == NULL) {
    perror(argv[1]);
    return EXIT_FAILURE;
  }
  charger(f);
  fclose(f);
  co = 0;
  executer();
  return EXIT_SUCCESS;
}
