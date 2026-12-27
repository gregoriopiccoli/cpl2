#!/usr/bin/env python3
# Programmi casuali sulla delega (change delega): una classe F, decoratori annidati e loro derivate, con get_x e set_x al
# posto di un attributo, metodi ridefiniti, i post di F, piu' nomi per lo stesso oggetto. Un modello in Python calcola
# ogni riga stampata e il punto in cui il programma si ferma, che devono essere quelli dell'interprete; con verify,
# nessun assert dimostrato deve essere falso in un'esecuzione.
#   delega_casuali.py <primo seme> <quanti> <cartella> <interprete> [<verify>]     compilatore: quello accanto
import os, random, re, subprocess, sys

QUI = os.path.dirname(os.path.abspath(__file__))

class Fermo(Exception):
    pass

class Classe:
    def __init__(self, nome, base=None):
        self.nome, self.base = nome, base
        self.slot, self.met = {}, {}      # slot: attributo -> valore iniziale; met: nome -> corpo
    def cerca(self, tab, n):
        c = self
        while c:
            if n in getattr(c, tab): return getattr(c, tab)[n]
            c = c.base
        return None

class Oggetto:
    def __init__(self, c, f):
        self.c, self.f, self.v = c, f, {}
        l = []
        while c: l.insert(0, c); c = c.base
        for c in l: self.v.update(c.slot)

class Modello:
    def __init__(self, post):
        self.tot, self.post, self.uscita = 0, post, []
    def leggi(self, o, n):
        if n in o.v: return o.v[n]
        g = o.c.cerca('met', 'get_' + n)
        if g: return self.corpo(o, g, None, False)
        return self.leggi(o.f, n)
    def scrivi(self, o, n, v):
        if n in o.v: o.v[n] = v; return
        s = o.c.cerca('met', 'set_' + n)
        if s: self.corpo(o, s, v, False); return
        self.scrivi(o.f, n, v)
    def chiama(self, o, m, n):
        prima = {x: self.leggi(o, x) for x in ('a', 'b')} if self.post and m == 'p' else None
        c = o.c.cerca('met', m)
        r = self.corpo(o, c, n, True) if c else self.chiama(o.f, m, n)
        if prima and not self.vale(self.post, prima, {x: self.leggi(o, x) for x in ('a', 'b')}, n): raise Fermo()
        return r
    @staticmethod
    def vale(post, prima, dopo, n):
        return {'b fermo': dopo['b'] == prima['b'], 'a cresce': dopo['a'] >= prima['a'], 'a piu n': dopo['a'] == prima['a'] + n}[post]
    # un'espressione: [(coefficiente, termine)], termine: 'n', 'tot', 'k<c>', ('this'|'f'|'', attributo)
    def espr(self, o, e, n):
        t = 0
        for k, x in e:
            if x == 1: v = 1
            elif x == 'n': v = n
            elif x == 'tot': v = self.tot
            else: v = self.leggi(o.f if x[0] == 'f' else o, x[1])
            t += k * v
        return t
    def corpo(self, o, ist, n, metodo):
        r = None
        for i in ist:
            if i[0] == '=': self.scrivi(o.f if i[1][0] == 'f' else o, i[1][1], self.espr(o, i[2], n))
            elif i[0] == 'r': r = self.espr(o, i[1], n)
            elif i[0] == 'c': self.chiama(o.f if i[1] == 'f' else o, i[2], self.espr(o, i[3], n))
            elif i[0] == 'rc': r = self.chiama(o.f if i[1] == 'f' else o, i[2], self.espr(o, i[3], n)) + i[4]
        return r

def testo(e):
    return ' + '.join('(%d)' % k if x == 1 else '(%d) * %s' % (k, x if isinstance(x, str) else (x[0] + '.' if x[0] else '') + x[1]) for k, x in e)
def scritto(corpo):
    r = []
    for i in corpo:
        if i[0] == '=': r.append('    %s := %s' % ((i[1][0] + '.' if i[1][0] else '') + i[1][1], testo(i[2])))
        elif i[0] == 'r': r.append('    result := ' + testo(i[1]))
        elif i[0] == 'c': r.append('    %s.%s(%s)' % (i[1], i[2], testo(i[3])))
        else: r.append('    result := %s.%s(%s) + (%d)' % (i[1], i[2], testo(i[3]), i[4]))
    return r

def classi(rng):
    K = lambda: rng.randint(-3, 3)
    F = Classe('F')
    F.slot = {'a': rng.randint(0, 5), 'b': rng.randint(0, 5)}
    F.met['p'] = [('=', ('', 'a'), [(1, ('', 'a')), (1, 'n')])]
    if rng.random() < 0.3: F.met['p'].append(('=', ('', 'b'), [(1, ('', 'b')), (rng.choice([0, 1]), 1)]))
    if rng.random() < 0.5: F.met['p'].append(('=', ('', 'b'), [(1, ('', 'b')), (rng.choice([0, 1]), 'tot')]))
    F.met['q'] = [('c', 'this', 'p', [(1, 'n')]), ('r', [(1, ('this', 'a')), (2, ('', 'b'))])]
    tutte = [F]
    for i in range(rng.randint(2, 4)):
        base = rng.choice(tutte[1:]) if len(tutte) > 1 and rng.random() < 0.3 else None
        c = Classe('D%d' % i, base)
        def ha(n): return base and (base.cerca('slot', n) is not None or base.cerca('met', 'get_' + n) or base.cerca('met', 'set_' + n))
        for x, y in (('a', 'b'), ('b', 'a')):
            k = rng.random()
            if ha(x): continue
            if k < 0.12 and not base: c.slot[x] = rng.randint(0, 5); continue
            if k < 0.45: c.met['get_' + x] = [('=', ('', 'memo'), [(1, ('f', x))])] * rng.randint(0, 1) + \
                [('r', [(1, ('f', x)), (1, rng.choice([1, 1, 'tot', ('f', y)])), (K(), 1)])]
            if 0.35 < k < 0.7: c.met['set_' + x] = [('=', ('f', x), [(1, 'n'), (K(), 1)])] + [('=', ('f', y), [(1, 'n')])] * (rng.random() < 0.3)
        if rng.random() < 0.6:
            c.met['p'] = [('c', 'f', 'p', [(1, 'n'), (rng.choice([0, 0, 1]), 1)])] + \
                [('=', ('this', rng.choice('ab')), [(1, ('this', 'a')), (K(), 1)])] * (rng.random() < 0.3) + [('=', ('', 'conta'), [(1, ('', 'conta')), (1, 1)])]
        if rng.random() < 0.4: c.met['q'] = [('rc', 'f', 'q', [(1, 'n')], K())]
        if not base: c.slot.update({'memo': 0, 'conta': 0})
        tutte.append(c)
    return tutte

def programma(rng, tutte, post):
    r = ['var int! tot := 0']
    for c in tutte:
        if c.nome == 'F': r.append('class F')
        elif c.base: r.append('class %s(%s)' % (c.nome, c.base.nome))
        else: r += ['class %s <F>' % c.nome, '  var F! f delegate']
        for n, v in c.slot.items(): r.append('  var int! %s := %d%s' % (n, v, ' local' if n == 'memo' else ''))
        if c.nome != 'F' and not c.base: r += ['  proc Init(F! w)', '    f := w', '  end']
        for n, corpo in c.met.items():
            r.append('  ' + ('func int! ' if n[0] in 'gq' else 'proc ') + n + ('()' if n[0] == 'g' else '(int! n)'))
            if c.nome == 'F' and n == 'p' and post:
                r.append('    post ' + {'b fermo': 'b = old.b', 'a cresce': 'a >= old.a', 'a piu n': 'a = old.a + old.n'}[post])
            r += scritto(corpo) + ['  end']
        r.append('end')
    return r

# le istruzioni di prova(p, q): nomi di oggetti (p e q di tipo F!), poi quelli costruiti dentro
def istruzioni(rng, tutte):
    l, nomi, nv, tipo = [], ['p', 'q'], 0, {}
    deco = [c for c in tutte if c.nome != 'F']
    for _ in range(rng.randint(5, 11)):
        k, o, x = rng.random(), rng.choice(nomi), rng.choice('ab')
        if k < 0.15:
            c = rng.choice(tutte); nv += 1; n = 'o%d' % nv
            l.append(('nuovo', n, c, rng.choice(nomi) if c.nome != 'F' else None, rng.random() < 0.4)); nomi.append(n)
        elif k < 0.38: l.append(('=', o, x, rng.randint(-3, 9)))
        elif k < 0.48: l.append(('tot', rng.randint(0, 9)))
        elif k < 0.6: l.append(('p', o, rng.randint(0, 3)))
        elif k < 0.66: l.append(('q', o, rng.randint(0, 3)))
        elif k < 0.85: nv += 1; l.append(('v', 'v%d' % nv, o, x)); 
        else: l.append(('?', o, x))
        visti = [i for i in l if i[0] == 'v']
        if visti and rng.random() < 0.6:
            v = rng.choice(visti); l.append(('assert', v[2], v[3], v[1]))
        elif l[-1][0] == '=' and rng.random() < 0.6: l.append(('vale', rng.choice(nomi), l[-1][2], l[-1][3]))
    return l

def corpo(l, con_assert):
    r = []
    for j, i in enumerate(l):
        k = i[0]
        if k == 'nuovo': r.append('  var %s %s := %s(%s)' % ('F!' if i[4] else i[2].nome + '!', i[1], i[2].nome, i[3] or ''))
        elif k == '=': r.append('  %s.%s := %d' % i[1:])
        elif k == 'tot': r.append('  tot := %d' % i[1])
        elif k == 'p': r.append('  %s.p(%d)' % i[1:])
        elif k == 'q': r.append('  ? %s.q(%d)' % i[1:])
        elif k == 'v': r.append('  var int! %s := %s.%s' % i[1:])
        elif k == '?': r.append('  ? %s.%s' % i[1:])
        else: r.append(('  assert %s.%s = %s' if con_assert else '  ? "A%d ", %%s.%%s = %%s' % j) % i[1:])
    return r

def esegui(m, l, p, q, falsi):
    env = {'p': p, 'q': q}
    vero = True
    for j, i in enumerate(l):
        k = i[0]
        if k == 'nuovo': env[i[1]] = Oggetto(i[2], env[i[3]] if i[3] else None)
        elif k == '=': m.scrivi(env[i[1]], i[2], i[3])
        elif k == 'tot': m.tot = i[1]
        elif k == 'p': m.chiama(env[i[1]], 'p', i[2])
        elif k == 'q': m.uscita.append(str(m.chiama(env[i[1]], 'q', i[2])))
        elif k == 'v': env[i[1]] = m.leggi(env[i[2]], i[3])
        elif k == '?': m.uscita.append(str(m.leggi(env[i[1]], i[2])))
        else:
            v = m.leggi(env[i[1]], i[2]) == (env[i[3]] if k == 'assert' else i[3])
            m.uscita.append('A%d %s' % (j, 'true' if v else 'false'))
            if not v and vero: falsi.add(j); vero = False      # quelli dopo, per verify, non si raggiungono

def comando(c, cwd):
    return subprocess.run(c, cwd=cwd, capture_output=True, text=True, timeout=60)

def main():
    primo, quanti, dove, interprete = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], os.path.abspath(sys.argv[4])
    verify = os.path.abspath(sys.argv[5]) if len(sys.argv) > 5 else None
    os.makedirs(dove, exist_ok=True)
    errori = fermi = dimostrati = asserti = confutati = 0
    for seme in range(primo, primo + quanti):
        rng = random.Random(seme)
        tutte = classi(rng)
        post = rng.choice([None, None, 'b fermo', 'a cresce', 'a piu n'])
        testa = programma(rng, tutte, post)
        l = istruzioni(rng, tutte)
        falsi = set()
        # le esecuzioni: ognuna un programma, con una catena di oggetti e due nomi scelti fra quelli
        for giro in range(4):
            m = Modello(post)
            ogg, righe = [Oggetto(tutte[0], None)], ['var F! x0 := F()']
            for j in range(1, rng.randint(2, 5)):
                c = rng.choice(tutte)
                f = rng.randrange(len(ogg))
                ogg.append(Oggetto(c, ogg[f] if c.nome != 'F' else None))
                righe.append('var F! x%d := %s(%s)' % (j, c.nome, 'x%d' % f if c.nome != 'F' else ''))
            p, q = rng.randrange(len(ogg)), rng.randrange(len(ogg))
            fermo = False
            try:
                esegui(m, l, ogg[p], ogg[q], falsi)
                for j, o in enumerate(ogg): m.uscita.append('%d %d' % (m.leggi(o, 'a'), m.leggi(o, 'b')))
            except Fermo: fermo = True; fermi += 1
            righe += ['prova(x%d, x%d)' % (p, q)] + ['? x%d.a, " ", x%d.b' % (j, j) for j in range(len(ogg))]
            nome = 'd%d_%d' % (seme, giro)
            open(os.path.join(dove, nome + '.cpl'), 'w').write('\n'.join(testa + ['proc prova(F! p, F! q)'] + corpo(l, False) + ['end'] + righe) + '\n')
            c = comando([os.path.join(QUI, 'cpl2-comp'), nome + '.cpl'], dove)
            if c.returncode: print('%s: compiler: %s' % (nome, c.stderr)); errori += 1; continue
            e = comando([interprete, '-c', nome + '.pcd'], dove)
            if e.stdout.split('\n')[:-1] != m.uscita or (e.returncode != 0) != fermo or (fermo and 'post' not in e.stderr):
                print('%s: expected %s%s, got %s %s' % (nome, m.uscita, ' and a post' if fermo else '', e.stdout.split('\n')[:-1], e.stderr)); errori += 1
        if verify:
            nome = 'v%d' % seme
            sorg = testa + ['proc prova(F! p, F! q)'] + corpo(l, True) + ['end']
            open(os.path.join(dove, nome + '.cpl'), 'w').write('\n'.join(sorg) + '\n')
            comando([os.path.join(QUI, 'cpl2-comp'), nome + '.cpl'], dove)
            v = comando([verify, '--all', nome + '.pcd'], dove)
            if v.returncode > 1 or ' refuted\n  error:' in v.stdout: print('%s: %s%s' % (nome, v.stdout, v.stderr)); errori += 1; continue
            prima = len(testa) + 2
            for r, esito in re.findall(r'^\w+:(\d+): assert (.*)$', v.stdout, re.M):
                asserti += 1
                confutati += esito == 'refuted'
                if esito.startswith('proved'):
                    dimostrati += 1
                    if int(r) - prima in falsi: print('%s:%s: proved, but false when run' % (nome, r)); errori += 1
    print('delega: %d programs, %d stopped by a post, %d errors%s' % (quanti * 4, fermi, errori,
          '; %d asserts, %d proved, %d refuted' % (asserti, dimostrati, confutati) if verify else ''))
    return 1 if errori else 0

sys.exit(main())
