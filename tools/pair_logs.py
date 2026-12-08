#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""pair_logs.py - APPARIE LES JOURNAUX DES DEUX JEUX PAR IDENTIFIANT DE DEMANDE (lot B, audit des objets, 2026-12-08).

A QUOI ÇA SERT.  Un échange d'objet entre les deux jeux porte un identifiant de demande (ex. 737549124). Chaque jeu écrit
ses lignes sur cet identifiant dans son propre journal. Ce script lit les deux journaux (lecture seule), range les lignes
par identifiant, et liste les échanges où UN CÔTÉ A DÉTRUIT SA COPIE SANS QUE L'AUTRE AIT POSÉ L'OBJET (perte possible),
les échanges où un côté a posé pendant que l'autre a rendu sa copie (double possible), et les « oui » sans pose vue sur le
même jeu (le motif des 10 viandes du 2026-12-08).

CE QU'IL NE FAIT PAS.  Il ne modifie aucun fichier, n'écrit rien sur le disque, ne lance rien. Il ne prouve pas une perte :
il montre où regarder. Une ligne absente peut venir d'un plafond de lignes (la ligne « IN line written » n'est écrite que
pour les 20 premières puis une sur 100), d'une coupe du milieu du journal ou d'une rotation : le rapport le dit à chaque fois.

UTILISATION
    python tools/pair_logs.py --hote LOG [LOG ...] --ami LOG [LOG ...] [--tous] [--id 737549124]
    python tools/pair_logs.py --essai          (essai du script sur deux petits journaux inventés, sans fichier)
  Un LOG peut être un fichier .txt (shared_wastelands_log.txt, .prev.txt, .start.txt...) ou un .zip de rapport de bug :
  le zip est lu sur place (jamais extrait), seuls ses fichiers shared_wastelands_log*.txt sont lus.
  Les temps (premier nombre de chaque ligne) sont en secondes depuis le lancement de CHAQUE jeu : ils ne se comparent pas
  d'un jeu à l'autre.

Python 3 standard seulement.
"""

import argparse
import os
import re
import sys
import zipfile

# ---- ce que dit une ligne sur un identifiant ----------------------------------------------------------------------------
# Chaque motif donne une ÉTIQUETTE. Les étiquettes se rangent en familles :
#   POSE    l'objet a été ajouté chez ce jeu (preneur d'une prise, propriétaire d'un don)
#   DETRUIT ce jeu a détruit sa propre copie (propriétaire d'une prise après le oui de l'autre, donneur après le oui)
#   MONTRE  le preneur a réglé « oui » et détruit la copie montrée (elle n'est réelle que si la pose a eu lieu chez lui)
#   RENDU   ce jeu a remis sa copie (refus, délai, garantie rendue, retour)
#   DOUBLE  le jeu dit lui-même qu'un double est possible
#   AUTRE   une ligne qui cite l'identifiant, sans verdict
RULES = [
    ("DOUBLE", "PLACED après garantie rendue", re.compile(r"arrived AFTER its escrow was handed back")),
    ("POSE", "registre IN preneur", re.compile(r"ledger line: IN role=requester\b")),
    ("POSE", "registre IN propriétaire", re.compile(r"ledger line: IN role=owner\b")),
    ("POSE", "ligne IN avant la pose, posé", re.compile(r"IN line written before the placement; placed at")),
    ("POSE", "prise vers un sac posée", re.compile(r"gz-pack-take placed")),
    ("POSE", "don construit ici", re.compile(r"\bgive\b.*\bbuilt here\b(?!.*could not)")),
    ("DETRUIT", "registre OUT propriétaire", re.compile(r"ledger line: OUT role=owner\b")),
    ("DETRUIT", "registre OUT donneur", re.compile(r"ledger line: OUT role=requester\b")),
    ("DETRUIT", "don réglé, garantie détruite", re.compile(r"closed \(the give stood: its escrow was destroyed\)")),
    ("DETRUIT", "remise close sur PLACED ok=1", re.compile(r"closed \(PLACED ok=1\)")),
    ("DETRUIT", "garantie réglée par PLACED ok=1", re.compile(r"escrowed TAKE \d+ settled by .*PLACED ok=1")),
    ("MONTRE", "réglé oui, copie montrée détruite", re.compile(r"settle take \d+ .*outcome=yes(?!-noSplit)")),
    ("MONTRE", "réglé oui sans division", re.compile(r"settle take \d+ .*outcome=yes-noSplit")),
    ("RENDU", "réglé non (refus, délai, pose ratée)", re.compile(r"settle take \d+ .*outcome=(refused|lapsed|ourHalfFailed|holderMoved)")),
    ("RENDU", "remise close sur PLACED ok=0", re.compile(r"closed \(PLACED ok=0\)")),
    ("RENDU", "registre REV (annulé)", re.compile(r"ledger line: REV\b")),
    ("RENDU", "garantie rendue au propriétaire", re.compile(r"handed back|escrow: nothing heard|put back")),
    ("RENDU", "demande refusée", re.compile(r"REFUSED")),
    ("RENDU", "don revenu (délai)", re.compile(r"\bgive \d+ .*lapsed with no answer")),
]

# Où se trouve l'identifiant dans une ligne. Les identifiants de demande partent d'une base au hasard à chaque lancement :
# ce sont de grands nombres (6 à 10 chiffres). Les coordonnées (ex. -514597) et les uid (5 chiffres) ne passent pas.
ID_PATTERNS = [
    re.compile(r"\b\d{1,2}/(\d{6,10})/\d{1,2}\b"),          # 0/737549124/1 (demandeur/identifiant/détenteur)
    re.compile(r"\bmsg=(\d{6,10})\b"),
    re.compile(r"\b(?:take|give|TAKE|GIVE|hold|land|request|confirm|revoke|REVOKE|PLACED)\s+(\d{6,10})\b"),
    re.compile(r"\bid=(\d{6,10})\b"),
    re.compile(r"\bfor TAKE (\d{6,10})\b"),
]
LINE_TIME = re.compile(r"^\s*(\d+(?:\.\d+)?)\s")
INTEREST = re.compile(r"\[(ITEMS|OWNSAVE|GROUND|SHOP)\]")


def read_texts(path):
    """[(nom, lignes)] pour un .txt ou pour chaque journal d'un .zip (lu sur place)."""
    out = []
    if path.lower().endswith(".zip"):
        with zipfile.ZipFile(path, "r") as z:
            for name in sorted(z.namelist()):
                base = os.path.basename(name)
                if base.startswith("shared_wastelands_log") and base.endswith(".txt"):
                    data = z.read(name).decode("utf-8", errors="replace")
                    out.append((os.path.basename(path) + ":" + base, data.splitlines()))
    else:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            out.append((os.path.basename(path), f.read().splitlines()))
    return out


def ids_in(line):
    found = []
    for p in ID_PATTERNS:
        for m in p.finditer(line):
            v = m.group(1)
            if v not in found:
                found.append(v)
    return found


def classify(line):
    for fam, label, rx in RULES:
        if rx.search(line):
            return fam, label
    return "AUTRE", "cite l'identifiant"


class Ev(object):
    __slots__ = ("side", "fam", "label", "src", "lineno", "time", "text")

    def __init__(self, side, fam, label, src, lineno, time, text):
        self.side, self.fam, self.label, self.src, self.lineno, self.time, self.text = side, fam, label, src, lineno, time, text


def collect(side, texts, table):
    """Range chaque ligne utile de `texts` dans table[id] (une liste d'Ev)."""
    n = 0
    for src, lines in texts:
        for i, line in enumerate(lines, 1):
            if not INTEREST.search(line):
                continue
            ids = ids_in(line)
            if not ids:
                continue
            fam, label = classify(line)
            m = LINE_TIME.match(line)
            t = m.group(1) if m else "?"
            for v in ids:
                table.setdefault(v, []).append(Ev(side, fam, label, src, i, t, line.strip()))
                n += 1
    return n


def fams(evs, side):
    return set(e.fam for e in evs if e.side == side)


def judge(evs):
    """Les constats sur un identifiant : liste de (gravité, phrase). 1 = perte possible, 2 = double possible, 3 = à voir,
    4 = non apparié (l'autre journal ne cite pas cet identifiant : rien ne se conclut)."""
    out = []
    sides = ("hote", "ami")
    other = {"hote": "ami", "ami": "hote"}
    seen = set(e.side for e in evs)
    for s in sides:
        f, g = fams(evs, s), fams(evs, other[s])
        if "DETRUIT" in f and "POSE" not in g:
            if other[s] in seen:
                out.append((1, "le jeu %s a DÉTRUIT sa copie, et le journal %s ne montre aucune pose de cet objet" % (nom(s), nom(other[s]))))
            else:
                out.append((4, "le jeu %s a DÉTRUIT sa copie ; le journal %s ne cite jamais cet identifiant "
                               "(autre session, journal coupé ou tourné, ou journal manquant)" % (nom(s), nom(other[s]))))
        if "POSE" in f and "RENDU" in g and "DETRUIT" not in g:
            out.append((2, "le jeu %s a POSÉ l'objet pendant que le jeu %s a rendu sa copie : double possible" % (nom(s), nom(other[s]))))
        if "DOUBLE" in f:
            out.append((2, "le jeu %s écrit lui-même qu'un double est possible (PLACED arrivé après la garantie rendue)" % nom(s)))
        if "MONTRE" in f and "POSE" not in f:
            out.append((3, "le jeu %s a réglé « oui » sans ligne de pose chez lui (la ligne IN est plafonnée : "
                           "20 premières puis une sur 100 ; le registre IN, s'il est allumé, tranche)" % nom(s)))
    return out


def nom(side):
    return "de l'hôte" if side == "hote" else "de l'ami"


def report(table, show_all=False, only=None, out=sys.stdout):
    ids = sorted(table.keys(), key=lambda v: (min(float(e.time) if e.time != "?" else 0.0 for e in table[v]), v))
    if only:
        ids = [v for v in ids if v == only]
    both = sum(1 for v in ids if set(e.side for e in table[v]) == {"hote", "ami"})
    counts = {1: 0, 2: 0, 3: 0, 4: 0}
    blocks = []
    for v in ids:
        evs = table[v]
        cs = judge(evs)
        for g, _ in cs:
            counts[g] += 1
        if not cs and not show_all and not only:
            continue
        b = ["", "== demande %s  (%d lignes : hôte %d, ami %d)" % (v, len(evs), sum(1 for e in evs if e.side == "hote"),
                                                              sum(1 for e in evs if e.side == "ami"))]
        for g, phrase in cs:
            b.append("   [%s] %s" % ({1: "PERTE POSSIBLE", 2: "DOUBLE POSSIBLE", 3: "A VOIR", 4: "NON APPARIE"}[g], phrase))
        for e in evs:
            b.append("   %-4s %-8s t=%-10s %s:%d  %s" % (e.side, e.fam, e.time, e.src, e.lineno, e.label))
        blocks.append("\n".join(b))
    out.write("Identifiants vus : %d (dans les deux journaux : %d)\n" % (len(ids), both))
    out.write("Constats : %d perte(s) possible(s), %d double(s) possible(s), %d à voir, %d non apparié(s)\n"
              % (counts[1], counts[2], counts[3], counts[4]))
    for b in blocks:
        out.write(b + "\n")
    return counts


# ---- essai sur deux journaux inventés --------------------------------------------------------------------------------
ESSAI_HOTE = [
    "100.000 KenshiCoop: [ITEMS] T-889 take transfer 0/737549124/1: IN line written before the placement; placed at 0,0 (0 -> 1) (itemHandover in)",
    "100.001 KenshiCoop: [ITEMS] T-338 settle take 737549124 box 'x@1,2@3,4,5' backpack_content 0,0 sid=a.mod held=item outcome=yes absorbed=0 holderMoved=0",
    "100.002 KenshiCoop: [OWNSAVE] mmo6 ledger line: IN role=requester uid=19461 item='a.mod' qty=1 peer=p1 msg=737549124 fileLines=512",
    "101.000 KenshiCoop: [ITEMS] T-338 settle take 737549125 box 'x@1,2@3,4,5' backpack_content 1,0 sid=a.mod held=item outcome=yes absorbed=0 holderMoved=0",
    "102.000 KenshiCoop: [ITEMS] T-338 settle take 737549126 box 'x@1,2@3,4,5' backpack_content 2,0 sid=a.mod held=item outcome=refused absorbed=0 holderMoved=0",
    "103.000 KenshiCoop: [OWNSAVE] mmo6 ledger line: IN role=requester uid=19461 item='a.mod' qty=1 peer=p1 msg=737549127 fileLines=512",
    "104.000 KenshiCoop: [GROUND] record ground.3 gen=4 rows=2 stamp=1234567890 kept",
    "105.000 KenshiCoop: [ITEMS] T-889 hand-over transfer 0/737549200/1 closed (the give stood: its escrow was destroyed); CLOSED 1 to slot 1",
]
ESSAI_AMI = [
    "50.000 KenshiCoop: [OWNSAVE] mmo6 ledger line: OUT role=owner uid=1 item='a.mod' qty=1 peer=p0 msg=737549124 fileLines=10",
    "51.000 KenshiCoop: [OWNSAVE] mmo6 ledger line: OUT role=owner uid=1 item='a.mod' qty=1 peer=p0 msg=737549125 fileLines=11",
    "52.000 KenshiCoop: [ITEMS] item request 737549126 REFUSED by the owner of uid 1 - nothing changed here.",
    "53.000 KenshiCoop: [ITEMS] inv7c: escrow: nothing heard for 5 minutes - TAKE 737549127 handed back to the owner first (D6)",
]


def essai():
    table = {}
    collect("hote", [("essai_hote.txt", ESSAI_HOTE)], table)
    collect("ami", [("essai_ami.txt", ESSAI_AMI)], table)
    fails = []

    def want(cond, what):
        if not cond:
            fails.append(what)

    want(set(table.keys()) == {"737549124", "737549125", "737549126", "737549127", "737549200"},
         "les identifiants lus (la ligne GROUND stamp= ne compte pas)")
    want([g for g, p in judge(table["737549200"])] == [4], "200 : détruit chez l'hôte, l'ami ne le cite pas - non apparié, pas une perte")
    want(judge(table["737549124"]) == [], "124 : détruit chez l'ami, posé chez l'hôte - rien à dire")
    j125 = judge(table["737549125"])
    want(any(g == 1 and "DÉTRUIT" in p for g, p in j125), "125 : détruit chez l'ami sans pose chez l'hôte - perte possible")
    want(any(g == 3 for g, p in j125), "125 : oui chez l'hôte sans ligne de pose - à voir")
    want(judge(table["737549126"]) == [], "126 : refusé des deux côtés - rien à dire")
    want(any(g == 2 for g, p in judge(table["737549127"])), "127 : posé chez l'hôte, rendu chez l'ami - double possible")
    want(ids_in("x -514597,36485 uid=19461") == [], "une coordonnée ou un uid n'est pas un identifiant")
    if fails:
        for f in fails:
            print("ESSAI RATÉ : " + f)
        return 1
    print("essai réussi : 8 vérifications")
    return 0


def main(argv):
    try:
        sys.stdout.reconfigure(errors="replace")
    except AttributeError:
        pass
    ap = argparse.ArgumentParser(description="Apparie les journaux des deux jeux par identifiant de demande (lecture seule).")
    ap.add_argument("--hote", nargs="+", default=[], help="journal(aux) de l'hôte (.txt ou .zip)")
    ap.add_argument("--ami", nargs="+", default=[], help="journal(aux) de l'ami (.txt ou .zip)")
    ap.add_argument("--tous", action="store_true", help="montrer aussi les échanges sans constat")
    ap.add_argument("--id", default=None, help="ne montrer que cet identifiant")
    ap.add_argument("--essai", action="store_true", help="essai du script sur deux petits journaux inventés")
    a = ap.parse_args(argv)
    if a.essai:
        return essai()
    if not a.hote or not a.ami:
        ap.error("il faut --hote et --ami (ou --essai)")
    table = {}
    nh = sum(collect("hote", read_texts(p), table) for p in a.hote)
    na = sum(collect("ami", read_texts(p), table) for p in a.ami)
    print("Lignes utiles : hôte %d, ami %d" % (nh, na))
    if na == 0 or nh == 0:
        print("ATTENTION : un des deux journaux n'a aucune ligne d'échange - rien ne peut être apparié.")
    counts = report(table, a.tous, a.id)
    return 1 if counts[1] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
