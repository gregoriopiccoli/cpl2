#!/usr/bin/env python3
# Programmi casuali con enum, costruttori con Init e chiamate che modificano attributi (change init-e-valori-enum-verify):
#   enum_casuali.py <primo seme> <quanti> <directory di lavoro> [<interprete> [<verify>]]
# Ogni programma si scrive due volte, con le stesse righe: in una le affermazioni sono "assert e", per verify, nell'altra
# stampano il loro valore, per l'interprete (-c). Fino alla prima affermazione falsa dell'esecuzione: una dimostrata deve
# essere vera ogni volta che si esegue, una confutata del codice di modulo dev'essere falsa. Esce con 1 se ne trova di sbagliate.
import os, random, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

QUI = os.path.dirname(os.path.abspath(__file__))
COL = ['A', 'B', 'C']
TONI = ['chiaro', 'scuro']

class Gen:
    def __init__(self, seme):
        self.r = random.Random(seme)
        self.righe = []
        self.n = 0
        self.nega = set()

    def riga(self, liv, testo): self.righe.append('  ' * liv + testo)
    def uno(self, l): return self.r.choice(l)
    def prob(self, p): return self.r.random() < p

    # amb: nomi visibili per tipo ('P' oggetti, 'col', 'tono', 'int', 'bool')
    def espr(self, t, amb, prof=0):
        r, nomi = self.r, amb.get(t, [])
        ogg = amb['P']
        if nomi and self.prob(0.4): return self.uno(nomi)
        if ogg and t != 'P' and self.prob(0.6):
            return self.uno(ogg) + '.' + {'col': 'c', 'tono': 't', 'int': self.uno(['n', 'm']), 'bool': 'b'}[t]
        if t == 'col': return 'col.' + self.uno(COL)
        if t == 'tono': return 'P.tono.' + self.uno(TONI)
        if t == 'int': return str(r.randint(0, 3))
        if t == 'bool': return self.cond(amb, prof + 1) if prof < 2 else self.uno(['true', 'false'])
        return 'nil'

    def oggetto(self, amb): return self.uno(amb['P'])

    def cond(self, amb, prof=0):
        k = self.r.random()
        op = self.uno(['=', '<>'])
        if k < 0.45: return '(%s %s %s)' % (self.espr('col', amb), op, self.espr('col', amb))
        if k < 0.55: return '(%s %s %s)' % (self.espr('tono', amb), op, self.espr('tono', amb))
        if k < 0.7: return '(%s %s %s)' % (self.espr('int', amb), op, self.espr('int', amb))
        if k < 0.75 and amb['P']: return '(%s.b = %s)' % (self.oggetto(amb), self.uno(['true', 'false']))
        if k < 0.85 and amb['P']: return '(%s is P.%s)' % (self.oggetto(amb), self.uno(['SA', 'SB']))
        if k < 0.9 and len(amb['P']) > 1: return '(%s %s %s)' % (self.oggetto(amb), op, self.oggetto(amb))
        if prof > 1: return 'true'
        return '(%s %s %s)' % (self.cond(amb, prof + 1), self.uno(['and', 'or']), self.cond(amb, prof + 1))

    def afferma(self, liv, amb, modulo=False):
        self.n += 1
        self.righe.append(('  ' * liv, self.n, self.cond(amb), modulo))

    def nuovo(self, amb):
        if self.prob(0.15): return 'Q()'
        c = self.uno(['P', 'P', 'D'])
        if self.prob(0.3): return '%s(k:=%s, s:=%s)' % (c, self.espr('int', amb), self.espr('col', amb))
        if self.prob(0.2): return '%s(%s)' % (c, self.espr('col', amb))
        return '%s(%s, %s)' % (c, self.espr('col', amb), self.espr('int', amb))

    def istruzione(self, liv, amb, dove, prof=0):
        k = self.r.random()
        ogg = amb['P']
        if k < 0.3 and ogg:
            a, t = self.uno([('c', 'col'), ('c', 'col'), ('t', 'tono'), ('n', 'int'), ('m', 'int'), ('b', 'bool')])
            self.riga(liv, '%s.%s := %s' % (self.oggetto(amb), a, self.espr(t, amb)))
        elif k < 0.38 and dove == 'metodo':
            a, t = self.uno([('c', 'col'), ('n', 'int'), ('t', 'tono'), ('b', 'bool')])
            self.riga(liv, '%s := %s' % (a, self.espr(t, amb)))
        elif k < 0.42 and dove == 'metodo': self.riga(liv, 'inc(@n)')
        elif k < 0.46 and dove == 'metodo': self.riga(liv, self.uno(['cambia(%s)' % self.espr('col', amb), 'this.cambia(%s)' % self.espr('col', amb)]))
        elif k < 0.5: self.riga(liv, 'tot := tot + 1')
        elif k < 0.6 and prof < 2:
            self.riga(liv, 'if %s' % self.cond(amb))
            self.istruzione(liv + 1, amb, dove, prof + 1)
            if self.prob(0.5):
                self.riga(liv, 'else')
                self.istruzione(liv + 1, amb, dove, prof + 1)
            self.riga(liv, 'end')
        elif k < 0.66 and prof < 2:
            self.riga(liv, 'switch %s' % self.espr('col', amb))
            for v in self.r.sample(COL, self.r.randint(1, 2)):
                self.riga(liv + 1, 'case col.%s' % v)
                self.istruzione(liv + 2, amb, dove, prof + 1)
            if self.prob(0.5):
                self.riga(liv + 1, 'else')
                self.istruzione(liv + 2, amb, dove, prof + 1)
            self.riga(liv, 'end')
        elif k < 0.69 and prof < 1:
            self.riga(liv, 'for int i%d := 1 to 2' % liv)
            self.istruzione(liv + 1, amb, dove, prof + 1)
            self.riga(liv, 'end')
        elif k < 0.72 and prof < 1:
            self.riga(liv, 'try')
            self.istruzione(liv + 1, amb, dove, prof + 1)
            self.riga(liv, 'catch (error e%d)' % liv)
            self.riga(liv, 'end')
        elif ogg:
            o = self.oggetto(amb)
            f = [('%s.cambia(%s)', 2), ('%s.somma(%s)', 3)]
            if dove == 'modulo' or dove == 'usa': f += [('%s.copia(%s)', 4), ('tocca(%s, %s)', 4), ('lascia(%s, %s)', 4), ('%s.vuoto(%s)', 3)]
            if dove == 'modulo': f += [('usa(%s, %s)', 4), ('usa(%s, %s)', 4)]
            s, q = self.uno(f)
            self.riga(liv, s % (o, self.espr('col', amb) if q == 2 else self.espr('int', amb) if q == 3 else self.oggetto(amb)))
        else: self.riga(liv, 'tot := tot + 2')

    def corpo(self, liv, amb, dove, massimo=3):
        for _ in range(self.r.randint(1, massimo)): self.istruzione(liv, amb, dove)
        if self.prob(0.6): self.afferma(liv, amb)

    def programma(self):
        R = self.riga
        self.riga(0, 'enum col ' + ','.join(COL))
        R(0, 'var int tot := 0')
        R(0, 'proc inc(int@ x)')
        R(1, 'x := x + 1')
        R(0, 'end')
        R(0, 'class P')
        R(1, 'enum tono ' + ','.join(TONI))
        R(1, 'var col c' + self.uno(['', ' := col.A', ' := col.' + self.uno(COL)]))
        R(1, 'var tono t' + self.uno(['', ' := tono.chiaro']))
        R(1, 'var int n := %d, m := 1' % self.r.randint(0, 2))
        R(1, 'var bool b := false')
        R(1, 'with c = col.A SA')
        R(1, 'end')
        R(1, 'with c <> col.A and n > 0 SB')
        R(1, 'end')
        if self.prob(0.25): R(1, 'invariant m > 0 or c = col.%s' % self.uno(COL))
        this = {'P': ['this'], 'int': ['n', 'm'], 'col': ['c'], 'tono': ['t'], 'bool': ['b']}
        def con(**k):
            a = {t: list(v) for t, v in this.items()}
            for t, v in k.items(): a[t] += v
            return a
        R(1, 'proc Init(col s, int k := 1)')
        if self.prob(0.2): R(2, 'pre s <> nil')
        if self.prob(0.8): R(2, 'c := s')
        if self.prob(0.5): R(2, 'n := k')
        if self.prob(0.4):
            R(2, 'if s = col.%s' % self.uno(COL))
            R(3, 't := tono.%s' % self.uno(TONI))
            R(2, 'end')
        if self.prob(0.5): self.corpo(2, con(col=['s'], int=['k']), 'metodo', 2)
        R(1, 'end')
        R(1, 'proc cambia(col s)')
        if self.prob(0.5): R(2, 'c := s')
        else: self.corpo(2, con(col=['s']), 'metodo', 2)
        R(1, 'end')
        R(1, 'proc somma(int k)')
        if self.prob(0.3): R(2, 'post m = old.m')
        R(2, 'n := n + 1')
        R(1, 'end')
        R(1, 'proc vuoto(int k)')
        self.corpo(2, con(int=['k']), 'metodo', 1)
        R(1, 'end')
        R(1, 'proc copia(P! p)')
        if self.prob(0.4): R(2, 'pre %s' % self.cond({'P': ['p'], 'int': ['p.n'], 'col': ['p.c'], 'tono': ['p.t'], 'bool': []}))
        self.corpo(2, con(P=['p']), 'metodo', 2)
        R(1, 'end')
        R(0, 'end')
        R(0, 'class D(P)')
        R(1, 'var col d := col.%s' % self.uno(COL))
        if self.prob(0.6):
            R(1, 'proc cambia(col s)')
            if self.prob(0.5): R(2, 'inherited(s)')
            R(2, self.uno(['n := 2', 'd := c', 'c := col.B', 'm := n']))
            R(1, 'end')
        if self.prob(0.2): R(1, 'invariant d <> nil')
        R(0, 'end')
        R(0, 'class Q(P)')
        R(1, 'proc Init()')
        R(2, self.uno(['inherited.Init(col.%s, 2)' % self.uno(COL), 'c := col.C', 'cambia(col.B)', 'this.cambia(col.B)']))
        R(1, 'end')
        R(0, 'end')
        for f in ('tocca', 'lascia'):
            R(0, 'proc %s(P! p, P! q)' % f)
            if self.prob(0.3): R(1, 'post p.c = old.p.c' if False else 'post p <> nil')
            self.corpo(1, {'P': ['p', 'q'], 'int': [], 'col': [], 'tono': [], 'bool': []}, 'func', 2)
            R(0, 'end')
        R(0, 'proc usa(P! p, P! q)')
        a = {'P': ['p', 'q'], 'int': [], 'col': [], 'tono': [], 'bool': []}
        if self.prob(0.6):
            R(1, 'var P! z := %s' % self.nuovo(a))
            a['P'].append('z')
        for _ in range(self.r.randint(1, 3)): self.istruzione(1, a, 'usa')
        self.afferma(1, a)
        R(0, 'end')
        amb = {'P': [], 'int': ['tot'], 'col': [], 'tono': [], 'bool': []}
        if self.prob(0.5):
            R(0, 'const col K := col.%s' % self.uno(COL))
            amb['col'].append('K')
        for j in range(self.r.randint(2, 3)):
            R(0, 'var P! o%d := %s' % (j, self.nuovo(amb) if not amb['P'] or self.prob(0.85) else self.oggetto(amb)))
            amb['P'].append('o%d' % j)
            if self.prob(0.5): self.afferma(0, amb, True)
        R(0, 'var col v := %s' % self.espr('col', amb))
        amb['col'].append('v')
        for _ in range(self.r.randint(3, 8)):
            if self.prob(0.12): R(0, 'v := %s' % self.espr('col', amb))
            else: self.istruzione(0, amb, 'modulo')
            if self.prob(0.75): self.afferma(0, amb, True)

    def testo(self, stampa):
        r = []
        for x in self.righe:
            if isinstance(x, str): r.append(x)
            else: r.append(x[0] + ('? "@%d ", %s' if stampa else 'assert%.0s %s') % (x[1], ('not ' if x[1] in self.nega else '') + x[2]))
        return '\n'.join(r) + '\n'

def esegui(cmd, tempo=60):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=tempo).stdout.decode('utf8', 'replace')

def prova(seme, dove, interprete, verify):
    g = Gen(seme)
    g.programma()
    # un primo giro: le affermazioni false la prima volta che si eseguono si negano, salvo una ogni tanto
    a = os.path.join(dove, 'ep%d' % seme)
    with open(a + '.cpl', 'w') as h: h.write(g.testo(True))
    e = esegui([QUI + '/compiler', a + '.cpl'])
    if e: return seme, 'compilazione: ' + e, 0, 0, 0
    viste = set()
    for l in esegui([interprete, '-c', a + '.pcd']).splitlines():
        if l.startswith('@'):
            n, v = l[1:].split(None, 1)
            if n not in viste and v.strip() == 'false' and g.r.random() > 0.08: g.nega.add(int(n))
            viste.add(n)
    a, b = os.path.join(dove, 'es%d' % seme), os.path.join(dove, 'ev%d' % seme)
    for f, s in ((a, True), (b, False)):
        with open(f + '.cpl', 'w') as h: h.write(g.testo(s))
        e = esegui([QUI + '/compiler', f + '.cpl'])
        if e: return seme, 'compilazione: ' + e, 0, 0, 0
    traccia = []
    for l in esegui([interprete, '-c', a + '.pcd']).splitlines():
        if l.startswith('@'):
            n, v = l[1:].split(None, 1)
            traccia.append((int(n), v.strip() == 'true'))
            if v.strip() not in ('true', 'false'): return seme, 'uscita: ' + l, 0, 0, 0
            if v.strip() == 'false': break
    righe = {j + 1: x for j, x in enumerate(g.righe) if not isinstance(x, str)}
    esito = {}
    for l in esegui([verify, '--all', b + '.pcd'], 300).splitlines():
        p = l.split(':', 2)
        if len(p) == 3 and p[2].startswith(' assert ') and p[1].isdigit() and int(p[1]) in righe:
            esito[righe[int(p[1])][1]] = p[2][8:]
    moduli = {x[1] for x in righe.values() if x[3]}
    male = []
    for n, v in traccia:
        if not v and esito.get(n) == 'proved': male.append('@%d dimostrata ma falsa' % n)
        if v and n in moduli and esito.get(n) == 'refuted': male.append('@%d confutata ma vera' % n)
    visti = {n for n, v in traccia}
    return seme, '; '.join(male), sum(esito.get(n) == 'proved' for n in visti), sum(esito.get(n) == 'refuted' for n in visti), len(visti)

if __name__ == '__main__':
    if len(sys.argv) < 4:
        sys.exit('usage: enum_casuali.py <first seed> <count> <dir> [<interpreter> [<verify>]]')
    primo, quanti, dove = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
    interprete = sys.argv[4] if len(sys.argv) > 4 else QUI + '/interpreter'
    verify = sys.argv[5] if len(sys.argv) > 5 else QUI + '/verify'
    os.makedirs(dove, exist_ok=True)
    male = dim = conf = tot = 0
    with ThreadPoolExecutor(min(6, os.cpu_count() or 1)) as ex:
        for seme, e, d, c, t in ex.map(lambda s: prova(s, dove, interprete, verify), range(primo, primo + quanti)):
            dim += d; conf += c; tot += t
            if e:
                male += 1
                print('seed %d: %s' % (seme, e))
    print('%d programs, %d wrong; %d assertions run: %d proved, %d refuted' % (quanti, male, tot, dim, conf))
    sys.exit(1 if male else 0)
