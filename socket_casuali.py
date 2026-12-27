#!/usr/bin/env python3
# change modulo-socket: programmi casuali che usano socket negli stati giusti e sbagliati, con copie, funzioni, cicli,
# Done, state e switch state. Un errore a runtime su una riga i cui obblighi verify da' tutti per proved (o su cui non
# elenca niente) e' uno sbaglio di verify. L'interprete meglio se raccoglie a ogni allocazione:
#   c++ -g -O1 -DGC_MIN_OBJS=1 -DGC_PERCENT=0 interpreter.cpp rete.cpp archivio.cpp sistema.cpp terminale.cpp zlib/libzcpl2.a -o <igc>
#   ./socket_casuali.py <primo seme> <quanti> <directory> <interprete> [<verify>]
import os, random, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
QUI = os.path.dirname(os.path.abspath(__file__))
V = ['s', 't', 'c', 'a']
ST = ['Closed', 'Bound', 'Listening', 'Connected']

def programma(r):
    done = r.choice(['', 'mio.Close()', 'mio.Bind(0)', 'n := 0'])
    p = ['import socket', 'var socket.Socket! unico := socket.Socket()', 'var int! n := 1']
    if done: p += ['class Fine', '  var socket.Socket! mio := unico', '  proc Done()', '    ' + done, '  end', 'end']
    p += ['proc chiudi(socket.Socket! x)', '  x.Close()', 'end', 'proc niente()', '  n := n + 1', 'end',
          'func socket.Socket.Listening! ascolta()', '  var socket.Socket! x := socket.Socket()', '  if not x.Bind(0) or not x.Listen(3)', '    raise("x")', '  end', '  result := x', 'end',
          'func socket.Socket.' + r.choice(ST) + ' forse(bool! b)', '  var socket.Socket! x := socket.Socket()', '  if b', '    x.Bind(0)', '  end', '  result := x', 'end']
    p += ['proc due(socket.Socket! x, socket.Socket! y)', '  state x.' + r.choice(ST), '  y.Close()', '  assert x.' + r.choice(ST), 'end']
    def controllo():
        v = r.choice(V + ['unico']); s = r.choice(ST)
        if r.random() < .6:                                   # spesso vero: quello che lo stato permette
            return [f'if {v} <> nil', f'  if {v}.{s}', '    ' + r.choice(['niente()', f'{r.choice(V)} := {v}', '? 0', 'unico.Close()']), f'    assert {v}.{s}', '  end', 'end']
        return [r.choice([f'state {v}.{s}', f'assert {v}.{s}', f'assert not {v}.{s}', f'assert ({v} is socket.Socket.{s})'])]
    # quasi sempre l'operazione e' protetta dallo stato giusto, se no ogni procedura finirebbe al primo errore
    def uno(prof):
        x = unoSolo(prof)
        if len(x) > 1 or r.random() < .12: return x
        m = re.match(r'(?:\w+ := )?(\w+)\.(\w+)\(', x[0])
        if m and m[1] in V and m[2] != 'Socket':
            st = {'Bind': 'Closed', 'Connect': 'Closed', 'Listen': 'Bound', 'Accept': 'Listening'}.get(m[2], 'Connected')
            g = f'{m[1]} <> nil' if m[2] == 'Close' else f'{m[1]}.{st}'
            return [f'if {m[1]} <> nil', f'  if {g}', '    ' + x[0].replace('porta', '0' if m[2] == 'Bind' else 'aperto.Port'), '  end', 'end']
        return x
    def unoSolo(prof):
        v = r.choice(V); w = r.choice(V); k = r.random()
        # le sequenze critiche: un'operazione che non riesce per colpa della rete, un Done, un altro nome, un ciclo
        if k > .985 and done: return ['unico := socket.Socket()', 'unico.Bind(0)', 'Fine()', '? [1].Len', '? [1].Len', 'assert unico.Bound']
        if k > .97: return [f'{v} := ascolta()', r.choice([f'{w} := {v}', f'chiudi({w})', 'niente()']), f'{w}.Close()', f'assert {v}.Listening']
        if k > .95 and prof < 2: return [f'{v} := ascolta()', f'for int i{prof} := 1 to 2', f'  assert {v}.Listening', '  ' + r.choice([f'{v}.Close()', f'chiudi({v})', '? 0']), 'end']
        if k > .92:
            return [f'{v} := socket.Socket()'] + r.choice([[f'{v}.Connect("127.0.0.1", 1)', f'assert {v}.' + r.choice(['Connected', 'Closed'])],
                [f'{v}.Connect("127.0.0.1", 1)', f'{v}.Send("a")'], [f'{v}.Bind(0, "nome sbagliato")', f'{v}.Listen()'],
                [f'if {v}.Connect("127.0.0.1", 1) or n = 1', f'  {v}.Write("a")', 'end']])
        if k < .10: return [f'{v}.Bind({r.choice(["0", "0", "0", "porta"])})']
        if k < .16: return [f'{v}.Listen({r.choice(["", "2", "n"])})']
        if k < .24: return [f'{v}.Connect("127.0.0.1", {r.choice(["porta", "aperto.Port"])})']
        if k < .30: return [f'{w} := {v}.Accept()']
        if k < .35: return [f'{v}.Close()']
        if k < .39: return [f'{v}.' + r.choice(['Send("a")', 'Write("b")', 'Recv()', 'ReadLine()', 'Read(n)', 'Recv(n - 1)'])]
        if k < .45: return [f'{v} := ' + r.choice(['socket.Socket()', w, 'unico', 'ascolta()', 'forse(n = 1)', 'forse(false)'])]
        if k < .51: return [r.choice([f'chiudi({v})', 'niente()', f'due({v}, {w})'])]
        if k < .54 and done: return ['Fine()', '? [1].Len', '? [1].Len']
        if k < .57: return ['n := ' + r.choice(['0', '1', '-1', 'n + 1'])]
        if k < .72 and prof < 2:
            c = r.choice([f'{v}.Bind(0)', f'{v}.Connect("127.0.0.1", aperto.Port)', f'{v}.Listen()', f'not {v}.Bind(0)', f'{v}.Bind(0) and {v}.Listen()', f'{v}.{r.choice(ST)}', f'{v} <> nil', 'n > 1'])
            out = [f'if {c}'] + blocco(prof + 1, r.randint(1, 3))
            if r.random() < .5: out += ['else'] + blocco(prof + 1, r.randint(1, 2))
            return out + ['end']
        if k < .80 and prof < 2:
            out = [f'switch state {v}']
            for x in r.sample(ST, r.randint(1, 3)): out += [f'  case {x}'] + blocco(prof + 1, r.randint(1, 2))
            if r.random() < .4: out += ['  else'] + blocco(prof + 1, 1)
            return out + ['end']
        if k < .87 and prof < 2: return [f'for int i{prof} := 1 to {r.randint(1, 3)}'] + blocco(prof + 1, r.randint(1, 3)) + ['end']
        if k < .91 and prof < 2: return ['try'] + blocco(prof + 1, r.randint(1, 3)) + [f'catch (error e{prof})'] + blocco(prof + 1, 1) + ['end']
        return controllo()
    def blocco(prof, quanti):
        out = []
        for _ in range(quanti):
            out += uno(prof)
            if r.random() < .35: out += controllo()
        return ['  ' + x for x in out]
    for j in range(8):
        p += [f'proc p{j}(int! porta, socket.Socket.Listening! aperto)', '  var socket.Socket s := socket.Socket(), t := unico, c := socket.Socket(), a := ' + r.choice(['nil', 'aperto', 's'])]
        p += ['  aperto.SetTimeout(5)', '  c.SetTimeout(5)', '  s.SetTimeout(5)', '  t.SetTimeout(5)'] + blocco(0, r.randint(5, 10)) + ['end']
    # l'altro lato di una connessione: aperto resta fermo, quindi le letture finiscono solo per il tempo massimo
    p += ['var socket.Socket! aperto := ascolta()']
    for j in range(8):
        p += ['try', f'  p{j}({r.choice([0, 1, 70000, -1])}, aperto)', 'catch (error e)', '  ? "ERR ", e.Line(), " ", e.Message()', 'end', 'unico.Close()', 'aperto.Close()', 'aperto := ascolta()', 'n := 1']
    # niente attese senza fine
    return re.sub(r'^(\s*)((?:\w+ := )?(\w+)\.(?:Accept|Recv|ReadLine|Read)\()', r'\1\3.SetTimeout(5); \2', '\n'.join(p) + '\n', flags=re.M)

def prova(seme):
    d, igc, ver = sys.argv[3], sys.argv[4], sys.argv[5] if len(sys.argv) > 5 else QUI + '/cpl2-verify'
    n = f'so{seme}'; src = f'{d}/{n}.cpl'
    testo = programma(random.Random(seme)); open(src, 'w').write(testo)
    c = subprocess.run([QUI + '/cpl2-comp', src], capture_output=True, text=True)
    if c.returncode: return seme, 'NON COMPILA ' + c.stderr[:300], 0, 0
    v = subprocess.run([ver, '--all', f'{d}/{n}'], capture_output=True, text=True, timeout=300)
    if 'verify: ' not in v.stdout: return seme, 'VERIFY ' + v.stderr[:300], 0, 0
    try: e = subprocess.run([igc, '-c', f'{d}/{n}'], capture_output=True, text=True, timeout=20)
    except subprocess.TimeoutExpired: return seme, 'FERMO', 0, 0
    if e.returncode: return seme, 'INTERPRETE ' + e.stderr[:300], 0, 0
    righe = {}; prov = 0
    for m in re.finditer(rf'^{n}:(\d+): (.*?) (proved|refuted|not proved|proved assuming .*)$', v.stdout, re.M):
        righe.setdefault(int(m[1]), []).append((m[2], m[3])); prov += m[3] == 'proved'
    male = []; err = 0
    for m in re.finditer(r'ERR (\d+) (.*)', e.stdout):
        err += 1
        if 'load not implemented' in m[2] or m[2] == 'x': continue            # un ricevente nil; ascolta() non riuscita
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
    print(f'socket_casuali: {quanti} programs, {tot} proved, {err} runtime errors, {sbagliati} wrong')
    sys.exit(1 if sbagliati else 0)
