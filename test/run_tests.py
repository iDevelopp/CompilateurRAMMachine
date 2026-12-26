"""Tests de bout en bout : compile des programmes ALGO et les exécute.

Usage : python3 test/run_tests.py DOSSIER_BIN
Seule la bibliothèque standard est nécessaire.
"""

import random
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

BIN = Path(sys.argv.pop(1) if len(sys.argv) > 1 else "bin").resolve()
TEST = Path(__file__).resolve().parent


def lancer(*args, entree=""):
    return subprocess.run(
        [str(a) for a in args], input=entree, capture_output=True, text=True, timeout=30
    )


class Base(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.tmp = Path(tmp.name)
        self.ram = self.tmp / "sortie.ram"

    def compiler(self, source, *options):
        """Compile un fichier, ou un texte source."""
        if isinstance(source, str):
            texte, source = source, self.tmp / "source.algo"
            source.write_text(texte)
        return lancer(BIN / "arc", *options, source, self.ram)

    def executer(self, source, entrees=()):
        """Compile, exécute et retourne la liste des entiers écrits."""
        res = self.compiler(source)
        self.assertEqual(res.returncode, 0, res.stderr)
        res = lancer(BIN / "ramsim", self.ram, entree=" ".join(map(str, entrees)))
        self.assertEqual(res.returncode, 0, res.stderr)
        return [int(x) for x in res.stdout.split()]

    def valeur(self, expression):
        return self.executer(f"PROGRAMME()\nDEBUT\nECRIRE({expression})\nFIN\n")[0]

    def refuser(self, source, message):
        """La compilation échoue avec un message et n'écrit aucun fichier."""
        res = self.compiler(source)
        self.assertEqual(res.returncode, 1, res.stderr)
        self.assertIn(message, res.stderr)
        self.assertFalse(self.ram.exists())


class Programmes(Base):
    def programme(self, nom, entrees):
        return self.executer(TEST / "programmes" / nom, entrees)

    def test_factorielle(self):
        for n, attendu in [(0, 1), (1, 1), (5, 120), (10, 3628800)]:
            self.assertEqual(self.programme("factorielle.algo", [n]), [attendu])

    def test_pgcd(self):
        for a, b, attendu in [(48, 18, 6), (18, 48, 6), (7, 0, 7), (17, 5, 1)]:
            self.assertEqual(self.programme("pgcd.algo", [a, b]), [attendu])

    def test_premiers(self):
        self.assertEqual(self.programme("premiers.algo", [30]), [2, 3, 5, 7, 11, 13, 17, 19, 23, 29])
        self.assertEqual(self.programme("premiers.algo", [1]), [])

    def test_signe(self):
        for x, attendu in [(12, 1), (0, 0), (-3, -1)]:
            self.assertEqual(self.programme("signe.algo", [x]), [attendu])


class Langage(Base):
    def test_priorites(self):
        self.assertEqual(self.valeur("(12+3)*4 - 7/2*(1-8)"), 81)
        self.assertEqual(self.valeur("20 - 5 - 3"), 12)
        self.assertEqual(self.valeur("1 + 2 < 4"), 1)
        self.assertEqual(self.valeur("NON 1 = 2"), 1)
        self.assertEqual(self.valeur("VRAI OU FAUX ET FAUX"), 1)

    def test_division_tronquee_vers_zero(self):
        self.assertEqual(self.valeur("(0-7)/2"), -3)
        self.assertEqual(self.valeur("(0-7)%2"), -1)

    def test_comparaisons(self):
        for op, attendus in {
            "<": (1, 0, 0), ">": (0, 0, 1), "=": (0, 1, 0),
            "<=": (1, 1, 0), ">=": (0, 1, 1), "!=": (1, 0, 1),
        }.items():
            for (a, b), attendu in zip([(1, 2), (2, 2), (3, 2)], attendus):
                self.assertEqual(self.valeur(f"{a} {op} {b}"), attendu, f"{a} {op} {b}")

    def test_evaluation_paresseuse(self):
        self.assertEqual(self.valeur("FAUX ET 1/0 = 1"), 0)
        self.assertEqual(self.valeur("VRAI OU 1/0 = 1"), 1)

    def test_operandes_lus_de_gauche_a_droite(self):
        source = "PROGRAMME()\nDEBUT\nECRIRE(LIRE() - LIRE())\nFIN\n"
        self.assertEqual(self.executer(source, [10, 3]), [7])

    def test_condition_de_boucle_reevaluee(self):
        """La dernière instruction du corps ne laisse pas i dans l'accumulateur."""
        source = (
            "PROGRAMME()\nVAR i <- 3, s\nDEBUT\nTQ i > 0 FAIRE\n"
            "i <- i - 1\ns <- s + 10\nFTQ\nECRIRE(s)\nFIN\n"
        )
        self.assertEqual(self.executer(source), [30])

    def test_affectation_en_chaine(self):
        source = "PROGRAMME()\nVAR a, b\nDEBUT\na <- b <- 3\nECRIRE(a+b)\nFIN\n"
        self.assertEqual(self.executer(source), [6])

    def test_variable_locale_masque_la_globale(self):
        source = "VAR x <- 1, y <- 5\nPROGRAMME()\nVAR x <- 2\nDEBUT\nECRIRE(x)\nECRIRE(y)\nFIN\n"
        self.assertEqual(self.executer(source), [2, 5])

    def test_mise_en_page_libre(self):
        source = "\n// titre\n\nPROGRAMME()\r\n\nDEBUT\n\n\tSI 1 ALORS ECRIRE(4)\nFSI // fin\n\nFIN"
        self.assertEqual(self.executer(source), [4])

    def test_instruction_expression(self):
        self.assertEqual(self.executer(TEST / "exemple1.algo"), [])

    def test_sortie_par_defaut(self):
        source = self.tmp / "p.algo"
        source.write_text("PROGRAMME()\nDEBUT\n1\nFIN\n")
        res = subprocess.run([BIN / "arc", source], cwd=self.tmp, timeout=30)
        self.assertEqual(res.returncode, 0)
        self.assertTrue((self.tmp / "a.ram").exists())

    def test_option_asa(self):
        source = (
            "VAR g\nALGO f(a, b)\nVAR c\nDEBUT\na\nFIN\nPROGRAMME()\nDEBUT\n"
            "SI NON VRAI ALORS\ng <- 1+2\nSINON\nECRIRE(LIRE())\nFSI\n"
            "TQ g < 1 ET FAUX FAIRE\ng\nFTQ\nFIN\n"
        )
        lignes = self.compiler(source, "--asa").stdout.split("\n")
        for attendu in [
            "PROG_ALGO", "  DECLA_VAR g", "  FCT f", "    SI", "      OPL NON", "    SINON",
            "      AFFECTATION g", "        OP +", "          NB 1", "        LIRE", "    TQ",
            "        CMP <",
        ]:
            self.assertIn(attendu, lignes)


class Erreurs(Base):
    def corps(self, texte):
        return f"PROGRAMME()\nVAR x\nDEBUT\n{texte}\nFIN\n"

    def test_exemples_non_pris_en_charge(self):
        """Tableaux et fonctions de l'énoncé : refus explicite, jamais de code faux."""
        self.refuser(TEST / "exemple3.algo", "exemple3.algo:2:7: caractère '[' inattendu")
        self.refuser(TEST / "exemple4.algo", "caractère '@' inattendu")
        source = "ALGO f(a)\nDEBUT\na\nFIN\n" + self.corps("x <- 1")
        self.refuser(source, "les fonctions ALGO ne sont pas encore compilées : f")

    def test_variable_non_declaree(self):
        self.refuser(TEST / "exemple2.algo", "exemple2.algo:6: variable non déclarée : a")
        self.refuser(TEST / "exemple2bis.algo", "variable non déclarée : b")
        self.refuser("PROGRAMME()\nVAR x <- x\nDEBUT\n1\nFIN\n", "variable non déclarée : x")

    def test_variable_deja_declaree(self):
        self.refuser("PROGRAMME()\nVAR x, x\nDEBUT\n1\nFIN\n", "variable déjà déclarée : x")

    def test_syntaxe(self):
        self.refuser(self.corps("SI x ALORS\nx <- 1"), "syntax error")
        self.refuser(self.corps("x <- (1 + 2"), "source.algo:4:12: syntax error")
        self.refuser(self.corps("1 < 2 < 3"), "syntax error")

    def test_lexique(self):
        self.refuser(self.corps("x <- 32768"), "nombre trop grand")
        self.refuser(self.corps("x <- 99999999999999999999"), "nombre trop grand")
        self.refuser(self.corps("x <- " + "a" * 32), "identificateur trop long")
        self.assertEqual(self.executer(self.corps("ECRIRE(32767)")), [32767])

    def test_pile(self):
        def imbriquee(n):
            return "1+(" * n + "1+1" + ")" * n
        self.refuser(self.corps(imbriquee(33)), "expression trop imbriquée")
        self.assertEqual(self.valeur(imbriquee(32)), 34)

    def test_fichiers_et_arguments(self):
        self.assertIn("usage", lancer(BIN / "arc").stderr)
        self.assertEqual(lancer(BIN / "arc", self.tmp / "absent.algo").returncode, 1)
        res = lancer(BIN / "arc", TEST / "exemple1.algo", self.tmp / "absent" / "x.ram")
        self.assertEqual(res.returncode, 1)


class Simulateur(Base):
    def simuler(self, texte, entree=""):
        fichier = self.tmp / "p.ram"
        fichier.write_text(texte)
        return lancer(BIN / "ramsim", fichier, entree=entree)

    def test_somme_de_reference(self):
        """Moyenne d'une liste terminée par 0, exemple du cours de J.-P. Zanotti."""
        texte = (
            "LOAD #0\nSTORE 1\nSTORE 2\nREAD\nJUMZ 9\nADD 2\nSTORE 2\nINC 1\nJUMP 3\n"
            "LOAD 2 ; total\nDIV 1\nWRITE\nSTOP\n"
        )
        self.assertEqual(self.simuler(texte, "4 8 9 0").stdout, "7\n")

    def test_adressage_indirect(self):
        texte = "NOP\nLOAD #7\nSTORE 1\nLOAD #5\nSTORE @1\nJUMP @1\nSTOP\nLOAD 7\nWRITE\nSTOP\n"
        self.assertEqual(self.simuler(texte).stdout, "5\n")

    def test_erreurs(self):
        for texte, message in [
            ("FOO\n", "instruction inconnue"),
            ("LOAD\n", "nombre d'opérandes"),
            ("STOP 1\n", "nombre d'opérandes"),
            ("LOAD x\n", "opérande invalide"),
            ("STORE #1\n", "immédiat interdit"),
            ("LOAD 5000\n", "hors de la mémoire"),
            ("JUMP 9\n", "saut hors du programme"),
            ("DIV #0\nSTOP\n", "division par zéro"),
            ("READ\nSTOP\n", "entrée épuisée"),
            ("NOP\n", "sans STOP"),
            ("JUMP 0\n", "nombre maximal"),
            ("LOAD #9223372036854775807\nADD #1\n", "dépassement"),
            ("LOAD #-9223372036854775807\nSUB #1\nDIV #-1\n", "dépassement"),
        ]:
            with self.subTest(texte=texte):
                res = self.simuler(texte)
                self.assertEqual(res.returncode, 1)
                self.assertIn(message, res.stderr)
        self.assertIn("entrée invalide", self.simuler("READ\nSTOP\n", "3x").stderr)
        self.assertIn("usage", lancer(BIN / "ramsim").stderr)
        self.assertEqual(lancer(BIN / "ramsim", self.tmp / "absent").returncode, 1)
        self.assertIn("trop long", self.simuler("NOP\n" * 65537).stderr)


def tronquer(a, b):
    """Division entière du C, tronquée vers zéro."""
    q = abs(a) // abs(b)
    return q if (a < 0) == (b < 0) else -q


OPERATIONS = {
    "+": lambda a, b: a + b,
    "-": lambda a, b: a - b,
    "*": lambda a, b: a * b,
    "/": tronquer,
    "%": lambda a, b: a - b * tronquer(a, b),
    "<": lambda a, b: int(a < b),
    ">": lambda a, b: int(a > b),
    "=": lambda a, b: int(a == b),
    "<=": lambda a, b: int(a <= b),
    ">=": lambda a, b: int(a >= b),
    "!=": lambda a, b: int(a != b),
    "ET": lambda a, b: int(bool(a and b)),
    "OU": lambda a, b: int(bool(a or b)),
}


class Differentiel(Base):
    """Expressions aléatoires, comparées à une évaluation indépendante."""

    def expression(self, rng, variables, profondeur):
        if profondeur == 0 or rng.random() < 0.15:
            if rng.random() < 0.5:
                return rng.choice(list(variables.items()))
            n = rng.randint(0, 50)
            return str(n), n
        if rng.random() < 0.1:
            texte, val = self.expression(rng, variables, profondeur - 1)
            return f"(NON {texte})", int(not val)
        op = rng.choice(list(OPERATIONS))
        ta, a = self.expression(rng, variables, profondeur - 1)
        tb, b = self.expression(rng, variables, profondeur - 1)
        if op in "/%" and b == 0:
            op = "+"
        return f"({ta} {op} {tb})", OPERATIONS[op](a, b)

    def test_expressions_aleatoires(self):
        rng = random.Random(2024)
        variables = {"x": 7, "y": -12, "z": 0}
        lignes, attendus = [], []
        for _ in range(500):
            texte, val = self.expression(rng, variables, rng.randint(1, 4))
            lignes.append(f"ECRIRE({texte})")
            attendus.append(val)
        source = "PROGRAMME()\nVAR x <- 7, y <- 0-12, z\nDEBUT\n" + "\n".join(lignes) + "\nFIN\n"
        self.assertEqual(self.executer(source), attendus)


if __name__ == "__main__":
    unittest.main()
