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

# --- change tui-textarea: tasti a caso in una TextArea contro un modello che tiene il testo in una stringa sola
def svolta(riga):                             # le celle: (carattere, posizione nella riga), None la seconda meta' di uno largo
    c = []
    for i, g in enumerate(riga):
        if g == '\t': c += [(' ', i)] * (4 - len(c) % 4)
        else: c += [(g, i)] + [None] * (larghezza(g) - 1)
    return c
def colonna(riga, k): return len(svolta(riga[:k]))
def acolonna(riga, x): return max(k for k in range(len(riga) + 1) if colonna(riga, k) <= x)
class Area:
    def __init__(s, t): s.t = s.inizio = t; s.p = 0; s.a = None; s.meta = None; s.app = ''; s.fatte = 0; s.rifare = None
    def rc(s, p=None): p = s.p if p is None else p; r = s.t.count('\n', 0, p); return r, p - (s.t.rfind('\n', 0, p) + 1)
    def pos(s, r, c): rr = s.t.split('\n'); return sum(len(x) + 1 for x in rr[:r]) + c
    def scelta(s): return None if s.a is None or s.a == s.p else (min(s.a, s.p), max(s.a, s.p))
    def vai(s, p, sel):
        if not sel: s.a = None
        elif s.a is None: s.a = s.p
        s.p = p
    def cambia(s, a, b, x):
        if a != b or x: s.t = s.t[:a] + x + s.t[b:]; s.rifare = None; s.fatte += 1; s.p = a + len(x); s.a = s.meta = None
    def scrivi(s, x): a, b = s.scelta() or (s.p, s.p); s.cambia(a, b, x)
    def verticale(s, n, sel):
        rr = s.t.split('\n'); r, c = s.rc(); x = s.meta[1] if s.meta and s.meta[0] == s.p else colonna(rr[r], c)
        q = min(max(r + n, 0), len(rr) - 1); s.vai(s.pos(q, acolonna(rr[q], x)), sel); s.meta = (s.p, x)
    def tasto(s, k):
        sel = 'shift-' in k; k = k.replace('shift-', ''); r, c = s.rc(); rr = s.t.split('\n'); d = s.scelta()
        if k == 'left': s.vai(d[0] if d and not sel else max(0, s.p - 1), sel)
        elif k == 'right': s.vai(d[1] if d and not sel else min(len(s.t), s.p + 1), sel)
        elif k in ('up', 'down'): s.verticale(-1 if k == 'up' else 1, sel)
        elif k in ('pageup', 'pagedown'): s.verticale(-3 if k == 'pageup' else 3, sel)
        elif k == 'home': s.vai(s.pos(r, 0), sel)
        elif k == 'end': s.vai(s.pos(r, len(rr[r])), sel)
        elif k == 'ctrl-home': s.vai(0, sel)
        elif k == 'ctrl-end': s.vai(len(s.t), sel)
        elif k == 'ctrl-right':
            m = re.match(r'\n|[^\w🙂\n]*[\w🙂]*', s.t[s.p:]); s.vai(s.p + m.end(), sel)
        elif k == 'ctrl-left':
            m = re.match(r'\n|[^\w🙂\n]*[\w🙂]*', s.t[:s.p][::-1]); s.vai(s.p - m.end(), sel)
        elif k == 'ctrl-a': s.a = 0; s.p = len(s.t)
        elif k == 'ctrl-c': s.app = s.t[d[0]:d[1]] if d else s.app
        elif k == 'ctrl-x':
            if d: s.app = s.t[d[0]:d[1]]; s.scrivi('')
        elif k == 'ctrl-v': s.scrivi(s.app)
        elif k == 'backspace': s.scrivi('') if d else s.cambia(max(0, s.p - 1), s.p, '')
        elif k == 'delete': s.scrivi('') if d else s.cambia(s.p, min(len(s.t), s.p + 1), '')
        elif k == 'enter': s.scrivi('\n')
        else: s.scrivi(k)
MOSSE = ['left', 'right', 'up', 'down', 'home', 'end', 'pageup', 'pagedown', 'ctrl-home', 'ctrl-end', 'ctrl-left', 'ctrl-right']
SCRITTI = ['a', 'b', 'è', ' ', '日', '_', '7', '.', '-']
ALTRI = ['backspace', 'delete', 'enter', 'ctrl-a', 'ctrl-c', 'ctrl-x', 'ctrl-v']
righe = ['import tui', '''func str! testo(array[str]! r)
  result := r[0]
  for int i := 1 to r.Len - 1
    result := result + Chr(10) + r[i]
  end
end
proc vedi(tui.TextArea! t)
  t.Arrange()
  var tui.Block! b := t.Draw()
  var tuple[int, int] c := t.Cursor()
  ? t.row, " ", t.col, " ", t.modified, " ", t.tui_alto, " ", t.tui_sx, " ", c[0], " ", c[1]
  ? t.lines.Len
  for each str! x in t.lines
    ? x
  end
  ? (t.Selected()).Len
  for each str! x, int! i in b.lines
    ? x, "|", b.styles[i]
  end
end
var tui.TextArea! t := tui.TextArea()'''.replace('var tui.TextArea! t := tui.TextArea()', 'var tui.TextArea! t := tui.TextArea()\nvar bool! ok := false')]
passi = []
for n in range(GIRI * 3):
    larg, alt = rnd.randint(1, 12), 4
    t = '\n'.join(''.join(rnd.choice(['a', 'cd', 'è', ' ', '日', '\t', '🙂', '.']) for _ in range(rnd.randint(0, 9))) for _ in range(rnd.randint(1, 8)))
    m = Area(t); righe += [f't := tui.TextArea(testo({lista(t.split(chr(10)))}))', 'tui.SetClipboard("")', f't.width := {larg}', f't.height := {alt}', 't.focused := true']; storia = [f'{t!r} {larg}']; k = ''
    for _ in range(40):
        x = rnd.random()
        if x < .04:                           # annullare tutto riporta all'inizio, ripetere tutto a dopo
            fine = m.t if m.fatte else m.rifare; m.meta = None if m.fatte else m.meta; m.t, m.rifare, m.fatte, m.a = m.inizio, fine, 0, None; k = 'undo'; righe.append('while t.Undo()\nend\nt.MoveTo(0, 0)'); m.p = 0
        elif x < .08:
            if m.rifare is not None: m.t, m.fatte, m.meta = m.rifare, 1, None
            m.rifare = None; k = 'redo'; righe.append('while t.Redo()\nend\nt.MoveTo(0, 0)'); m.p = 0; m.a = None
        elif x < .12:
            r, c = rnd.randint(0, 9), rnd.randint(0, 9); k = f'moveto {r} {c}'; righe.append(f't.MoveTo({r}, {c})'); rr = m.t.split('\n'); r = min(r, len(rr) - 1); m.vai(m.pos(r, min(c, len(rr[r]))), False)
        else:
            if k not in ALTRI or rnd.random() < .4: k = rnd.choice(rnd.choice([MOSSE, ['shift-' + y if not y.startswith('ctrl-') else 'ctrl-shift-' + y[5:] for y in MOSSE], SCRITTI, SCRITTI, ALTRI]))
            righe.append(f'ok := t.Key("{k}")'); m.tasto(k)
        righe.append('vedi(t)'); storia.append(k); passi.append((list(storia), m.t, m.p, m.scelta(), m.fatte, m.rc(), larg, alt))
compila('area', '\n'.join(righe) + '\n')
rc, out, err = gira('area'); esito('TextArea: the program', (0, ''), (rc, err)); out = out.split('\n'); q = 0
for storia, t, p, sel, fatte, rc, larg, alt in passi:
    if falliti > 5 or q + 1 >= len(out): break
    r, c, mod, alto, sx, cr, cc = out[q].split(' '); n = int(out[q + 1]); alto, sx = int(alto), int(sx)
    esito(f'TextArea {storia}: text', (t, rc), ('\n'.join(out[q + 2:q + 2 + n]), (int(r), int(c)))); q += 2 + n
    esito(f'TextArea {storia}: selection', (sel[1] - sel[0] if sel else 0, fatte > 0), (int(out[q]), mod == 'true')); q += 1
    rr = t.split('\n'); esito(f'TextArea {storia}: cursor', (rc[0] - alto, colonna(rr[rc[0]], rc[1]) - sx, True, True), (int(cr), int(cc), 0 <= int(cr) < alt, 0 <= int(cc) < larg))
    attese = []
    for i in range(alto, alto + alt):
        if i >= len(rr): attese.append(' ' * larg + '|' + ' ' * larg); continue
        inizio = sum(len(x) + 1 for x in rr[:i]); cel = [y and (y[0], bool(sel and sel[0] <= inizio + y[1] < sel[1])) for y in svolta(rr[i])]
        cel.append((' ', bool(sel and sel[0] <= inizio + len(rr[i]) < sel[1]))); cel += [(' ', False)] * (sx + larg + 1)
        if cel[sx] is None: cel[sx] = (' ', cel[sx - 1][1])
        vis = cel[sx:sx + larg]
        if cel[sx + larg] is None: vis[-1] = (' ', False if sx + larg == 0 else vis[-1][1])
        vis = [y for y in vis if y]; attese.append(''.join(y[0] for y in vis) + '|' + ''.join('F' if y[1] else ' ' for y in vis))
    esito(f'TextArea {storia}: screen', attese, out[q:q + alt]); q += alt

# --- change tui-canvas: mouse e tasti a caso su un Canvas contro un modello; le linee seguite cella per cella
class Area2:
    def __init__(s, ff): s.f = ff; s.p = (0, 0); s.o = (0, 0); s.modo = ''; s.fatti = []; s.rifatti = []; s.aperte = []; s.unito = False; s.cambiato = False
    def copia(s): return [dict(x) for x in s.f]
    def salva(s): s.fatti.append(s.copia()); s.rifatti = []; s.unito = False
    def su(s, r, c):
        for strato in (0, 1):
            for x in reversed(s.f):
                if x['k'] != strato: continue
                a, b = r - x['r'], c - x['c']
                if 0 <= a < x['h'] and 0 <= b < x['w'] and (not x['k'] or a in (0, x['h'] - 1) or b in (0, x['w'] - 1)): return x
    def solo(s, x):
        for y in s.f: y['s'] = y is x
    def muovi(s): return [x for x in s.f if x['s'] or any(k['k'] and k['s'] and k is not x and x['r'] >= k['r'] and x['c'] >= k['c'] and x['r'] + x['h'] <= k['r'] + k['h'] and x['c'] + x['w'] <= k['c'] + k['w'] for k in s.f)]
    def sposta(s, chi, dr, dc):
        dr = max([dr] + [-x['r'] for x in chi]); dc = max([dc] + [-x['c'] for x in chi])
        for x in chi: x['r'] += dr; x['c'] += dc
        return dr, dc
    def tasto(s, k):
        g = k.split(' ')
        if len(g) == 3 and g[0]:
            k, r, c = g[0], int(g[1]) + s.o[0], int(g[2]) + s.o[1]
            if k.endswith('click'):
                s.p = s.da = s.q = (r, c); s.fatto = (0, 0); s.cambiato = s.unito = False; x = s.preso = s.su(r, c)
                if x is None:
                    if k == 'click': s.solo(None)
                    s.modo = 'r'
                elif k != 'click': x['s'] = not x['s']; s.modo = ''
                elif x['s']: s.modo = 'm' if x['k'] and (r, c) == (x['r'] + x['h'] - 1, x['c'] + x['w'] - 1) else 'a'
                else: s.solo(x); s.modo = 's'
            elif k == 'drag':
                d = (r - s.da[0], c - s.da[1])
                if s.modo == 'a' and d != (0, 0): s.modo = 's'
                if s.modo == 'r': s.q = (r, c)
                elif s.modo in ('s', 'm') and (s.cambiato or d != (0, 0)) and d != s.fatto:
                    if not s.cambiato: s.salva(); s.cambiato = True; s.mossi = s.muovi()
                    if s.modo == 's': f = s.sposta(s.mossi, d[0] - s.fatto[0], d[1] - s.fatto[1]); s.fatto = (s.fatto[0] + f[0], s.fatto[1] + f[1])
                    else: s.preso['w'] = max(x_min(s.preso), c - s.preso['c'] + 1); s.preso['h'] = max(3, r - s.preso['r'] + 1)
            else:
                if s.modo == 'a': s.aperte.append(s.preso['t'])
                elif s.modo == 'r' and s.q != s.da:
                    a, b = min(s.da[0], s.q[0]), min(s.da[1], s.q[1]); e, f = max(s.da[0], s.q[0]), max(s.da[1], s.q[1])
                    for x in s.f:
                        if x['r'] >= a and x['c'] >= b and x['r'] + x['h'] - 1 <= e and x['c'] + x['w'] - 1 <= f: x['s'] = True
                s.modo = ''; s.cambiato = False
            return
        frecce = {'up': (-1, 0), 'down': (1, 0), 'left': (0, -1), 'right': (0, 1)}; scelte = [x for x in s.f if x['s']]
        t = k.replace('shift-', '').replace('ctrl-', '')
        if t in frecce:
            n = 5 if 'ctrl-' in k else 1; dr, dc = (n * y for y in frecce[t])
            if not scelte: s.p = (max(0, s.p[0] + dr), max(0, s.p[1] + dc)); return
            chi = [x for x in scelte if x['k']] if 'shift-' in k else s.muovi()
            if chi:
                if not s.unito: s.salva()
                if 'shift-' in k:
                    for x in chi: x['w'] = max(x_min(x), x['w'] + dc); x['h'] = max(3, x['h'] + dr)
                else: s.sposta(chi, dr, dc)
                s.unito = True
        elif k == 'delete':
            if scelte: s.salva(); s.f = [x for x in s.f if not x['s']]
        elif k == 'ctrl-a':
            for x in s.f: x['s'] = True
        elif k in ('ctrl-u', 'ctrl-y'):
            a, b = (s.fatti, s.rifatti) if k == 'ctrl-u' else (s.rifatti, s.fatti)
            if a: b.append(s.f); s.f = a.pop(); s.modo = ''; s.unito = s.cambiato = False
        elif k == 'esc': s.solo(None) if scelte else None; s.unito = s.unito and not scelte
        elif k == 'enter':
            if scelte: s.aperte.append(scelte[0]['t'])
            else: s.solo(s.su(*s.p))
def x_min(x): return len(x['t']) + 6
righe = ['import tui', """func tui.Shape! f(str! t, int! r, int! c, int! w, int! h, bool! k)
  result := tui.Shape(t)
  result.container := k
  result.resizable := k
  result.row := r
  result.col := c
  result.width := w
  result.height := h
  result.Measure()
end
class O
  var tui.Canvas c
  proc apre(tui.Shape! shape) observer c.opened
    ?? "!", shape.text, " "
  end
end
proc vedi(tui.Canvas! c)
  c.Measure()
  c.Arrange()
  for each tui.Shape! s in c.shapes
    ?? s.text, ",", s.row, ",", s.col, ",", s.width, ",", s.height, iif(s.selected, ",1 ", ",0 ")
  end
  ? "|", c.pointRow, ",", c.pointCol, "|", c.firstRow, ",", c.firstCol
end
var tui.Canvas! c := tui.Canvas()
var O! o := O()
var bool! ok := false
"""]; storie = []
for n in range(GIRI * 3):
    ff = []
    for i in range(rnd.randint(1, 5)):
        t = 'pqrst'[i] * rnd.randint(1, 4); k = rnd.random() < .3; x = dict(t=t, r=rnd.randint(0, 12), c=rnd.randint(0, 25), w=rnd.randint(10, 20) if k else len(t) + 4, h=rnd.randint(4, 9) if k else 3, k=int(k), s=False); ff.append(x)
    righe += ['c := tui.Canvas()', 'c.width := 30', 'c.height := 12', 'o.c := c', 'c.Load([' + ', '.join(f'f("{x["t"]}", {x["r"]}, {x["c"]}, {x["w"]}, {x["h"]}, {str(bool(x["k"])).lower()})' for x in ff) + '])', 'vedi(c)']
    mosse = []
    for _ in range(25):
        z = rnd.random(); punto = lambda: f'{rnd.randint(0, 11)} {rnd.randint(0, 29)}'
        if z < .6:
            x = rnd.choice(ff); p = punto() if rnd.random() < .3 else (lambda a, b: f'{min(11, a)} {min(29, b)}')(x['r'] + rnd.choice([0, 1, x['h'] - 1]), x['c'] + rnd.choice([0, 1, x['w'] - 1]))
            mosse.append(rnd.choice(['click', 'click', 'click', 'ctrl-click']) + ' ' + p)
            for _ in range(rnd.choice([0, 0, 1, 3])): p = punto(); mosse.append('drag ' + p)
            mosse.append('release ' + p)
        else: mosse.append(rnd.choice(['up', 'down', 'left', 'right', 'ctrl-down', 'ctrl-right', 'shift-right', 'shift-up', 'delete', 'ctrl-a', 'ctrl-u', 'ctrl-u', 'ctrl-y', 'esc', 'enter']))
    for k in mosse:
        g = k.split(' '); righe.append(f'ok := c.Mouse("{g[0]}", {g[1]}, {g[2]})' if len(g) == 3 else f'ok := c.Key("{k}")'); righe.append('vedi(c)')
    storie.append((ff, mosse))
compila('tela', '\n'.join(righe) + '\n')
rc, out, err = gira('tela'); esito('Canvas: the program', (0, ''), (rc, err)); out = out.split('\n'); q = 0
def leggi_tela(r):
    a = [x[1:] for x in r.split(' ') if x.startswith('!')]; forme, punto, primo = ' '.join(x for x in r.split(' ') if not x.startswith('!')).split('|')
    return a, forme.strip(), tuple(map(int, punto.split(','))), tuple(map(int, primo.split(',')))
for ff, mosse in storie:
    if falliti > 5 or q >= len(out) - 1: break
    m = Area2([dict(x) for x in ff]); q += 1
    for i, k in enumerate(mosse):
        m.aperte = []; m.tasto(k); a, forme, punto, m.o = leggi_tela(out[q]); q += 1
        bene = esito(f'Canvas {ff} {mosse[:i + 1]}', (m.aperte, ' '.join(f'{x["t"]},{x["r"]},{x["c"]},{x["w"]},{x["h"]},{int(x["s"])}' for x in m.f), m.p), (a, forme, punto))
        if falliti > 5: break
righe = ['import tui', 'var tui.Canvas! c := tui.Canvas()', 'var tui.Shape! a := tui.Shape("a")', 'var tui.Shape! b := tui.Shape("b")']; posti = []
for n in range(GIRI * 12):                    # una linea sola: seguendo i segni da a si deve arrivare a b
    r1, c1, r2, c2 = rnd.randint(0, 9), rnd.randint(0, 20), rnd.randint(0, 9), rnd.randint(0, 20)
    if rnd.random() < .5: r1, r2 = 0, rnd.randint(3, 9)
    posti.append((r1, c1, r2, c2)); righe += ['a := tui.Shape("a")', 'b := tui.Shape("b")', f'a.row := {r1}', f'a.col := {c1}', f'b.row := {r2}', f'b.col := {c2}', 'c.Load([a, b, tui.Link(a, b)])', '? c.Text(), "="']
compila('linee', '\n'.join(righe) + '\n'); rc, out, err = gira('linee'); esito('Link: the program', (0, ''), (rc, err))
LATI = {g: i for i, g in enumerate(' ╵╶└╷│┌├╴┘─┴┐┤┬┼')}; VERSI = {1: (-1, 0, 4), 2: (0, 1, 8), 4: (1, 0, 1), 8: (0, -1, 2)}
for (r1, c1, r2, c2), dis in zip(posti, out.split('=\n')):
    r0, c0 = min(r1, r2), min(c1, c2); dis = [list(x.ljust(40)) for x in dis.split('\n')] + [list(' ' * 40)] * 2
    dentro = lambda r, c, a, b: a - r0 <= r < a - r0 + 3 and b - c0 <= c < b - c0 + 5
    libero = max(r2 - r1 - 3, r1 - r2 - 3) > 0 or max(c2 - c1 - 5, c1 - c2 - 5) > 0; arrivi = set()
    for a in range(3):
        for b in range(5):
            for v, (dr, dc, opp) in VERSI.items():
                r, c, lato = r1 - r0 + a + dr, c1 - c0 + b + dc, opp; passi = 0
                if dentro(r, c, r1, c1): continue
                while passi < 99 and 0 <= r < len(dis) and 0 <= c < 40:
                    if dentro(r, c, r2, c2): arrivi.add('b' if passi else 'tocca'); break
                    g = LATI.get(dis[r][c], 0)
                    if not g & lato or dentro(r, c, r1, c1): break
                    u = g - lato
                    if u not in VERSI: arrivi.add('rotta'); break
                    r, c, lato, passi = r + VERSI[u][0], c + VERSI[u][1], VERSI[u][2], passi + 1
    esito(f'Link {(r1, c1, r2, c2)}\n' + '\n'.join(''.join(x) for x in dis), libero, 'b' in arrivi)
    if falliti > 8: break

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

# --- change tui-menu: docs/commander con tui.cpl su file veri
import shutil, stat, tempfile
F = {n: f'\x1b[{c}~' for n, c in ((3, 13), (4, 14), (5, 15), (6, 17), (7, 18), (8, 19), (9, 20), (10, 21))}
shutil.copy(os.path.dirname(os.environ['LIB']) + '/docs/commander con tui.cpl', 'comm.cpl')
r = subprocess.run([COMP, 'comm.cpl'], capture_output=True, text=True); esito('commander compiles', '', r.stderr)
def mondo():                                  # a e b, i due pannelli, e quello che nessuno deve toccare
    subprocess.run(['chmod', '-R', 'u+rwx', 'w'], capture_output=True); shutil.rmtree('w', ignore_errors=True)
    for d in ('w/a/sub/deep', 'w/a/vuota', 'w/b', 'w/fuori'): os.makedirs(d)
    for n, x in (('a/uno.txt', 'uno'), ('a/due.dat', 'duedue'), ('a/sub/x', 'x'), ('a/sub/deep/y', 'y'), ('a/.nasc', ''), ('fuori/prezioso', '!'), ('b/uno.txt', 'vecchio')):
        open('w/' + n, 'w').write(x)
    os.symlink('../../fuori', 'w/a/sub/legame'); os.symlink('manca', 'w/a/rotto')
    os.makedirs(b'w/a/sub/mal\xff'); open(b'w/a/sub/mal\xff/z', 'w').write('z')
def albero(d): return sorted(os.fsencode(os.path.join(a, x))[len(d) + 1:].decode('latin1') for a, b, c in os.walk(d) for x in b + c)
class Perso(Exception): pass
class Comm(ProgTui):
    def __init__(s, a='w/a', b='w/b'):
        global INT
        open('comm.sh', 'w').write(f'#!/bin/sh\nEDITOR="${{ED:-true}}" exec "{INT}" -c -p "{os.environ["LIB"]}" comm {a} {b}\n'); os.chmod('comm.sh', 0o755)
        vero, INT = INT, os.path.abspath('comm.sh')
        try: Prog.__init__(s, None, opzioni=(), col=120, rig=26)
        finally: INT = vero
        s.k('', 'F10 Esci')
    def k(s, tasti, *attesi, no=None):        # preme, e aspetta che si veda tutto (e no non si veda piu')
        if tasti: s.premi(tasti)
        ok = s.leggi(lambda: all(x in s.testo() for x in attesi) and (no is None or no not in s.testo()), 8)
        if not ok:                            # perso il passo non si preme piu' niente: i tasti dopo cancellerebbero altro
            esito(f'{type(s).__name__}: {tasti[-40:]!r} {attesi} not {no}', '', s.testo()); s.via(); raise Perso
        if tasti == '\x1b': s.leggi(lambda: False, .15)            # un tasto subito dopo esc sarebbe alt-
    def basta(s): s.k(F[10], 'Esco dal'); s.premi('\r'); esito('commander: end', (0, COMERA), (s.fine(), s.comera())); s.via()
PEZZI = ['sub', 'sub/deep', 'sub/deep/y', 'sub/mal\xff', 'sub/mal\xff/z', 'sub/x']
RESTA = ['.nasc', 'due.dat', 'rotto', 'uno.txt', 'vuota']

def prova0():
    mondo(); p = Comm()
    p.k('s', ' sub '); p.k(F[8], 'Cancello sub'); p.k('\r', no='Cancello'); p.k('', no='│ sub')
    esito('commander: delete a folder', (RESTA, ['prezioso']), (albero('w/a'), os.listdir('w/fuori')))
    p.k('r', 'rotto'); p.k(F[8], 'Cancello rotto'); p.k('\r', no='@rotto'); p.k('u'); p.k(F[8], 'Cancello uno.txt'); p.k('\x1b', no='Cancello')
    esito('commander: delete a link; esc', ['.nasc', 'due.dat', 'uno.txt', 'vuota'], albero('w/a'))
    p.k(F[7], 'Nome della cartella'); p.k('città\r', '/città'); esito('commander: new folder', True, os.path.isdir('w/a/città'))
    p.k(F[7], 'Nome della cartella'); p.k('città\r', 'Errore'); p.k('\r', no='Errore')
    p.basta()
def prova1():
    mondo(); p = Comm()
    p.k('s'); p.k(F[5], 'Copia sub in:'); p.k('\r', 'collegamento'); p.k('\t\r', no='collegamento')
    esito('commander: copy a folder', PEZZI + ['uno.txt'], albero('w/b'))
    open('w/b/sub/x', 'w').write('altro')         # di nuovo: tutto c'e' gia'
    p.k(F[5], 'Copia sub in:'); p.k('\r', 'sostituisco'); p.k('\t\t\t\r', 'collegamento'); p.k('\t\r', no='collegamento')
    esito('commander: no to all', 'altro', open('w/b/sub/x').read())
    p.k(F[5], 'Copia sub in:'); p.k('\r', 'sostituisco'); p.k('\t\r', 'collegamento'); p.k('\t\r', no='collegamento')
    esito('commander: yes to all', 'x', open('w/b/sub/x').read())
    p.k(F[5], 'in:'); p.k('\x7f' * 200 + 'sub/deep\r', 'dentro se stessa'); p.k('\r', no='stessa')
    p.k(F[5], 'in:'); p.k('\x7f' * 200 + 'manca/\r', 'non c\'è'); p.k('\r', no='Errore')
    p.k('u'); p.k(F[5], 'Copia uno.txt'); p.k('\x7f' * 200 + 'tre.txt\r', '│  tre.txt', no='in:'); p.k(F[5], 'Copia uno.txt'); p.k('\x7f' * 200 + 'uno.txt\r', 'lo stesso file'); p.k('\x1b', no='stesso')
    esito('commander: copy with a new name', ('uno', 'uno'), (open('w/a/tre.txt').read(), open('w/a/uno.txt').read()))
    p.basta()
def prova2():
    mondo(); os.makedirs('w/b/sub'); open('w/b/sub/x', 'w').write('altro'); p = Comm()
    p.k('s'); p.k(F[6], 'Sposta sub in:'); p.k('\r', 'sostituisco'); p.k('\t\t\r', no='sostituisco'); p.k('', no='da fare')
    esito('commander: move into an existing folder', (['.nasc', 'due.dat', 'rotto', 'sub', 'sub/x', 'uno.txt', 'vuota'], sorted(PEZZI + ['sub/legame', 'uno.txt']), 'altro'), (albero('w/a'), albero('w/b'), open('w/b/sub/x').read()))
    p.k('v'); p.k(F[6], 'Sposta vuota in:'); p.k('\x7f' * 200 + 'piena\r', '/piena'); esito('commander: rename', True, os.path.isdir('w/a/piena'))
    p.basta()
def prova3():
    altro = tempfile.mkdtemp(dir='/dev/shm') if os.path.isdir('/dev/shm') else None
    if altro and os.stat(altro).st_dev != os.stat('.').st_dev:
        mondo(); os.remove('w/a/sub/legame'); p = Comm('w/a', altro)
        p.k('s'); p.k(F[6], 'Sposta sub in:'); p.k('\r', no='Sposta sub in:'); p.k('', no='da fare')
        esito('commander: move to another disk', (RESTA, PEZZI), (albero('w/a'), albero(altro))); p.basta()
    if altro: shutil.rmtree(altro)
def prova4():
    mondo(); p = Comm()
    p.k(' ' , '..'); p.k('\x1b[H\x1b[B  ', 'Segnati: 2 elementi'); p.k('-', no='Segnati'); p.k('+', 'Segna i file'); p.k('.dat\r', 'Segnati: 1 elemento,'); p.k('*', 'Segnati: 4'); p.k('-', no='Segnati')
    p.k('\x1b.', '.nasc'); p.k(F[9], 'Sposta o rinomina'); p.k('\x1b[C\x1b[C', '√ Per nome'); p.k('\x1b[B\x1b[B\r', no='√')
    righe = [r[5:19].strip() for r in p.testo().split('\n') if r.startswith('│ │')]
    esito('commander: by size, hidden files', ['..', 'sub', 'vuota', 'due.dat', 'uno.txt', '.nasc', 'rotto'], [x for x in righe if x])
    p.k('u'); p.k('\r', '┌─ uno.txt'); p.k('q', no='┌─ uno.txt'); p.k('s'); p.k('\r', 'legame', 'illeggibile'); p.k('\x7f', 'vuota')
    p.k('\x07', 'Cartella:'); p.k('\x7f' * 200 + 'manca\r', "non c'è"); p.k('\r', no='Errore'); p.k('\x07', 'Cartella:'); p.k('\x7f' * 200 + 'sub/deep\r', 'sub/deep/')
    os.rename('w/a/sub', 'w/a/via'); p.k('\x12', '/via'); os.rename('w/a/via', 'w/a/sub')          # la cartella mostrata non c'e' piu': si sale
    p.k('u'); p.v.celle = {}; p.k(F[4], 'F10 Esci', 'due.dat')      # si aspetta lo schermo nuovo, non quello di prima
    p.k('\x1b[<0;6;2M\x1b[<0;6;2m', 'Sposta o rinomina'); p.k('\x1b[<0;100;20M\x1b[<0;100;20m', no='Sposta o rinomina')
    p.basta()
def prova5():
    if os.getuid():                               # permessi: si dice, e si va avanti
        mondo(); os.chmod('w/a/sub/deep', 0); os.chmod('w/b', 0o555); p = Comm()
        p.k('s'); p.k(F[5], 'Copia sub'); p.k('\r', 'Errore', 'enied'); p.k('\t\t\r', no='Errore'); esito('commander: read only folder', ['uno.txt'], albero('w/b'))
        p.k(F[8], 'Cancello sub'); p.k('\r', 'Errore', 'enied'); p.k('\t\t\r', no='Errore'); p.k('\r'); p.k('d'); p.k('\r', 'Errore'); p.k('\r', no='Errore'); p.basta()
        os.chmod('w/b', 0o755); os.chmod('w/a/sub/deep', 0o755)
    mondo(); p = Comm(); p.k(F[8].replace('19', '15'), 'F10 Esci'); p.basta()
for f in (prova0, prova1, prova2, prova3, prova4, prova5):
    try: f()
    except Perso: pass

# --- change tui-textarea: docs/editor con tui.cpl su file veri
shutil.copy(os.path.dirname(os.environ['LIB']) + '/docs/editor con tui.cpl', 'edit.cpl')
r = subprocess.run([COMP, 'edit.cpl'], capture_output=True, text=True); esito('editor compiles', '', r.stderr)
class Edit(Comm):
    def __init__(s, *nomi, prima=''):
        global INT
        open('edit.sh', 'w').write(f'#!/bin/sh\n{prima}\nexec "{INT}" -c -p "{os.environ["LIB"]}" edit {" ".join(nomi)}\n'); os.chmod('edit.sh', 0o755)
        vero, INT = INT, os.path.abspath('edit.sh')
        try: Prog.__init__(s, None, opzioni=(), col=90, rig=20)
        finally: INT = vero
        s.k('', 'Ctrl-Q esce')
    def basta(s): s.premi('\x11'); esito('editor: end', (0, COMERA), (s.fine(), s.comera())); s.via()
def byte(n): return open(n, 'rb').read()
def edit0():
    p = Edit('nuovo.txt'); p.k('uno\rdue è\r\ttre', 'nuovo.txt *', 'Riga 3 di 3, colonna 8'); p.k('\x13', no='nuovo.txt *')
    esito('editor: a new file', 'uno\ndue è\n    tre'.encode(), byte('nuovo.txt'))
    p.k('\x1b[1;2A\x18', 'Riga 2 di 2'); p.k('\x15', 'Riga 2 di 3, colonna 6', no='*'); p.k('\x01\x03\x1b[1;5F\x16', 'Riga 5 di 5'); p.k('\x13', no='*')
    esito('editor: ctrl-c copies, ctrl-v pastes', 'uno\ndue è\n    treuno\ndue è\n    tre'.encode(), byte('nuovo.txt'))
    p.k('\x06', 'Testo da cercare'); p.k('due\r', 'Riga 2 di 5, colonna 4'); p.k('\x1bOR', 'Riga 4 di 5, colonna 4')
    p.k('\x12', 'Testo da sostituire'); p.k('\r', 'Al posto di due'); p.k('2\r', '2 sostituzioni'); p.k('\r', '2 è', no='due'); p.k('\x07', 'Numero'); p.k('1\r', 'Riga 1 di')
    p.k('\x11', 'Lo salvo?'); p.k('\x1b', no='Lo salvo?'); p.k('\x11', 'Lo salvo?'); p.premi('\r')
    esito('editor: save and exit', (0, COMERA), (p.fine(), p.comera())); p.via(); esito('editor: replaced', 'uno\n2 è\n    treuno\n2 è\n    tre'.encode(), byte('nuovo.txt'))
def edit1():                                  # il file resta uguale, byte per byte, a parte la modifica
    for n, x in enumerate((b'a\r\nb\r\n', b'\tx\n\n\n', b'', b'\xef\xbb\xbfa\nb', '日本\n'.encode() * 50)):
        open('f.txt', 'wb').write(x); p = Edit('f.txt'); p.k('Z\x13', 'colonna 2', no='*'); p.basta(); esito(f'editor: file {n}', b'Z' + x, byte('f.txt'))
    open('f.txt', 'wb').write(b'a\r\nb\nc'); p = Edit(); p.k('\x0f', 'Nome del file'); p.k('f.txt\r', 'mescola'); p.k('\r', 'CRLF', no='mescola'); p.k('Z\x13', no='*'); p.basta()
    esito('editor: mixed line ends', b'Za\r\nb\r\nc', byte('f.txt'))
    open('f.txt', 'wb').write(b'a\xff\nb'); p = Edit(); p.k('ciao\x0f', 'Lo salvo?'); p.k('\t\r', 'Nome del file'); p.k('f.txt\r', 'non è un testo UTF-8'); p.k('\r', 'ciao', 'senza nome *', no='UTF-8')
    p.k('\x0f', 'Lo salvo?'); p.k('\x1b', no='Lo salvo?'); p.k('\x1bOQ', 'Nome del file'); p.k('f.txt\r', "c'è già"); p.k('\t\r', no='già'); esito('editor: not replaced', b'a\xff\nb', byte('f.txt'))
    p.k('\x11', 'Lo salvo?'); p.premi('\t\r'); esito('editor: exit without saving', 0, p.fine()); p.via()
def edit2():
    open('f.txt', 'w').write('uno'); p = Edit('f.txt'); time.sleep(.05); open('f.txt', 'w').write('altro'); os.utime('f.txt', (1e9, 1e9))
    p.k('Z\x13', 'cambiato sul disco'); p.k('\t\r', 'f.txt *', no='disco'); esito('editor: changed on disk', b'altro', byte('f.txt'))
    p.k('\x13', 'cambiato sul disco'); p.k('\r', no='*'); esito('editor: replaced on request', b'Zuno', byte('f.txt'))
    if os.getuid():
        os.chmod('f.txt', 0o444); p.k('Y\x13', 'Errore', 'enied'); p.k('\r', 'f.txt *', no='Errore'); p.k('\x15', no='*'); os.chmod('f.txt', 0o644)
    p.k('\x1b[20~', 'Salva con nome'); p.k('\x1b[C', 'Annulla  '); p.k('\x1b', no='Taglia'); p.k('\x1b[<0;4;4M\x1b[<32;5;4M\x1b[<0;5;4m\x7f', 'Riga 1 di 1', '*'); p.k('\x15', 'Zuno', no='*')
    p.basta(); r = subprocess.run([INT, *OPZ, 'edit'], capture_output=True, text=True, stdin=subprocess.DEVNULL, start_new_session=True)
    esito('editor: no terminal', (0, True), (r.returncode, r.stdout.startswith('Serve un terminale: ')))
    p = Edit(prima="trap '' XFSZ; ulimit -f 1"); p.k('ciao\x13', 'Nome del file'); p.k('/dev/null\r', 'non è un file normale'); p.k('\r', no='Errore')
    p.k('\x01\x18' + 'x' * 60); p.k('', 'colonna 61'); p.k('\x01\x03\x1b[F' + '\x16' * 30, 'colonna 1861')     # disco pieno: niente si perde
    p.k('\x13', 'Nome del file'); p.k('g.txt\r', 'non è stato scritto tutto'); p.k('\r', 'senza nome *', 'colonna 1861', no='Errore'); p.k('\x11', 'Lo salvo?'); p.premi('\t\r'); p.fine(); p.via()
for f in (edit0, edit1, edit2):
    try: f()
    except Perso: pass

# --- change tui-canvas: docs/casi uso con tui.cpl su file veri
shutil.copy(os.path.dirname(os.environ['LIB']) + '/docs/casi uso con tui.cpl', 'casi.cpl')
r = subprocess.run([COMP, 'casi.cpl'], capture_output=True, text=True); esito('use cases compile', '', r.stderr)
class Casi(Comm):
    def __init__(s, *nomi):
        global INT
        open('casi.sh', 'w').write(f'#!/bin/sh\nexec "{INT}" -c -p "{os.environ["LIB"]}" casi {" ".join(nomi)}\n'); os.chmod('casi.sh', 0o755)
        vero, INT = INT, os.path.abspath('casi.sh')
        try: Prog.__init__(s, None, opzioni=(), col=110, rig=30)
        finally: INT = vero
        s.k('', 'F9 menu')
    def topo(s, cosa, r, c, su=False): s.premi(f'\x1b[<{cosa};{c + 1};{r + 1}{"m" if su else "M"}')
    def clic(s, r, c, *attesi, no=None): s.topo(0, r, c); s.topo(0, r, c, True); s.k('', *attesi, no=no)
    def tira(s, r, c, r2, c2, *attesi): s.topo(0, r, c); s.topo(32, r2, c2); s.topo(0, r2, c2, True); s.k('', *attesi)
def casi0():
    p = Casi('d.casi'); p.clic(3, 40); p.k('s', '┌─ Sistema'); p.k('Negozio\x13', '┌─ Negozio', '1 scelta')
    p.clic(8, 4, 'a attore'); p.k('a', '┌─ Attore'); p.k('Cliente\t\r', 'Cliente', '/|\\', 'd.casi *')
    p.clic(5, 50, 'a attore'); p.k('c', "┌─ Caso d'uso"); p.k('Compra\x13', '( Compra )'); p.clic(12, 50, 'a attore'); p.k('c', "┌─ Caso d'uso"); p.k('Paga\x13', '( Paga )')
    a, b = cerca(p, 'Compra'), cerca(p, 'Paga'); o = cerca(p, 'Cliente')
    p.k('l', 'Collegamento (associazione)'); p.clic(o[0], o[1]); p.clic(*a, 'a attore'); p.k('', '─( Compra )')
    p.k('i', 'Collegamento (include)'); p.tira(*a, *b, 'a attore', '«include»')
    p.clic(*b, '1 scelta'); p.clic(*b, 'Proprietà', 'Cancella la forma'); p.k('Paga ora\x13', '( Paga ora )', no='Proprietà'); p.tira(*b, b[0] + 1, b[1] + 6); esito('use cases: dragged', True, p.leggi(lambda: cerca(p, 'Paga ora') == (b[0] + 1, b[1] + 6), 8))
    l = cerca(p, '«include»'); p.k('\x1b', 'a attore'); p.clic(*l, '1 scelta'); p.clic(*l, 'Inverti il verso'); p.k('\t\x1b[B\x13', '«extend»', no='Proprietà')
    p.k('\x13', no='d.casi *'); prima = p.testo(); p.k('\x14', 'Nome del file'); p.k('\r', no='Nome del file'); p.k('\x1b[21~'); p.premi('\x11'); esito('use cases: end', (0, COMERA), (p.fine(), p.comera())); p.via()
    t = open('d.txt').read(); esito('use cases: text', True, all(x in t for x in ('┌─ Negozio', '( Compra )', '( Paga ora )', '«extend»', '/|\\')))
    p = Casi('d.casi'); corpo = lambda x: x.split('\n')[2:-2]
    p.k('', '«extend»'); esito('use cases: the same after reading', [x.replace('F', ' ') for x in corpo(prima)], corpo(p.testo()))
    a = cerca(p, 'Compra'); p.clic(*a, '1 scelta'); p.k('\x1b[3~', 'd.casi *', no='Compra'); p.k('', no='«extend»'); p.k('\x15', '«extend»', 'Compra', no='d.casi *'); p.k('\x01', '6 scelte'); p.k('\x1b', 'a attore'); p.premi('\x11'); esito('use cases: exit', (0, COMERA), (p.fine(), p.comera())); p.via()
def casi1():
    open('no.txt', 'w').write('ciao\n'); p = Casi('altro.casi'); p.k('\x0f', 'Nome del file'); p.k('\x7f' * 20 + 'no.txt\r', 'non è un diagramma'); p.k('\r', 'altro.casi', no='Errore')
    p.k('n', '┌─ Nota'); p.k('\x1b', no='┌─ Nota'); p.k('n', '┌─ Nota'); p.k('uno\rdue\x13', '│ due │'); p.k('\x11', 'Lo salvo?'); p.premi('\t\r'); esito('use cases: exit without saving', (0, False), (p.fine(), os.path.exists('altro.casi'))); p.via()
for f in (casi0, casi1):
    try: f()
    except Perso: pass

# --- docs/progetti: l'albero delle attivita' e il Gantt, su file veri
shutil.copytree(os.path.dirname(os.environ['LIB']) + '/docs/progetti', 'progetti', ignore=shutil.ignore_patterns('*.pcd'))
r = subprocess.run([COMP] + [os.path.join('progetti', x) for x in sorted(os.listdir('progetti')) if x.endswith('.cpl')], capture_output=True, text=True); esito('projects compile', '', r.stderr)
class Progetti(Casi):
    def __init__(s, *nomi, primo='F9 menu'):
        global INT
        open('progetti.sh', 'w').write(f'#!/bin/sh\nexec "{INT}" -c -p "{os.environ["LIB"]}" progetti/progetti {" ".join(nomi)}\n'); os.chmod('progetti.sh', 0o755)
        vero, INT = INT, os.path.abspath('progetti.sh')
        try: Prog.__init__(s, None, opzioni=(), col=120, rig=20)
        finally: INT = vero
        s.k('', primo)
    def riga(s, t): return next((x for x in s.testo().split('\n') if t in x), '')
    def barra(s, t):                          # riga, prima e ultima colonna della barra
        r = cerca(s, t)[0]; x = s.testo().split('\n')[r]; c = [i for i, y in enumerate(x) if y in '█▒']; return r, c[0], c[-1]
def prog0():
    p = Progetti('s.prog'); p.k('p', 'Nome del progetto'); p.k('\x7f' * 10 + 'Sito\r', 'Comincia il'); p.k('\x7f' * 12 + '4/1/2027\r', 'Sito', 's.prog *', no='Comincia')
    p.k('n', '┌─ Nuova attività'); p.k('Analisi\r', '1 Analisi', no='┌─ Nuova'); p.k('d', '┌─ Nuova attività'); p.k('Interviste\t\x7f3\r', '1.1 Interviste', 'mer 06/01/2027', no='┌─ Nuova')
    p.k('n', '┌─ Nuova attività'); p.k('Requisiti\t\t\t9.9', 'non c\'è un\'attività 9.9'); p.k('\x7f\x7f\x7f1.1\r', '1.2 Requisiti', 'gio 07/01/2027 - mer 13/01/2027', no='┌─ Nuova')
    p.k('', '┐'); p.k('++', '- ven 15/01/2027'); p.k('-', '- gio 14/01/2027'); p.k('\x1b[1;2D', '1.2: gio 07/01/2027'); p.k('\x1b[1;2C', '1.2: ven 08/01/2027'); p.k('\x15', '1.2: gio 07/01/2027')
    p.k('<', '2 Requisiti', no='1.2 Req'); p.k('>', '1.2 Requisiti'); r, a, b = p.barra('1.2 Requisiti')
    p.tira(r, a, r, a + 4, '1.2: lun 11/01/2027'); r, a, b = p.barra('1.2 Requisiti'); p.tira(r, b, r, b + 7, '- lun 25/01/2027'); r, a, b = p.barra('1.2 Requisiti')
    p.clic(r, a + 1, '┌─ 1.2 Requisiti'); p.k('\x1b', no='┌─ 1.2'); o = cerca(p, '1.1 Interviste'); p.clic(o[0], o[1], '1.1: lun 04'); o = cerca(p, '▾ 1'); p.clic(o[0], o[1], '▸ 1 Analisi', no='1.1 Interviste'); p.clic(o[0], o[1], '▾ 1 Analisi', '1.1 Interviste')
    p.k('\t'); p.k('3', '2027'); p.k('1', '04 05 06'); p.k('2', '11     18'); p.k('\x13', no='s.prog *'); prima = p.testo()
    p.k('\x1b[A\x1b[A\x1b[3~', 'Cancello Analisi'); p.k('\r', 'n aggiunge', no='Analisi'); p.k('\x15', '1.2 Requisiti', no='s.prog *'); p.premi('\x11'); esito('projects: end', (0, COMERA), (p.fine(), p.comera())); p.via()
    p = Progetti('s.prog'); esito('projects: the same after reading', [x[:48] for x in prima.split('\n')[2:8]], [x[:48] for x in p.testo().split('\n')[2:8]])
    p.k('n', '┌─ Nuova'); p.k('Altra\r', 'Altra', 's.prog *', no='┌─ Nuova'); p.k('\x11', 'Lo salvo?'); p.premi('\t\r'); esito('projects: exit without saving', (0, False), (p.fine(), 'Altra' in open('s.prog').read())); p.via()
def prog1():
    p = Progetti('no.txt', primo='non è un progetto'); p.k('\r', 'senza nome', no='non è un'); p.premi('\x11'); esito('projects: bad file', 0, p.fine()); p.via()
for f in (prog0, prog1):
    try: f()
    except Perso: pass

print(f'tui_test: {passati} passed, {falliti} failed', file=sys.stderr)
sys.exit(1 if falliti else 0)
