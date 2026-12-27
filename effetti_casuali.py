#!/usr/bin/env python3
# change attributi-negli-effetti: classi a caso (basi, derivate, inherited, stati, contratti, @, contenitori, oggetti in un
# attributo). cpl2-verify --effects da' le liste di ogni metodo; l'interprete lo esegue su un oggetto e su uno uguale con un valore
# diverso in quello che il metodo non dovrebbe leggere:
#  - quello che cambia sta in modifies;
#  - quello che non sta in reads non cambia ne' l'uscita ne' il resto.
# uso: effetti_casuali.py <primo seme> <quanti> <dir> <interprete> <verify>
import random,subprocess,sys,os,re
from concurrent.futures import ThreadPoolExecutor
primo,quanti,dirp,interp,ver=int(sys.argv[1]),int(sys.argv[2]),*map(os.path.abspath,sys.argv[3:6])
comp=os.path.join(os.path.dirname(os.path.abspath(__file__)),"cpl2-comp")
VARI=["n","m","k","l","p","g1","g2"]            # attributi (l array, p oggetto), variabili del modulo
VISTA='Str(o.n)+" "+Str(o.m)+" "+Str(o.k)+" "+o.l.Print()+" "+Str(o.p.x)+" "+Str(g1)+" "+Str(g2)'
def programma(r):
    out=["var int! g1 := 1, g2 := 2","class Punto","  var int! x := 0","end",
         "proc tocca(int!@ r, int! v)","  r := v","end","proc suP(Punto! q)","  ? q.x","end",
         "func int! somma(int! a, int! b) pure","  result := a + b","end"]
    A=["n","m","k"]
    def att(): return r.choice(["","this."])+r.choice(A)
    def espr(p=0):
        c=r.randrange(9)
        if c<3: return att()
        if c==3: return r.choice(["g1","g2"])
        if c==4: return r.choice(["","this."])+"l.Len"
        if c==5: return r.choice(["","this."])+"p.x"
        if c==6 and p<2: return f"({espr(p+1)} - {espr(p+1)})"
        if c==7 and p<2: return f"somma({espr(p+1)}, {espr(p+1)})"
        return str(r.randrange(9))
    def istr(ind,altri,p=0):
        c=r.randrange(14); s=" "*ind
        if c<4: return [f"{s}{att()} := {espr()}"]
        if c==4: return [f"{s}{r.choice(['g1','g2'])} := {espr()}"]
        if c==5: return [f"{s}{r.choice(['','this.'])}l.Append({espr()})"]
        if c==6: return [f"{s}{r.choice(['','this.'])}l[0] := {espr()}"]
        if c==7: return [f"{s}{r.choice(['','this.'])}p.x := {espr()}"]
        if c==8: return [f"{s}tocca(@{r.choice(A+['g1'])}, {espr()})"]
        if c==9: return [f"{s}? {espr()}"]
        if c==10 and altri: return [f"{s}{altri()}"]
        if c==11 and p<2: return [f"{s}if {espr()} > {espr()}"]+istr(ind+2,altri,p+1)+[s+"end"]
        if c==12 and p<2: return [f"{s}for int i{ind} := 1 to 2"]+istr(ind+2,altri,p+1)+[s+"end"]
        if c==13: return [f"{s}suP({r.choice(['','this.'])}p)"]
        return [f"{s}{att()} := {espr()} + 1"]
    def metodo(nome,altri,ind=2):
        b=[" "*ind+f"proc {nome}()"]
        if r.random()<.25: b.append(" "*ind+f"  post {espr()} <> 123456")
        for _ in range(r.randint(1,4)): b+=istr(ind+2,altri)
        return b+[" "*ind+"end"]
    out+=["class A","  var int! n := 3, m := 4","  var array[int]! l := [7]","  var Punto! p := Punto()","  var int! k := 5"]
    for i in range(3): out+=metodo(f"a{i}",None)
    if r.random()<.5:
        out+=[f"  with {r.choice(A)} > -1000000 Su"]+metodo("s0",None,4)+["  end"]
    else: out+=metodo("s0",None)
    out+=["end","class B(A)"]
    for i in range(3):
        nome=r.choice([f"b{i}",f"a{i}"])
        out+=metodo(nome,lambda nome=nome: "inherited()" if nome[0]=="a" and r.random()<.6 else f"inherited.{r.choice(['a0','a1','a2','s0'])}()")
    out.append("end")
    return "\n".join(out)+"\n"
def lancia(c,d): return subprocess.run(c,cwd=d,capture_output=True,text=True,timeout=60)
CAMBIA={"n":"o.n := 1001","m":"o.m := 1002","k":"o.k := 1003","l":"o.l.Append(77)","p":"o.p.x := 1004","g1":"g1 := 1005","g2":"g2 := 1006"}
def prova(seme):
    src=programma(random.Random(seme)); nome=f"e{seme}"; f=os.path.join(dirp,nome)
    open(f+".cpl","w").write(src)
    c=lancia([comp,nome+".cpl"],dirp)
    if c.returncode: return [f"{nome}: compiler: {c.stderr}"],0,0
    eff={}
    for m,s,l in re.findall(r"^\w+:\d+: (reads|modifies) of (\S+): (.*)$",lancia([ver,"--effects",nome+".pcd"],dirp).stdout,re.M):
        eff.setdefault(s,{})[m]=None if l.startswith("not known") else {x.replace("this.","") for x in l.split(", ") if x!="nil"}
    err,noti,totale,casi,corpo=[],0,0,[],[src]
    for q,e in eff.items():
        if "." not in q: continue
        totale+=1
        if e["reads"] is None or e["modifies"] is None: continue
        noti+=1
        cls,met=q.split(".")
        for v in [None]+[x for x in VARI if x not in e["reads"]]:
            casi.append((q,v))
            corpo.append(f'''begin
  g1 := 1
  g2 := 2
  var {cls}! o := {cls}()
  {CAMBIA[v] if v else ""}
  ? "#1 ", {VISTA}
  try
    o.{met}()
  catch (error x)
    ? "errore ", x.Message()
  end
  ? "#2 ", {VISTA}
end
''')
    open(f+"_x.cpl","w").write("\n".join(corpo))
    c=lancia([comp,nome+"_x.cpl"],dirp)
    if c.returncode: return [f"{nome}_x: compiler: {c.stderr}"],0,0
    x=lancia([interp,"--contracts",nome+"_x.pcd"],dirp)
    if x.returncode: return [f"{nome}_x: {x.stderr}"],0,0
    pezzi=x.stdout.split("#1 ")[1:]
    if len(pezzi)!=len(casi): return [f"{nome}_x: {len(pezzi)} runs, expected {len(casi)}"],0,0
    def val(t):
        m=re.match(r"(\S+) (\S+) (\S+) (\[.*\]) (\S+) (\S+) (\S+)$",t.strip()); return dict(zip(VARI,m.groups()))
    base={}
    for (q,v),t in zip(casi,pezzi):
        testa,_,resto=t.partition("\n"); uscita,_,fine=resto.partition("#2 ")
        a,b=val(testa),val(fine)
        camb={w:b[w] for w in VARI if a[w]!=b[w]}
        for w in camb:
            if w not in eff[q]["modifies"]: err.append(f"{nome}: {q} modifies {w}, not in the list")
        if v is None: base[q]=(uscita,b); continue
        u0,b0=base[q]
        if u0!=uscita or any(b0[w]!=b[w] for w in VARI if w!=v): err.append(f"{nome}: {q} reads {v}, not in the list")
    return err,noti,totale
with ThreadPoolExecutor(4) as p: R=list(p.map(prova,range(primo,primo+quanti)))
for r in R:
    for e in r[0]: print(e)
n=sum(len(r[0]) for r in R)
print(f"effetti: {quanti} programs, {sum(r[1] for r in R)} of {sum(r[2] for r in R)} methods with known lists, {n} errors")
sys.exit(1 if n else 0)
