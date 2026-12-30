# Prove di --path e lib/ (change cartella-lib): lanciato da lib_test.sh in una cartella vuota.
import os, random, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
QUI = os.environ['QUI']; T = os.path.realpath(os.getcwd()); C = T + '/cpl2 qui'
SEME = int(os.environ.get('SEME', '1')); GIRI = int(os.environ.get('GIRI', '150'))
passati = falliti = 0
def esito(nome, atteso, avuto):
    global passati, falliti
    if atteso == avuto: passati += 1; return
    falliti += 1; print(f'lib_test: FAIL {nome}\n  expected {atteso!r}\n  got      {avuto!r}', file=sys.stderr)

os.mkdir(C)
for x in ('cpl2-comp', 'cpl2-verify', 'cpl2-elaborate'): shutil.copy(f'{QUI}/{x}', C)
shutil.copy(os.environ['INT'], C + '/cpl2')
Z3 = shutil.which('z3') is not None
AMB = dict(os.environ); AMB.pop('CPL2_ASSISTANT', None)
def scrivi(d, **m):   # geo__forma: geo/forma
    for n, t in m.items():
        f = f'{d}/{n.replace("__", "/")}.cpl'; os.makedirs(os.path.dirname(f), exist_ok=True); open(f, 'w').write(t)
def compila(*d):
    f = [os.path.join(a, x) for y in d for a, _, l in os.walk(y) for x in l if x.endswith('.cpl')]
    r = subprocess.run([C + '/cpl2-comp', *f], capture_output=True, text=True)
    if r.returncode: print(r.stderr, file=sys.stderr); sys.exit(2)
def gira(riga, cwd=T, amb=None, ingresso=''):
    r = subprocess.run(riga, cwd=cwd, env=amb or AMB, input=ingresso, capture_output=True, text=True, timeout=60)
    return r.returncode, r.stdout, r.stderr
I = C + '/cpl2'; V = C + '/cpl2-verify'; E = C + '/cpl2-elaborate'

# --- senza lib/ il messaggio e' quello di sempre
scrivi('p', manca='import nonce\n', prog='import tui\n? tui\n? tui.chi()\n')
compila('p')
esito('no lib', (1, '', 'cannot open p-code file: p/nonce.pcd\nmanca:1: import failed: nonce\n'), gira([I, 'p/manca']))

# --- lib/
L = C + '/lib'
scrivi(L, tui='import util\nimport tui.lista\nfunc str chi()\n  result := "lib " + util.u\nend\nclass Bottone\n  var int n := 7\nend\nenum tasto su, giu\n',
       util='var str u := "util di lib"\n', tui__lista='? "lista: ", thismodule\n', tui__campo='import lista\n? lista\n',
       interno='module local\nvar int k := 1\n', facciata='import interno\nvar int k := interno.k\n', rotto='func int f(int! a)\n  result := 1 div a\nend\n',
       scrive='import file\nfunc bool c()\n  result := file.Exist("x")\nend\n', mezzo='import scrive\nfunc int uno()\n  result := 1\nend\n')
scrivi('p', util='var str u := "util del programma"\n', campo='import tui.campo\n', loc='import interno\n', fac='import facciata\n? facciata.k\n',
       err='import rotto\nrotto.f(0)\n', da='from tui import chi\n? chi()\n')
compila('p', L)
TUI = 'lista: <module tui.lista>\n<module tui>\nlib util di lib\n'
esito('lib', (0, TUI, ''), gira([I, '-c', 'p/prog']))
esito('lib: a dotted module and a sibling', (0, 'lista: <module tui.lista>\n<module tui.lista>\n', ''), gira([I, 'p/campo']))
esito('lib: from', (0, 'lista: <module tui.lista>\nlib util di lib\n', ''), gira([I, 'p/da']))
esito('lib: runtime error', (1, '', 'rotto:2: integer division by zero\n'), gira([I, 'p/err']))
esito('missing', (1, '', f'cannot open p-code file: p/nonce.pcd (nor {L}/nonce.pcd)\nmanca:1: import failed: nonce\n'), gira([I, 'p/manca']))
esito('missing, --jit', (1, '', f'cannot open p-code file: p/nonce.pcd (nor p/nonce.cpl, {L}/nonce.pcd)\nmanca:1: import failed: nonce\n'), gira([I, '--jit', 'p/manca']))
esito('module local', (1, '', f'loc:1: module interno is local to {L}\n'), gira([I, 'p/loc']))
esito('module local: from the library', (0, '1\n', ''), gira([I, 'p/fac']))
esito('a program inside lib', (0, '1\n', ''), gira([I, 'fac'], cwd=T + '/p'))
scrivi(L, demo='import facciata\nimport interno\n? facciata.k, interno.k\n'); compila(L)
esito('a program of lib', (0, '11\n', ''), gira([I, L + '/demo']))

# --- l'eseguibile dal PATH, da un collegamento
amb = dict(AMB, PATH=C + ':' + AMB['PATH'])
esito('from the PATH', (0, TUI, ''), gira(['cpl2', 'p/prog'], amb=amb))
os.mkdir('bin'); os.symlink(I, 'bin/cpl'); os.symlink(V, 'bin/ver')
esito('from a link', (0, TUI, ''), gira(['bin/cpl', 'p/prog']))
os.remove('p/prog.pcd')
esito('--jit from the PATH', (0, TUI, ''), gira(['cpl2', '--jit', 'p/prog'], amb=amb))
os.remove('p/prog.pcd')
esito('--jit from a link', (0, TUI, ''), gira(['bin/cpl', '--jit', 'p/prog']))
esito('session from the PATH', (0, TUI, ''), gira(['cpl2', '-i'], amb=amb, ingresso='import tui\n? tui\n? tui.chi()\n'))
esito('session after a program', (0, TUI + '7\n', ''), gira([I, '-i', 'p/prog'], ingresso='? tui.Bottone().n\n'))
os.remove(L + '/util.pcd')
esito('--jit compiles in lib', (0, TUI, ''), gira([I, '--jit', 'p/prog'])); esito('--jit: lib/util.pcd', True, os.path.exists(L + '/util.pcd'))

# --- --path
for d in 'ab': scrivi('x' + d, solo=f'? "{d}"\n', tui=f'func str chi()\n  result := "{d}"\nend\n')
scrivi('p', solo_='import solo\n', cd='import os\nos.Cd("bin")\nimport solo\n? os.Cd().Right(4)\n', arg='import param\n? param.Args()\n')
compila('xa', 'xb', 'p')
esito('--path, in order', (0, 'b\n', ''), gira([I, '--path', 'xb', '--path=xa', 'p/solo_']))
esito('-p before lib', (0, '<module tui>\na\n', ''), gira([I, '-p', 'xa', 'p/prog']))
esito('--path after os.Cd', (0, 'a\nbin/\n', ''), gira([I, '-p', './xa/', 'p/cd']))
esito('-p after the program', (0, '[-p,xa]\n', ''), gira([I, 'p/arg', '-p', 'xa']))
esito('path not found', (1, '', 'path not found: comuin\n'), gira([I, '-p', 'xa', '--path', 'comuin', 'p/arg']))
esito('path is a file', (1, '', 'path not found: p/arg.cpl\n'), gira([I, '-p', 'p/arg.cpl', 'p/arg']))
r = gira([I, '--path']); esito('--path without a value', (1, 'option --path requires a value'), (r[0], r[2].split('\n')[0]))
r = gira([I, '-b', '-p', 'xa', 'p/arg']); esito('-b with --path', 0, r[0])

# --- un modulo non compilato ferma la ricerca
scrivi('q', prog='import tui\n? tui.chi()\n'); compila('q'); scrivi('q', tui='func str chi()\n  result := "mio"\nend\n')
esito('own .cpl not compiled', (1, '', 'cannot open p-code file: q/tui.pcd\nprog:1: import failed: tui\n'), gira([I, 'q/prog']))
esito('own .cpl, --jit', (0, 'mio\n', ''), gira([I, '--jit', 'q/prog']))
esito('the program first', (0, 'mio\n', ''), gira([I, 'q/prog']))

# --- due file, un nome; un file, due strade
scrivi('q', geo__forma='import tui\n', due='import tui\nimport geo.forma\n', due2='import geo.forma\nimport tui\n', uno='import geo.forma\n? "ok"\n'); compila('q')
D = f'module tui is already loaded from q/tui.pcd, cannot load {L}/tui.pcd\n'
esito('two files', (1, '', 'geo.forma:1: ' + D), gira([I, 'q/due']))
esito('two files, the library first', (1, 'lista: <module tui.lista>\n', f'due2:2: module tui is already loaded from {L}/tui.pcd, cannot load q/tui.pcd\n'), gira([I, 'q/due2']))
esito('only the library', (0, 'lista: <module tui.lista>\nok\n', ''), gira([I, 'q/uno']))
scrivi('a', b__x='? "una volta ", thismodule\nvar int n := 1\n'); scrivi('p', strade='import b.x\nvar any y := b.x\nproc p()\n  ? y\nend\nimport os\nfrom x import n\n? n\n')
compila('a', 'p')
esito('one file, two ways', (0, 'una volta <module b.x>\n1\n', ''), gira([I, '-p', 'a', '-p', 'a/b', 'p/strade']))

# --- Save e Retrieve
scrivi('p', salva='import tui\nimport file\nvar file.File f := file.File()\nf.Open("s.txt", "w")\nf.Save([tui.Bottone(), tui.tasto.giu])\nf.Close()\n',
       legge='import file\nvar file.File f := file.File()\nf.Open("s.txt")\nvar any v := f.Retrieve()\n? v, " ", v[0].n\n'); compila('p')
esito('Save', (0, 'lista: <module tui.lista>\n', ''), gira([I, 'p/salva']))
esito('Save: the name', True, 'i tui.Bottone\n' in open('s.txt').read())
esito('Retrieve', (0, 'lista: <module tui.lista>\n[<instance of tui.Bottone>,tasto.giu] 7\n', ''), gira([I, 'p/legge']))

# --- una libreria nativa accanto al modulo in lib/
if shutil.which(os.environ.get('CXX', 'c++')):
    for h in os.listdir(QUI):
        if h.startswith('cpl2_') and h.endswith('.h'): shutil.copy(f'{QUI}/{h}', C)
    scrivi(L, veloce='func int doppio(int n) native auto\n  result := n * 2\nend\n'); scrivi('p', nat='import veloce\n? veloce.doppio(21)\n'); compila('p')
    r = subprocess.run([C + '/cpl2-comp', '--build', L + '/veloce.cpl'], capture_output=True, text=True)
    esito('native: build', (0, ''), (r.returncode, r.stderr))
    esito('native: in lib', (0, '42\n', ''), gira([I, 'p/nat']))
    open(L + '/veloce.so', 'w').write('no')
    esito('native: the library beside the module is the one read', True, 'veloce.so' in gira([I, 'p/nat'])[2])

# --- verify ed elaborate
if Z3:
    def ver(*a, prog): r = gira([V, *a, '--all', prog]); return r[0], [x.split(': ', 1)[1] for x in r[1].split('\n') if ': import ' in x], [x.strip() for x in r[1].split('\n') if x.startswith('  error')]
    esito('verify: lib', (0, ['import tui proved'], []), ver(prog='p/prog'))
    esito('verify: from a link', 0, gira(['bin/ver', 'p/prog'])[0])
    esito('verify: missing', (1, ['import nonce refuted'], []), ver(prog='p/manca'))
    esito('verify: --path', (0, ['import solo proved'], []), ver('--path', 'xa', prog='p/solo_'))
    esito('verify: without --path', (1, ['import solo refuted'], []), ver(prog='p/solo_'))
    esito('verify: module local', (1, ['import interno refuted'], [f'error: module interno is local to {L}']), ver(prog='p/loc'))
    esito('verify: two files', (1, ['import geo.forma proved', 'import tui refuted'], [f'error: module tui is already loaded from {L}/tui.pcd, cannot load q/tui.pcd']), ver(prog='q/due2'))
    esito('verify: path not found', (2, '', 'verify: path not found: boh\n'), gira([V, '-p', 'boh', 'p/prog']))
    scrivi('p', contr='import rotto\nimport mezzo\nfunc int tre()\n  =? "dà tre"\n  result := 3\nend\n', pulito='import rotto\nimport solo\nfunc int tre()\n  =? "dà tre"\n  result := 3\nend\n'); compila('p')
    open('risposta', 'w').write('verdict ok\ncomment dà tre\nhead post result = 3\n')
    def ela(*a): r = gira([E, '--dry-run', '--line', '4', '--answer', 'risposta', *a]); return r[1] + r[2]
    u = ela('p/contr.cpl'); esito('elaborate: file through lib', True, 'not run: the program uses the module file' in u)
    u = ela('-p', 'xa', 'p/pulito.cpl'); esito('elaborate: --path', (False, False, True), ('not run' in u, 'import failed' in u, 'post result = 3' in u))
    if 'post result = 3' not in u: print(u, file=sys.stderr)
    os.rename(V, V + '.via'); prima = open('p/contr.cpl').read()
    esito('elaborate without cpl2-verify', (2, '', f'elaborate: cpl2-verify not found: {V}\n'), gira([E, 'p/contr.cpl'])); esito('the source is untouched', prima, open('p/contr.cpl').read())
    os.rename(V + '.via', V)
    esito('elaborate: path not found', (2, '', 'elaborate: path not found: boh\n'), gira([E, '-p', 'boh', 'p/prog.cpl']))

# --- disposizioni a caso contro un modello: ogni modulo stampa il suo file
def caso(n):
    rnd = random.Random(SEME * 100000 + n); D = f'{T}/caso{n}'; radici = [f'{D}/{x}' for x in rnd.sample(['r1', 'r2', 'r3', 'p/geo', 'p'], rnd.randint(0, 3))]
    nomi = ['a', 'b', 'geo.a', 'geo.b', 'geo.c', 'geo.sub.a', 'c', 'geo', 'geo.sub']
    file = {}
    for d in ['p', 'r1', 'r2', 'r3']:
        os.makedirs(f'{D}/{d}/geo/sub')
        for m in nomi:
            if rnd.random() < .35: file[f'{D}/{d}/{m.replace(".", "/")}'] = [rnd.choice(['a', 'b', 'c', 'geo', 'geo.a', 'geo.b', 'sub.a', 'sub']) for _ in range(rnd.randint(0, 2))]
    file[f'{D}/p/main'] = [rnd.choice(nomi) for _ in range(rnd.randint(1, 4))]
    chiusi = {f for f in file if not f.endswith('/main') and rnd.random() < .06}
    locali = {f for f in file if not f.endswith('/main') and f not in chiusi and rnd.random() < .1}
    for f, imp in file.items():
        visti = set(); righe = ['module local'] if f in locali else []
        righe += [f'? "{f[len(D):]} ", thismodule']
        for i in imp:
            if i not in visti: visti.add(i); righe.append(f'import {i}\n? {i}')
        file[f] = [r.split('\n')[0][7:] for r in righe if r.startswith('import ')]; open(f + '.cpl', 'w').write('\n'.join(righe) + '\n')
    # senza p-code: i chiusi
    r = subprocess.run([C + '/cpl2-comp', *[f + '.cpl' for f in file if f not in chiusi]], capture_output=True, text=True); assert r.returncode == 0, r.stderr
    # il modello
    mod = {}; uscita = []; primo = []   # nome -> (radice, file)
    class Errore(Exception): pass
    # change import-con-punti: i simboli di ogni modulo, un albero: nome -> [modulo, i nomi dentro]
    simboli = {}
    def esposto(m, n): x = simboli[m].get(n); return x is not None and not (x[0] and mod[x[0]][1] in locali)
    def lega(chi, nome, completo):
        qui = simboli[chi]; p = nome.split('.')
        for k, n in enumerate(p):
            x = qui.setdefault(n, [None, {}])
            if k == len(p) - 1:
                if any(esposto(completo, f) for f in x[1]): raise Errore(f'import {nome}: module {completo} already has a name ')
                x[0] = completo
            elif x[0] and esposto(x[0], p[k + 1]): raise Errore(f'import {nome}: module {x[0]} already has a name ')
            qui = x[1]
    def importa(nome, chi, cart, pre, rad):
        qui = f'{cart}/{nome.replace(".", "/")}'; completo = pre + nome
        if completo in mod and mod[completo][0] == rad: r2, f = mod[completo]
        else:
            f, r2 = qui, rad
            if qui not in file:
                for k, R in enumerate(radici):
                    if f'{R}/{nome.replace(".", "/")}' in file: f, r2, completo = f'{R}/{nome.replace(".", "/")}', k + 1, nome; break
                else: raise Errore(f'import failed: {nome}')
            if completo in mod and mod[completo][1] != f: raise Errore(f'module {completo} is already loaded')
            if completo not in mod:
                for c, (k, g) in mod.items():
                    if g == f and k != r2: completo, r2 = c, k; break
            else: r2 = mod[completo][0]
        pre2 = completo.rpartition('.')[0]; pre2 += '.' if pre2 else ''
        if f in chiusi: raise Errore(f'import failed: {nome}')
        if f in locali and not ((r2 == rad and (pre2 == pre or chi + '.' == pre2)) or (r2 != rad and os.path.dirname(f) == cart)): raise Errore(f'module {completo} is local to')
        if completo not in mod: esegui(completo, f, pre2, r2)
        return completo
    def esegui(nome, f, pre, rad):
        mod[nome] = (rad, f); simboli[nome] = {}; uscita.append(f'{f[len(D):]} <module {nome}>')
        for i in file[f]:
            try: c = importa(i, nome, os.path.dirname(f), pre, rad); lega(nome, i, c)
            except Errore as e:
                if not primo: primo.append((nome, i, str(e)))
                raise
            uscita.append(f'<module {c}>')
    err = ''
    try: esegui('main', f'{D}/p/main', '', 0)
    except Errore as e: err = str(e)
    opz = [y for R in radici for y in ('-p', R)]
    lib = C + '/lib'
    r = gira([I, *opz, f'{D}/p/main'])
    ok = r[1] == ''.join(x + '\n' for x in uscita) and (r[0] == 1 and err in r[2] if err else (r[0], r[2]) == (0, ''))
    dett = '' if ok else f'model {uscita} {err}\n  got {r}'
    if ok and Z3:
        v = gira([V, *opz, '--all', f'{D}/p/main'])
        rif = [x for x in v[1].split('\n') if ': import ' in x and (x.endswith(' refuted') or x.endswith(' not proved'))]
        # il primo import del programma che non va: quello che ferma l'interprete, se e' del programma
        if primo and primo[0][0] == 'main':
            if not any(f' import {primo[0][1]} ' in x for x in rif): ok = False; dett = f'verify misses {primo[0]}: {v}'
        if not err and rif: ok = False; dett = f'verify: {rif}, but it runs'
    shutil.rmtree(D)
    return n, ok, dett
os.rename(L, C + '/libx')   # la libreria a caso la fanno le radici
fatti = 0
with ThreadPoolExecutor(4) as ex:
    for n, ok, dett in ex.map(caso, range(GIRI)):
        if not ok and falliti < 5: esito(f'random layout {n} (SEME={SEME})', '', dett)
        elif not ok: falliti += 1
        else: passati += 1
print(f'lib_test: {passati} passed, {falliti} failed')
sys.exit(1 if falliti else 0)
