#!/usr/bin/env python3
# change modulo-ipc: programmi casuali che offrono un oggetto, chiamano se stessi e servono (ipc.Serve) un altro
# programma che intanto cambia variabili, attributi, file e contenitori. Un errore a runtime su una riga i cui obblighi
# verify da' tutti per proved (o su cui non elenca niente) e' uno sbaglio di verify.
#   ./ipc_casuali.py <primo seme> <quanti> <directory> <interprete> [<verify>]
import os, random, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
QUI = os.path.dirname(os.path.abspath(__file__))

def programma(r, nome):
    p = ['import ipc', 'import file', 'var int! n := 1', 'var int m := 2', 'var array[int]! a := [1, 2]', 'var file.File! f := file.File()']
    corpi = ['n := x', 'm := x', 'm := nil', 'saldo := x', 'a.Append(x)', 'a := []', 'f.Close()', 'n := n + 1', 'a := [x, x, x]', 'if x > 1\n      apri()\n    end']
    p += ['proc apri()', '  if f.Closed', f'    f.Open("{nome}.cpl")', '  end', 'end']
    p += ['class conto', '  var int! saldo := 1']
    for j in range(3): p += [f'  proc m{j}(int! x)'] + ['    ' + c for c in r.sample(corpi, r.randint(1, 3))] + ['  end']
    p += ['  func int! dai()', '    result := saldo', '  end', 'end', 'var conto! k := conto()', f'var ipc.Server s := ipc.Register("{nome}", k)', f'var ipc.Proxy! c := ipc.Object("{nome}")',
          'proc niente()', '  m := m', 'end', 'func int! conta() reads n modifies nil', '  result := n', 'end']
    def fatto():
        x = r.randint(1, 3)
        return r.choice([(f'n := {x}', f'n = {x}'), (f'm := {x}', f'm = {x}'), (f'k.saldo := {x}', f'k.saldo = {x}'), ('a := [1, 2]', 'a.Len = 2'), ('apri()', 'f.Opened'), ('f.Close()', 'f.Closed'),
                         (f'v := {x}', f'v = {x}'), (f'q.saldo := {x}', f'q.saldo = {x}'), ('b := [1]', 'b.Len = 1'), (f'n := {x}', f'conta() = {x}')])
    def disturbo():
        return r.choice(['ipc.Serve(0)', 'ipc.Serve(1)', 'ipc.Serve(3)', f'c.m{r.randint(0, 2)}({r.randint(0, 3)})', '? c.dai()', 'niente()', '? ipc.Servers().Len', '? s', f'k.m{r.randint(0, 2)}(2)', '? 0', f'v := v + c.dai()'])
    def usa(): return r.choice(['? a[0]', '? a[1]', '? m + 1', '? f.Eof()', '? 10 div n', 'state f.Opened', 'state f.Closed', '? 5 div (v + 1)'])
    def blocco(prof, quanti):
        out = []
        for _ in range(quanti):
            z = r.random(); x, y = fatto()
            if z < .5: out += [x] + ([disturbo()] if r.random() < .75 else []) + ['assert ' + y]
            elif z < .6: out += [x, disturbo(), usa()]
            elif z < .7 and prof < 2: out += [x, f'for int i{prof} := 1 to 3', '  assert ' + y] + blocco(prof + 1, 1) + ['  ' + disturbo(), 'end']
            elif z < .8 and prof < 2: out += [f'if {y}', '  ' + disturbo(), '  assert ' + y] + blocco(prof + 1, 1) + ['end']
            elif z < .88 and prof < 2: out += ['try'] + blocco(prof + 1, 2) + [f'catch (error e{prof})', '  ' + disturbo(), 'end']
            else: out += [disturbo()]
        return ['  ' + x for x in out]
    for j in range(10): p += [f'proc p{j}()', '  var int! v := 1', '  var conto! q := conto()', '  var array[int]! b := [1]'] + blocco(0, r.randint(3, 7)) + ['end']
    for j in range(10): p += ['try', f'  p{j}()', 'catch (error e)', '  ? "ERR ", e.Line(), " ", e.Message()', 'end']
    return '\n'.join(p) + '\n'

def prova(seme):
    d, igc, ver = os.path.abspath(sys.argv[3]), os.path.abspath(sys.argv[4]), sys.argv[5] if len(sys.argv) > 5 else QUI + '/verify'
    n = f'ip{seme}'; r = random.Random(seme); testo = programma(r, n); open(f'{d}/{n}.cpl', 'w').write(testo)
    # l'altro programma: chiama finche' il server c'e'
    altro = f'import ipc\nvar ipc.Proxy c\nwhile c = nil\n  c := ipc.Object("{n}")\nend\ntry\n  while true\n' + ''.join(f'    c.m{r.randint(0, 2)}({r.randint(0, 3)})\n' for _ in range(6)) + '  end\ncatch (error e)\nend\n'
    open(f'{d}/{n}x.cpl', 'w').write(altro)
    c = subprocess.run([QUI + '/compiler', f'{d}/{n}.cpl', f'{d}/{n}x.cpl'], capture_output=True, text=True)
    if c.returncode: return seme, 'NON COMPILA ' + c.stderr[:300], 0, 0
    v = subprocess.run([ver, '--all', f'{d}/{n}'], capture_output=True, text=True, timeout=300)
    if 'verify: ' not in v.stdout: return seme, 'VERIFY ' + v.stderr[:300], 0, 0
    amb = dict(os.environ, CPL2_IPC_DIR=f'{d}/ipc')
    x = subprocess.Popen([QUI + '/interpreter', f'{d}/{n}x'], env=amb, cwd=d, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    uscite = ''
    try:
        for giro in range(3):                                 # quando arriva una chiamata cambia da una volta all'altra
            e = subprocess.run([igc, '-c', n], capture_output=True, text=True, timeout=60, env=amb, cwd=d)
            if e.returncode: return seme, 'INTERPRETE ' + e.stderr[:300], 0, 0
            uscite += e.stdout
            if giro < 2: x.wait(10); x = subprocess.Popen([QUI + '/interpreter', f'{d}/{n}x'], env=amb, cwd=d, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except subprocess.TimeoutExpired: return seme, 'FERMO', 0, 0
    finally: x.kill(); x.wait()
    righe = {}; prov = 0
    for q in re.finditer(rf'^{n}:(\d+): (.*?) (proved|refuted|not proved|proved assuming .*)$', v.stdout, re.M):
        righe.setdefault(int(q[1]), []).append((q[2], q[3])); prov += q[3] == 'proved'
    male = set(); err = 0
    for q in re.finditer(r'ERR (\d+) (.*)', uscite):
        err += 1
        ob = righe.get(int(q[1]), [])
        if all(x[1] == 'proved' for x in ob): male.add(f'{q[1]}: {q[2]} {ob} | ' + testo.split('\n')[int(q[1]) - 1].strip())
    return seme, sorted(male), prov, err

if __name__ == '__main__':
    primo, quanti = int(sys.argv[1]), int(sys.argv[2]); os.makedirs(sys.argv[3], exist_ok=True)
    tot = err = sbagliati = 0
    with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as ex:
        for seme, male, prov, e in ex.map(prova, range(primo, primo + quanti)):
            tot += prov; err += e
            if male: sbagliati += 1; print(seme, male if isinstance(male, str) else '\n   '.join(male))
    print(f'ipc_casuali: {quanti} programs, {tot} proved, {err} runtime errors, {sbagliati} wrong')
    sys.exit(1 if sbagliati else 0)
