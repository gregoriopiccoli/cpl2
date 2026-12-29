# Prove del modulo term (change modulo-term): lanciato da term_test.sh. Il programma cpl2 ha come terminale uno
# pseudo-terminale; qui si premono i tasti e un piccolo emulatore dice che cosa si vedrebbe.
import errno, fcntl, os, random, re, select, signal, struct, subprocess, sys, termios, time, unicodedata
INT, COMP = os.environ['INT'], os.environ['COMP']
SEME = int(os.environ.get('SEME', '1')); GIRI = int(os.environ.get('GIRI', '12'))
passati = falliti = 0

def esito(nome, atteso, avuto):
    global passati, falliti
    if atteso == avuto: passati += 1; return True
    falliti += 1; print(f'term_test: FAIL {nome}\n  expected {atteso!r}\n  got      {avuto!r}', file=sys.stderr)
    return False

def compila(nome, testo):
    open(nome + '.cpl', 'w').write(testo)
    r = subprocess.run([COMP, nome + '.cpl'], capture_output=True, text=True)
    if r.returncode: print(r.stderr, file=sys.stderr); sys.exit(2)

# --- l'emulatore ---
def larghezza(c):
    o = ord(c); k = unicodedata.category(c)
    if o == 0xAD: return 1
    if k in ('Mn', 'Me', 'Cf') or 0x1160 <= o <= 0x11FF or 0xD7B0 <= o <= 0xD7FF: return 0
    return 2 if unicodedata.east_asian_width(c) in 'WF' else 1

class Schermo:
    def __init__(s, col, rig):
        s.col, s.rig = col, rig; s.modi = {}; s.celle = {}; s.r = s.c = 0; s.attr = frozenset(); s.coda = ''
        s.normale = ''; s.scritte = 0; s.b = b''
    def alt(s): return s.modi.get('1049', False)
    def riga(s, r): return [s.celle.get((r, c), (' ', frozenset())) for c in range(s.col)]
    def dai(s, dati):
        s.b += dati
        try: t = s.b.decode(); s.b = b''
        except UnicodeDecodeError as e: t = s.b[:e.start].decode(); s.b = s.b[e.start:]
        s.coda += t
        while s.coda:
            c = s.coda[0]
            if c == '\x1b':
                j = 2
                while j < len(s.coda) and not '\x40' <= s.coda[j] <= '\x7e': j += 1
                if j >= len(s.coda): return
                s.comando(s.coda[1:j], s.coda[j]); s.coda = s.coda[j+1:]; continue
            s.coda = s.coda[1:]
            if not s.alt(): s.normale += c; continue
            assert c >= ' ', 'a control character on the screen'
            w = larghezza(c); s.scritte += 1
            if w == 0:
                p = s.c - 1
                if s.celle.get((s.r, p), (' ',))[0] == '': p -= 1
                x = s.celle.get((s.r, p), (' ', s.attr)); s.celle[s.r, p] = (x[0] + c, x[1]); continue
            assert s.c + w <= s.col, 'past the right margin'
            # scrivere su meta' di un carattere largo cancella l'altra meta', come nei terminali veri
            if s.celle.get((s.r, s.c), (' ',))[0] == '': s.celle.pop((s.r, s.c - 1), None)
            if s.celle.get((s.r, s.c + w), (' ',))[0] == '': s.celle.pop((s.r, s.c + w), None)
            s.celle[s.r, s.c] = (c, s.attr)
            if w == 2: s.celle[s.r, s.c + 1] = ('', s.attr)
            s.c += w
    def comando(s, p, f):
        assert p[0] == '[', p
        p = p[1:]
        if p.startswith('?'):
            for m in p[1:].split(';'): s.modi[m] = f == 'h'
            if '1049' in p: s.celle = {}
        elif f == 'H': s.r, s.c = [int(x) - 1 for x in p.split(';')]
        elif f == 'J': assert p == '2'; s.celle = {}
        elif f == 'K':
            assert not s.attr
            if s.celle.get((s.r, s.c), (' ',))[0] == '': s.celle.pop((s.r, s.c - 1), None)
            for c in range(s.c, s.col): s.celle.pop((s.r, c), None)
        elif f == 'm':
            for x in p.split(';'): s.attr = frozenset() if x == '0' else s.attr | {int(x)}
        else: raise AssertionError('unknown sequence ' + p + f)

# --- un programma sul suo terminale ---
class Prog:
    def __init__(s, nome, col=80, rig=24, fuori=False, opzioni=('-c',), ambiente=None, prima=None, capo=None):
        s.m, s.s = os.openpty(); s.dim(col, rig)
        s.inizio = termios.tcgetattr(s.s)
        amb = dict(os.environ, TERM='xterm'); amb.pop('NO_COLOR', None); amb.update(ambiente or {})
        def pre():
            os.setsid(); fcntl.ioctl(s.s, termios.TIOCSCTTY, 0)
            if prima: prima()
        riga = [INT, *opzioni] + ([nome] if nome else [])
        if capo: riga = [sys.executable, '-I', capo] + riga
        s.p = subprocess.Popen(riga, stdin=s.s, stdout=subprocess.PIPE if fuori else s.s, stderr=s.s, preexec_fn=pre, env=amb, pass_fds=[s.s])
        s.v = Schermo(col, rig); s.out = b''
    def dim(s, col, rig): fcntl.ioctl(s.s, termios.TIOCSWINSZ, struct.pack('4H', rig, col, 0, 0))
    def leggi(s, quando, tempo=20):
        fine = time.time() + tempo
        while not quando():
            f = [s.m] + ([s.p.stdout] if s.p.stdout and not s.p.stdout.closed else [])
            for x in select.select(f, [], [], 0.02)[0]:
                if x == s.m: s.v.dai(os.read(s.m, 65536))
                else:
                    d = os.read(x.fileno(), 65536); s.out += d
                    if not d: x.close()
            if time.time() > fine: return False
        return True
    def premi(s, b): os.write(s.m, b if isinstance(b, bytes) else b.encode())
    def aperto(s): return s.leggi(s.v.alt)
    def fine(s, tempo=20):
        if not s.leggi(lambda: s.p.poll() is not None, tempo): s.p.kill(); s.p.wait(); return 'TIMEOUT'
        s.leggi(lambda: False, 0.05)
        return s.p.returncode
    def comera(s):   # le impostazioni e i modi tornati quelli di prima
        return (termios.tcgetattr(s.s) == s.inizio, s.v.alt(), s.v.modi.get('25', True), s.v.modi.get('7', True), s.v.modi.get('1002', False), s.v.modi.get('1006', False))
    def via(s):
        if s.p.poll() is None: s.p.kill(); s.p.wait()
        if s.p.stdout: s.p.stdout.close()
        os.close(s.m); os.close(s.s)
COMERA = (True, False, True, True, False, False)

# --- i tasti ---
compila('tasti', '''import term
import param
var bool! m := param.Opt("m")
if not term.Open(ctrl_c := true, mouse := m)
  ? term.Error()
end
? "pronto"
var str k := ""
while k <> "q"
  k := term.Key()
  ? "<", k, ">", iif(m, " " + Str(term.MouseRow()) + "," + Str(term.MouseCol()), "")
end
term.Close()
''')
TASTI = [('a', 'a'), ('è', 'è'), (' ', ' '), ('日', '日'), ('😀', '😀'), ('\r', 'enter'), ('\n', 'ctrl-j'), ('\t', 'tab'), ('\x7f', 'backspace'), ('\x08', 'ctrl-h'),
  ('\x13', 'ctrl-s'), ('\x11', 'ctrl-q'), ('\x03', 'ctrl-c'), ('\x16', 'ctrl-v'), ('\0', 'ctrl-space'), ('\x1f', 'ctrl-_'), ('\x1b[Z', 'shift-tab'), ('\x1b[A', 'up'), ('\x1bOB', 'down'), ('\x1b[C', 'right'),
  ('\x1b[D', 'left'), ('\x1b[H', 'home'), ('\x1bOF', 'end'), ('\x1b[1~', 'home'), ('\x1b[4~', 'end'), ('\x1b[2~', 'insert'), ('\x1b[3~', 'delete'), ('\x1b[5~', 'pageup'), ('\x1b[6~', 'pagedown'),
  ('\x1bOP', 'f1'), ('\x1b[11~', 'f1'), ('\x1b[[E', 'f5'), ('\x1b[15~', 'f5'), ('\x1b[17~', 'f6'), ('\x1b[21~', 'f10'), ('\x1b[23~', 'f11'), ('\x1b[24~', 'f12'), ('\x1b[1;6A', 'ctrl-shift-up'),
  ('\x1b[1;3D', 'alt-left'), ('\x1b[1;8C', 'ctrl-alt-shift-right'), ('\x1b[3;5~', 'ctrl-delete'), ('\x1b[1;5P', 'ctrl-f1'), ('\x1bO5Q', 'ctrl-f2'), ('\x1bx', 'alt-x'), ('\x1bè', 'alt-è'), ('\x1b\x13', 'ctrl-alt-s'),
  ('\x1b\x7f', 'alt-backspace'), ('\x1b\r', 'alt-enter'), ('\x1b\x1b[A', 'alt-up'), ('\x1b[27;5;13~', 'ctrl-enter'), ('\x1b[97;5u', 'ctrl-a'), ('\x1b[13;2u', 'shift-enter')]
SCARTATI = ['\x1b[200~', '\x1b[?1;2c', '\x1b[I', '\x1b[99~', '\x1b[1;2;3;4y', '\x1b[<0;5;3M', b'\xff', b'\xfe', '\u0085']
p = Prog('tasti', fuori=True)
p.leggi(lambda: b'pronto\n' in p.out)
p.premi(''.join(a for a, _ in TASTI))                       # tutti attaccati
n = len(TASTI)
p.leggi(lambda: p.out.count(b'\n') >= n + 1, 5)
esito('keys together', [b for _, b in TASTI], [x[1:-1] for x in p.out.decode().split('\n')[1:-1]])
p.out = b''
for a, b in TASTI:                                          # un byte alla volta, con pause piu' corte di quella dell'esc
    for x in a.encode(): p.premi(bytes([x])); time.sleep(0.001)
p.leggi(lambda: p.out.count(b'\n') >= n, 5)
esito('keys byte by byte', [b for _, b in TASTI], [x[1:-1] for x in p.out.decode().split('\n')[:-1]])
p.out = b''
for x in SCARTATI: p.premi(x); p.premi('a')
p.leggi(lambda: p.out.count(b'\n') >= len(SCARTATI), 5)
esito('unknown sequences', '<a>\n' * len(SCARTATI), p.out.decode())
p.out = b''; p.premi('\x1b'); p.leggi(lambda: p.out, 5); p.premi('\x1b\x1b'); p.leggi(lambda: p.out.count(b'\n') >= 3, 5); p.premi('[')
p.leggi(lambda: p.out.count(b'\n') >= 4, 5); esito('esc', '<esc>\n<esc>\n<esc>\n<[>\n', p.out.decode())
p.out = b''; p.dim(100, 30); p.leggi(lambda: p.out, 5); esito('resize', '<resize>\n', p.out.decode())
p.premi('q'); esito('keys: exit', 0, p.fine()); esito('keys: restored', COMERA, p.comera()); p.via()

compila('topo', open('tasti.cpl').read().replace('param.Opt("m")', 'true').replace('import param\n', ''))
TOPO = [('\x1b[<0;5;3M', 'click', 2, 4), ('\x1b[<32;6;3M', 'drag', 2, 5), ('\x1b[<0;6;3m', 'release', 2, 5), ('\x1b[<2;1;1M', 'right-click', 0, 0), ('\x1b[<1;1;2M', 'middle-click', 1, 0),
  ('\x1b[<80;300;200M', 'ctrl-wheel-up', 199, 299), ('\x1b[<65;1;1M', 'wheel-down', 0, 0), ('\x1b[<28;2;2M', 'ctrl-alt-shift-click', 1, 1), ('\x1b[<35;9;9M', None, 0, 0), ('a', 'a', 1, 1)]
p = Prog('topo', fuori=True); p.leggi(lambda: b'pronto\n' in p.out and p.v.modi.get('1006')); p.out = b''
esito('mouse on', (True, True), (p.v.modi.get('1002'), p.v.modi.get('1006')))
p.premi(''.join(x[0] for x in TOPO)); att = ''.join(f'<{k}> {r},{c}\n' for _, k, r, c in TOPO if k)
p.leggi(lambda: len(p.out) >= len(att), 5); esito('mouse', att, p.out.decode())
p.premi('q'); esito('mouse: exit', 0, p.fine()); esito('mouse: restored', COMERA, p.comera()); p.via()

compila('tempo', '''import term
import time
term.Open()
var int! t := time.Milliseconds()
var str k := term.Key(200)
var int! d := time.Milliseconds() - t
? k, " ", d >= 199 and d < 400, " ", term.Key(0)
? term.Width(), "x", term.Height()
''')
p = Prog('tempo', fuori=True); esito('timeout', (0, 'nil true nil\n80x24\n'), (p.fine(), p.out.decode())); esito('no Close', COMERA, p.comera()); p.via()

# --- i modi di uscire ---
def prova(nome, corpo, codice, testo=None, segnale=None, tasto=None, **k):
    compila('esce', 'import term\nproc ricorsione(int! n)\n  ricorsione(n + 1)\n  ? n\nend\nterm.Open(mouse := true)\n? "uno"\nterm.Draw(["disegno"])\n' + corpo)
    p = Prog('esce', **k)
    if segnale or tasto:
        p.leggi(lambda: p.v.celle.get((0, 6)))
        time.sleep(0.05)
        if segnale: p.p.send_signal(segnale)
        else: p.premi(tasto)
    r = p.fine(); esito(nome + ': exit', codice, r); esito(nome + ': restored', COMERA, p.comera())
    if testo is not None: esito(nome + ': text', testo, p.v.normale.replace('\r', ''))
    p.via()
prova('end', '', 0, 'uno\n')
prova('close', '? "due"\nterm.Close()\n? "tre"\nterm.Close()\n', 0, 'uno\ndue\ntre\n')
prova('error', 'raise("no")\n', 1, 'uno\nesce:9: no\n')
prova('twice', 'term.Open()\n', 1, 'uno\nesce:9: Open: the terminal is already open\n')
prova('reopen', 'term.Close()\n? term.Open()\nterm.Draw(["x"])\n', 0, 'uno\ntrue\n')
prova('style', 'term.Draw(["a"], ["z"])\n', 1, 'uno\nesce:9: Draw: unknown style: z\n')
for s in (signal.SIGTERM, signal.SIGHUP, signal.SIGQUIT, signal.SIGINT, signal.SIGSEGV, signal.SIGABRT): prova(s.name, 'term.Key()\n', -s, 'uno\n', segnale=s, prima=lambda: __import__('resource').setrlimit(4, (0, 0)))
prova('ctrl-c', 'term.Key()\n', -signal.SIGINT, 'uno\n', tasto='\x03')
prova('ctrl-c in a loop', 'while true\nend\n', -signal.SIGINT, 'uno\n', tasto='\x03')
prova('stack overflow', 'ricorsione(1)\n', -signal.SIGSEGV, 'uno\n', prima=lambda: __import__('resource').setrlimit(4, (0, 0)))
prova('-b', '', 0, opzioni=('-b',), segnale=None)

compila('sparito', 'import term\n? term.Open()\nterm.Key()\n')
for ign in (False, True):
    p = Prog('sparito', fuori=True, prima=(lambda: signal.signal(signal.SIGHUP, signal.SIG_IGN)) if ign else None); p.aperto()
    os.close(p.s); os.close(p.m)
    try: r = p.p.wait(10)
    except subprocess.TimeoutExpired: p.p.kill(); r = 'TIMEOUT'
    esito(f'terminal gone, SIGHUP ignored {ign}', 1 if ign else -signal.SIGHUP, r)

# senza terminale: il processo in una sessione sua
compila('senza', 'import term\n? term.Open(), " ", term.Opened(), " ", term.Error() <> "", " ", term.Width(), " ", term.Height()\n')
r = subprocess.run([INT, '-c', 'senza'], stdin=subprocess.DEVNULL, capture_output=True, text=True, start_new_session=True)
esito('no terminal', 'false false true nil nil\n', r.stdout + r.stderr)
p = Prog('senza', fuori=True, ambiente={'TERM': 'dumb'}); p.fine(); esito('dumb', b'false false true 80 24\n', p.out); esito('dumb: untouched', ({}, ''), (p.v.modi, p.v.normale)); p.via()

# la sessione interattiva: ogni pezzo lascia il terminale com'era
p = Prog(None, opzioni=('-i',))
p.leggi(lambda: 'cpl2> ' in p.v.normale); p.premi('import term\nterm.Open()\n'); p.leggi(lambda: p.v.normale.count('cpl2> ') >= 3, 10)
esito('session: restored', COMERA, p.comera()); p.premi(':quit\n'); esito('session: exit', 0, p.fine()); p.via()

# Ctrl-Z, con qualcuno che aspetta il programma come fa la shell
open('capo.py', 'w').write('''import os, signal, sys, termios
signal.signal(signal.SIGTTOU, signal.SIG_IGN)
f = os.open('/dev/tty', os.O_RDWR)
pid = os.fork()
if pid == 0:
    os.setpgid(0, 0); os.tcsetpgrp(f, os.getpid()); signal.signal(signal.SIGTTOU, signal.SIG_DFL); os.execv(sys.argv[1], sys.argv[1:])
while True:
    _, s = os.waitpid(pid, os.WUNTRACED)
    if not os.WIFSTOPPED(s): sys.exit(os.waitstatus_to_exitcode(s))
    os.tcsetpgrp(f, os.getpid()); open('fermo', 'w').close()
    while os.path.exists('fermo'): signal.sigtimedwait([], 0.01)
    os.tcsetpgrp(f, pid); os.kill(pid, signal.SIGCONT)
''')
compila('ferma', 'import term\nterm.Open(mouse := true)\nvar str k := ""\nwhile k <> "q"\n  term.Draw(["fermami", k])\n  k := term.Key()\nend\n')
p = Prog('ferma', capo='capo.py'); p.leggi(lambda: p.v.celle.get((0, 6)))
for giro in range(2):
    p.premi('\x1a'); esito('ctrl-z: stopped', True, p.leggi(lambda: os.path.exists('fermo'), 5)); p.leggi(lambda: False, 0.05); esito('ctrl-z: restored', COMERA, p.comera())
    p.v.celle = {}; os.remove('fermo'); esito('ctrl-z: back', True, p.leggi(lambda: ''.join(x[0] for x in p.v.riga(1)).startswith('resize') and p.v.riga(0)[6][0] == 'i', 5))
    esito('ctrl-z: modes', (True, False, True), (p.v.alt(), p.v.modi.get('25'), p.v.modi.get('1006')))
p.premi('q'); esito('ctrl-z: exit', 0, p.fine()); esito('ctrl-z: at the end', COMERA, p.comera()); p.via()

# --- disegni a caso: lo schermo dopo ogni Draw e' quello che dice il modello ---
ALFABETO = ['a', 'b', 'Z', ' ', ' ', ' ', '.', 'è', '€', '日', '本', '😀', 'e\u0301', 'e\u0301\u0323', '\u0301', '\u200d', '한', '─', '\x1b', '\x07', '\x9b', '\t']
STILI = {'t': ('"yellow", "blue", true', {33, 44, 1}), 'u': ('nil, "bright-red", underline := true', {101, 4}), 'è': ('reverse := true', {7}), 'g': ('"bright-green"', {92}), 'n': ('', set())}
def modello(righe, stili, col, rig):
    r = {}
    for y, t in enumerate(righe[:rig]):
        s = stili[y] if y < len(stili) else ''; x = 0; taglia = False
        for i, c in enumerate(t):
            w = larghezza(c); o = ord(c); ctl = o < 32 or 0x7f <= o < 0xa0
            if ctl: w = 1
            a = frozenset(STILI[s[i]][1]) if i < len(s) and s[i] != ' ' else frozenset()
            if w == 0:
                q = x - 1
                if q >= 0 and r[y, q][0] == '': q -= 1
                if q >= 0: r[y, q] = (r[y, q][0] + c, r[y, q][1])
                continue
            if x + w > col: break
            r[y, x] = ('?' if ctl else c, a)
            if w == 2: r[y, x + 1] = ('', a)
            x += w
    return r
NL = ',\n  '   # una riga di sorgente ha al piu' 2000 byte
def cpl(s): return '"' + s.replace('\x1b', '" + Chr(27) + "').replace('\x07', '" + Chr(7) + "').replace('\x9b', '" + Chr(155) + "').replace('\t', '" + Chr(9) + "') + '"'
for giro in range(GIRI):
    rnd = random.Random(SEME * 1000 + giro); col, rig = rnd.choice([(80, 24), (7, 4), (1, 3), (23, 6), (40, 12)])
    disegni = []; righe = []; stili = []
    for d in range(40):
        def riga(): return ''.join(rnd.choice(ALFABETO) for _ in range(rnd.choice([0, 1, 3, col // 2, col, col + 3])))
        def stile(t): return ''.join(rnd.choice('  tuègn') if rnd.random() < .3 else 't' for _ in range(rnd.randint(0, len(t) + 2)))
        c = rnd.random()
        if c < .15 or not righe: righe = [riga() for _ in range(rnd.randint(0, rig + 2))]; stili = [stile(t) for t in righe]
        elif c < .25: pass
        else:
            righe, stili = righe[:], stili[:]
            for _ in range(rnd.randint(1, 3)):
                y = rnd.randrange(len(righe)); t = righe[y]
                if rnd.random() < .3 or not t: righe[y] = riga()
                else: i = rnd.randrange(len(t)); righe[y] = t[:i] + rnd.choice(ALFABETO) + t[i + rnd.randint(0, 2):]
                if y < len(stili): stili[y] = stile(righe[y])
            if rnd.random() < .1: righe.pop(); stili = stili[:len(righe)]
        cur = (rnd.randrange(-1, rig + 1), rnd.randrange(-1, col + 1)) if rnd.random() < .5 else None
        disegni.append((righe, stili, cur))
    t = 'import term\nterm.Open()\n' + ''.join(f'term.Style("{k}"{", " if v[0] else ""}{v[0]})\n' for k, v in STILI.items())
    for d, (a, b, cur) in enumerate(disegni):
        t += f'term.Draw([{NL.join(map(cpl, a))}], [{NL.join(map(cpl, b))}]{", %d, %d" % cur if cur else ""})\n? {d}\nterm.Key()\n'
    compila('caso', t)
    p = Prog('caso', col, rig, fuori=True); bene = True
    for d, (a, b, cur) in enumerate(disegni):
        p.leggi(lambda: p.out.endswith(b'%d\n' % d) or p.p.poll() is not None)
        att = modello(a, b, col, rig); vuota = (' ', frozenset())
        def uguale(): return all(p.v.celle.get((y, x), vuota) == att.get((y, x), vuota) for y in range(rig) for x in range(col))
        vis = cur is not None and 0 <= cur[0] < rig and 0 <= cur[1] < col
        def cursore(): return p.v.modi.get('25') == vis and (not vis or (p.v.r, p.v.c) == cur)
        if not p.leggi(lambda: uguale() and cursore(), 1):
            esito(f'random draw {giro}.{d} ({col}x{rig}, SEME={SEME}) cursor {cur}', [[att.get((y, x), vuota)[0] for x in range(col)] for y in range(rig)], [[x[0] for x in p.v.riga(y)] for y in range(rig)]); bene = False; break
        # lo stesso disegno non riscrive niente
        if d and disegni[d-1][0] is a and disegni[d-1][1] is b and p.v.scritte: esito(f'same draw {giro}.{d}', 0, p.v.scritte); bene = False; break
        p.v.scritte = 0; p.premi('x')
    if bene: esito(f'random draws {giro}: exit', 0, p.fine()); esito('random draws: restored', COMERA, p.comera())
    p.via()

# un ridimensionamento fra un disegno e l'altro
compila('allarga', 'import term\nterm.Open()\nvar str k := ""\nwhile k <> "q"\n  term.Draw([term.Fit("", term.Width(), "x"), Str(term.Height())])\n  k := term.Key()\nend\n')
p = Prog('allarga'); p.leggi(lambda: p.v.celle.get((0, 79)))
for col, rig in ((100, 30), (20, 5), (81, 24)):
    p.v.col, p.v.rig = col, rig; p.dim(col, rig)
    esito(f'resize to {col}x{rig}', True, p.leggi(lambda: len(p.v.celle) == col + len(str(rig)) and p.v.celle.get((0, col - 1)) == ('x', frozenset()), 5))
p.premi('q'); p.fine(); p.via()

compila('colori', 'import term\nterm.Open()\nterm.Style("t", "red", bold := true)\nterm.Draw(["ciao mondo"], ["tttt"])\nterm.Key()\n')
for amb, a in (({}, {31, 1}), ({'NO_COLOR': '1'}, {1})):
    p = Prog('colori', ambiente=amb); p.leggi(lambda: p.v.celle.get((0, 9)))
    esito(f'colors {amb}', [('c', frozenset(a)), ('o', frozenset(a)), (' ', frozenset()), ('m', frozenset())], [p.v.riga(0)[j] for j in (0, 3, 4, 5)]); p.premi('x'); p.fine(); p.via()

# change modulo-time: i timer mentre Key aspetta
compila('battito', '''import term
import time
class B
  var int! n := 0
  var time.Timer! t := time.Timer(60)
  proc s() observer t.elapsed
    n := n + 1
  end
end
var B! b := B()
? term.Open()
var str k := ""
while k <> "q"
  k := term.Key()
  term.Draw([Str(b.n), iif(k = nil, "nil", k)])
end
b.t.interval := 1
k := ""
while k <> "z"
  k := term.Key()
end
b.t.interval := 5000
var int! t := time.Milliseconds()
k := term.Key(100)
t := time.Milliseconds() - t
b.t.Stop()
var str k2 := term.Key(100)
term.Close()
? k, " ", t >= 100 and t < 2000, " ", k2
''')
p = Prog('battito'); p.aperto()
esito('timer: Key gives timer', True, p.leggi(lambda: ''.join(p.v.riga(0)[j][0] for j in range(2)).strip() in [str(x) for x in range(4, 99)], 10) and ''.join(p.v.riga(1)[j][0] for j in range(5)) == 'timer')
p.premi('q'); p.leggi(lambda: False, .2); p.premi('z')         # con uno scatto al millisecondo un tasto si legge lo stesso
esito('timer: keys and timeouts', (0, True), (p.fine(10), 'nil true nil' in p.v.normale)); esito('timer: the terminal is back', COMERA, p.comera()); p.via()

print(f'term_test: {passati} passed, {falliti} failed')
sys.exit(1 if falliti else 0)
