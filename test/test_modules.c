/* Tests unitaires de l'arbre abstrait et de la table des symboles. */
#include "asa.h"
#include "ts.h"

static int nb_checks = 0, nb_echecs = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    nb_checks++;                                                        \
    if (!(cond)) {                                                      \
      nb_echecs++;                                                      \
      fprintf(stderr, "%s:%d: échec : %s\n", __FILE__, __LINE__, #cond); \
    }                                                                   \
  } while (0)

static void test_table_symboles(void) {
  table_symb t = ts_init_table("global");
  symbole *x, *y;

  CHECK(ts_rechercher_identificateur(t, "x", "global") == NULL);
  x = ts_ajouter_identificateur(t, "global", "x", TYPE_ENTIER, 1);
  y = ts_ajouter_identificateur(t, "global", "y", TYPE_TABLEAU, 1);
  CHECK(x != y);
  CHECK(ts_rechercher_identificateur(t, "x", "global") == x);
  CHECK(ts_rechercher_identificateur(t, "y", "global") == y);
  CHECK(ts_rechercher_identificateur(t, "z", "global") == NULL);

  /* un contexte est créé à la demande et isole ses identificateurs */
  CHECK(ts_rechercher_contexte(t, "f") == NULL);
  CHECK(ts_ajouter_identificateur(t, "f", "x", TYPE_PTR, 1) != x);
  ts_ajouter_identificateur(t, "f", "g", TYPE_FCT, 1);
  CHECK(ts_rechercher_contexte(t, "f") != NULL);
  CHECK(ts_rechercher_identificateur(t, "y", "f") == NULL);

  /* les doublons renvoient l'élément existant */
  CHECK(ts_ajouter_identificateur(t, "global", "x", TYPE_ENTIER, 1) == x);
  CHECK(ts_ajouter_contexte(t, "f") == ts_rechercher_contexte(t, "f"));

  /* un nom trop long est tronqué, il ne déborde pas sur les champs voisins */
  symbole *l = ts_ajouter_identificateur(t, "global", "un_identificateur_bien_plus_long_que_la_limite",
                                         TYPE_ENTIER, 1);
  CHECK(strlen(l->id) == ID_SIZE_MAX - 1 && l->type == TYPE_ENTIER && l->next == NULL);

  ts_print(t);
  ts_print(NULL);
  ts_free_table(t);
  ts_free_table(NULL);
}

static void test_arbre(void) {
  asa *a = creer_noeudDECLA_VAR(creer_feuilleID("a", 1), NULL, NULL, 1);
  asa *b = creer_noeudDECLA_VAR(creer_feuilleID("b", 2), creer_feuilleNB(3, 2), NULL, 2);
  asa *op = creer_noeudOP('*', creer_feuilleNB(2, 3), creer_feuilleBOOL(1, 3), 3);

  CHECK(concat_DECLA_VAR(NULL, a) == a);
  CHECK(concat_DECLA_VAR(a, b) == a);
  CHECK(a->decla_var.decla_suiv == b);
  CHECK(b->ligne == 2 && b->decla_var.decla_exp->nb.val == 3);
  CHECK(op->type == typeOP && op->op.noeud[1]->bool_value.booleen == 1);
  CHECK(strcmp(str_cmp(typeSUP_EQ), ">=") == 0);
  free_asa(a);
  free_asa(op);
  free_asa(NULL);
}

int main(void) {
  test_table_symboles();
  test_arbre();
  fprintf(stderr, "%d vérifications, %d échec(s)\n", nb_checks, nb_echecs);
  return nb_echecs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
