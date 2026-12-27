#!/usr/bin/env python3
# Programmi casuali sui contratti ereditati (change contratti-ereditati): gerarchie di classi con pre, post, inherited
# e "not liskov"; alcune classi implementano (<C>) invece di derivare, e contratti nominano un attributo local, h, che
# chi implementa non ha (change interfaccia-esposta). Un modello in Python calcola l'esito di ogni chiamata, che deve essere quello dell'interprete; con
# verify, cio' che e' dimostrato non deve fallire in nessuna esecuzione, e ogni controesempio di un contratto
# confutato, eseguito, deve fallire.
#   contratti_casuali.py <primo seme> <quanti> <cartella> [<verify>]      compilatore e interprete: quelli accanto
import os, random, re, subprocess, sys

QUI = os.path.dirname(os.path.abspath(__file__))
CMP = {'<': lambda a, b: a < b, '<=': lambda a, b: a <= b, '>': lambda a, b: a > b, '>=': lambda a, b: a >= b,
       '=': lambda a, b: a == b, '<>': lambda a, b: a != b}

class Errore(Exception):
    pass

# un termine lineare: (coefficienti {nome: k}, costante)
def lin(rng, nomi):
    c = {}
    for n in rng.sample(nomi, rng.choice([1, 1, 2]) if len(nomi) > 1 else 1):
        c[n] = rng.choice([1, 1, 1, -1, 2])
    return (c, rng.choice([0, 0, 0, 1, -1, 2, 3]))
def testo(t):
    return ' + '.join(['%s * (%d)' % (n, k) if k != 1 else n for n, k in t[0].items()] + ['(%d)' % t[1]])
def vale(t, env):
    return sum(env[n] * k for n, k in t[0].items()) + t[1]

class Metodo:
    pass

def metodo(rng, cls, base, func):
    m = Metodo()
    m.cls, m.func = cls, func
    if cls.conf: base = None
    ha = ['h'] if cls.h is not None and rng.random() < 0.3 else []
    m.pre = [(lin(rng, ['n'] + ha), rng.choice(['>', '>=', '<=', '<>']), rng.randint(-4, 3)) for _ in range(rng.choice([0, 0, 1, 1, 2]))]
    m.corpo = []
    for _ in range(rng.randint(1, 3)):
        k = rng.random()
        if base and k < 0.45: ist = ('inh', lin(rng, ['n']))
        elif k < 0.7: ist = ('s', lin(rng, ['s', 'n']))
        elif k < 0.8: ist = ('n', lin(rng, ['n']))
        else: ist = ('r', lin(rng, ['s', 'n'])) if func else ('s', lin(rng, ['s', 'n']))
        if rng.random() < 0.3: ist = ('if', (lin(rng, ['n']), rng.choice(['>', '<=']), rng.randint(-2, 2)), ist)
        m.corpo.append(ist)
    if func: m.corpo.insert(0, ('r', ({'n': 1}, 0)))
    if cls.h is not None and rng.random() < 0.3: ha = ['h']
    nomi = ['s', 'n', 'old.s', 'old.n'] + ha + (['result'] if func else [])
    m.post = []
    for _ in range(rng.choice([0, 1, 1, 2])):
        # quasi sempre un post vero: ricavato dal corpo quando e' semplice
        semplici = [i for i in m.corpo if i[0] == 's']
        if len(semplici) == 1 and all(i[0] in 'sr' for i in m.corpo) and rng.random() < 0.7:
            c, k = semplici[0][1]
            m.post.append((({'s': 1}, 0), rng.choice(['=', '=', '<=', '>=']), ({'old.' + n: v for n, v in c.items()}, k)))
        else:
            m.post.append((lin(rng, nomi), rng.choice(['<', '<=', '>', '>=', '<>']), lin(rng, nomi)))
    return m

class Classe:
    pass

def programma(rng):
    classi = []
    for i in range(rng.randint(2, 4)):
        c = Classe()
        c.nome = 'C%d' % i
        c.base = rng.choice(classi) if classi else None
        c.aperta = rng.random() < 0.25
        c.conf = c.base is not None and rng.random() < 0.35
        c.h = c.base.h if c.base and not c.conf else rng.choice([0, 1, 3]) if not c.conf or rng.random() < 0.3 else None
        c.met = {}
        for nm, func in (('p', False), ('f', True)):
            if c.base is None or c.conf or rng.random() < 0.75: c.met[nm] = metodo(rng, c, c.base, func)
        classi.append(c)
    r2 = random.Random(rng.random())                       # change liskov-sui-membri: metodi promessi
    for c in classi:
        for m in c.met.values(): m.promesso = r2.random() < 0.3
    return classi

def visibile(c, nm):
    while nm not in c.met: c = c.base
    return c.met[nm]
# un post che nomina un parametro assegnato dal corpo parla di un valore che chi chiama non conosce: non si eredita
def eredita(m, post):
    def scrive(i): return i[0] == 'n' or (i[0] == 'if' and scrive(i[2]))
    return not (any(scrive(i) for i in m.corpo) and ('n' in post[0][0] or 'n' in post[2][0]))
# (metodo, i post che si chiedono): chi implementa non ha i nomi local dell'interfaccia
def dalla_base(c, nm):
    if not c.base: return []
    l = promesse(c.base, nm)
    if not c.conf or c.base.h is None: return l
    r = []
    for m, post in l:
        testa = any('h' in t[0] for t, _, _ in m.pre) or 'old.h' in str(m.post)
        post = [p for p in post if 'h' not in p[0][0] and 'h' not in p[2][0]]
        if not testa and post: r.append((m, post))
    return r
def promesse(c, nm):
    l = list(dalla_base(c, nm))
    m = visibile(c, nm)
    if (not c.aperta or (m.cls is c and m.promesso)) and m not in [x for x, _ in l]: l.append((m, m.post))
    return l
def ereditate(c, nm):
    m = visibile(c, nm)
    return [x for x in dalla_base(c, nm) if x[0] is not m]

def esegui(ist, m, nm, env, ogg):
    k = ist[0]
    env['s'] = ogg['s']
    if k == 'if':
        t, op, v = ist[1]
        if CMP[op](vale(t, env), v): esegui(ist[2], m, nm, env, ogg)
    elif k == 's': ogg['s'] = vale(ist[1], env)
    elif k == 'n': env['n'] = vale(ist[1], env)
    elif k == 'r': env['result'] = vale(ist[1], env)
    else:
        r = chiama(m.cls.base, nm, vale(ist[1], env), ogg)
        if m.func: env['result'] = r
def chiama(c, nm, n, ogg):
    m = visibile(c, nm)
    er = [(x, post, all(CMP[op](vale(t, {'n': n, 'h': c.h}), v) for t, op, v in x.pre)) for x, post in ereditate(c, nm)]
    env = {'n': n, 'h': c.h, 's': ogg['s'], 'old.n': n, 'old.s': ogg['s'], 'result': None}
    for j, (t, op, v) in enumerate(m.pre):
        if not CMP[op](vale(t, env), v): raise Errore('%s.%s pre %d' % (m.cls.nome, nm, j))
    for ist in m.corpo: esegui(ist, m, nm, env, ogg)
    env['s'] = ogg['s']
    for j, (a, op, b) in enumerate(m.post):
        if not CMP[op](vale(a, env), vale(b, env)): raise Errore('%s.%s post %d' % (m.cls.nome, nm, j))
    env['n'] = n
    for x, post, ok in er:
        for j, (a, op, b) in enumerate(x.post):
            if ok and x.post[j] in post and eredita(x, x.post[j]) and not CMP[op](vale(a, env), vale(b, env)):
                raise Errore('%s.%s does not keep the post of %s.%s: %d' % (m.cls.nome, nm, x.cls.nome, nm, j))
    return env['result']

def sorgente(classi, rng):
    r, righe = [], {}
    def s(x): r.append(x)
    for c in classi:
        s('class %s%s%s' % (c.nome, ('<%s>' if c.conf else '(%s)') % c.base.nome if c.base else '', ' not liskov' if c.aperta else ''))
        if not c.base or c.conf:
            s('  var int! s := 0')
            if c.h is not None: s('  var int! h := %d local' % c.h)
        for nm, m in c.met.items():
            s('  %s %s(int! n)%s' % ('func int!' if m.func else 'proc', nm, ' liskov' if m.promesso else ''))
            for j, (t, op, v) in enumerate(m.pre):
                s('    pre %s %s (%d) : "%s.%s pre %d"' % (testo(t), op, v, c.nome, nm, j))
                righe[len(r)] = m
            for ist in m.corpo:
                se = ist[0] == 'if'
                if se:
                    t, op, v = ist[1]
                    s('    if %s %s (%d)' % (testo(t), op, v))
                    ist = ist[2]
                if ist[0] == 'inh': s('    %sinherited(%s)' % ('result := ' if m.func else '', testo(ist[1])))
                else: s('    %s := %s' % ({'s': 's', 'n': 'n', 'r': 'result'}[ist[0]], testo(ist[1])))
                if se: s('    end')
            for j, (a, op, b) in enumerate(m.post):
                s('    post %s %s %s : "%d"' % (testo(a), op, testo(b), j))
                righe[len(r)] = m
            s('  end')
            m.fine = len(r)
        s('end')
    # chi chiama conosce solo la classe dichiarata
    usa = []
    for i in range(4):
        c, nm, v = rng.choice(classi), rng.choice('pf'), rng.randint(-3, 5)
        a = (lin(rng, ['x', 'y'] + (['z'] if nm == 'f' else [])), rng.choice(['<', '<=', '>', '>=', '=']), lin(rng, ['x', 'n']))
        cand = [x for x, post in promesse(c, nm) if [q for q in post if 'h' not in q[0][0] and 'h' not in q[2][0]]]
        if cand and rng.random() < 0.7:                    # proprio un post della classe dichiarata
            mm = rng.choice(cand)
            pp = [q for q in mm.post if 'h' not in q[0][0] and 'h' not in q[2][0]]
            p = rng.choice([q for q in pp if eredita(mm, q)] or pp)
            nn = {'s': 'y', 'n': 'n', 'old.n': 'n', 'old.s': 'x', 'result': 'z'}
            def tr(t):
                d = {}
                for k, q in t[0].items(): d[nn[k]] = d.get(nn[k], 0) + q
                return (d, t[1])
            a = (tr(p[0]), p[1], tr(p[2]))
        s('proc usa%d(%s! c, int! n)' % (i, c.nome))
        s('  var int! x := c.s')
        s('  %sc.%s(n)' % ('var int! z := ' if nm == 'f' else '', nm))
        s('  var int! y := c.s')
        s('  assert %s %s %s : "usa"' % (testo(a[0]), a[1], testo(a[2])))
        s('end')
        usa.append((c, nm, a, len(r) - 1))
    return r, righe, usa

PROVA = '''proc prova%s(%s o, any n, int s0)
  o.s := s0
  try
    %s
    ? "ok ", o.s
  catch (error e)
    ? e.Message()
  end
end'''

def deriva(a, b):
    while a:
        if a is b: return True
        a = a.base
    return False

def main():
    primo, quanti, cart = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
    ver = sys.argv[4] if len(sys.argv) > 4 else None
    os.makedirs(cart, exist_ok=True)
    sbagliati = 0
    conta = {}
    for seme in range(primo, primo + quanti):
        rng = random.Random(seme)
        classi = programma(rng)
        r, righe, usa = sorgente(classi, rng)
        base = os.path.join(cart, 'cc%d' % seme)
        lib = list(r)
        casi, out = [], []
        falliti = set()                                    # (classe del metodo, metodo, base): post della base falso
        esito_ver = {}
        if ver:
            open(base + 'v.cpl', 'w').write('\n'.join(lib) + '\n')
            subprocess.run([QUI + '/cpl2-comp', base + 'v.cpl'], check=True)
            t = subprocess.run([ver, '--all', '--no-overflow', base + 'v.pcd'], capture_output=True, text=True)
            ls = t.stdout.split('\n')
            for i, l in enumerate(ls):
                x = re.match(r'[^:]*:(\d+): (post of \S+|pre wider than \S+|assert|post) (proved|refuted|not proved)', l)
                if not x: continue
                cex = dict(re.findall(r'(n|this\.s|this\.h|c\.s) = (-?\d+)', ls[i + 1])) if x[3] == 'refuted' else None
                esito_ver.setdefault((int(x[1]), x[2]), []).append((x[3], cex))
                k = x[2].split(' C')[0] + ' ' + x[3]
                conta[k] = conta.get(k, 0) + 1
            if t.returncode not in (0, 1): print('verify:', t.stderr); sbagliati += 1
        prove = [(c, nm, n, s0) for c in classi for nm in 'pf' for n in (-3, -1, 0, 1, 2, 5) for s0 in (0, 7)]
        for (rg, ob), l in esito_ver.items():
            for e, cex in l:
                if e != 'refuted' or not cex or 'n' not in cex or 'this.h' in cex or ob == 'assert': continue
                if abs(int(cex['n'])) > 10**9 or abs(int(cex.get('this.s', 0))) > 10**9: continue   # integer overflow
                for c in classi:
                    for nm, m in c.met.items():
                        if m.fine == rg or righe.get(rg) is m:
                            prove.append((c, nm, int(cex['n']), int(cex.get('this.s', 0))))
        r = list(lib)
        r += (PROVA % ('p', 'any', 'o.p(n)')).split('\n') + (PROVA % ('f', 'any', '? o.f(n)')).split('\n')
        attesi = []
        def atteso(f, ogg, dopo):
            try:
                v = f()
                if dopo is not None: attesi.append(str(v))
                attesi.append('ok %d' % ogg['s'])
                return None
            except Errore as e:
                attesi.append(re.sub(r'(C\d\.\w+) (does not keep the post of) ', 'M.\\1 \\2 M.', str(e)))
                return str(e)
        for c, nm, n, s0 in prove:
            r.append('prova%s(%s(), %d, %d)' % (nm, c.nome, n, s0))
            ogg = {'s': s0}
            e = atteso(lambda: chiama(c, nm, n, ogg), ogg, 1 if nm == 'f' else None)
            falliti.add((c.nome, nm, n, s0, e))
        nome = os.path.basename(base)
        attesi = [re.sub(r'\bM\.', nome + '.', a) for a in attesi]
        # il messaggio di un pre: "pre: C.p pre j"; di un post proprio: "post: j"
        attesi = [re.sub(r'^(C\d\.\w pre \d+)$', r'pre: \1', a) for a in attesi]
        attesi = [re.sub(r'^C\d\.\w post (\d+)$', r'post: \1', a) for a in attesi]
        open(base + '.cpl', 'w').write('\n'.join(r) + '\n')
        subprocess.run([QUI + '/cpl2-comp', base + '.cpl'], check=True)
        t = subprocess.run([QUI + '/cpl2', '-c', base + '.pcd'], capture_output=True, text=True)
        male = []
        o = t.stdout.split('\n')[:-1]
        if o != attesi or t.returncode:
            d = [(a, b) for a, b in zip(o, attesi) if a != b][:1] or [(len(o), len(attesi), t.stderr)]
            male.append('interprete: %r' % (d,))
        # verify: dimostrato non fallisce, confutato fallisce con il suo controesempio
        for (rg, ob), l in esito_ver.items():
            if ob == 'assert':
                for c, nm, a, ra in usa:
                    if ra != rg or l[0][0] != 'proved': continue
                    for d in classi:
                        if not deriva(d, c): continue
                        for n in range(-6, 8):
                            for s0 in (0, 7, -5):
                                ogg = {'s': s0}
                                try: z = chiama(d, nm, n, ogg)
                                except Errore: continue
                                env = {'x': s0, 'y': ogg['s'], 'n': n, 'z': z}
                                if not CMP[a[1]](vale(a[0], env), vale(a[2], env)):
                                    male.append('verify: riga %d dimostrata, falsa con %s n=%d s=%d' % (rg, d.nome, n, s0))
                continue
            for c in classi:
                for nm, m in c.met.items():
                    if ob.startswith('post of') and m.fine == rg:
                        chi = '%s.%s does not keep the post of %s:' % (c.nome, nm, ob[8:])
                        fatti = [(n, s0) for (k, q, n, s0, e) in falliti if k == c.nome and q == nm and e and e.startswith(chi)]
                        if all(e == 'proved' for e, _ in l) and fatti: male.append('verify: riga %d %s dimostrato, falso con %r' % (rg, ob, fatti[0]))
                        for e, cex in l:
                            if e != 'refuted': continue
                            if not cex or 'n' not in cex or 'this.h' in cex or abs(int(cex['n'])) > 10**9 or abs(int(cex.get('this.s', 0))) > 10**9: continue
                            q = (int(cex['n']), int(cex.get('this.s', 0)))
                            es = [e2 for (k, qq, n, s0, e2) in falliti if k == c.nome and qq == nm and (n, s0) == q]
                            if not es or es[0] is None: male.append('verify: riga %d %s confutato, ma con %r va bene' % (rg, ob, q))
                    if ob.startswith('pre wider than') and righe.get(rg) is m:
                        b = [x for x in classi if x.nome == ob.split()[3].split('.')[0]][0].met[nm]
                        def passa(z, n): return all(CMP[op](vale(t2, {'n': n, 'h': c.h}), v) for t2, op, v in z.pre)
                        if len(l) == len([x for x in m.pre if True]) and all(e == 'proved' for e, _ in l) and any(passa(b, n) and not passa(m, n) for n in range(-50, 51)):
                            male.append('verify: riga %d %s dimostrato, falso' % (rg, ob))
                        for e, cex in l:
                            if e == 'refuted' and 'this.h' not in cex and (not passa(b, int(cex['n'])) or passa(m, int(cex['n']))): male.append('verify: riga %d %s confutato male' % (rg, ob))
        if male:
            sbagliati += 1
            print('seme %d: %s' % (seme, '; '.join(male[:3])))
        else:
            for f in (base + '.cpl', base + '.pcd', base + 'v.cpl', base + 'v.pcd'):
                if os.path.exists(f): os.remove(f)
    print('contratti_casuali: %d programmi, %d sbagliati' % (quanti, sbagliati), ', '.join('%s %d' % x for x in sorted(conta.items())))
    sys.exit(1 if sbagliati else 0)
main()
