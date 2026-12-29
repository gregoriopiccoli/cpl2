#!/usr/bin/env python3
# change libreria-sqlite: valori a caso scritti da python e letti da cpl2 in una classe, riscritti da cpl2 con i parametri e riletti
# da python: devono essere gli stessi. Lo lancia sqlite_test.sh. Uso: sqlite_casuali.py <dir> <interprete> <compilatore> <lib>
import os,random,sqlite3,subprocess,sys,datetime as D
dirp,interp,comp,lib=sys.argv[1:5]
r=random.Random(int(os.environ.get("SEME","1")))
os.chdir(dirp)
if os.path.exists("caso.db"): os.remove("caso.db")
def testo(): return "".join(r.choice("abc '\"?;%_\n\tàè€😀-1") for _ in range(r.randint(0,12)))
def istante():
    d=D.datetime(1,1,1)+D.timedelta(days=r.randrange(3652058),seconds=r.randrange(86400))
    return d.isoformat(" ")+(f".{r.randint(1,999):03}" if r.random()<.3 else "")
def riga(i):
    v=[i,r.choice([0,1,-1,2**63-1,-2**63,r.randint(-10**6,10**6)]),r.choice([0.0,1.5,1e300,r.uniform(-1e6,1e6),float(r.randint(0,99))]),testo(),r.randint(0,1),
       istante()[:10],istante(),istante()[11:]]
    return [v[0]]+[None if r.random()<.15 else x for x in v[1:]]
righe=[riga(i) for i in range(3000)]
c=sqlite3.connect("caso.db"); COL="(id int, i int, f real, s text, b int, d text, t text, o text)"
c.execute("create table a "+COL); c.execute("create table z "+COL)
c.executemany("insert into a values (?,?,?,?,?,?,?,?)",righe); c.commit(); c.close()
open("caso.cpl","w").write('''import sqlite
class R
  var int! id := -1
  var int i
  var float f
  var str s
  var bool b
  var date d
  var datetime t
  var clocktime o
end
var sqlite.Connection! c := sqlite.DB("caso.db").Connect()
c.Exec("begin")
for each R! x in c.Query[R]("select * from a order by id").Rows()
  c.Exec("insert into z values (?, ?, ?, ?, ?, ?, ?, ?)", x.id, x.i, x.f, x.s, x.b, x.d, x.t, x.o)
end
c.Exec("commit")
''')
for cmd in ([comp,"caso.cpl"],[interp,"-c","--path",lib,"caso"]):
    x=subprocess.run(cmd,capture_output=True,text=True)
    if x.returncode: print(x.stdout,x.stderr); sys.exit(1)
lette=[list(x) for x in sqlite3.connect("caso.db").execute("select * from z order by id")]
if lette==righe: print("ok")
else:
    print(len(righe),len(lette))
    for a,b in [p for p in zip(righe,lette) if p[0]!=p[1]][:5]: print(a,b,sep="\n")
