#!/usr/bin/env python3
# change done-e-call: programmi casuali con classi che hanno Done e Call. Nessun assert che verify da'
# per proved deve fallire eseguendo il programma con un interprete che raccoglie a ogni allocazione
# (i Done girano a quasi ogni riga):
#   c++ -g -O1 -DGC_MIN_OBJS=1 -DGC_PERCENT=0 interpreter.cpp rete.cpp archivio.cpp sistema.cpp terminale.cpp zlib/libzcpl2.a -o <igc>
#   ./done_casuali.py <primo seme> <quanti> <directory> <igc>
import os, random, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
QUI = os.path.dirname(os.path.abspath(__file__))
V = ['a', 'b', 'c']

def programma(r):
    corpo = []
    for v in r.sample(V, r.choice([0, 1, 1, 2])):
        corpo.append(r.choice([f'{v} := {v} + 1', f'{v} := {r.randint(0, 3)}', f'if {v} > 2\n      {v} := 0\n    end']))
    altro = r.random()
    if altro < .25: corpo.append('lista[0] := lista[0] + 1')
    elif altro < .4: corpo.append('segna()')
    elif altro < .55: corpo.append('if altro <> nil\n      altro.n := 9\n    end')
    corpo.append(r.choice(['n := 0', 'this.n := 7', '']))
    p = [f'var int! {v} := {r.randint(0, 3)}' for v in V]
    p += ['var array[int!]! lista := [1, 2]', 'proc segna()', f'  {r.choice(V)} := 1', 'end',
          'class C', '  var int! n := 1', '  var any altro', '  proc Done()'] + ['    ' + x for x in corpo if x] + ['  end',
          '  func int! Call(int! k)', f'    post result >= {r.randint(0, 2)}',
          r.choice(['    n := k', f'    {r.choice(V)} := k', '']), '    result := iif(k > 2, k, 2)', '  end', 'end',
          'class F', '  var int! m := 1', 'end']
    def assertion(vs):
        x = r.choice(vs)
        return f'assert {x} {r.choice(["=", "<=", ">=", "<>"])} {r.randint(0, 4)}'
    def blocco(prof, ind):
        out = []
        for _ in range(r.randint(3, 6)):
            k = r.random(); vs = V + ['x', 'o.n', 'q.m', 'lista[0]']
            if k < .22: out.append(f'{r.choice(V)} := {r.randint(0, 4)}')
            elif k < .3: out.append(f'x := {r.randint(0, 4)}')
            elif k < .36: out.append(f'o.n := {r.randint(0, 4)}')
            elif k < .4: out.append(f'q.m := {r.randint(0, 4)}')
            elif k < .43: out.append(f'lista[0] := {r.randint(0, 4)}')
            elif k < .46: out += [r.choice(['C()', f'C(); {r.choice(V)} := {r.randint(0, 4)}'])] + ['? [1].Len'] * r.randint(1, 2)
            elif k < .54:                                    # la sequenza critica: scrive, il Done gira, controlla
                w, z = r.choice(V + ['o.n', 'lista[0]', 'x']), r.randint(0, 4)
                out += [f'{w} := {z}', 'C()', '? [1].Len', '? [1].Len', f'assert {w} = {z}']
            elif k < .57: out.append('o := C()')
            elif k < .6: out.append(f'x := o({r.randint(0, 4)})')
            elif k < .63: out.append('o.altro := o')
            elif k < .65: out.append('o.Done()')
            elif k < .72 and prof < 2:
                out += [f'for int i{prof} := 1 to {r.randint(1, 3)}'] + blocco(prof + 1, '  ') + ['end']
            elif k < .78 and prof < 2:
                out += [f'if {r.choice(V)} > {r.randint(0, 3)}'] + blocco(prof + 1, '  ') + ['end']
            elif k < .82 and prof < 2:
                out += ['try'] + blocco(prof + 1, '  ') + [f'catch (error e{prof})', '  x := 1', 'end']
            elif k < .9: out.append(f'{r.choice(V)} := {r.randint(0, 4)}; {assertion(vs)}')
            else: out.append(assertion(vs))
            if r.random() < .3: out.append('? [1].Len')      # alloca: la raccolta, e il Done alla riga dopo
            if r.random() < .5: out.append(assertion(vs))
        return [ind + x for x in out]
    for j in range(5):
        p += [f'proc p{j}()', '  var int! x := 0', '  var C! o := C()', '  var F! q := F()'] + blocco(0, '  ') + ['end']
    # ogni proc da sola: un assert che fallisce non deve nascondere gli altri
    for j in range(5):
        p += ['try', f'  p{j}()', 'catch (error e)', '  ? e.Line(), " ", e.Message()', 'end']
    return '\n'.join(p) + '\n'

def prova(a):
    seme, d, igc = a
    n = os.path.join(d, f'd{seme}')
    open(n + '.cpl', 'w').write(programma(random.Random(seme)))
    c = subprocess.run([QUI + '/cpl2-comp', n + '.cpl'], capture_output=True, text=True)
    if c.returncode: return seme, 'compile: ' + c.stderr[:300], 0
    e = subprocess.run([igc, '-c', n + '.pcd'], capture_output=True, text=True, timeout=60)
    if e.returncode: return seme, 'run: ' + e.stderr[-300:], 0
    v = subprocess.run([QUI + '/cpl2-verify', '--all', n + '.pcd'], capture_output=True, text=True, timeout=300)
    if v.returncode not in (0, 1): return seme, 'verify: ' + v.stderr[:300], 0
    esiti = {}
    for x in re.finditer(r'^\w+:(\d+): (assert|post) (.*)$', v.stdout, re.M): esiti.setdefault(int(x[1]), []).append(x[3])
    for x in re.finditer(r'^(\d+) (assert|post) failed', e.stdout, re.M):
        if esiti.get(int(x[1])) == ['proved']: return seme, f'riga {x[1]}: proved, ma fallisce', 0
    return seme, None, sum(x.count('proved') for x in esiti.values())

if __name__ == '__main__':
    if len(sys.argv) != 5: sys.exit('usage: done_casuali.py <first seed> <count> <dir> <interpreter>')
    s, q, d, igc = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], os.path.abspath(sys.argv[4])
    os.makedirs(d, exist_ok=True)
    with ThreadPoolExecutor(5) as ex: ris = list(ex.map(prova, [(x, d, igc) for x in range(s, s + q)]))
    male = [x for x in ris if x[1]]
    for x in male[:10]: print(f'd{x[0]}: {x[1]}')
    print(f'done_casuali: {q} programs, {len(male)} wrong, {sum(x[2] for x in ris)} proved')
    sys.exit(1 if male else 0)
