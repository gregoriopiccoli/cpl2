#!/bin/sh
# Prova dei thread (change thread-a-turno e thread-insieme): gli errori di compilazione, come finisce un programma con dei thread, la sessione
# interattiva, -b, i corpi tradotti in C++, programmi casuali contro un modello. Il resto e' in test/thread*.cpl.
# Uso: make && ./thread_test.sh [<interprete>]   (accanto all'interprete ci deve essere cpl2-comp)
qui=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d) || exit 2
trap 'rm -rf "$tmp"' EXIT
interprete=$(realpath "${1:-$qui/cpl2}")
(cd "$tmp" && mkdir casuali && python3 "$qui/thread_casuali.py" 1 150 "$tmp/casuali" "$interprete" "$qui/cpl2-verify" > casuali.txt; r=$?
  python3 "$qui/thread_casuali.py" 1 24 "$tmp/tradotti" "$interprete" - nativo >> casuali.txt; r=$((r+$?))
  python3 "$qui/thread_casuali.py" 1 150 "$tmp/max" "$interprete" "$qui/cpl2-verify" max >> casuali.txt; r=$((r+$?))
  python3 "$qui/thread_casuali.py" 25 12 "$tmp/maxT" "$interprete" - nativo max >> casuali.txt; r=$((r+$?))
  python3 "$qui/max_casuali.py" 1 12 "$tmp/maxC" "$interprete" >> casuali.txt; r=$((r+$?))
  python3 "$qui/thread_casuali.py" 1 200 "$tmp/pool" "$interprete" "$qui/cpl2-verify" pool >> casuali.txt; r=$((r+$?))
  python3 "$qui/thread_casuali.py" 40 12 "$tmp/poolT" "$interprete" - nativo pool >> casuali.txt; r=$((r+$?))
  python3 "$qui/canali_casuali.py" 1 300 "$tmp/canali" "$interprete" >> casuali.txt; r=$((r+$?))
  python3 "$qui/canali_casuali.py" 1 16 "$tmp/canaliT" "$interprete" nativo >> casuali.txt; r=$((r+$?))
  python3 "$qui/start_casuali.py" 1 400 "$tmp/avviati" "$interprete" >> casuali.txt; r=$((r+$?))
  python3 "$qui/start_casuali.py" 1 16 "$tmp/avviatiT" "$interprete" nativo >> casuali.txt; echo $((r+$?)) > casuali.rc) &
cd "$tmp" && python3 - "$qui" "$interprete" <<'FINE'
import os, signal, subprocess, sys, time
QUI, INT = sys.argv[1], sys.argv[2]
falliti = passati = 0
def esito(nome, atteso, avuto):
    global falliti, passati
    if atteso == avuto: passati += 1
    else: falliti += 1; print(f'thread_test: FAIL {nome}\n  expected {atteso!r}\n  got      {avuto!r}', file=sys.stderr)
def compila(nome, testo):
    open(nome + '.cpl', 'w').write(testo)
    p = subprocess.run([QUI + '/cpl2-comp', nome + '.cpl'], capture_output=True, text=True)
    return p.returncode, p.stderr
def lancia(*riga, dentro='', prog=INT):
    p = subprocess.run([prog, *riga], input=dentro, capture_output=True, text=True, timeout=60)
    return p.returncode, p.stdout, p.stderr
def errore(nome, testo, *attesi):            # i messaggi, senza la riga di testo e il ^
    c, e = compila('e', testo)
    esito(nome, (len(attesi), list(attesi)), (c, [r.split('e.cpl:', 1)[1] for r in e.split('\n') if r.startswith('e.cpl:')]))
def prova(nome, testo, out, err='', rc=0, opz=('-c',)):
    c, e = compila('p', testo)
    if c: return esito(nome, '', e)
    esito(nome, (rc, out, err), lancia(*opz, 'p'))

# --- errori di compilazione
S = 'var int n := 0, m := 0 shared\nvar int fuori := 0\n'
errore('fuori da own', S + '? n\n', "3:3: 'n' is shared: use it inside 'own n'")
errore('scritta fuori da own', S + 'proc p()\n  n := 1\nend\n', "4:3: 'n' is shared: use it inside 'own n'")
errore('@ fuori da own', S + 'proc q(int@ x)\nend\nq(@n)\n', "5:4: 'n' is shared: use it inside 'own n'")
errore('non shared', S + 'own fuori\nend\n', "3:5: 'fuori' is not shared")
errore('own annidati', S + 'own n\n  own m\n  end\nend\n', "4:3: 'own' cannot be inside another own")
errore('when con un\'altra variabile', S + 'own n when n > m\nend\n', "3:16: 'm' cannot be used in this condition: only the variables listed by own, local names and constants")
errore('own in una func pura', S + 'proc p() pure\n  own n\n  end\nend\n', "4:3: 'own' cannot be used in a pure func")
errore('start in una func pura', 'proc q() pure\nend\nproc p() pure\n  start q()\nend\n', "4:3: 'start' cannot be used in a pure func or in a contract")
errore('start senza chiamata', 'proc q()\nend\nvar any x := start q\n', "3:14: 'start' needs a call: start f(...)")
errore('shared in una func', 'proc p()\n  var int k := 0 shared\nend\n', "2:18: 'shared' is allowed only at module level")
errore('shared e const', 'const int k := 0 shared\n', "1:18: 'shared' and 'const' cannot be used together")
errore('shared ripetuto', 'var int k := 0 shared shared\n', "1:23: 'shared' is repeated")
c, e = compila('e', S + 'func int g() generator\n  own n\n    yield 1\n  end\nend\n')
esito('yield in own', True, c > 0 and 'yield' in e)
c, e = compila('e', S + 'own n\n  n := 1\n')
esito('own senza end', True, c == 1 and "'own' opened here has no matching 'end'" in e)
# start max (change start-max)
errore('start max senza chiamata', 'proc q()\nend\nvar any x := start max 3 q\n', "3:14: 'start' needs a call: start f(...)")
errore('start max in una func pura', 'proc q() pure\nend\nproc p() pure\n  start max 3 q()\nend\n', "4:3: 'start' cannot be used in a pure func or in a contract")
c, e = compila('e', 'proc q()\nend\nstart max 2 + 1 q()\n'); esito('start max con un calcolo', True, c > 0 and 'syntax error' in e)
errore('start pool senza chiamata', 'proc q()\nend\nvar any x := start pool 3 q\n', "3:14: 'start' needs a call: start f(...)")
c, e = compila('e', 'proc q()\nend\nstart max 2 pool 3 q()\n'); esito('start max e pool', True, c > 0 and 'syntax error' in e)
# start, own, when e shared sono parole solo dove servono
prova('nomi', 'var int start := 1, own := 2, when := 3, shared := 4\nstart := start + 1\nown := own + when\n? start, " ", own, " ", shared\nproc f(int start)\n  ? start\nend\nf(start)\n', '2 5 4\n2\n')
compila('q', 'var int n := 0 shared\nproc su()\n  own n\n    n := n + 1\n    ? n\n  end\nend\n')
prova('di un altro modulo', 'import q\n(start q.su()).Join()\ntry\n  ? q.n\ncatch (error e)\n  ? e\nend\n', '1\nn is local to module q\n')

# --- la fine del programma
F = 'import time\nproc rompe()\n  raise(3, "ko")\nend\nproc lento(int ms)\n  time.Sleep(ms)\n  ? "fatto"\nend\n'
prova('aspetta i thread', F + 'start lento(50)\n? "fine"\n', 'fine\nfatto\n')
prova('errore non chiesto', F + 'start rompe()\n? "fine"\n', 'fine\n', 'p:3: ko\n', 1)
prova('errore non chiesto, gli altri finiscono', F + 'start rompe()\nstart lento(30)\n', 'fatto\n', 'p:3: ko\n', 1)
prova('errore chiesto', F + 'try\n  (start rompe()).Join()\ncatch (error e)\n  ? e\nend\n', 'ko\n')
t = time.time()
prova('il principale si ferma', F + 'start lento(20000)\nraise(1, "basta")\n', '', 'p:10: basta\n', 1)
prova('il principale si ferma, in un catch', F + 'proc testardo()\n  while true\n    try\n      time.Sleep(20000)\n    catch (error e)\n      ? "mai"\n    finally\n      ? "mai"\n    end\n  end\nend\nstart testardo()\nraise(1, "basta")\n', '', 'p:21: basta\n', 1)
esito('senza aspettare', True, time.time() - t < 10)
prova('stallo del principale', 'var array[int] a := [] shared\nown a when a.Len > 0\nend\n', '', 'p:2: all threads are waiting\n', 1)
prova('un ciclo senza attese', 'var bool ferma := false shared\nproc gira()\n  var bool f := false\n  while not f\n    own ferma\n      f := ferma\n    end\n  end\nend\nvar thread t := start gira()\nvar int k := 0\nwhile k < 100000\n  k := k + 1\nend\nown ferma\n  ferma := true\nend\nt.Join()\n? k\n', '100000\n')
# --- start max (change start-max)
prova('max, errore non chiesto', F + 'start max 0 rompe()\n? "fine"\n', 'fine\n', 'p:3: ko\n', 1)
prova('max, errore chiesto', F + 'var thread t := start max 0 rompe()\ntry\n  t.Join()\ncatch (error e)\n  ? e.Line(), " ", e\nend\n', '3 ko\n')
prova('max, un errore nei pre e poi uno del principale', 'proc p(int! n)\n  pre n > 0\nend\ntry\n  start max 0 p(0)\ncatch (error e)\n  ? e.Line()\nend\nraise(1, "basta")\n', '5\n', 'p:9: basta\n', 1)
prova('max, il principale si ferma', F + 'proc testardo()\n  try\n    start max 1 lento(20000)\n    start max 1 lento(20000)\n  catch (error e)\n    ? "mai"\n  end\nend\nstart testardo()\nraise(1, "basta")\n', '', 'p:18: basta\n', 1)
prova('max, chi dialoga si ferma', 'proc legge(channel[int]! c)\n  ? c.Next()\nend\nvar channel[int]! c := channel[int](1)\nvar thread t := start max 0 legge(c)\ntry\n  t.Join()\ncatch (error e)\n  ? e\nend\n', 'all threads are waiting\n')
prova('max, stesso programma con un thread', 'proc legge(channel[int]! c)\n  ? c.Next()\nend\nvar channel[int]! c := channel[int](1)\nvar thread t := start max 1 legge(c)\nc.Send(4)\nt.Join()\n', '4\n')
prova('max, un elemento tenuto torna al canale', 'proc guarda(channel[int]! c)\n  c.Eof()\nend\nproc prende(channel[int]! c)\n  ? c.Next()\nend\nvar channel[int]! c := channel[int](1)\nc.Send(7)\nstart max 0 guarda(c)\n(start prende(c)).Join()\n', '7\n')
prova('max, un Done del principale', 'var int libera := 0\nclass C\n  proc Done()\n    libera := libera + 1\n  end\nend\nproc spreca()\n  for int i := 1 to 200000\n    [i]\n  end\nend\nproc crea()\n  C()\nend\ncrea()\nstart max 0 spreca()\n? libera\n', '1\n')
compila('p', 'import time\nproc dorme()\n  time.Sleep(300)\nend\nfor int i := 1 to 8\n  start max 3 dorme()\nend\n')
p = subprocess.Popen([INT, 'p']); quanti = 0     # tre thread e il principale, che intanto fa la quarta
while p.poll() is None:
    try: quanti = max(quanti, len(os.listdir('/proc/%d/task' % p.pid)))
    except OSError: pass
    time.sleep(0.02)
esito('max, quanti thread', (0, 4), (p.returncode, quanti))
esito('max, sessione', (0, '6\n1\n', ''), lancia('-i', dentro='var int libera := 1\nfunc int f(int k)\n  result := k * 2\nend\n? (start max 0 f(3)).Result()\n? libera\n'))
compila('p', F + 'start max 0 lento(0)\nstart max 1 lento(0)\n'); c, o, e = lancia('-b', 'p'); esito('max, -b', (0, ''), (c, e))
# --- start pool (change start-pool)
prova('pool, errore non chiesto', F + 'start pool 1 lento(20)\nstart pool 1 rompe()\n? "fine"\n', 'fine\nfatto\n', 'p:3: ko\n', 1)
prova('pool, errore chiesto', F + 'start pool 1 lento(200)\nvar thread t := start pool 1 rompe()\ntry\n  t.Join()\ncatch (error e)\n  ? e.Line(), " ", e\nend\n', '3 ko\nfatto\n')
prova('pool, il principale si ferma', F + 'start pool 1 lento(20000)\nfor int i := 1 to 5\n  start pool 1 lento(0)\nend\nraise(1, "basta")\n', '', 'p:13: basta\n', 1)
prova('pool, il principale si ferma mentre un thread esegue un lavoro in coda', F + 'proc chiede()\n  start pool 1 lento(20000)\n  var thread t := start pool 1 lento(20000)\n  t.Join()\n  ? "mai"\nend\nstart chiede()\ntime.Sleep(50)\nraise(1, "basta")\n', '', 'p:17: basta\n', 1)
prova('pool, non contano gli altri thread', F + 'for int i := 1 to 4\n  start lento(400)\nend\nproc svelto()\n  ? "svelto"\nend\nstart pool 1 svelto()\n', 'svelto\n' + 'fatto\n' * 4)
prova('pool, due chiedono lo stesso lavoro', F + 'func int f(int k)\n  time.Sleep(50)\n  ? "f"\n  result := k\nend\nfunc int chiede(thread[int] t)\n  t.Join()\n  result := 1\nend\nstart pool 1 lento(150)\nvar thread[int] t := start pool 1 f(3)\nvar thread[int] a := start chiede(t), b := start chiede(t)\n? a.Result() + b.Result() + t.Result()\n', 'f\n5\nfatto\n')
prova('pool, un lavoro che aspetta se stesso', 'import time\nvar array[thread] tt := [] shared\nproc io()\n  var any t\n  own tt when tt.Len > 0\n    t := tt[0]\n  end\n  try\n    t.Join()\n  catch (error e)\n    ? e\n  end\nend\nproc dorme()\n  time.Sleep(200)\nend\nfor int i := 1 to 2\n  start pool 1 dorme()\n  var thread t := start pool 1 io()\n  own tt\n    tt := [t]\n  end\n  if i = 1\n    t.Join()\n  else\n    JoinAny([t])\n  end\n  own tt\n    tt := []\n  end\nend\n', 'Join: a thread cannot wait for itself\n' * 2)
prova('pool, stallo', 'proc legge(channel[int]! c)\n  ? c.Next()\nend\nvar channel[int]! c := channel[int](1)\nvar thread t := start pool 1 legge(c), u := start pool 1 legge(c)\ntry\n  JoinAny([t, u])\ncatch (error e)\n  ? e\nend\nc.Send(1)\nc.Send(2)\n', 'all threads are waiting\n1\n2\n')
prova('pool, numeri diversi', 'import time\nproc p(int k, int ms)\n  time.Sleep(ms)\n  ?? k, " "\nend\nstart pool 1 p(1, 100)\nstart pool 1 p(2, 20)\nstart pool 9 p(3, 60)\n', '1 2 3 ')
prova('pool, typecheck in coda', 'import time\nproc dorme()\n  time.Sleep(50)\nend\nproc p()\n  var int k := "x"\nend\ntypecheck(false)\nstart pool 1 dorme()\nvar thread t := start pool 1 p()\ntypecheck(true)\ntry\n  t.Join()\ncatch (error e)\n  ? e\nend\n', 'k: value x is not compatible with type int\n')
esito('pool, sessione', (0, '6\n1\n', ''), lancia('-i', dentro='var int libera := 1\nfunc int f(int k)\n  result := k * 2\nend\nvar any a := start pool 1 f(1), t := start pool 1 f(3)\n? t.Result()\n? libera\n'))
compila('p', F + 'for int i := 1 to 20\n  start pool 2 lento(0)\nend\n'); c, o, e = lancia('-b', 'p'); esito('pool, -b', (0, ''), (c, e))
compila('p', 'import time\nproc dorme()\n  time.Sleep(150)\nend\nfor int i := 1 to 9\n  start pool 3 dorme()\nend\n')
p = subprocess.Popen([INT, 'p']); quanti = 0
while p.poll() is None:
    try: quanti = max(quanti, len(os.listdir('/proc/%d/task' % p.pid)))
    except OSError: pass
    time.sleep(0.01)
esito('pool, quanti thread', (0, 4), (p.returncode, quanti))
modi = open(QUI + '/test/thread_modi.cpl').read()   # la stessa uscita in tutti i modi; in coda, dietro a uno che dorme
compila('sonno', 'import time\nproc dorme()\n  time.Sleep(1500)\nend\nproc occupa()\n  start pool 1 dorme()\nend\n')
for m, prima in (('max 0', ''), ('max 5', ''), ('pool 8', ''), ('pool 1', ''), ('pool 1', 'import sonno\nsonno.occupa()\n')):
    compila('thread_modi', (prima or '\n\n') + modi.replace('start ', 'start ' + m + ' ').split('\n', 2)[2])
    esito('modi, ' + m + (', in coda' if prima else ''), (0, open(QUI + '/test/thread_modi.out').read(), ''), lancia('-c', 'thread_modi'))
# --- canali (change canali)
G = 'proc manda(channel[int]! c, int! n)\n  for int i := 1 to n\n    c.Send(i)\n  end\nend\nvar channel[int]! c := channel[int](1)\n'
prova('canale, nessuno chiude', G + 'start manda(c, 2)\nfor each int x in c\n  ? x\nend\n', '1\n2\n', 'p:8: all threads are waiting\n', 1)
prova('canale, nessuno chiude, mentre si aspetta', 'import time\n' + G + 'proc piano(channel[int]! c)\n  time.Sleep(30)\n  c.Send(1)\n  time.Sleep(30)\nend\nstart piano(c)\nfor each int x in c\n  ? x\nend\n', '1\n', 'p:14: all threads are waiting\n', 1)
prova('canale, nessuno legge', G + 'start manda(c, 2)\n? "fine"\n', 'fine\n', 'p:3: all threads are waiting\n', 1)
prova('canale, pieno senza thread', G + 'c.Send(1)\nc.Send(2)\n', '', 'p:8: all threads are waiting\n', 1)
prova('canale, stallo e poi avanti', G + 'c.Send(1)\ntry\n  c.Send(2)\ncatch (error e)\n  ? e, " ", c.Next(), " ", c.Len\nend\nc.Send(3)\n? c.Next()\n', 'all threads are waiting 1 0\n3\n')
prova('canale, tenuto da chi finisce', G + 'proc somma(channel[int]! c)\n  var int s := 0\n  for each int x in c\n    s := s + x\n  end\n  ? s\nend\nstart manda(c, 1)\n? c.Eof()\nstart somma(c)\nc.Close()\n', 'false\n1\n')
prova('canale, tenuto da chi si ferma', G + 'proc guarda(channel[int]! c)\n  if not c.Eof()\n    raise(1, "ko")\n  end\nend\nvar thread t := start guarda(c)\nstart manda(c, 1)\ntry\n  t.Join()\ncatch (error e)\n  ? e, " ", c.Next()\nend\n', 'ko 1\n')
prova('canale, il principale si ferma', G + 'start manda(c, 5)\nraise(1, "basta")\n', '', 'p:8: basta\n', 1)
prova('canale, uno solo ha il valore', G + 'func int prende(channel[int]! c)\n  result := c.Next()\nend\nvar thread[int] a := start prende(c), b := start prende(c)\nc.Send(1)\nc.Send(2)\n? a.Result() + b.Result()\n', '3\n')
prova('canale, i nomi', 'var int channel := 3\n? channel\nproc p(int channel)\n  ? channel\nend\np(4)\nclass C\n  var int channel := 5\nend\n? C().channel, builtin.channel[int](1)\n', '3\n4\n5<channel[int]>\n')
prova('canale, -c spento', G + 'c.Send("x")\n? c.Next()\n', 'x\n', opz=())
# start su un generatore (change start-sui-generatori)
H = 'func int conta(int! n, int! rompe) generator\n  var int i := 0\n  while i <> n\n    i := i + 1\n    if i = rompe\n      raise(i, "ko")\n    end\n    yield i\n  end\nend\n'
prova('generatore, nessuno legge', H + 'start conta(-1, 0)\n? "fine"\n', 'fine\n')
prova('generatore, errore che nessuno legge', H + 'start conta(5, 3)\n? "fine"\n', 'fine\n', 'p:6: ko\n', 1)
prova('generatore, errore piu\' avanti', H + '? (start conta(5, 3)).Next()\n', '1\n')
prova('generatore, il principale si ferma', H + 'var any c := start conta(-1, 0)\nraise(1, "basta")\n', '', 'p:12: basta\n', 1)
prova('generatore, stallo che il GC scioglie', H + 'proc usa()\n  for each int x in start conta(-1, 0) while x < 3\n  end\nend\nvar channel[int]! c := channel[int](1)\nproc scrive(channel[int]! c)\n  usa()\nend\nstart scrive(c)\ntry\n  c.Next()\ncatch (error e)\n  ? e\nend\n', 'all threads are waiting\n')
prova('generatore, un thread fermo alla fine', H + 'proc legge(channel[int]! d, channel[int]! c)\n  ? c.Next()\n  d.Next()\nend\nstart legge(channel[int](1), start conta(-1, 0))\n', '1\n', 'p:13: all threads are waiting\n', 1)
prova('generatore, built-in e classi', 'class C\nend\ntry\n  start C()\ncatch (error e)\n  ? e\nend\n', 'start: only a func, a proc or a method written in cpl2 can be started, not <class p.C>\n')
compila('p', H + 'for each int x in start conta(300, 0)\nend\nfor each int x in start conta(-1, 0) while x < 5\nend\n')
c, o, e = lancia('-b', 'p'); esito('generatore, -b', (0, ''), (c, e))
esito('generatore, sessione', (0, '1\n2\n', ''), lancia('-i', dentro=H + 'var any c := start conta(-1, 0)\n? c.Next()\n? c.Next()\n'))
esito('canale, sessione', (0, '1\n2\n', ''), lancia('-i', dentro=G + 'start manda(c, 2)\n? c.Next()\n? c.Next()\n'))
compila('p', F + 'start lento(20000)\ntime.Sleep(20000)\n')
p = subprocess.Popen([INT, 'p'], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                     preexec_fn=lambda: signal.signal(signal.SIGINT, signal.SIG_DFL)); time.sleep(0.5); p.send_signal(signal.SIGINT)   # SIG_DFL: con & la shell lo fa ignorare
try: p.communicate(timeout=10); esito('Ctrl-C', -2, p.returncode)
except subprocess.TimeoutExpired: p.kill(); esito('Ctrl-C', 'fermo', 'ancora vivo')

# --- insieme (change thread-insieme)
prova('righe intere', 'proc p()\n  for int i := 1 to 1000\n    ? "aaaa", "bbbb"\n  end\nend\nJoin([start p(), start p()])\n', 'aaaabbbb\n' * 2000)
prova('ceduto a chi lo modifica', 'proc cresce(array[int]! a, channel[int]! c)\n  c.Send(1)\n  for int i := 1 to 20000\n    a.Append(i)\n  end\nend\nvar channel[int]! c := channel[int](1)\nvar array[int]! a := [1, 2]\nvar any b := a\nvar thread t := start cresce(a, c)\nc.Next()\nvar int! ko := 0\nfor int i := 1 to 2000\n  try\n    ? b[0]\n  catch (error e)\n    if e.Message().At("the value was handed over to a thread at") >= 0\n      ko := ko + 1\n    end\n  end\nend\nt.Join()\n? ko\n', '2000\n')
if len(os.sched_getaffinity(0)) >= 4:        # il tempo di quattro calcoli insieme e uno dopo l'altro: il migliore di tre
    calcolo = 'func int! f()\n  result := 0\n  for int i := 1 to 400000\n    result := (result * 7 + i) mod 1000\n  end\nend\n'
    compila('uno', calcolo + 'for int i := 1 to 4\n  f()\nend\n')
    compila('tanti', calcolo + 'Join([start f(), start f(), start f(), start f()])\n')
    def tempo(x):
        t = time.time(); lancia(x); return time.time() - t
    for giro in range(10):                   # la macchina puo' essere occupata da altro
        a, b = min(tempo('uno') for i in range(3)), min(tempo('tanti') for i in range(3))
        if b < a * 0.7: break
    esito('quattro calcoli insieme', True, b < a * 0.7)

# --- sessione, -b, -l
esito('sessione', (0, '6\n5\n', ''), lancia('-i', dentro='var int n := 0 shared\nproc p(int k)\n  own n\n    n := n + k\n  end\nend\nJoin([start p(1), start p(2), start p(3)])\nown n\n  ? n\nend\nfunc int f(int k)\n  result := k\nend\nvar thread[int] t := start f(5)\n? t.Result()\n:quit\n'))
c, o, e = lancia('-i', dentro='proc p()\n  raise("ko")\nend\nvar thread t := start p()\nt.Join()\n? "ancora"\n:quit\n')
esito('sessione, errore', (True, 'ancora\n'), ('ko' in e, o))
compila('p', 'var int n := 0 shared\nproc p()\n  own n\n    n := n + 1\n  end\nend\nJoin([start p() for each int i in [1, 2, 3]])\n')
c, o, e = lancia('-b', 'p'); esito('-b', (0, ''), (c, e))
prova('test', 'func int f(int k)\n  var thread[int] t := start g(k)\n  result := t.Result()\nend\nfunc int g(int k)\n  result := k + 1\nend\ntest f(1) = 2\n', '', 'test: 1 passed, 0 failed\n', 0, ('-l',))

# --- corpi tradotti: la stessa uscita con il C++ e senza, anche quando il programma si ferma
for x in ('native_thread', 'native_own', 'native_max', 'native_pool', 'native_start_max'):
    compila(x, open(QUI + '/test/' + x + '.cpl').read())
    primo = lancia('-c', '--no-native', x)
    esito(x + ', atteso', (0, open(QUI + '/test/' + x + '.out').read(), ''), primo)
    b = subprocess.run([QUI + '/cpl2-comp', '--build', x + '.cpl'], capture_output=True, text=True)
    esito(x + ', compilato', (0, True, True), (b.returncode, os.path.exists(x + '.so'), x in ('native_max', 'native_pool', 'native_start_max') or 'm.interrotto()' in open(x + '_native.cpp').read()))
    esito(x, primo, lancia('-c', x))
compila('nf', 'module native auto\nimport time\nproc testardo()\n  while true\n    try\n      time.Sleep(20000)\n    catch (error e)\n      ? "mai"\n    end\n  end\nend\nstart testardo()\nraise(1, "basta")\n')
subprocess.run([QUI + '/cpl2-comp', '--build', 'nf.cpl'], capture_output=True)
esito('native, il principale si ferma', (1, '', 'nf:13: basta\n'), lancia('-c', 'nf'))
compila('na', 'module native auto\nimport time\nvar array[int] c := [] shared\nproc p()\n  try\n    own c when c.Len > 0\n      ? "mai"\n    end\n  finally\n    ? "mai"\n  end\nend\nstart p()\ntime.Sleep(10)\nraise(1, "basta")\n')
subprocess.run([QUI + '/cpl2-comp', '--build', 'na.cpl'], capture_output=True)
esito('native, fermato mentre aspetta in own', (True, 1, '', 'na:15: basta\n'), (os.path.exists('na.so'), *lancia('-c', 'na')))
print(f'thread_test: {passati} passed, {falliti} failed', file=sys.stderr)
sys.exit(1 if falliti else 0)
FINE
rc=$?
wait
cat "$tmp/casuali.txt"
[ "$rc" = 0 ] && [ "$(cat "$tmp/casuali.rc")" = 0 ]
