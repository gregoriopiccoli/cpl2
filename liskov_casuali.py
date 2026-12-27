#!/usr/bin/env python3
# Programmi casuali con classi normali e "not liskov", ridefinizioni e redef (change redef-e-liskov), per verify.
# Le dichiarazioni sono spesso sbagliate: l'interprete e verify devono dire la stessa cosa (stessa classe, stesso
# messaggio). Se le classi vanno bene, ogni procedura si chiama con -c su un oggetto di ogni classe e con ogni valore:
# un errore su una riga che verify da' per dimostrata, o su cui non dice niente, e' uno sbaglio di verify.
# Uso: liskov_casuali.py <primo seme> <quanti> <cartella> [<verify>]
import random, re, subprocess, sys, os
from concurrent.futures import ThreadPoolExecutor
qui = os.path.dirname(os.path.abspath(__file__))
primo, quanti, dir = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
VERIFY = sys.argv[4] if len(sys.argv) > 4 else qui + "/cpl2-verify"
TIPI = ["any", "int", "int!", "str", "bool", "int|str", "K0", "K0!", "K1", "K1!", "K2", "K3"]
VALORI = ["nil", "1", '"s"', "true", "K0()", "K1()", "K2()", "K3()"]
SOTTO = {"any": TIPI, "int": ["int", "int!"], "int|str": ["int|str", "int", "int!", "str"], "str": ["str"], "bool": ["bool"],
         "K0": ["K0", "K0!", "K1", "K1!", "K2", "K3"], "K0!": ["K0!", "K1!"], "K1": ["K1", "K1!", "K3"], "K1!": ["K1!"],
         "K2": ["K2"], "K3": ["K3"], "int!": ["int!"]}

def programma(seme):
    r = random.Random(seme)
    r2 = random.Random(seme + 10**6)                        # change liskov-sui-membri: liskov, a volte con il motivo
    def promesso(): return r2.choice(["", "", " liskov", ' liskov : "perche\' %d"' % r2.randint(1, 9)])
    v = ["class K0", "end", "class K1(K0)", "end", "class K2(K0)", "end", "class K3(K1)", "end"]
    classi = []            # (nome, basi, metodi: nome -> parametri, risultato; attributi: nome -> tipo)
    for i in range(r.randint(2, 5)):
        nome = "C%d" % i
        base = None if i == 0 or (i > 2 and r.random() < .2) else r.choice(classi)
        aperta = r.random() < .6
        met, att = (dict(base[2]), dict(base[3])) if base else ({}, {})
        if base is None:
            corpo = []
            for x in ("x", "y"):
                att[x] = r.choice(TIPI)
                corpo.append("  var %s %s" % (att[x], x) + promesso())
            met = {"m": [("p", r.choice(TIPI))], "g": [("p", r.choice(TIPI)), ("q", r.choice(TIPI))], "f": r.choice(TIPI[:-3])}
            nuovi = list(met)
        else:
            corpo = []
            for x in ("x", "y"):
                if r.random() < .35:
                    att[x] = r.choice(SOTTO[att[x]] if r.random() < .85 else TIPI)
                    corpo.append("  redef %s %s" % (att[x], x))
            nuovi = [n for n in met if r.random() < .5]
            for n in nuovi:
                caso = r.random()
                if n == "f":
                    met[n] = r.choice(SOTTO[met[n]] if caso < .8 else TIPI)
                elif caso < .45:
                    pass                                        # stessa firma
                elif caso < .6:
                    met[n] = met[n] + [("z%d" % i, r.choice(["int", "str", "any"]))]
                else:
                    met[n] = [(a, r.choice(SOTTO[t] if r.random() < .5 else TIPI)) for a, t in met[n]]
        intest = "class " + nome + ("(%s)" % base[0] if base else "") + (" not liskov" + r2.choice(["", ' : "si esplora"']) if aperta else r2.choice(["", "", ' liskov : "deciso"']))
        v.append(intest); v += corpo
        for n in nuovi:
            if n == "f":
                v += ["  func %s f()" % met[n] + promesso(), "    result := %s" % valore(r, met[n]), "  end"]
            else:
                v += ["  proc %s(%s)" % (n, ", ".join("%s %s" % (t, a) for a, t in met[n])) + promesso()]
                if r.random() < .4: v.append("    x := p")
                v.append("  end")
        senza = [x for x in "xy" if att[x].endswith("!")]       # un T! deve avere un valore alla fine della costruzione
        if senza: v += ["  proc Init()"] + ["    %s := %s" % (x, valore(r, att[x])) for x in senza] + ["  end"]
        v.append("end")
        classi.append((nome, base, met, att))
    prove = []
    for k in range(8):
        c = r.choice(classi)
        t1, t2 = r.choice(TIPI), r.choice(TIPI)
        v.append("proc t%d(%s! a, %s v, %s w)" % (k, c[0], t1, t2))
        def istr(c, rientro):
            g = len(c[2]["g"])
            caso = r.randint(0, 6)
            if caso == 0: s = "a.x := v"
            elif caso == 1: s = "a.y := w"
            elif caso == 2: s = "a.m(%s)" % r.choice(["v", "w", "p := v", r.choice(VALORI)])
            elif caso == 3: s = "a.g(%s)" % r.choice(["v, w", "q := v, p := w", "v", "v, w, 1"])
            elif caso == 4: s = "var %s r%d := a.f()" % (r.choice(TIPI), len(v))
            elif caso == 5: s = "var %s r%d := a.%s" % (r.choice(TIPI), len(v), r.choice("xy"))
            else: s = "a.m()"
            v.append(rientro + s)
        for _ in range(r.randint(1, 2)): istr(c, "  ")
        if r.random() < .5:
            d = r.choice(classi)
            v.append("  if is(a, %s)" % d[0]); istr(c, "    ")
            v.append("  else"); istr(c, "    "); v.append("  end")
        if r.random() < .5:
            v.append("  switch type a")
            for d in r.sample(classi, r.randint(1, min(3, len(classi)))):
                v.append("    case %s" % d[0]); istr(c, "      ")
            v.append("    else"); istr(c, "      "); v.append("  end")
        v.append("end")
        prove.append((k, c, classi))
    modulo, m = "\n".join(v) + "\n", "l%d" % seme
    v = ["import " + m, '? "PRONTO"', "from %s import K0, K1, K2, K3" % m, "var any o"]     # le prove in un altro programma: verify non le legge
    for k, c, _ in prove:
        for d in classi:
            e = d
            while e and e[0] != c[0]: e = e[1]
            if not e: continue
            for a in VALORI:
                for b in r.sample(VALORI, 5):
                    v += ["o := %s.%s()" % (m, d[0])]
                    for x in "xy":                             # attributi con un valore, quando il loro tipo lo accetta
                        if r.random() < .7: v += ["try", "  o.%s := %s" % (x, r.choice(VALORI)), "catch (error e)", "end"]
                    v += ["try", "  %s.t%d(o, %s, %s)" % (m, k, a, b), "catch (error e)", '  ? "E ", e.Module(), " ", e.Line(), " ", e.Message()', "end"]
    return modulo, "\n".join(v) + "\n"

def valore(r, t):
    v = {"int": "1", "int!": "1", "str": '"a"', "bool": "true", "any": "nil", "int|str": "2"}.get(t)
    return v or t.rstrip("!") + "()"

def prova(seme):
    n = "l%d" % seme
    f = os.path.join(dir, n)
    testo, uso = programma(seme)
    open(f + ".cpl", "w").write(testo)
    open(f + "u.cpl", "w").write(uso)
    if subprocess.run([qui + "/cpl2-comp", f + ".cpl", f + "u.cpl"]).returncode: return seme, "does not compile", 0, 0
    i = subprocess.run([qui + "/cpl2", "-c", f + "u"], capture_output=True, text=True, timeout=60)
    v = subprocess.run([VERIFY, "--all", f], capture_output=True, text=True, timeout=300)
    righe = v.stdout.split("\n")
    if not righe[-2:-1] or not righe[-2].startswith("verify:"): return seme, "verify: " + v.stderr, 0, 0
    esiti = {}
    rifiutata = None
    for k, x in enumerate(righe):
        m = re.match(n + r":(\d+): (.*?) (proved(?: assuming .*)?|refuted|not proved)$", x)
        if not m: continue
        # la fine dei nomi "x not" di "not proved" sta nell'esito
        esito = "not proved" if x.endswith("not proved") else m[3]
        esiti.setdefault(int(m[1]), []).append(esito)
        if m[2].startswith("class ") and esito != "proved" and rifiutata is None:
            rifiutata = "%s:%s: %s" % (n, m[1], righe[k + 1].replace("  error: ", "")) if esito == "refuted" else "?"
    if "PRONTO" not in i.stdout:
        e = i.stderr.strip().split("\n")[0]
        return seme, None if e == rifiutata else "interpreter: %s\n  verify: %s" % (e, rifiutata), 0, 0
    if rifiutata: return seme, "verify: %s, but the interpreter accepts it" % rifiutata, 0, 0
    if i.returncode: return seme, "interpreter: " + i.stderr, 0, 0
    sbagli, buoni, inutili = [], 0, 0
    fallite = set()
    for m in re.finditer(r"^E " + n + r" (\d+) (.*)$", i.stdout, re.M):
        riga = int(m[1])
        fallite.add(riga)
        testoRiga = testo.split("\n")[riga - 1].strip()
        if any(not e.startswith("proved") for e in esiti.get(riga, [])): buoni += 1
        else: sbagli.append("%d: %s   [%s] %s" % (riga, testoRiga, m[2], esiti.get(riga)))
    for riga, ee in esiti.items():
        if "refuted" in ee and riga not in fallite:
            inutili += 1
            if os.environ.get("INUTILI"): print("l%d:%d refuted: %s" % (seme, riga, testo.split("\n")[riga - 1].strip()))
    return seme, "\n  ".join(sorted(set(sbagli))) or None, buoni, inutili

male = tot = inutili = 0
with ThreadPoolExecutor(4) as p:
    for seme, errore, b, u in p.map(prova, range(primo, primo + quanti)):
        tot += b; inutili += u
        if errore: male += 1; print("l%d: %s" % (seme, errore))
        else:                                                  # restano solo i programmi sbagliati
            for x in (".cpl", ".pcd", "u.cpl", "u.pcd"):
                p1 = os.path.join(dir, "l%d%s" % (seme, x))
                if os.path.exists(p1): os.remove(p1)
print("liskov_casuali: %d programs, %d wrong (%d errors foreseen, %d refuted lines without an error)" % (quanti, male, tot, inutili))
sys.exit(1 if male else 0)
