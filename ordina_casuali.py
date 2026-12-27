#!/usr/bin/env python3
"""Array casuali ordinati da array.Sort e da Python (change sort-e-compare): ordine naturale e con un confronto, stabilita'
compresa.   ordina_casuali.py <primo seme> <quanti> <cartella> <interprete>"""
import os, random, subprocess, sys
from functools import cmp_to_key
qui = os.path.dirname(os.path.abspath(__file__))
primo, quanti, cartella, interprete = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], sys.argv[4]
TESTA = """func int! resto(int a, int b) <Compare[int]> pure
  if a = nil or b = nil
    result := iif(a = b, 0, iif(a = nil, 1, -1))
  else
    result := iif(a mod 10 < b mod 10, -1, iif(a mod 10 > b mod 10, 1, 0))
  end
end
func int! guasto(int a, int b) <Compare[int]> pure
  result := iif(a = nil or b = nil, 1, iif((a * 7 + b * 3) mod 3 = 0, 1, -1))
end
"""
def resto(a, b):
    if a is None or b is None: return 0 if a is b else 1 if a is None else -1
    return (a % 10 > b % 10) - (a % 10 < b % 10)
def scrivi(v): return "nil" if v is None else '"%s"' % v if isinstance(v, str) else repr(v)
def stampa(a): return "[" + ",".join("nil" if v is None else str(v) for v in a) + "]"
sbagliati = 0
for seme in range(primo, primo + quanti):
    r = random.Random(seme)
    righe, attese = [TESTA], []
    for _ in range(40):
        n = r.choice([0, 1, 2, 3, r.randrange(20), r.randrange(200)])
        genere = r.randrange(3)
        if genere == 0: a = [r.randrange(60) for _ in range(n)]
        elif genere == 1: a = [r.choice([r.randrange(9), float(r.randrange(9)), r.randrange(90) / 4]) for _ in range(n)]
        else: a = ["".join(r.choice("abZè1") for _ in range(r.randrange(4))) for _ in range(n)]
        a = [None if r.random() < .1 else v for v in a]
        t = "[" + ", ".join(map(scrivi, a)) + "]"
        chiave = (lambda v: (v is not None, v.encode() if isinstance(v, str) else v or 0))
        righe.append("? %s.Sort()" % t); attese.append(stampa(sorted(a, key=chiave)))
        if genere == 0:
            righe.append("? %s.Sort(resto)" % t); attese.append(stampa(sorted(a, key=cmp_to_key(resto))))
            # un confronto incoerente: finisce e non perde elementi
            righe.append("? %s.Sort(guasto).Sort()" % t); attese.append(stampa(sorted(a, key=chiave)))
    base = os.path.join(cartella, "ord%d" % seme)
    with open(base + ".cpl", "w") as f: f.write("\n".join(righe) + "\n")
    subprocess.run([os.path.join(qui, "cpl2-comp"), base + ".cpl"], check=True)
    p = subprocess.run([interprete, "-c", base], capture_output=True, text=True)
    if p.returncode or p.stdout.splitlines() != attese:
        sbagliati += 1
        print("seed %d: %s" % (seme, p.stderr.strip() or next(("%s, expected %s" % x for x in zip(p.stdout.splitlines(), attese) if x[0] != x[1]), "lines")))
print("ordina_casuali: %d programs, %d wrong" % (quanti, sbagliati))
sys.exit(sbagliati > 0)
