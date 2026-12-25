#!/bin/sh
# Prova del modulo socket (change modulo-socket) fra due programmi: cpl2 con cpl2, e cpl2 con un programma Python che
# spedisce messaggi a pezzi, attaccati, tagliati a meta', che non legge, che non risponde. Le porte le sceglie il sistema.
# Quello che un programma solo puo' provare sta in test/socket_mod.cpl. Uso: make && ./socket_test.sh
qui=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d) || exit 2
trap 'rm -rf "$tmp"' EXIT
cd "$tmp" && exec python3 - "$qui" <<'FINE'
import os, socket, struct, subprocess, sys, threading, time
QUI = sys.argv[1]
INT = QUI + '/interpreter'
falliti = passati = 0

def esito(nome, atteso, avuto):
    global falliti, passati
    if atteso == avuto: passati += 1
    else: falliti += 1; print(f'socket_test: FAIL {nome}\n  expected {atteso!r}\n  got      {avuto!r}', file=sys.stderr)

def compila(nome, testo):
    open(nome + '.cpl', 'w').write('import socket\n' + testo)
    r = subprocess.run([QUI + '/compiler', nome + '.cpl'], capture_output=True, text=True)
    if r.returncode: print(r.stderr, file=sys.stderr); sys.exit(2)

def lancia(nome, prima=None):
    return subprocess.Popen([INT, '-c', nome], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, preexec_fn=prima)

def fine(p):
    try: o, e = p.communicate(timeout=30)
    except subprocess.TimeoutExpired: p.kill(); o, e = p.communicate(); e += 'TIMEOUT'
    return o + e

def porta(nome):                              # il file dove un server cpl2 scrive la sua porta
    for _ in range(1000):
        try:
            t = open(nome).read()
            if t.endswith('\n'): return int(t)
        except OSError: pass
        time.sleep(.01)
    raise SystemExit('socket_test: the server did not start')

ANNUNCIA = '''import file
proc annuncia(str! dove, int! p)
  var file.File f := file.File()
  f.Open(dove, "w")
  f.WriteLine(Str(p))
  f.Close()
end
'''

# --- due programmi cpl2: un server che risponde a tre clienti, uno alla volta
compila('server', ANNUNCIA + '''var socket.Socket! s := socket.Socket()
if not s.Bind(0) or not s.Listen(5)
  raise(s.Error)
end
annuncia("porta", s.Port)
for int i := 1 to 3
  var socket.Socket! c := s.Accept()
  var str m := c.Recv()
  while m <> nil
    c.Send(m.Upper())
    m := c.Recv()
  end
  ? "cliente ", i, " [", c.Error, "]"
  c.Close()
end
''')
s = lancia('server'); p = porta('porta')
compila('cliente', f'''var socket.Socket! c := socket.Socket()
if not c.Connect("localhost", {p})
  raise(c.Error)
end
var str! lungo := "perché "
for int i := 1 to 18
  lungo := lungo + lungo
end
c.Send("ciao")
c.Send(lungo)
? c.Recv(), " ", c.Recv() = lungo.Upper(), " ", lungo.Len
c.Close()
''')
clienti = [lancia('cliente') for _ in range(3)]
for k, c in enumerate(clienti): esito(f'client {k}', 'CIAO true 1835008\n', fine(c))
esito('server', 'cliente 1 []\ncliente 2 []\ncliente 3 []\n', fine(s))

# --- cpl2 chiama un programma Python che si comporta come f
def con(nome, testo, f, atteso, prima=None):
    a = socket.socket(); a.bind(('127.0.0.1', 0)); a.listen(5); a.settimeout(20)
    errori = []
    def corpo():
        try:
            c, _ = a.accept()
            c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1); c.settimeout(20)
            f(c); c.close()
        except Exception as e: errori.append(repr(e))
    t = threading.Thread(target=corpo); t.start()
    compila(nome, f'''var socket.Socket! c := socket.Socket()
if not c.Connect("127.0.0.1", {a.getsockname()[1]})
  raise(c.Error)
end
''' + testo)
    avuto = fine(lancia(nome, prima)); t.join(); a.close()
    esito(nome, atteso, avuto + ''.join(errori))

def pezzi(c):
    for b in 'però\0'.encode(): c.sendall(bytes([b])); time.sleep(.005)
    c.sendall(b'due\0tre\0\0qua'); time.sleep(.02); c.sendall(b'ttro\0mezzo')
con('pezzi', 'for int i := 1 to 7\n  ? c.Recv(), "|", c.Error\nend\n', pezzi,
    'però|\ndue|\ntre|\n|\nquattro|\nnil|the connection was closed in the middle of a message\nnil|\n')

def righe(c):
    c.sendall(b'a\r'); time.sleep(.02); c.sendall(b'\nb\n\nsenza fine')
con('righe', 'for int i := 1 to 5\n  ? c.ReadLine(), "|"\nend\n', righe, 'a|\nb|\n|\nsenza fine|\nnil|\n')

def tutto(c): c.sendall(b'x' * 100); time.sleep(.02); c.sendall(b'y' * 300000)
con('tutto', 'var str! a := c.Read(150)\n? a.Len, " ", a.At("y")\n? c.ReadAll().Len, " ", c.ReadAll()\n', tutto, '150 100\n299950 nil\n')

def riceve(c):
    d = b''
    while (x := c.recv(65536)): d += x
    if d != b'uno\0' + 'è'.encode() + b'\0\0GET\n': raise Exception(d)
con('riceve', 'c.Send("uno"); c.Send("è"); c.Send(""); c.Write("GET" + Chr(10))\nc.Close()\n', riceve, '')

def lento(c): time.sleep(.3); c.sendall(b'ec'); time.sleep(.3); c.sendall(b'co\0'); c.recv(1)
con('lento', '''c.SetTimeout(100)
var str m := c.Recv()
var int! volte := 0
while c.TimedOut
  volte := volte + 1
  m := c.Recv()
end
? m, " ", volte >= 4 and volte <= 6
''', lento, 'ecco true\n')

# un tempo massimo vale per tutta l'operazione, anche se arriva sempre qualcosa
def goccia(c):
    try:
        for _ in range(60): c.sendall(b'a'); time.sleep(.03)
    except OSError: pass
con('goccia', 'import time\nc.SetTimeout(200)\nvar int! t := time.Milliseconds()\n? c.Recv(), " ", c.TimedOut, " ", time.Milliseconds() - t < 1000\nc.Close()\n', goccia, 'nil true true\n')

def rompe(c):
    c.recv(1); c.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack('ii', 1, 0))
con('rompe', '''c.Send("a")
? c.Recv(), " ", c.Error <> "", " ", c.Connected, " ", c.Recv()
var bool! b := true
for int i := 1 to 5
  b := c.Send("dopo")
end
? b, " ", c.Error <> ""
''', rompe, 'nil true true nil\nfalse true\n')

def troppo(c):
    try: c.sendall(b'x' * (17 * 1024 * 1024))
    except OSError: pass
con('troppo', '''try
  c.Recv()
catch (error e)
  ? e.Message()
end
? c.Recv(), " ", c.Send("a"), " ", c.Error, " ", c.Connected
''', troppo, 'Recv: the message is too long\nnil false the connection was interrupted true\n')

def limite(c): c.sendall(b'x' * (16 * 1024 * 1024) + b'\0ok\0')
con('limite', '? c.Recv().Len, " ", c.Recv()\n', limite, '16777216 ok\n')

ferma = threading.Event()
def sordo(c): ferma.wait(20)
threading.Timer(1.5, ferma.set).start()
con('sordo', '''c.SetTimeout(200)
var str! a := "x"
for int i := 1 to 24
  a := a + a
end
? c.Write(a), " ", c.TimedOut, " ", c.Error
? c.Write("b"), " ", c.TimedOut, " ", c.Error, " ", c.Recv(), " ", c.Connected
''', sordo, 'false true timed out\nfalse false the connection was interrupted nil true\n')

# --- i socket dimenticati aperti: 300 con al massimo 40 file aperti
def pochi():
    import resource
    resource.setrlimit(resource.RLIMIT_NOFILE, (40, 40))
compila('dimenticati', '''var socket.Socket! s := socket.Socket()
s.Bind(0)
s.Listen(5)
for int i := 1 to 300
  var socket.Socket! c := socket.Socket()
  if not c.Connect("127.0.0.1", s.Port)
    raise("Connect " + Str(i) + ": " + c.Error)
  end
  var socket.Socket a := s.Accept()
  if a = nil
    raise("Accept " + Str(i) + ": " + s.Error)
  end
  a.Send("x")
  c.Recv()
end
? "fatto"
''')
esito('dimenticati', 'fatto\n', fine(lancia('dimenticati', pochi)))

# --- la porta si puo' riprendere subito, e 127.0.0.1 non si raggiunge da un altro indirizzo
compila('riprende', '''var socket.Socket! s := socket.Socket(), c := socket.Socket()
s.Bind(0)
s.Listen()
var int! p := s.Port
c.Connect("127.0.0.1", p)
var socket.Socket! a := s.Accept()
a.Close(); c.Close(); s.Close()
? s.Bind(p), s.Listen()
? c.Connect("127.0.0.2", p)
s.Close()
? s.Bind(p, "0.0.0.0"), s.Listen()
? c.Connect("127.0.0.2", p)
''')
esito('riprende', 'truetrue\nfalse\ntruetrue\ntrue\n', fine(lancia('riprende')))

print(f'socket_test: {passati} passed, {falliti} failed', file=sys.stderr)
sys.exit(1 if falliti else 0)
FINE
