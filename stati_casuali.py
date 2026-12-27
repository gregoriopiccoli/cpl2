#!/usr/bin/env python3
# change istruzione-state: programmi casuali con file, classi con stati, state, switch state e risultati con uno stato.
# Un errore a runtime su una riga i cui obblighi verify da' tutti per proved (o su cui non elenca niente) e' uno sbaglio
# di verify. L'interprete meglio se raccoglie a ogni allocazione (i Done girano a quasi ogni riga):
#   c++ -g -O1 -DGC_MIN_OBJS=1 -DGC_PERCENT=0 interpreter.cpp rete.cpp archivio.cpp sistema.cpp terminale.cpp zlib/libzcpl2.a -o <igc>
#   ./stati_casuali.py <primo seme> <quanti> <directory> <interprete> [<verify>]
import os, random, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
QUI = os.path.dirname(os.path.abspath(__file__))
NF = ['f', 'g', 'h']                     # file
NC = ['c', 'd']                          # canali
ST = ['Opened', 'Closed', 'Readable', 'Writable']

def programma(r):
    done = r.choice(['', 'unico.Close()', 'unico.Close()', 'n := 0', 'canale.aperto := false'])
    p = ['import file', 'class Canale', '  var bool! aperto := false', '  var int! n := 0', '  with aperto Opened',
         '    func int! Read()', '      result := 1', '    end', '  end', '  with not aperto Closed',
         '    proc Open() >> Opened', '      aperto := true', '    end', '  end',
         '  proc Close() Opened >> Closed', '    aperto := false', '  end', 'end',
         'class Der(Canale)', 'end',
         'var file.File! unico := file.MemFile()', 'var Canale! canale := Canale()', 'var int! n := 1']
    if done == 'n := 0': done = 'mio.Close()'
    if done: p += ['class Fine', '  var file.File mio', '  proc Done()', '    ' + done, '  end', 'end']
    # funzioni con uno stato nel risultato: alcune mentono (l'errore e' alla loro fine)
    def func(nome, tipo, base, corpi, rip):
        p.extend([f'func {tipo} {nome}(bool! b)', f'  var {base}! x := ' + ('file.MemFile()' if 'file' in base else 'Canale()')])
        p.extend('  ' + y for y in r.choice(corpi))
        p.append('  result := x' if r.random() < .8 else '  if b\n    result := x\n  end')
        p.extend('  ' + y for y in r.choice(rip))
        p.append('end')
    func('faF', 'file.File.' + r.choice(ST) + r.choice(['!', '']), 'file.File', [[], ['x.Close()'], ['x.Close()', 'x.Open("a", "w")']], [[], [], ['x.Close()'], ['x := file.File()']])
    func('faC', 'Canale.' + r.choice(ST[:2]) + r.choice(['!', '']), 'Canale', [[], ['x.Open()']], [[], [], ['x.aperto := not x.aperto']])
    p += ['proc chiudi(file.File! x)', '  x.Close()', 'end', 'proc niente(int! k)', '  n := k', 'end']
    a, b = r.choice(['xy', 'yx'])
    p += ['proc due(file.File! x, file.File! y)', f'  state {a}.' + r.choice(['Opened', 'Readable']), f'  {b}.Close()'] + r.choice([[], ['  y.Open("a", "w")']]) + [f'  assert {a}.' + r.choice(['Opened', 'Closed']), f'  assert {b}.Closed', 'end']
    def var(): return r.choice(NF + NF + NC)
    def stati(v): return ST if v in NF or v == 'unico' else ST[:2]
    def uno(prof):
        v = r.choice(NF); c = r.choice(NC); k = r.random()
        # le sequenze critiche: un Done, il giro dopo, un altro nome dello stesso file
        if k > .97 and done: return ['unico := file.MemFile()', 'Fine()', '? [1].Len', '? [1].Len', 'assert unico.Opened']
        if .94 < k <= .97 and prof < 2:
            return [f'{v} := file.MemFile()', f'for int i{prof} := 1 to 2', f'  assert {v}.Opened', '  ' + r.choice([f'{v}.Close()', f'chiudi({v})', '? 0', f'{v}.Eof()']), 'end']
        if .91 < k <= .94: return [r.choice([f'due({v}, {v})', f'due({v}, {r.choice(NF)})', f'due(file.MemFile(), {v})'])]
        if k < .10: return [f'{v}.Close()']
        if k < .20: return [f'{v}.Open("a"' + r.choice(['', ', "r"', ', "w"', ', "a"', ', modo']) + ')']
        if k < .24: return [f'{v} := ' + r.choice(['file.MemFile()', 'unico', r.choice(NF), 'file.MemFile()'])]
        if k < .32: return [f'{v}.{r.choice(["Eof()", "ReadAll()"])}']
        if k < .38: return [f'{v}.Write("x")']
        if k < .42: return [f'{c}.' + r.choice(['Open()', 'Close()', 'Read()'])]
        if k < .45: return [f'{c} := ' + r.choice(['Canale()', 'Der()', 'canale'] + NC)]
        if k < .48: return [f'{c}.aperto := {r.choice(["true", "false"])}']
        if k < .51: return [r.choice([f'chiudi({v})', 'niente(2)', f'niente({r.randint(0, 3)})'])]
        if k < .54 and done: return ['Fine()', '? [1].Len', '? [1].Len']
        if k < .59: return [f'{v} := faF({r.choice(["true", "false", "modo = 1"])})'.replace('modo = 1', 'n = 1')]
        if k < .63: return [f'{c} := faC({r.choice(["true", "false", "n = 1"])})']
        if k < .72 and prof < 2:
            w = var(); s = r.sample(stati(w), r.randint(1, 2)); out = [f'switch state {w}']
            for x in s: out += [f'  case {x}'] + blocco(prof + 1, r.randint(1, 2))
            if r.random() < .3: out += ['  case nil'] + ['  ? 0']
            if r.random() < .4: out += ['  else'] + blocco(prof + 1, 1)
            return out + ['end']
        if k < .79 and prof < 2:
            return [r.choice([f'for int i{prof} := 1 to {r.randint(1, 3)}', f'if n > {r.randint(0, 2)}'])] + blocco(prof + 1, r.randint(1, 4)) + ['end']
        if k < .82 and prof < 2:
            return ['try'] + blocco(prof + 1, r.randint(1, 3)) + [f'catch (error e{prof})'] + blocco(prof + 1, 1) + ['end']
        return controllo()
    def controllo():
        w = r.choice(NF + NF + NC + ['unico']); s = r.choice(stati(w))
        return [r.choice([f'state {w}.{s}', f'assert {w}.{s}', f'assert not {w}.{s}', f'assert ({w} is ' + ('file.File' if w not in NC else 'Canale') + f'.{s})'])]
    def blocco(prof, quanti):
        out = []
        for _ in range(quanti):
            out += uno(prof)
            if r.random() < .35: out += controllo()
        return ['  ' + x for x in out]
    for j in range(6):
        p += [f'proc p{j}(str! modo)', '  var file.File f := file.MemFile(), g := unico, h := file.MemFile()', '  var Canale c := Canale(), d := canale']
        p += blocco(0, r.randint(5, 10)) + ['end']
    # le stesse da sole, che un errore prima non le nasconda
    p += ['proc q0(str! modo)', '  var file.File! f := file.MemFile()', '  due(f, ' + (r.choice(['f', 'file.MemFile()']) if done else 'f') + ')', 'end',
          'proc q1(str! modo)', '  unico := file.MemFile()', '  var file.File! z := file.MemFile()'] + (['  var Fine w := Fine()', '  w.mio := z', '  w := nil'] if done == 'mio.Close()' else ['  Fine()'] if done else []) + ['  ? [1].Len', '  ? [1].Len', '  assert ' + ('z' if done == 'mio.Close()' else 'unico') + '.Opened', 'end']
    p += ['try', '  q0("r")', 'catch (error e)', '  ? "ERR ", e.Line(), " ", e.Message()', 'end', 'try', '  q1("r")', 'catch (error e)', '  ? "ERR ", e.Line(), " ", e.Message()', 'end', 'unico := file.MemFile()']
    for j in range(6):
        p += ['try', f'  p{j}("{r.choice("rwa")}")', 'catch (error e)', '  ? "ERR ", e.Line(), " ", e.Message()', 'end', 'unico.Close()', 'canale.aperto := false', 'n := 1']
    return '\n'.join('\n'.join(p).split('\n')) + '\n'

def prova(seme):
    d, igc, ver = sys.argv[3], sys.argv[4], sys.argv[5] if len(sys.argv) > 5 else QUI + '/cpl2-verify'
    n = f'sr{seme}'; src = f'{d}/{n}.cpl'
    testo = programma(random.Random(seme)); open(src, 'w').write(testo)
    c = subprocess.run([QUI + '/cpl2-comp', src], capture_output=True, text=True)
    if c.returncode: return seme, 'NON COMPILA ' + c.stderr[:300], 0, 0
    v = subprocess.run([ver, '--all', f'{d}/{n}'], capture_output=True, text=True, timeout=300)
    if 'verify: ' not in v.stdout: return seme, 'VERIFY ' + v.stderr[:300], 0, 0
    e = subprocess.run([igc, '-c', f'{d}/{n}'], capture_output=True, text=True, timeout=300)
    if e.returncode: return seme, 'INTERPRETE ' + e.stderr[:300], 0, 0
    righe = {}; prov = 0
    for m in re.finditer(rf'^{n}:(\d+): (.*?) (proved|refuted|not proved|proved assuming .*)$', v.stdout, re.M):
        righe.setdefault(int(m[1]), []).append((m[2], m[3])); prov += m[3] == 'proved'
    male = []; err = 0
    for m in re.finditer(r'ERR (\d+) (.*)', e.stdout):
        err += 1
        # la riga e' quella del chiamato (i metodi di Canale), un disco, un ricevente nil: verify non li promette qui
        if int(m[1]) < 17 or 'cannot open' in m[2] or 'load not implemented' in m[2]: continue
        ob = [x for x in righe.get(int(m[1]), []) if not x[0].startswith('switch state covers')]
        if all(x[1] == 'proved' for x in ob): male.append(f'{m[1]}: {m[2]} {ob} | ' + testo.split('\n')[int(m[1]) - 1].strip())
    return seme, male, prov, err

if __name__ == '__main__':
    primo, quanti = int(sys.argv[1]), int(sys.argv[2]); os.makedirs(sys.argv[3], exist_ok=True)
    tot = err = sbagliati = 0
    with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) - 2)) as ex:
        for seme, male, prov, e in ex.map(prova, range(primo, primo + quanti)):
            tot += prov; err += e
            if male: sbagliati += 1; print(seme, male if isinstance(male, str) else '\n   '.join(male))
    print(f'stati_casuali: {quanti} programs, {tot} proved, {err} runtime errors, {sbagliati} wrong')
    sys.exit(1 if sbagliati else 0)
