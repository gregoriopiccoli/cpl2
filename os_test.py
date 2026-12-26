# le prove di os_test.sh, eseguite in una cartella provvisoria. Ogni caso e' una funzione, in una cartella sua
import os, re, shutil, stat, signal, subprocess, sys, tempfile, time, traceback
from concurrent.futures import ThreadPoolExecutor

INT, COMP = os.environ['INT'], os.environ['COMP']
LENTO = 'asan' in subprocess.run(['ldd', INT], capture_output=True, text=True).stdout
TESTA = 'import os\nimport file\n'

class Prova:
    def __init__(s, d):
        s.d = d
    def scrivi(s, nome, testo):
        p = os.path.join(s.d, nome)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'wb') as f:
            f.write(testo if isinstance(testo, bytes) else testo.encode())
        return p
    def leggi(s, nome):
        with open(os.path.join(s.d, nome), 'rb') as f:
            return f.read()
    def compila(s, nome, testo):
        s.scrivi(nome + '.cpl', testo)
        subprocess.run([COMP, nome + '.cpl'], cwd=s.d, check=True)
    def esegui(s, testo, nome='m', cmd='exec "$INT" -c m', timeout=60, **k):
        s.compila(nome, TESTA + testo)
        return subprocess.run(['bash', '-c', cmd], cwd=k.pop('cwd', s.d), capture_output=True, timeout=timeout,
                              stdin=k.pop('stdin', subprocess.DEVNULL), **k)
    def righe(s, testo, **k):
        r = s.esegui(testo, **k)
        assert r.returncode == 0 and not r.stderr, (r.returncode, r.stderr.decode(errors='replace')[-600:], r.stdout[-300:])
        return r.stdout.decode(errors='replace').splitlines()

def uguale(a, b):
    assert a == b, 'atteso %.400r, trovato %.400r' % (a, b)

# un testo di 1 MB, raddoppiandolo
MEGA = '''var str! t := "0123456789abcde" + Chr(10)
while t.Len < 1048576
  t := t + t
end
'''

def caso_due_versi(p):          # 100 MB nel programma e 100 indietro, scritti tutti prima di leggere
    n = 10 if LENTO else 100
    uguale([str(n * 1048576), 'true'], p.righe(MEGA + '''var file.Pipe! a := file.Pipe(), b := file.Pipe()
os.Exec("cat", input := a, output := b)
for int i := 1 to %d
  a.Write(t, false)
end
a.Close()
? b.ReadAll().Len
? b.Eof()
''' % n))

def caso_memoria(p):            # letti a pezzi 200 MB non restano in memoria
    if LENTO: return
    r = p.righe('''var file.Pipe! a := file.Pipe()
os.Exec("yes 0123456789012345678901234567890123456789 | head -c 200000000", output := a)
var int! n := 0
while not a.Eof()
  n := n + a.Read().Len
end
? n > 190000000
os.Exec("grep VmHWM /proc/$PPID/status", wait := true)
''')
    uguale('true', r[0])
    assert int(re.search(r'\d+', r[1])[0]) < 60000, r

def caso_errore_pieno(p):       # si legge solo output, mentre error si riempie: non ci si blocca
    uguale(['fine', '3000000'], p.righe('''var file.Pipe! a := file.Pipe(), b := file.Pipe()
os.Exec("head -c 3000000 /dev/zero | tr '\\\\0' x >&2; echo fine", output := a, error := b)
? a.Read()
? b.ReadAll().Len
'''.replace('\\\\', '\\')))

def caso_nipote(p):             # chi resta in sottofondo tiene aperta l'uscita: Exec finisce lo stesso
    t = time.time()
    uguale(['0 via'], p.righe('''var file.Pipe! a := file.Pipe()
? os.Exec("sleep 5 2>/dev/null & echo via", wait := true, output := a), " ", a.Read()
'''))
    assert time.time() - t < 3

def caso_attese(p):             # un Wait svuota i canali del suo programma; poi si aspettano in un altro ordine
    uguale(['7 5000000', '3 4', 'nil'], p.righe('''var file.Pipe! a := file.Pipe()
var int x := os.Exec("head -c 5000000 /dev/zero; exit 7", output := a)
var int r := os.Wait(x)
? r, " ", a.ReadAll().Len
var int y := os.Exec("exit 3")
var int z := os.Exec("sleep 0.1; exit 4")
var int w := os.Wait(z)
? os.Wait(y), " ", w
? os.Wait(12345678)
'''))

def caso_catena_lunga(p):       # quattro programmi, 20 MB, senza passare da cpl2
    uguale(['20000000 0'], p.righe('''var file.Pipe! a := file.Pipe(), b := file.Pipe(), c := file.Pipe()
os.Exec("head -c 20000000 /dev/zero", output := a)
os.Exec("tr '\\\\0' x", input := a, output := b)
os.Exec("cat", input := b, output := c)
var int r := os.Exec("wc -c", wait := true, input := c, output := a)
? a.Read().Trim(), " ", r
'''.replace('\\\\', '\\')))

def caso_catena_scritta(p):     # cpl2 scrive in cima e legge in fondo a una catena: tr toglie 2 caratteri su 16
    n = 4 if LENTO else 40
    uguale([str(n * 1048576 * 14 // 16)], p.righe(MEGA + '''var file.Pipe! a := file.Pipe(), b := file.Pipe(), c := file.Pipe()
os.Exec("cat", input := a, output := b)
os.Exec("tr -d ab", input := b, output := c)
for int i := 1 to %d
  a.Write(t, false)
end
a.Close()
? c.ReadAll().Len
''' % n))

def caso_ereditati(p):          # il programma lanciato non vede altri file aperti, neanche con i canali
    r = p.righe('''import zip
import socket
var file.File! f := file.File()
f.Open("x.txt", "w")
var zip.Zip! z := zip.Zip()
z.Open("x.zip", "w")
var socket.Socket! s := socket.Socket()
s.Bind(0)
s.Listen()
var file.Pipe! a := file.Pipe(), b := file.Pipe(), c := file.Pipe()
os.Exec("cat", input := a, output := b)
os.Exec(["ls", "/proc/self/fd"], wait := true)
os.Exec(["ls", "/proc/self/fd"], wait := true, output := c)
? c.ReadAll()
a.Close()
''')
    uguale(['0', '1', '2', '3'] * 2, [x for x in r if x])       # il 3 e' la cartella che ls sta leggendo

def caso_senza_standard(p):     # cpl2 partito con input, output o errore chiusi: i numeri 0, 1, 2 non si confondono
    prog = '''var file.Pipe! a := file.Pipe(), b := file.Pipe(), c := file.Pipe()
os.Exec("cat; echo err >&2", input := a, output := b, error := c)
a.Write("ciao")
a.Close()
var file.File! f := file.File()
f.Open("r.txt", "w")
f.Write(b.Read() + c.Read(), false)
f.Close()
'''
    for c in ['0<&-', '1>&-', '2>&-', '0<&- 1>&- 2>&-']:
        r = p.esegui(prog, cmd='exec "$INT" -c m ' + c)
        uguale((c, 0, b'ciaoerr'), (c, r.returncode, p.leggi('r.txt')))

def caso_sigpipe(p):            # cpl2 | head finisce; un programma lanciato riceve il segnale come al solito
    uguale(['riga'], p.righe('while true\n  ? "riga"\nend\n', cmd='"$INT" m | head -1', timeout=20))
    uguale(['nil', 'nil'], p.righe('''var file.Pipe! a := file.Pipe()
var int x := os.Exec(["yes"], output := a)
a.Read()
a.Close()
? os.Wait(x)
try
  os.Exec(["true"], input := a)
  for int i := 1 to 1000000
    a.Write("x")
  end
catch (error e)
end
a.Close()
x := os.Exec(["yes"], output := a)
a.Read()
a.Close()
? os.Wait(x)
'''))

def caso_dimenticati(p):        # Pipe e processi lasciati li': li raccoglie cpl2
    r = p.righe('''for int i := 1 to 400
  var file.Pipe! a := file.Pipe()
  if os.Exec(["true"], output := a) = nil
    ? os.Error()
  end
end
os.Exec("ps -o stat= --ppid $PPID | grep -c Z", wait := true)
''', cmd=('' if LENTO else 'ulimit -n 64; ') + 'exec "$INT" -c m')
    assert len(r) == 1 and int(r[0]) < 10, r

def caso_ordine(p):             # le uscite nell'ordine del programma, anche verso un file
    p.esegui('? "uno"\nos.Exec("echo due", wait := true)\n?? "tre "\nos.Exec(["echo", "quattro"], wait := true)\n? "cinque"\n',
             cmd='"$INT" m > r.txt')
    uguale(b'uno\ndue\ntre quattro\ncinque\n', p.leggi('r.txt'))

def caso_cd(p):                 # dopo Cd: import, Retrieve, --jit, WorkingPath, con un percorso relativo
    p.scrivi('app/util.cpl', 'import sotto.fondo\nvar int x := sotto.fondo.y + 1\n'.replace('sotto.fondo.y', 'fondo.y'))
    p.scrivi('app/sotto/fondo.cpl', 'var int y := 6\n')
    p.scrivi('app/dati.cpl', 'class punto\n  var int x\nend\n')
    p.scrivi('app/m.cpl', TESTA + '''import param
? param.WorkingPath()
? os.Cd("/")
import util
? util.x, " ", os.Cd()
var file.MemFile! f := file.MemFile()
f.SetText("i dati.punto" + Chr(10) + "x=5" + Chr(10) + "I" + Chr(10) + "*--*" + Chr(10))
var any q := f.Retrieve()
? q.x
? param.WorkingPath()
''')
    atteso = [p.d + '/app/', 'true', '7 /', '5', p.d + '/app/']
    os.mkdir(p.d + '/bin')                  # --jit cerca il compilatore accanto all'interprete
    shutil.copy(INT, p.d + '/bin/interpreter')
    shutil.copy(COMP, p.d + '/bin/compiler')
    int_rel = 'bin/interpreter'
    for cmd in [int_rel + ' --jit app/m', int_rel + ' app/m', 'cd app && ../' + int_rel + ' m', 'cd app && touch -d "+5 sec" util.cpl && ../' + int_rel + ' --jit m.pcd']:
        r = subprocess.run(['bash', '-c', cmd], cwd=p.d, capture_output=True, text=True)
        uguale((cmd, atteso, ''), (cmd, r.stdout.splitlines(), r.stderr))
    uguale(['m.cpl', 'm.pcd'], sorted(x for x in os.listdir(p.d + '/app') if x[0] == 'm'))

def caso_cd_bench(p):           # -b: ogni giro riparte dalla cartella iniziale
    if LENTO: return
    os.mkdir(p.d + '/sotto')
    r = p.esegui('? os.Cd("sotto")\n', cmd='timeout 20 "$INT" -b m')
    assert b'true' in r.stdout and b'false' not in r.stdout, r.stdout[-200:]

def caso_disco_pieno(p):        # la copia non riesce: quello che c'era resta, e niente avanzi
    p.scrivi('a.txt', b'x' * 3000000)
    p.scrivi('b.txt', 'prima')
    r = p.righe('? os.Copy("a.txt", "b.txt"), " ", os.Error()\n? os.Dir("*")\n', cmd="trap '' XFSZ; ulimit -f 1000; exec \"$INT\" -c m")
    uguale(['false b.txt: File too large', '[a.txt,b.txt,m.cpl,m.pcd]'], r)
    uguale(b'prima', p.leggi('b.txt'))

def caso_permessi(p):
    a = p.scrivi('a.sh', '#!/bin/sh\necho eseguito\n')
    os.chmod(a, 0o750)
    p.scrivi('vuoto', '')
    os.chmod(p.d + '/vuoto', 0o640)
    os.mkdir(p.d + '/chiusa', 0o500)
    p.scrivi('segreto', 'x')
    os.chmod(p.d + '/segreto', 0)
    r = p.righe('''? os.Copy("a.sh", "b.sh"), " ", os.Exec(["./b.sh"], wait := true)
? os.Copy("vuoto", "v2")
? os.Copy("a.sh", "chiusa/b.sh"), " ", os.Error()
? os.Copy("segreto", "s2"), " ", os.Error(), " ", os.Exist("s2")
? os.Delete("chiusa/manca"), os.Md("chiusa/d"), " ", os.Error()
''')
    uguale(['eseguito', 'true 0', 'true', 'false chiusa/b.sh: Permission denied', 'false segreto: Permission denied false',
            'falsefalse chiusa/d: Permission denied'], r)
    uguale([0o750, 0o640], [stat.S_IMODE(os.stat(p.d + '/' + x).st_mode) for x in ['b.sh', 'v2']])

def caso_altro_disco(p):
    if not os.path.isdir('/dev/shm') or os.stat('/dev/shm').st_dev == os.stat(p.d).st_dev: return
    d = tempfile.mkdtemp(dir='/dev/shm')
    try:
        a = p.scrivi('a.txt', b'dati' * 100000)
        os.utime(a, (1000000000, 1000000000))
        uguale(['true false ', 'false manca: No such file or directory'], p.righe(
            '? os.Move("a.txt", "%s/b.txt"), " ", os.Exist("a.txt"), " ", os.Error()\n? os.Move("manca", "%s/c"), " ", os.Error()\n' % (d, d)))
        uguale(1000000000, int(os.stat(d + '/b.txt').st_mtime))
        uguale(400000, os.path.getsize(d + '/b.txt'))
        uguale(['b.txt'], os.listdir(d))
    finally:
        shutil.rmtree(d)

def caso_collegamenti(p):
    p.scrivi('vero.txt', 'vero')
    p.scrivi('nuovo.txt', 'nuovo')
    p.scrivi('d/x.txt', 'x')
    os.symlink('vero.txt', p.d + '/link')
    os.symlink('..', p.d + '/d/su')
    os.symlink('d', p.d + '/dl')
    os.symlink('manca', p.d + '/rotto')
    r = p.righe('''? os.Copy("nuovo.txt", "link"), " ", os.DirCount("d/", recursive := true), " ", os.IsDir("dl"), " ", os.Exist("rotto")
? os.Copy("link", "vero.txt"), " ", os.Delete("dl"), " ", os.Exist("d/x.txt"), " ", os.Delete("rotto"), " ", os.Dir("*", files := false)
''')
    uguale(['true 2 true false', 'true true true true [d]'], r)
    assert os.path.islink(p.d + '/link') and p.leggi('vero.txt') == b'nuovo'

def caso_nomi(p):               # nomi strani: UTF-8, spazi, a capo, -; e ? vale un carattere
    os.mkdir(p.d + '/n')
    for n in ['è.txt', 'a b.txt', '-x', 'a\nb', '*']: p.scrivi('n/' + n, '')
    r = p.esegui('''? os.Dir("n/").Len, " ", os.Dir("n/?.txt"), " ", os.Dir("n/a*").Len
for each str! s in os.Dir("n/")
  if os.Exec(["test", "-f", s], wait := true, dir := "n") <> 0 or not os.Delete("n/" + s)
    ? "NO ", s
  end
end
? os.Dir("n/")
''')
    uguale(('5 [è.txt] 2\n[]\n', b''), (r.stdout.decode(), r.stderr))

def caso_speciali(p):           # file senza una dimensione vera, e dispositivi
    uguale(['true true', 'true true', 'false .: is a directory'], p.righe('''? os.Copy("/proc/version", "v.txt"), " ", file.Size("v.txt") > 10
? os.Copy("v.txt", "/dev/null"), " ", os.Exist("/dev/null")
? os.Copy("v.txt", "."), " ", os.Error()
'''))

def caso_interrotto(p):         # Ctrl-C arriva a cpl2 e al programma che sta aspettando
    p.compila('m', TESTA + '? "via"\nos.Exec(["sleep", "30"], wait := true)\n? "dopo"\n')
    # una suite lanciata con & da uno script eredita SIGINT ignorato: qui torna quello normale
    r = subprocess.Popen([INT, 'm'], cwd=p.d, stdout=subprocess.PIPE, start_new_session=True,
                         preexec_fn=lambda: signal.signal(signal.SIGINT, signal.SIG_DFL))
    uguale(b'via\n', r.stdout.readline())
    time.sleep(0.2)
    os.killpg(r.pid, 2)
    uguale(b'', r.stdout.read())            # chiusa: nessuno e' rimasto
    uguale(-2, r.wait(5))

def caso_file_condiviso(p):     # il programma continua un File da dove e' arrivato cpl2, e viceversa
    p.scrivi('dati.txt', ''.join('riga %d\n' % i for i in range(5000)))
    uguale(['riga 0', 'riga 1', '4998 0', 'true'], p.righe('''var file.File! f := file.File()
f.Open("dati.txt")
? f.Read()
? f.Read()
var file.Pipe! a := file.Pipe()
var int r := os.Exec(["wc", "-l"], wait := true, input := f, output := a)
? a.Read().Trim(), " ", r
? f.Eof()
'''))

casi = sorted((n[5:], f) for n, f in globals().items() if n.startswith('caso_'))
def uno(c):
    n, f = c
    d = os.path.join(os.getcwd(), n)
    os.mkdir(d)
    try:
        f(Prova(d))
        return n, None
    except Exception:
        return n, traceback.format_exc(limit=-1)
falliti = 0
with ThreadPoolExecutor(3) as ex:
    for n, e in ex.map(uno, casi):
        if e:
            falliti += 1
            print('os_test: FAIL %s\n%s' % (n, e), file=sys.stderr)
print('os_test: %d passed, %d failed' % (len(casi) - falliti, falliti), file=sys.stderr)
sys.exit(falliti != 0)
