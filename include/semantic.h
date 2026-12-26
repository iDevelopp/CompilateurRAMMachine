#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "asa.h"
#include "ts.h"

/* Déclare les variables, vérifie qu'elles existent et fixe leur adresse.
 * Retourne le nombre d'erreurs, chacune étant affichée sur stderr. */
int semantic(asa *p, const char *srcname);

#endif
