#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>

#include "asa.h"

/* Génère le code du programme en mémoire. L'arbre doit avoir été validé par
 * semantic(). Retourne 0, ou 1 si une expression déborde de la pile. */
int codegen(const asa *p, const char *srcname);

void ecrire_code(FILE *sortie);
void liberer_code(void);

#endif
