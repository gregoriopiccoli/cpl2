# --- da qui tui_test.py (change libreria-tui): lanciato da tui_test.sh dopo l'emulatore di term_test.py ---
OPZ = ('-c', '-p', os.environ['LIB'])
def gira(nome):
    r = subprocess.run([INT, *OPZ, nome], capture_output=True, text=True, timeout=120)
    return r.returncode, r.stdout, r.stderr
rnd = random.Random(SEME)

compila('lontano', 'import tui\n? tui\n')
r = subprocess.run([INT, *OPZ, os.path.abspath('lontano')], capture_output=True, text=True, cwd='/'); esito('import tui', ('<module tui>\n', ''), (r.stdout, r.stderr))
# --- Paste contro un modello a celle
LETTERE = ['a', 'b', 'è', '─', ' ', '日', '本', '🙂', 'e\u0301', '日\u0301']
def testo(largo):   # celle: (gruppo di caratteri, larghezza, stili del gruppo)
    r = []; n = 0
    while n < largo:
        g = rnd.choice(LETTERE); w = sum(map(larghezza, g))
        if n + w <= largo: r.append((g, w, ''.join(rnd.choice('TBFx ') for _ in g))); n += w
    return r
def celle(gruppi):
    c = []
    for g in gruppi: c.append(g); c += [None] * (g[1] - 1)
    return c
def meta(c):        # un carattere largo rimasto a meta' diventa uno spazio
    r = []
    for i, g in enumerate(c):
        if g is None: r.append((' ', 1, ' ') if i == 0 or not (c[i-1] and c[i-1][1] == 2) else None)
        elif g[1] == 2 and (i + 1 >= len(c) or c[i+1] is not None): r.append((' ', 1, ' '))
        else: r.append(g)
    return r
def scritto(c): return ''.join(g[0] for g in c if g), ''.join(g[2] for g in c if g)
def paste(d, s, row, col):
    d = [celle(x) for x in d]
    for i, x in enumerate(s):
        x = celle(x); r = row + i
        if 0 <= r < len(d) and col < len(d[r]) and x: d[r] = meta(d[r][:col]) + meta(x[:len(d[r]) - col]) + meta(d[r][col + len(x):])
    return [scritto(x) for x in d]
def lista(x): return '[' + ', '.join('"' + y + '"' for y in x) + ']'
righe = ['import tui', 'var tui.Block! d := tui.Blank(0, 0)', 'var tui.Block! s := tui.Blank(0, 0)', '''proc mostra()
  for each str! x, int! i in d.lines
    ? x, "|", d.styles[i], "|"
  end
end''']; attesi = []; casi = []
for n in range(GIRI * 40):
    w = rnd.randint(0, 14); d = [testo(w) for _ in range(rnd.randint(1, 3))]; ws = rnd.randint(0, 9); s = [testo(ws) for _ in range(rnd.randint(1, 3))]
    row, col = rnd.randint(-2, 3), rnd.randint(0, 15); casi.append((d, s, row, col))
    for v, b in (('d', d), ('s', s)):
        t = [scritto(celle(x)) for x in b]; righe += [f'{v}.lines := {lista(x[0] for x in t)}', f'{v}.styles := {lista(x[1] for x in t)}']
    righe += [f'tui.Paste(d, s, {row}, {col})', 'mostra()']; attesi.append([f'{a}|{b}|' for a, b in paste(d, s, row, col)])
compila('sovra', '\n'.join(righe) + '\n')
rc, out, err = gira('sovra'); esito('Paste: the program', (0, ''), (rc, err)); out = out.split('\n'); p = 0
for c, a in zip(casi, attesi):
    if falliti > 5: break
    esito(f'Paste {c}', a, out[p:p + len(a)]); p += len(a)

# --- la disposizione contro un modello
def albero(prof):
    k = 'f' if prof == 0 or rnd.random() < .4 else rnd.choice('rc')
    x = dict(k=k, grow=rnd.random() < .4, fill=rnd.random() < .4, min=(rnd.randint(0, 9), rnd.randint(0, 3)), gap=rnd.randint(0, 2), figli=[])
    if k != 'f': x['figli'] = [albero(prof - 1) for _ in range(rnd.randint(0, 4))]
    return x
def misura(x):
    if x['k'] == 'f': x['mw'], x['mh'] = x['min']; return
    for y in x['figli']: misura(y)
    g = x['gap'] * max(0, len(x['figli']) - 1); ww = [y['mw'] for y in x['figli']]; hh = [y['mh'] for y in x['figli']]
    x['mw'], x['mh'] = (max(ww, default=0), sum(hh) + g) if x['k'] == 'r' else (sum(ww) + g, max(hh, default=0))
def disponi(x, w, h):
    x['w'], x['h'] = w, h
    if x['k'] == 'f' or not x['figli']: return
    v = x['k'] == 'r'; ff = x['figli']; resto = (h if v else w) - x['gap'] * (len(ff) - 1); m = []
    for y in ff: q = min(y['mh' if v else 'mw'], max(0, resto)); m.append(q); resto -= q
    cresce = [i for i, y in enumerate(ff) if y['grow']]
    if resto > 0 and cresce:
        for j, i in enumerate(cresce): m[i] += resto // len(cresce) + (j < resto % len(cresce))
    p = 0
    for y, q in zip(ff, m):
        t = w if v else h; tutto = y['fill'] or y['k'] != 'f'; o = t if tutto else min(t, y['mw' if v else 'mh'])
        y['pos'] = (p, 0) if v else (0, p); disponi(y, *((o, q) if v else (q, o))); p += q + x['gap']
def foglie(x, r=0, c=0):
    for y in x['figli']:
        a, b = r + y['pos'][0], c + y['pos'][1]
        if y['k'] == 'f': yield a, b, y['w'], y['h']
        else: yield from foglie(y, a, b)
righe = ['import tui', '''class F(tui.Control)
  proc Init(int! w, int! h, bool! g, bool! f)
    minWidth := w
    minHeight := h
    grow := g
    fill := f
  end
end
func tui.Rows! r(array[tui.Control]! c, bool! g, int! gap)
  result := tui.Rows(c)
  result.grow := g
  result.gap := gap
end
func tui.Columns! c(array[tui.Control]! c, bool! g, int! gap)
  result := tui.Columns(c, gap)
  result.grow := g
end
proc vedi(tui.Panel! p, int! a, int! b)
  for each tui.Control! x in p.controls
    if (x is tui.Panel)
      vedi(x, a + x.top, b + x.left)
    else
      ?? a + x.top, ",", b + x.left, ",", x.width, ",", x.height, " "
    end
  end
end
proc prova(tui.Panel! p, int! w, int! h)
  p.Measure()
  p.width := w
  p.height := h
  p.Arrange()
  vedi(p, 0, 0)
  ? p.minWidth, " ", p.minHeight
end''']; attesi = []
def fonte(x):
    b = lambda q: 'true' if q else 'false'
    if x['k'] == 'f': return f'F({x["min"][0]}, {x["min"][1]}, {b(x["grow"])}, {b(x["fill"])})'
    return f'{x["k"]}([{", ".join(map(fonte, x["figli"]))}], {b(x["grow"])}, {x["gap"]})'
while len(attesi) < GIRI * 25:
    x = albero(3); f = fonte(x)
    if x['k'] == 'f' or len(f) > 1700: continue
    w, h = rnd.randint(0, 40), rnd.randint(0, 15); misura(x); disponi(x, w, h)
    righe.append(f'prova({f}, {w}, {h})'); attesi.append((f, w, h, ''.join('%d,%d,%d,%d ' % y for y in foglie(x)) + f'{x["mw"]} {x["mh"]}'))
compila('disp', '\n'.join(righe) + '\n')
rc, out, err = gira('disp'); esito('layout: the program', (0, ''), (rc, err))
for (f, w, h, a), o in zip(attesi, out.split('\n')):
    if falliti > 9: break
    esito(f'layout {f} in {w}x{h}', a, o)

# --- Run in un terminale
compila('maschera', '''import tui
import term
import param
class Saluto(tui.Window)
  var tui.Field! nome := tui.Field(25)
  var tui.Button! ok := tui.Button("OK")
  var tui.Label! ora := tui.Label("t0")
  var int! n := 0
  var Saluto io
  proc Init()
    title := "Saluto"
    Add(tui.Columns([tui.Label("Nome"), nome]))
    Add(ok)
    Add(ora)
  end
  proc conferma() observer ok.pressed
    if param.Opt("e")
      raise("rotto")
    end
    ? "conferma: ", tui.Confirm("Ciao " + nome.text + "?")
  end
  proc passa() observer io.tick
    n := n + 1
    ora.text := "t" + Str(n)
  end
end
var Saluto! s := Saluto()
if param.Opt("t")
  s.interval := 150
  s.io := s
end
var bool! r := tui.Run(s)
? "fine ", r, " ", s.nome.text, " ", term.Opened(), iif(r, "", " " + term.Error())
''')
class ProgTui(Prog):
    def __init__(s, *arg, **k):
        global INT
        vero = INT
        open('lancia.sh', 'w').write(f'#!/bin/sh\nexec "{vero}" -c -p "{os.environ["LIB"]}" maschera {" ".join(arg)}\n'); os.chmod('lancia.sh', 0o755)
        INT = os.path.abspath('lancia.sh')
        try: Prog.__init__(s, None, opzioni=(), **k)
        finally: INT = vero
    def testo(s): return '\n'.join(''.join(c[0] for c in s.v.riga(r)).rstrip() for r in range(s.v.rig))
    def vede(s, t): return s.leggi(lambda: t in s.testo(), 10)
def cerca(p, t):
    for r in range(p.v.rig):
        x = [c[0] or '\0' for c in p.v.riga(r)]; c = ''.join(y[0] for y in x).find(t)
        if c >= 0: return r, c
    return None
p = ProgTui(col=50, rig=12); p.aperto()
esito('Run: the window', True, p.vede('[ OK ]') and p.vede('Saluto'))
r, c = cerca(p, 'Nome'); esito('Run: the cursor is in the field', (r, c + 5), (p.v.r, p.v.c))
p.premi('Adà'); esito('Run: typing', True, p.vede('Nome Adà')); esito('Run: the cursor moves', (r, c + 8), (p.v.r, p.v.c))
p.premi('\t'); a, b = cerca(p, '[ OK ]')
esito('Run: tab, the focus is reverse and the cursor hidden', True, p.leggi(lambda: 7 in p.v.riga(a)[b][1] and not p.v.modi.get('25', True), 10))
p.premi('\r'); esito('Run: a dialog over', True, p.vede('Ciao Adà?'))
esito('Run: the window below is dimmed', ('[', False), (p.v.riga(a)[b][0], 7 in p.v.riga(a)[b][1]))
y, x = cerca(p, '[ Yes ]'); p.premi(f'\x1b[<0;{x+2};{y+1}M'); esito('Run: a click on Yes', True, p.leggi(lambda: 'Ciao Adà?' not in p.testo(), 10))
p.v.col, p.v.rig = 30, 8; p.dim(30, 8); esito('Run: resize', True, p.leggi(lambda: cerca(p, 'Nome') is not None and cerca(p, 'Nome')[0] == 2, 10))
p.premi('\x1b'); esito('Run: esc', 0, p.fine()); esito('Run: the terminal is back', COMERA, p.comera())
esito('Run: the output after Close', True, 'conferma: true' in p.v.normale and 'fine true Adà false' in p.v.normale); p.via()
p = ProgTui('-t', col=40, rig=10); p.aperto(); esito('Run: tick without keys', True, p.vede('t3')); p.premi('\x1b'); p.fine(); p.via()
p = ProgTui('-t', col=40, rig=10); p.aperto(); p.premi('\t\r'); p.vede('Yes'); t = p.testo(); n = int(t[t.index('│ t') + 3:].split()[0]) if '│ t' in t else 0
esito('Run: the window below ticks too', True, p.vede(f't{n+2}')); p.premi('\x1b\x1b'); p.leggi(lambda: False, .3); p.premi('\x1b'); p.leggi(lambda: False, .3); p.premi('\x1b'); p.fine(); p.via()
p = ProgTui('-e', col=40, rig=10); p.aperto(); p.vede('OK'); p.premi('\t\r'); esito('Run: an error in an observer', 1, p.fine()); esito('Run: the terminal is back after an error', COMERA, p.comera())
esito('Run: the error', True, 'maschera:18: rotto' in p.v.normale); p.via()
r = subprocess.run([INT, *OPZ, 'maschera'], capture_output=True, text=True, stdin=subprocess.DEVNULL, start_new_session=True)
esito('Run: no terminal', (0, True), (r.returncode, r.stdout.startswith('fine false  false ') and len(r.stdout) > 25))

# change modulo-time: un time.Timer durante Run
compila('conta', '''import tui
import time
class C(tui.Window)
  var tui.Field! f := tui.Field(5)
  var tui.Label! l := tui.Label("t0")
  var int! n := 0
  var time.Timer! t := time.Timer(100)
  proc Init()
    Add(f)
    Add(l)
  end
  proc s() observer t.elapsed
    n := n + 1
    l.text := "t" + Str(n)
    if n = 3
      tui.Message("tre")
    end
  end
end
var C! c := C()
tui.Run(c)
? "campo <", c.f.text, ">"
''')
open('conta.sh', 'w').write(f'#!/bin/sh\nexec "{INT}" -c -p "{os.environ["LIB"]}" conta\n'); os.chmod('conta.sh', 0o755)
vero, INT = INT, os.path.abspath('conta.sh'); p = Prog(None, opzioni=(), col=30, rig=9); INT = vero
T = lambda: '\n'.join(''.join(c[0] for c in p.v.riga(r)) for r in range(9))
p.aperto(); esito('Timer: a dialog opened by an observer', True, p.leggi(lambda: 'tre' in T(), 10))
p.premi('\r'); esito('Timer: the window is redrawn', True, p.leggi(lambda: 't6' in T(), 10)); p.premi('\x1b')
esito('Timer: no key reaches the field', (0, True), (p.fine(), 'campo <>' in p.v.normale)); p.via()

print(f'tui_test: {passati} passed, {falliti} failed', file=sys.stderr)
sys.exit(1 if falliti else 0)
