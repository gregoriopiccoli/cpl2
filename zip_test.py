# Le prove di zip_test.sh, eseguite in una directory provvisoria: programmi cpl2 e zipfile di Python si scambiano archivi
import os, random, shutil, struct, subprocess, sys, time, zipfile, zlib
from concurrent.futures import ThreadPoolExecutor
INT, COMP = os.environ["INT"], os.environ["COMP"]
passate = fallite = 0

def esito(nome, ok, testo=""):
    global passate, fallite
    if ok: passate += 1
    else:
        fallite += 1
        print("zip_test: FAIL", nome, str(testo)[:1500], file=sys.stderr)

def compila(nome, src):
    with open(nome + ".cpl", "w") as f: f.write("import zip\nimport file\n" + src)
    r = subprocess.run([COMP, nome + ".cpl"], capture_output=True, text=True)
    if r.returncode: sys.exit("zip_test: " + r.stderr)

def lancia(nome, *arg, cwd=None, attesa=120, prima=()):
    return subprocess.run([*prima, INT, "-c", os.path.abspath(nome) + ".pcd", *arg], capture_output=True, cwd=cwd, timeout=attesa)

def esegui(nome, src, atteso, *arg):
    compila(nome, src)
    r = lancia(nome, *arg)
    out = r.stdout.decode()
    esito(nome, r.returncode == 0 and out == atteso and not r.stderr, out + r.stderr.decode())

def leggi(p):
    with open(p, "rb") as f: return f.read()
def scrivi(p, b):
    os.makedirs(os.path.dirname(p) or ".", exist_ok=True)
    with open(p, "wb") as f: f.write(b)

caso = random.Random(7)
def dati(n): return bytes(caso.randrange(256) for _ in range(n)) if caso.random() < .5 else bytes(caso.choice(b"abc \n") for _ in range(n))

# --- cpl2 scrive, Python legge
os.mkdir("s")
contenuti = {f"s/{'sotto/' * (i % 3)}f{i}{'è' * (i % 2)}.dat": dati(caso.choice([0, 1, 100, 65535, 65536, 70000])) for i in range(30)}
for p, b in contenuti.items(): scrivi(p, b)
quando = 1700000000
for p in contenuti: os.utime(p, (quando, quando))
esegui("crea", 'var zip.Zip! z := zip.Zip()\n? z.Open("c.zip", "w"), z.Compress("s"), z.Close()\n', "truetruetrue\n")
with zipfile.ZipFile("c.zip") as z:
    esito("python legge", z.testzip() is None)
    nomi = [n for n in z.namelist() if not n.endswith("/")]
    esito("nomi", sorted("s/" + n for n in nomi) == sorted(contenuti) and z.namelist() == sorted(z.namelist(), key=lambda n: n.encode()), z.namelist())
    esito("contenuti", all(z.read(n) == contenuti["s/" + n] for n in nomi))
    esito("flag utf8", all(bool(i.flag_bits & 0x800) == (not i.filename.isascii()) for i in z.infolist()))
    esito("date", all(i.date_time[:5] == time.localtime(quando)[:5] for i in z.infolist() if not i.filename.endswith("/")))
prima = leggi("c.zip")
esegui("crea2", 'var zip.Zip! z := zip.Zip()\n? z.Open("c.zip", "w"), z.Compress("s"), z.Close()\n', "truetruetrue\n")
esito("stesso archivio", leggi("c.zip") == prima)

# --- Python scrive, cpl2 legge: compressi e no, con commenti, campi extra, descrittori dopo i dati
class SenzaRitorno:                       # un'uscita su cui non si torna indietro: le dimensioni vanno dopo i dati
    def __init__(self, f): self.f = f
    def write(self, b): return self.f.write(b)
    def flush(self): self.f.flush()
with open("p.zip", "wb") as g, zipfile.ZipFile(SenzaRitorno(g), "w") as z:
    for i, (p, b) in enumerate(contenuti.items()):
        x = zipfile.ZipInfo(p, time.localtime(quando)[:6])
        x.compress_type = zipfile.ZIP_DEFLATED if i % 2 else zipfile.ZIP_STORED
        x.comment = b"c" * (i * 7)
        x.extra = struct.pack("<HH", 0x7777, i) + b"e" * i
        z.writestr(x, b)
    z.comment = b"PK\1\2 commento"
esegui("estrai", '''var zip.Zip! z := zip.Zip()
? z.Open("p.zip"), z.Extract("out"), z.Dir().Len
var int n := 0
for each file.File! f, str! nome in z
  if zip.Crc32(nome) = zip.Crc32("out/" + nome) and f.ReadAll() <> nil
    n := n + 1
  end
end
? n
''', "truetrue30\n30\n")
esito("estratti", all(leggi("out/" + p) == b for p, b in contenuti.items()))
esito("date estratte", all(abs(os.path.getmtime("out/" + p) - quando) <= 2 for p in contenuti))
esito("niente provvisori", not [f for d, _, fs in os.walk("out") for f in fs if f.startswith(".cpl2zip")])

# --- in coda a un file: con le posizioni vere (Python) e relative (copiato in coda)
scrivi("prog", b"#!/bin/sh\n" + b"x" * 5000 + b"PK\1\2PK\3\4" * 50)
scrivi("copiato", leggi("prog") + leggi("p.zip"))
shutil.copy("prog", "aggiunto")
with zipfile.ZipFile("aggiunto", "a") as z:
    for p, b in contenuti.items(): z.writestr(p, b)
shutil.copy("prog", "nostro")
esegui("coda", '''var zip.Zip! z := zip.Zip()
for each str! n in ["copiato", "aggiunto"]
  ? z.Open(n), z.Dir().Len, z.Extract("coda/" + n), z.Close()
end
? z.Open("nostro", "x"), z.Compress("s"), z.Close(), z.Open("nostro"), z.Extract("coda/nostro/s"), z.Close()
? z.Open("nostro", "a"), z.CompressFile("prog", "in piu"), z.Close(), z.Open("nostro"), z["in piu"].ReadAll().Len
''', "true30truetrue\n" * 2 + "true" * 6 + "\n" + "true" * 4 + str(len(leggi("prog"))) + "\n")
esito("in coda", all(leggi(f"coda/{n}/{p}") == b for n in ("copiato", "aggiunto", "nostro") for p, b in contenuti.items()))
esito("il programma resta", leggi("nostro").startswith(leggi("prog")))
with zipfile.ZipFile("nostro") as z: esito("python in coda", z.testzip() is None)

# --- nomi pericolosi
nomi = ["a.txt", "../fuori.txt", "/assoluto.txt", "d/../../su.txt", "d\\..\\..\\barre.txt", "d/ok.txt", "..", "d/..", "..nome..", "e/..x/y"]
with zipfile.ZipFile("male.zip", "w") as z:
    for i, n in enumerate(nomi):
        x = zipfile.ZipInfo("x"); x.filename = n
        z.writestr(x, b"%d" % i)
esegui("pericolosi", '''var zip.Zip! z := zip.Zip()
z.Open("male.zip")
? z.Extract("m/n/sicuri"), " ", z.Error
? z["../fuori.txt"].ReadAll(), z.ExtractFile("../fuori.txt", "scelto.txt"), z.ExtractFile("../fuori.txt"), z.ExtractFile(".."), " ", z.Error
? z.Extract("m/n/piatti", keep_relative_path := false), " ", z.Error
? z.Extract("m/q/r/tutti", ["../fuori.txt", "/assoluto.txt", "d/../../su.txt", "d/ok.txt"], unsafe := true), " [", z.Error, "]"
''', "false unsafe name: ../fuori.txt\n1truetruefalse invalid name: ..\nfalse invalid name: ..\ntrue []\n")
def albero(d): return sorted(os.path.relpath(os.path.join(a, f), d) for a, _, fs in os.walk(d) for f in fs)
esito("sicuri", albero("m/n/sicuri") == ["..nome..", "a.txt", "d/ok.txt", "e/..x/y"], albero("m"))
esito("niente fuori", not os.path.exists("m/n/fuori.txt") and not os.path.exists("/assoluto.txt"))
esito("piatti", albero("m/n/piatti") == ["..nome..", "a.txt", "assoluto.txt", "barre.txt", "fuori.txt", "ok.txt", "su.txt", "y"], albero("m/n/piatti"))
esito("unsafe", albero("m/q") == ["r/fuori.txt", "r/su.txt", "r/tutti/assoluto.txt", "r/tutti/d/ok.txt"], albero("m/q"))
esito("scelto", leggi("scelto.txt") == b"1" and leggi("fuori.txt") == b"1")

# --- dati rovinati: il file di prima resta com'era
with zipfile.ZipFile("r.zip", "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("a", b"contenuto " * 1000); z.writestr("b", b"buono")
b = bytearray(leggi("r.zip")); b[45] ^= 0x55; scrivi("r.zip", b)
scrivi("dest", b"prima")
esegui("rovinato", '''var zip.Zip! z := zip.Zip()
z.Open("r.zip")
? z.ExtractFile("a", "dest"), z.Error.At("damaged") > 0, z.ExtractFile("b", "dest2")
? z.Extract("rr"), file.Exist("rr/a"), file.Exist("rr/b")
try
  ? z["a"]
catch (error e)
  ? e
end
''', "falsetruetrue\nfalsefalsetrue\nzip: 'a': the data are damaged\n")
esito("dest", leggi("dest") == b"prima" and not [f for f in os.listdir(".") if f.startswith(".cpl2zip")])

# --- cifrato, metodo sconosciuto: si dice, senza fermare gli altri
b = bytearray(leggi("p.zip")); c = b.index(b"PK\1\2")
b[c + 8] |= 1; scrivi("cifrato.zip", b)
b = bytearray(leggi("p.zip")); b[c + 10] = 12; scrivi("metodo.zip", b)
esegui("strani", '''var zip.Zip! z := zip.Zip()
for each str! n in ["cifrato.zip", "metodo.zip"]
  z.Open(n)
  ? z.Extract("strani"), " ", z.Error
  z.Close()
end
''', "false 's/f0.dat': the file is encrypted\nfalse 's/f0.dat': unsupported compression method 12\n")

# --- disco pieno, directory che non si puo' scrivere
if os.path.exists("/dev/full"):
    esegui("pieno", '''var zip.Zip! z := zip.Zip()
z.Open("p.zip")
? z.ExtractFile("s/f0.dat", "/proc/niente/x"), " ", z.Error
''', "false cannot create /proc/niente\n")
    compila("limite", 'var zip.Zip! z := zip.Zip()\n? z.Open("limite.zip", "w")\nvar bool! ok := z.Compress("s", compression_level := 0)\n? ok and z.Close()\n')
    r = subprocess.run(["bash", "-c", "trap '' XFSZ; ulimit -f 100; exec \"$0\" -c limite.pcd", INT], capture_output=True)
    esito("scrittura fallita", r.stdout == b"true\nfalse\n", r.stdout + r.stderr)

# --- 70.000 voci: oltre 65.535 serve zip64
esegui("molte", '''var zip.Zip! z := zip.Zip()
z.Open("molte.zip", "w")
for int i := 1 to 70000
  z.CompressFile("dest", "d/" + Str(i), 0)
end
? z.Close(), z.Open("molte.zip"), z.Dir().Len, z["d/70000"].ReadAll(), z.Has("d/70001")
''', "truetrue70000primafalse\n")
with zipfile.ZipFile("molte.zip") as z: esito("python molte", len(z.namelist()) == 70000 and z.read("d/65536") == b"prima")

# --- zip64 anche per un file piccolo
with zipfile.ZipFile("z64.zip", "w") as z:
    with z.open("a", "w", force_zip64=True) as f: f.write(b"ciao")
esegui("z64", 'var zip.Zip! z := zip.Zip()\n? z.Open("z64.zip"), z["a"].ReadAll()\n', "trueciao\n")

# --- archivi alterati a caso: un errore o un risultato, mai un arresto. Quello che si estrae e' giusto, o Error lo dice
compila("altera", '''import param
for each str! nome in param.Args()
  var zip.Zip! z := zip.Zip()
  if z.Open(nome)
    try
      z.Dir(true, true)
      z.Extract("alt")
      z.Extract("alt2", keep_relative_path := false)
      for each any f, str n in z
        f.ReadAll()
      end
    catch (error e)
    end
    z.Close()
    if z.Open(nome, "a")
      z.CompressFile("dest")
      z.Close()
    end
  end
end
? "fine"
''')
with zipfile.ZipFile("base1.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for i in range(6): z.writestr(f"d{i}/f{i}", dati(300))
with zipfile.ZipFile("base2.zip", "w") as z:
    with z.open("a", "w", force_zip64=True) as f: f.write(b"ciao" * 20)
    z.writestr("b/", b""); z.writestr("è", b"x")
    z.comment = b"commento"
basi = [leggi("base1.zip"), leggi("base2.zip"), leggi("molte.zip")[-1200:]]
def alterato(k):
    r = random.Random(k)
    b = bytearray(r.choice(basi))
    for _ in range(r.randint(1, 6)):
        q = r.random()
        if not b: break
        if q < .4: b[r.randrange(len(b))] = r.randrange(256)
        elif q < .6:                      # le lunghezze dell'indice e della fine
            firma = r.choice([b"PK\1\2", b"PK\5\6", b"PK\6\6", b"PK\6\7", b"PK\3\4"]); p = b.find(firma)
            if p >= 0:
                n = r.choice([1, 2, 4, 8]); d = p + r.randrange(4, 56)
                b[d:d + n] = r.choice([b"\xff" * n, b"\0" * n, r.randbytes(n)])
        elif q < .75: del b[r.randrange(len(b)):]
        elif q < .85: p = r.randrange(len(b)); del b[p:p + r.randint(1, 50)]
        else: p = r.randrange(len(b)); b[p:p] = b[p:p + r.randint(1, 80)]
    return bytes(b)
def gruppo(g):
    d = f"alt{g}"; os.mkdir(d); scrivi(d + "/dest", b"x")
    nomi = []
    for k in range(g * 100, g * 100 + 100):
        scrivi(f"{d}/{k}.zip", alterato(k)); nomi.append(f"{k}.zip")
    try: r = lancia("altera", *nomi, cwd=d)
    except subprocess.TimeoutExpired: return "timeout"
    if r.returncode or r.stdout != b"fine\n" or b"Sanitizer" in r.stderr or b"runtime error" in r.stderr: return r.stdout + r.stderr
    shutil.rmtree(d)
with ThreadPoolExecutor(4) as ex:
    for g, r in enumerate(ex.map(gruppo, range(int(os.environ.get("GRUPPI", 12))))): esito(f"alterati {g}", r is None, r)

# --- l'indice si legge una volta sola, e degli altri file non si legge niente
if os.path.exists("/proc/self/io"):
    with zipfile.ZipFile("largo.zip", "w") as z:
        for i in range(2000): z.writestr(f"cartella/{i}", bytes(5000))
        z.writestr("ultimo", b"ciao")
    compila("uno", '''func int! letti()
  result := IntVal(file.Open("/proc/self/io").Read().Substr(7))
end
var zip.Zip! z := zip.Zip()
var int! prima := letti()
? z.Open("largo.zip"), z.ExtractFile("cartella/1000"), z["ultimo"].Read()
var int! dopo := letti()
for int i := 0 to 99
  z.ExtractFile("cartella/" + Str(i))
end
? dopo - prima
? letti() - dopo
''')
    r = lancia("uno").stdout.decode().split()
    # l'archivio e' di 10 MB, l'indice di 120 KB; ogni file 5 KB, letti a blocchi
    esito("byte letti", r[0] == "truetrueciao" and int(r[1]) < 400000 and int(r[2]) < 100 * 20000, r)

if os.environ.get("GRANDE"):
    t = time.time()
    with zipfile.ZipFile("grande.zip", "w") as z:
        for i in range(100000): z.writestr(f"cartella{i % 100}/file{i}.txt", (b"%d " % i) * 800)
    compila("grande", '''import time
var zip.Zip! z := zip.Zip()
z.Open("grande.zip")
var int! a := time.Milliseconds()
? z.ExtractFile("cartella99/file99999.txt", "g.txt")
?? time.Milliseconds() - a, " ms il primo, "
a := time.Milliseconds()
for int i := 0 to 99999 step 100
  z.ExtractFile("cartella0/file" + Str(i) + ".txt", "g2.txt")
end
? time.Milliseconds() - a, " ms altri mille"
''')
    r = lancia("grande"); print(f"{os.path.getsize('grande.zip') >> 20} MB:", r.stdout.decode().split("\n", 1)[1], end="")
    esito("grande", leggi("g.txt") == b"99999 " * 800, r.stderr)
    os.remove("grande.zip")
    with open("enorme", "wb") as f: f.truncate((4 << 30) + 12345); f.seek(1 << 32); f.write(b"in fondo")
    c = 0
    esegui("enorme", '''var zip.Zip! z := zip.Zip()
? z.Open("e.zip", "w"), z.CompressFile("enorme", compression_level := 0), z.CompressFile("dest"), z.Close()
? z.Open("e.zip"), z["dest"].ReadAll(), z.ExtractFile("enorme", "enorme2"), file.Size("enorme2"), zip.Crc32("enorme") = zip.Crc32("enorme2")
''', "truetruetruetrue\ntrueprimatrue4294979641true\n")
    with zipfile.ZipFile("e.zip") as z: esito("python enorme", z.getinfo("enorme").file_size == (4 << 30) + 12345 and z.read("dest") == b"prima")

print(f"zip_test: {passate} passed, {fallite} failed")
sys.exit(fallite > 0)
