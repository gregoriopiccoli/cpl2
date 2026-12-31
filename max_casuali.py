#!/usr/bin/env python3
# Programmi casuali con start max in variabili locali thread[T] (change start-max-veloce): func ricorsive con argomenti int, float,
# bool e str, pre, errori chiesti e non chiesti. Lo stesso programma deve dare la stessa uscita e gli stessi errori con i corpi cpl2 e
# con quelli tradotti in C++, con 0, 1, 3 e 8 posti, e con start senza max (che passa per un'altra strada dell'interprete).
# Uso: max_casuali.py <primo seme> <quanti> <cartella> <interprete>     (cpl2-comp accanto all'interprete)
import os, random, subprocess, sys

def programma(seme):
    r = random.Random(seme)
    n = r.randint(2, 4)
    tipi = [r.choice(['int', 'int', 'float', 'str', 'bool']) for _ in range(n)]
    ris = [r.choice(['int', 'int', 'str', 'float']) for _ in range(n)]
    nil = [r.choice(['', '!']) for _ in range(n)]
    def valore(t, i='n'):
        if t == 'int': return r.choice([f'n * {r.randint(1, 5)}', f'{i} + {r.randint(0, 9)}', str(r.randint(0, 20))])
        if t == 'float': return r.choice([f'n * {r.randint(1, 5)}.5', '0.25', f'{i} / 4'])
        if t == 'str': return r.choice(['"a" + Str(n)', '"xy"', f'Str({i} * 3)'])
        return r.choice(['n mod 2 = 0', 'true', f'{i} > 2'])
    def dato(k, chi):                                   # un int che dipende dall'argomento p della func k
        return {'int': f'{chi}', 'float': f'math.Trunc({chi})', 'str': f'{chi}.Len', 'bool': f'({chi} and n > 1 implies n > 3)'}[tipi[k]]
    def comeStr(e): return f'Str({e})'
    out = ['module native auto', 'import math', '']
    for k in range(n):
        out.append(f'func {ris[k]}{nil[k]} f{k}(int! m, int! n, {tipi[k]}! p)')
        if r.random() < .5: out.append(f'  pre n + {r.randint(0, 9)} <> {r.randint(3, 12)}' + r.choice(['', f' : "pre di f{k}"']))
        if r.random() < .3: out.append('  post n >= 0')
        acc = {'int': 'n', 'str': '"s"', 'float': '0.5'}[ris[k]]
        out.append(f'  var {ris[k]}! acc := {acc}')
        def somma(e, t):
            if ris[k] == 'str': return f'    acc := acc + Str({e}).Left(6)'
            if ris[k] == 'float': return f'    acc := acc + ' + (e if t in ('int', 'float') else f'{e}.Len')
            return f'    acc := (acc * 3 + ' + (e if t == 'int' else f'math.Trunc({e})' if t == 'float' else f'{e}.Len') + ') mod 100003'
        if r.random() < .35: out += [f'  if n = {r.randint(0, 3)}', r.choice([f'    raise(n, "alzato da f{k}")', f'    raise("testo f{k}")', '    acc := ' + {'int': '10 div (n - n)', 'str': 'Str(1 div (n - n))', 'float': '1 / (n - n)'}[ris[k]]]), '  end']
        out.append('  if n > 0')
        v = 0
        ciclo = r.random() < .3
        if ciclo: out.append(f'  for int! i := 1 to {r.randint(1, 2)}')
        i = 'i' if ciclo else 'n'
        attivi = []
        for _ in range(r.randint(1, 3)):
            j = r.randrange(n)
            v += 1
            arg = f'm, n - {r.randint(1, 2)}, {valore(tipi[j], i)}'
            if r.random() < .75:
                out.append(f'    var thread[{ris[j]}{r.choice(["", nil[j]])}]{r.choice(["", "!"])} t{v} := start max m f{j}({arg})')
                attivi.append((f't{v}', ris[j]))
            else:
                out.append(f'    var {ris[j]} d{v} := f{j}({arg})')
                out.append(somma(f'd{v}', ris[j]))
        for t, tt in attivi:
            q = r.random()
            if q < .1: continue                        # nessuno lo chiede
            if q < .25: out.append(f'    {t}.Join()')
            out.append(somma(f'{t}.Result()', tt))
            if q > .9: out.append(somma(f'{t}.Result()', tt))
        if ciclo: out.append('  end')
        out += ['  end', '  result := acc', 'end', '']
    out += ['proc prova(int! m)']
    for q in range(6):
        k = r.randrange(n)
        a = {'int': '7', 'float': '2.5', 'str': '"via"', 'bool': 'true'}[tipi[k]]
        out += ['  try', f'    ? {q}, " ", f{k}(m, {r.randint(0, 4)}, {a})', '  catch (error e)', f'    ? {q}, " ", e.Line(), " ", e.Message(), " ", e.Value()', '  end']
    out += ['end', 'prova(POSTI)', '? "fine"', '']
    return '\n'.join(out)

def esegui(interprete, cartella, *a):
    try: p = subprocess.run([interprete, '-c', *a], cwd=cartella, capture_output=True, text=True, timeout=60)
    except subprocess.TimeoutExpired: return 'FERMO', '', 0
    return p.stdout, '\n'.join(sorted(p.stderr.splitlines())), p.returncode

def main():
    primo, quanti, cartella, interprete = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], os.path.realpath(sys.argv[4])
    comp = os.path.join(os.path.dirname(interprete), 'cpl2-comp')
    os.makedirs(cartella, exist_ok=True)
    diversi = conErrori = misti = 0
    for seme in range(primo, primo + quanti):
        testo = programma(seme)
        atteso = None
        for nome, posti, nativo in (('a', 0, False), ('b', 3, False), ('c', 'S', False), ('d', 0, True), ('e', 8, True), ('f', 1, True)):
            m = f'm{seme}{nome}'
            t = testo.replace('start max m', 'start') if posti == 'S' else testo
            open(f'{cartella}/{m}.cpl', 'w').write(t.replace('POSTI', '0' if posti == 'S' else str(posti)))
            c = subprocess.run([comp, '--build' if nativo else '--', m + '.cpl'], cwd=cartella, capture_output=True, text=True)
            if c.returncode: print(f'{cartella}/{m}.cpl: non si compila\n{c.stderr[:600]}'); diversi += 1; break
            if nome == 'd' and any(x.startswith('  m.') for x in open(f'{cartella}/{m}_native.cpp').read().split('static cpl2::rt::M')[0].split('prova(')[0].splitlines()): misti += 1
            e = esegui(interprete, cartella, *([] if nativo else ['--no-native']), m)
            e = (e[0], e[1].replace(m, 'm'), e[2])
            if atteso is None: atteso = e; conErrori += e[1] != ''
            elif e != atteso: print(f'{cartella}/{m}.cpl: diverso da m{seme}a\n--- {atteso}\n+++ {e}'[:1500]); diversi += 1; break
    print(f'max_casuali: {quanti} programmi, {conErrori} con errori non chiesti, {misti} con un corpo misto, {diversi} diversi')
    sys.exit(diversi != 0)
main()
