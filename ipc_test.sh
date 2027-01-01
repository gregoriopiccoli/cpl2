#!/bin/sh
# Prova del modulo ipc (change modulo-ipc) fra piu' programmi: chiamate a vicenda, server uccisi, nomi contesi, e un
# programma Python che si collega con la chiave sbagliata, si ferma a meta' di una richiesta, non legge la risposta.
# Quello che un programma solo puo' provare sta in test/ipc_mod.cpl. Uso: make && ./ipc_test.sh
qui=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d) || exit 2
trap 'rm -rf "$tmp"' EXIT
cd "$tmp" && exec python3 - "$qui" "${1:-$qui/cpl2}" <<'FINE'
import os, signal, socket, subprocess, sys, time
QUI, INT = sys.argv[1], os.path.abspath(sys.argv[2])
REG = os.environ['CPL2_IPC_DIR'] = os.getcwd() + '/ipc'
falliti = passati = 0

def esito(nome, atteso, avuto):
    global falliti, passati
    if atteso == avuto: passati += 1
    else: falliti += 1; print(f'ipc_test: FAIL {nome}\n  expected {atteso!r}\n  got      {avuto!r}', file=sys.stderr)

def compila(nome, testo):
    open(nome + '.cpl', 'w').write(testo)
    r = subprocess.run([QUI + '/cpl2-comp', nome + '.cpl'], capture_output=True, text=True)
    if r.returncode: print(r.stderr, file=sys.stderr); sys.exit(2)

def lancia(nome): return subprocess.Popen([INT, '-c', nome], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

def fine(p):
    try: o, e = p.communicate(timeout=60)
    except subprocess.TimeoutExpired: p.kill(); o, e = p.communicate(); e += 'TIMEOUT'
    return o + e

def leggi(nome):                              # un server: porta, chiave
    try: t = open(f'{REG}/{nome}.srv').read().split('\n')
    except OSError: return None
    return (int(t[0]), t[1]) if len(t) >= 3 else None

def aspetta(*nomi):
    for _ in range(3000):
        if all(leggi(n) for n in nomi): return
        time.sleep(.01)
    raise SystemExit(f'ipc_test: {nomi} did not start')

COMUNE = 'class fondi\n  var int manca\n  proc Init(int m)\n    manca := m\n  end\nend\n'
compila('comune', COMUNE)
SERVER = '''import ipc
import comune
import time
class conto
  var int saldo := 10
  func int versa(int n)
    saldo := saldo + n
    result := saldo
  end
  proc togli(int n)
    raise(comune.fondi(n - saldo), "fondi insufficienti")
  end
  func any eco(any x)
    result := x
  end
  func int dormi(int ms)
    var int t := time.Milliseconds()
    while time.Milliseconds() - t < ms
    end
    result := ms
  end
  proc fine()
    s.Unregister()
    t.Unregister()
  end
end
class altro
  func str chi()
    result := "altro"
  end
end
var any s := ipc.Register("conto", conto())
var any t := ipc.Register("altro", altro(), group := "g")
? "servite ", ipc.Serve()
'''

# --- un server con due oggetti, e un cliente
compila('server', SERVER)
s = lancia('server'); aspetta('conto', 'altro')
compila('cliente', '''import ipc
import comune
var any c := ipc.Object("conto")
var any d := ipc.Object("altro")
? c.versa(50), " ", d.chi(), " ", ipc.Servers(), " ", ipc.Servers(group := "g")
try
  c.togli(100)
catch (comune.fondi f)
  ? "mancano ", f.manca
end
var str x := "0123456789perché"
for int i := 1 to 19
  x := x + x
end
? x.Len, " ", c.eco(x) = x
? c.eco([comune.fondi(7)])[0].manca
''')
esito('client', '60 altro [altro,conto] [altro]\nmancano 40\n8388608 true\n7\n', fine(lancia('cliente')))

# --- un tempo scaduto: la risposta in ritardo non si scambia con quella dopo
compila('tempo', '''import ipc
import time
var any c := ipc.Object("conto", timeout := 200)
var int t := time.Milliseconds()
try
  c.dormi(700)
catch (error e)
  ? e.Line(), " ", e, " ", time.Milliseconds() - t < 600
end
c := ipc.Object("conto", timeout := 200)
for int i := 1 to 10
  try
    ? c.eco(i)
    i := 10
  catch (error e)
  end
end
''')
r = fine(lancia('tempo')).split('\n')
esito('timeout', ['6 ipc: conto.dormi: timed out true', True], [r[0], r[1].isdigit()])
compila('ritardo', '''import ipc
var any c := ipc.Object("conto", timeout := 300)
try
  c.dormi(400)
catch (error e)
  ? e
end
? c.eco("la mia")
''')
esito('late answer', 'ipc: conto.dormi: timed out\nla mia\n', fine(lancia('ritardo')))

# --- un'istanza di un modulo che il server non ha caricato: errore, e il modulo non si esegue
compila('geo', '? "geo eseguito"\nclass punto\n  var int x := 1\nend\n')
compila('estraneo', '''import ipc
import geo
var any c := ipc.Object("conto")
try
  c.eco(geo.punto())
catch (error e)
  ? e
end
''')
esito('module not loaded', 'geo eseguito\neco: module geo is not loaded\n', fine(lancia('estraneo')))

# --- clienti fatti male, tutti aperti mentre un cliente vero lavora
def collega(nome='conto', chiave=None):
    porta, k = leggi(nome)
    c = socket.create_connection(('127.0.0.1', porta)); c.settimeout(20)
    if chiave is None: chiave = k
    m = ('cpl2-ipc 1\n' + chiave).encode(); c.sendall(b'%d\n' % len(m) + m)
    return c
def msg(t): t = t.encode(); return b'%d\n' % len(t) + t
VERSA = '1\nversa\n|>\n[\n+1\n]\n{}\n>|\n*--*\n'
def chiusa(c):
    try: return c.recv(100) == b''
    except ConnectionResetError: return True
c = collega(chiave='0' * 64); c.sendall(msg(VERSA)); esito('wrong key', True, chiusa(c))
porta, chiave = leggi('conto')
c = socket.create_connection(('127.0.0.1', porta)); c.settimeout(20); c.sendall(msg(VERSA)); esito('no key', True, chiusa(c))
c = socket.create_connection(('127.0.0.1', porta)); c.settimeout(20); c.sendall(b'5000\n' + b'x' * 900); esito('too long before the key', True, chiusa(c))
c = socket.create_connection(('127.0.0.1', porta)); c.settimeout(20); c.sendall(b'GET / HTTP/1.1\r\n\r\n'); esito('not ours', True, chiusa(c))
muto = socket.create_connection(('127.0.0.1', porta)); muto.settimeout(20); t0 = time.time()
meta = collega(); meta.sendall(msg(VERSA)[:20])
sordo = collega(); grande = '1\neco\n|>\n[\n"' + 'x' * 30000000 + '\n]\n{}\n>|\n*--*\n'; sordo.sendall(msg(grande))      # non legge la risposta
rotta = collega(); rotta.sendall(msg('1\nversa\nrobaccia\n')); esito('bad arguments', True, b'error' in rotta.recv(1000))
corta = collega(); corta.sendall(msg('1')); esito('bad request', True, chiusa(corta))
pezzi = collega()
for b in msg(VERSA): pezzi.sendall(bytes([b])); time.sleep(.001)
esito('byte by byte', b'1\nok\n61\n*--*\n', pezzi.recv(100).split(b'\n', 1)[1])
compila('ancora', 'import ipc\nvar any c := ipc.Object("conto")\n? c.versa(1)\n')
esito('others are served', '62\n', fine(lancia('ancora')))
esito('silent client closed after 5 s', True, chiusa(muto) and 4 < time.time() - t0 < 8)
meta.sendall(msg(VERSA)[20:]); esito('second half', True, b'ok\n63' in meta.recv(100))
sordo.close()
compila('chiudi', 'import ipc\nvar any c := ipc.Object("conto")\nc.fine()\n? "ok"\ntry\n  c.versa(1)\ncatch (error e)\n  ? e\nend\n? ipc.Servers()\n')
esito('Unregister from a call', 'ok\nipc: conto: the server is closed\n[]\n', fine(lancia('chiudi')))
r = fine(s); esito('Serve ends', True, r.startswith('servite ') and r.count('\n') == 1)
esito('files removed', ['turno'], sorted(os.listdir(REG)))

# --- due programmi che si chiamano a vicenda: a.f -> b.g -> a.h
def doppio(io, altro, comincia): return f'''import ipc
class cosa
  var any c
  func int f(int n)
    if c = nil
      c := ipc.Object("{altro}")
    end
    result := iif(n = 0, 0, 1)
    if n > 0
      result := 1 + c.f(n - 1)
    end
  end
  proc fine()
    s.Unregister()
  end
end
var any s := ipc.Register("{io}", cosa())
{comincia}
ipc.Serve()
? "finito"
'''
compila('a', doppio('a', 'b', '')); compila('b', doppio('b', 'a', ''))
a, b = lancia('a'), lancia('b'); aspetta('a', 'b')
compila('inizia', '''import ipc
var any a := ipc.Object("a")
var any b := ipc.Object("b")
? a.f(3), " ", b.f(90)
try
  a.f(1000)
catch (error e)
  ? e
end
? a.f(5)
''')
esito('calling each other', '3 90\nipc: too many nested calls\n5\n', fine(lancia('inizia')))
compila('smetti', 'import ipc\nipc.Object("a").fine()\nipc.Object("b").fine()\n')
fine(lancia('smetti')); esito('both end', ['finito\n'] * 2, [fine(a), fine(b)])

# --- molti dati nei due sensi insieme: ognuno dei due chiama l'altro, e nessuno dei due resta fermo a scrivere
def grossi(io, altro): return f'''import ipc
class cosa
  func any eco(any x)
    result := x
  end
end
var any s := ipc.Register("{io}", cosa())
var ipc.Proxy c
while c = nil
  c := ipc.Object("{altro}")
  ipc.Serve(5)
end
var str x := "0123456789"
for int i := 1 to 20
  x := x + x
end
var bool bene := true
for int i := 1 to 5
  bene := bene and c.eco(x) = x
end
? bene
ipc.Serve(1500)
'''
compila('g1', grossi('g1', 'g2')); compila('g2', grossi('g2', 'g1'))
a, b = lancia('g1'), lancia('g2'); esito('10 MB both ways', ['true\n'] * 2, [fine(a), fine(b)])

# --- il server ucciso mentre un cliente aspetta; il nome torna libero
compila('eterno', 'import ipc\nclass c\n  proc mai()\n    while true\n    end\n  end\nend\nif ipc.Register("eterno", c()) = nil\n  raise("occupato")\nend\nipc.Serve()\n')
s = lancia('eterno'); aspetta('eterno')
compila('vittima', 'import ipc\nvar any c := ipc.Object("eterno")\ntry\n  c.mai()\ncatch (error e)\n  ? e\nend\n? ipc.Servers(), ipc.Object("eterno")\n')
v = lancia('vittima'); time.sleep(.4); esito('waiting', None, v.poll()); s.send_signal(signal.SIGKILL); s.communicate()
esito('killed server', 'ipc: eterno: the server is closed\n[]nil\n', fine(v))
s = lancia('eterno'); aspetta('eterno'); s.kill(); s.communicate()
s = lancia('eterno'); time.sleep(.3); esito('name free again', None, s.poll()); s.kill(); s.communicate()

# --- change attributi-per-nome: da fuori si chiamano i metodi della classe, non LoadAttr e StoreAttr
compila('chiuso', 'import ipc\nclass c\n  var int x := 1\nend\nvar any s := ipc.Register("chiuso", c())\nipc.Serve()\n')
s = lancia('chiuso'); aspetta('chiuso')
compila('curioso', 'import ipc\nvar any c := ipc.Object("chiuso")\nproc prova(any f)\n  try\n    f("x", 2)\n  catch (error e)\n    ? e\n  end\nend\nprova(c.LoadAttr)\nprova(c.StoreAttr)\nprova(c.AttrType)\n')
esito('by name', ''.join(f"ipc: chiuso: method '{m}' not found\n" for m in ('LoadAttr', 'StoreAttr', 'AttrType')), fine(lancia('curioso')))
s.kill(); s.communicate()

# --- un server che finisce per un errore si toglie da solo
compila('errore', 'import ipc\nclass c\nend\nvar any s := ipc.Register("breve", c())\n? 1 div 0\n')
esito('error', 'errore:5: integer division by zero\n', fine(lancia('errore'))); esito('error: removed', None, leggi('breve'))

# --- lo stesso nome chiesto da 12 programmi insieme, tante volte: uno solo lo ottiene
# (chi in 300 tentativi non l'ha mai avuto continua, al massimo 30 secondi: con la macchina carica capita)
compila('gara', '''import ipc
import time
class c
end
var int vinte := 0
var int i := 0
var int t := time.Milliseconds()
while i < 300 or vinte = 0 and time.Milliseconds() - t < 30000
  i := i + 1
  var ipc.Server s := ipc.Register("conteso", c())
  if s <> nil
    vinte := vinte + 1
    if ipc.Servers().Len <> 1 or ipc.Register("conteso", c()) <> nil
      raise("due server con un nome")
    end
    s.Unregister()
  end
end
? vinte > 0
''')
gara = [lancia('gara') for _ in range(12)]
esito('race for a name', ['true\n'] * 12, [fine(p) for p in gara])

# --- molti clienti insieme sullo stesso oggetto: nessuna chiamata persa
compila('conta', 'import ipc\nclass c\n  var int n := 0\n  proc piu()\n    n := n + 1\n    if n = 4000\n      s.Unregister()\n    end\n  end\nend\nvar c k := c()\nvar any s := ipc.Register("conta", k)\n? ipc.Serve(), " ", k.n\n')
s = lancia('conta'); aspetta('conta')
compila('tanti', 'import ipc\nvar any c := ipc.Object("conta")\nfor int i := 1 to 500\n  c.piu()\nend\n')
tanti = [lancia('tanti') for _ in range(8)]
esito('many clients', [''] * 8, [fine(p) for p in tanti]); esito('all counted', '4000 4000\n', fine(s))

# --- i Proxy dimenticati si chiudono: 300 con al massimo 40 file aperti
compila('dimenticati', 'import ipc\nclass c\n  func int uno()\n    result := 1\n  end\nend\nvar any s := ipc.Register("d", c())\nvar int n := 0\nfor int i := 1 to 300\n  n := n + ipc.Object("d").uno()\nend\n? n\n')
def pochi():
    import resource
    resource.setrlimit(resource.RLIMIT_NOFILE, (40, 40))
esito('forgotten proxies', '300\n', fine(subprocess.Popen([INT, '-c', 'dimenticati'], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, preexec_fn=pochi)))

# --- change modulo-time: i timer scattano durante Serve, anche mentre qualcuno chiama
compila('battito', '''import ipc
import time
class S
  var int! n := 0
  var time.Timer! t := time.Timer(100)
  func int volte()
    result := n
  end
  proc s() observer t.elapsed
    n := n + 1
    if n = 8
      ipc.Object("battito").Unregister2()
    end
  end
  proc Unregister2()
    t.Stop()
  end
end
var S! s := S()
var ipc.Server! r := ipc.Register("battito", s)
var int! k := ipc.Serve(350)
? k, " ", s.n >= 2 and s.n <= 3
r.Unregister()
s.t.Stop()
s := S()
r := ipc.Register("battito", s)
ipc.Serve(1500)
? s.n, " ", s.t.Active()
''')
esito('timers during Serve', '0 true\n8 false\n', fine(lancia('battito')))

# --- change ipc-multithread: le chiamate nei thread del server
def servente(nome, come, coda='? "servite ", ipc.Serve()'): return f"""import ipc
import time
var int insieme := 0, massimo := 0, totale := 0 shared
class Lavoro
  func int! Dormi(int! ms)
    own insieme, massimo
      insieme := insieme + 1
      massimo := Max(massimo, insieme)
    end
    time.Sleep(ms)
    own insieme, totale
      insieme := insieme - 1
      totale := totale + 1
    end
    result := ms
  end
  func int! Massimo()
    own massimo
      result := massimo
      massimo := 0
    end
  end
  proc Mai()
    while true
    end
  end
  proc Fine()
    s.Unregister()
  end
end
const Lavoro! l := Lavoro()
const any s := ipc.Register("{nome}", l, {come})
{coda}
own totale
  ? "totale ", totale
end
"""
def chiamate(nome, corpo): return f'import ipc\nimport time\nvar any c := ipc.Object("{nome}")\nvar int! t := time.Milliseconds()\ntry\n' + corpo + '\ncatch (error e)\n  ? e\nend\n'
compila('dorme', chiamate('mt', '  ? c.Dormi(400)'))
compila('quanti', chiamate('mt', '  ? c.Massimo()'))
compila('basta', chiamate('mt', '  c.Fine()\n  ? "ok"'))
for come, limite in (('multithread := true', 6), ('threads := 2', 2), ('threads := 1', 1), ('multithread := true, threads := 3', 3)):
    compila('mt', servente('mt', come))
    s = lancia('mt'); aspetta('mt')
    clienti = [lancia('dorme') for _ in range(6)]
    esito(come + ': answers', ['400\n'] * 6, [fine(p) for p in clienti])
    esito(come + ': together', f'{limite}\n', fine(lancia('quanti')))
    esito(come + ': stopped by a method', 'ok\n', fine(lancia('basta')))
    esito(come + ': Serve ends', 'servite 8\ntotale 6\n', fine(s))

# un server occupato non ferma l'altro, ne' quello nel thread principale
compila('mt', servente('mt', 'threads := 1', """class Semplice
  func str Ciao()
    result := "ciao"
  end
end
const any s2 := ipc.Register("mt2", l, threads := 1)
var any s3 := ipc.Register("mt3", Semplice())
? "servite ", ipc.Serve(2500)
s2.Unregister()
s3.Unregister()"""))
s = lancia('mt'); aspetta('mt', 'mt2', 'mt3')
compila('lungo', chiamate('mt', '  ? c.Dormi(1500)'))
compila('altri', chiamate('mt2', '  ? c.Dormi(1), " ", ipc.Object("mt3").Ciao(), " ", time.Milliseconds() - t < 800'))
a = lancia('lungo'); time.sleep(.5)
esito('the other servers go on', '1 ciao true\n', fine(lancia('altri'))); esito('the slow one', '1500\n', fine(a))
esito('Serve(n)', 'servite 3\ntotale 2\n', fine(s))

# Serve(0) e Serve(n) aspettano le chiamate partite; fine del programma con una chiamata in corso; una in coda non parte
for coda, atteso in (('while ipc.Serve(0) = 0\n  time.Sleep(10)\nend\n? "una"', 'una\ntotale 1\n'),
                     ('? ipc.Serve(700)', '1\ntotale 1\n')):
    compila('mt', servente('mt', 'threads := 1', coda))
    s = lancia('mt'); aspetta('mt'); a = lancia('lungo')
    esito('started before the end', ['1500\n', atteso], [fine(a), fine(s)])
# la chiamata parte mentre il server aspetta la risposta di una sua chiamata, e il programma finisce prima di lei
compila('mt', servente('mt', 'threads := 1', """while ipc.Object("lento") = nil
end
ipc.Object("lento").Dormi(700)
? "arrivato in fondo\""""))
compila('lento', servente('lento', 'threads := 1'))
b = lancia('lento'); aspetta('lento'); s = lancia('mt'); aspetta('mt')
a = lancia('lungo'); esito('still running at the end', '1500\n', fine(a)); r = fine(s)
esito('end of the server', 'arrivato in fondo\ntotale 0\n', r); b.kill(); b.communicate()
compila('mt', servente('mt', 'threads := 1', '? "servite ", ipc.Serve()'))
s = lancia('mt'); aspetta('mt'); a = lancia('lungo'); time.sleep(.4); b = lancia('basta'); time.sleep(.4); c = lancia('dorme')
esito('closed while queued', ['1500\n', 'ok\n', 'ipc: mt: the server is closed\n', 'servite 2\ntotale 1\n'], [fine(a), fine(b), fine(c), fine(s)])
# un errore del principale ferma le chiamate, e i clienti lo sanno; cosi' un server ucciso
compila('mai', chiamate('mt', '  c.Mai()'))
compila('mt', servente('mt', 'threads := 2', 'class T\n  var time.Timer! t := time.Timer(600, true)\n  proc p() observer t.elapsed\n    raise("basta")\n  end\nend\nvar T! tt := T()\nipc.Serve()'))
s = lancia('mt'); aspetta('mt'); a, b = lancia('mai'), lancia('mai')
esito('error of the main program', ['ipc: mt: the server is closed\n'] * 2, [fine(a), fine(b)]); esito('its message', True, fine(s).endswith(': basta\n') and s.returncode == 1)
compila('mt', servente('mt', 'multithread := true'))
s = lancia('mt'); aspetta('mt'); a = lancia('mai'); time.sleep(.3); s.kill(); s.communicate(); esito('killed', 'ipc: mt: the server is closed\n', fine(a))
# un tempo scaduto: la chiamata prosegue, la risposta in ritardo non si scambia
compila('fretta', 'import ipc\nvar any c := ipc.Object("mt", timeout := 150)\ntry\n  c.Dormi(300)\ncatch (error e)\n  ? e\nend\n? c.Dormi(7)\n')
vecchio = leggi('mt'); s = lancia('mt')           # il file di quello ucciso c'e' ancora
while leggi('mt') in (None, vecchio): time.sleep(.01)
esito('timeout', 'ipc: mt.Dormi: timed out\n7\n', fine(lancia('fretta'))); fine(lancia('basta')); esito('both counted', 'servite 3\ntotale 2\n', fine(s))
# programmi casuali contro un modello
r = subprocess.run([sys.executable, QUI + '/ipc_thread_casuali.py', '1', os.environ.get('GIRI', '16'), os.getcwd() + '/casuali', INT], capture_output=True, text=True)
esito('random programs', 0, r.returncode)
if r.returncode: print(r.stdout[-3000:], r.stderr[-2000:], file=sys.stderr)

# --- la cartella deve essere privata
os.chmod(REG, 0o755)
compila('cartella', 'import ipc\n? ipc.Servers()\n')
esito('private directory', f'cartella:2: Servers: {REG}: the directory must be private to the user\n', fine(lancia('cartella')))

print(f'ipc_test: {passati} passed, {falliti} failed', file=sys.stderr)
sys.exit(1 if falliti else 0)
FINE
