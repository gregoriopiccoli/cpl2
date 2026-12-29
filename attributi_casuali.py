#!/usr/bin/env python3
# change attributi-per-nome: lo stesso programma a caso scritto in tre modi: o.x, o.LoadAttr("x") e o.LoadAttr(n) con n un
# parametro (e cosi' le scritture). I tre devono stampare le stesse cose e fermarsi sulla stessa riga con lo stesso errore;
# per verify il nome costante da' lo stesso rapporto del punto, e nessun assert o tipo proved e' la riga dell'errore.
# uso: attributi_casuali.py <primo seme> <quanti> <dir> <interprete> <verify>
import random,subprocess,sys,os,re
from concurrent.futures import ThreadPoolExecutor
primo,quanti,dirp,interp,ver=int(sys.argv[1]),int(sys.argv[2]),*map(os.path.abspath,sys.argv[3:6])
comp=os.path.join(os.path.dirname(os.path.abspath(__file__)),"cpl2-comp")
os.makedirs(dirp,exist_ok=True)
NOMI=["x","y","f","s","v","acc","cost","g","p","S","m","zz"]
def programma(seme,modo):
    r=random.Random(seme)
    nome=lambda n: f'"{n}"' if modo==1 else "n_"+n
    L=lambda o,n: f"{o}.{n}" if modo==0 else f"{o}.LoadAttr({nome(n)})"
    W=lambda o,n,v: f"{o}.{n} := {v}" if modo==0 else f"{o}.StoreAttr({nome(n)}, {v})"
    inv,der=r.random()<.4,r.random()<.5
    P=", ".join("str! n_"+n for n in NOMI)          # uguali nei tre modi: le righe e gli ingressi non cambiano
    A=", ".join("n_"+n for n in NOMI)
    def intero(o):
        c=r.randrange(6)
        if c<2: return str(r.randint(-2,5))
        if c==2: return "g"
        return L(o(),r.choice(["x","y","acc","x"]))
    def valore(o,n):
        if r.random()<.06: return r.choice(['"t"',"nil","2.5","[1]"])
        if n=="s": return r.choice(['"a"','"b"'])
        if n=="v": return r.choice(["[1]","[2, 3]"])
        if n=="p": return "nil" if r.random()<.3 else o()
        return intero(o)
    def istr(ind,o,prof=0):
        s=" "*ind; c=r.randrange(17)
        if c<5:
            n=r.choice(["x","y","x","y","f","s","v","acc","g","p"]+(["cost","m","zz","S"] if r.random()<.25 else []))
            return [s+W(o(),n,valore(o,n))]
        if c<7: return [f"{s}? {L(o(),r.choice(NOMI[:10]+(['zz'] if r.random()<.1 else [])))}"]
        if c<11:
            q=o(); n=r.choice(["x","y","x","acc"])
            return [f"{s}assert {q}.{n} {r.choice(['=','>=','<='])} {r.randint(-1,4)}"] if r.random()<.35 else \
                   [f"{s}{q}.{n} := {(k:=r.randint(0,4))}"]+(istr(ind,o,prof+1) if prof<2 else [])+[f"{s}assert {q}.{n} = {k}"]
        if c==11: return [f"{s}g := {intero(o)}"]+(istr(ind,o,prof+1) if prof<2 else [])+[f"{s}assert g >= {r.randint(-2,2)}"]
        if c==12: return [f"{s}{L(o(),'v')}.Append({intero(o)})"]
        if c==13: return [f"{s}{L(o(),'m')}({r.randint(0,3)})"]
        if c==14 and prof<2: return [f"{s}if {intero(o)} > {intero(o)}"]+istr(ind+2,o,prof+1)+[s+"end"]
        if c==15 and prof<2: return [f"{s}for int i{ind} := 1 to 2"]+istr(ind+2,o,prof+1)+[s+"end"]
        if c==16 and o()!="this": return [f"{s}{r.choice(['a','b'])}.fai({A})"]
        return [s+W(o(),"y",str(r.randint(0,4)))]
    out=["var int! g := 0","class A","  var int x := 1, y := 2","  var float f","  var str! s := \"\"","  var array[int]! v := [0]",
         "  var A p","  const int cost := 7"]
    if inv: out.append("  invariant y <> 3")
    out+=["  func int get_acc()","    result := x","  end","  proc set_acc(int n)","    y := n","  end",
          "  proc m(int! n)","    x := n","  end","  with x > 0 S","    var int g","  end",f"  proc fai({P})"]
    for _ in range(r.randint(1,3)): out+=istr(4,lambda:"this")
    out+=["  end","end"]
    if der: out+=["class B(A)","  var int w := 0","  proc m(int! n)","    x := n + 1","  end","end"]
    out+=[f"proc corpo(A! a, A! b, {P})"]
    for _ in range(r.randint(3,8)): out+=istr(2,lambda:r.choice(["a","b","c"]))
    i=len(out)-1
    while not out[i].startswith("proc corpo"): i-=1
    out.insert(i+1,"  var A! c := A()")
    out+=["end","var A! u := A(), w := "+("B()" if der else "A()"),
          f"corpo(u, {r.choice(['w','u'])}, "+", ".join(f'"{n}"' for n in NOMI)+")",'? g, " ", u.x, " ", u.y, " ", w.x, " ", w.y, " ", u.v']
    return "\n".join(out)+"\n"
def lancia(c): return subprocess.run(c,cwd=dirp,capture_output=True,text=True,timeout=60)
def pulito(t,nome): return t.replace(nome,"prog")
def prova(seme):
    err,usc,rap,errore=[],[],[],None
    for modo in range(3):
        nome=f"a{seme}_{modo}"
        open(os.path.join(dirp,nome+".cpl"),"w").write(programma(seme,modo))
        c=lancia([comp,nome+".cpl"])
        if c.returncode: return [f"{nome}: compiler: {c.stderr}"],0,0,0
        x=lancia([interp,"-c",nome+".pcd"])
        if re.search(r"^\S+: class ",x.stderr): err.append(f"{nome}: the program does not start: {x.stderr}")
        usc.append(pulito(x.stdout+x.stderr,nome))
        if x.returncode not in (0,1): err.append(f"{nome}: exit code {x.returncode}")
        v=lancia([ver,"--all",nome+".pcd"])
        if v.returncode not in (0,1): err.append(f"{nome}: verify: {v.stderr}")
        rap.append(pulito(v.stdout,nome))
        m=re.search(r"^prog:(\d+): (assert failed|(\w+): value .* is not compatible)",pulito(x.stderr,nome),re.M)
        if m:
            errore=m
            ob="assert" if m[2]=="assert failed" else "type of "+m[3]
            if re.search(rf"^prog:{m[1]}: {ob} proved",rap[-1],re.M): err.append(f"{nome}: {m[0]}: but it is proved")
    if len(set(usc))!=1: err.append(f"a{seme}: different outputs:\n"+"\n--\n".join(usc))
    # il controesempio lo sceglie il solver
    esiti=[re.sub(r"\n  (possible )?counterexample:.*","",t) for t in rap]
    if esiti[0]!=esiti[1]: err.append(f"a{seme}: verify, the constant name and the dot differ:\n{esiti[0]}--\n{esiti[1]}")
    return err,errore is not None,*(len(re.findall(r" assert proved",rap[k])) for k in (1,2))
if __name__=="__main__":
    with ThreadPoolExecutor(4) as p: R=list(p.map(prova,range(primo,primo+quanti)))
    n=0
    for q in R:
        for e in q[0]: n+=1; print(e)
    print(f"attributi: {quanti} programs, {sum(q[1] for q in R)} stopped by an assert or a type, asserts proved: {sum(q[2] for q in R)} with the name, {sum(q[3] for q in R)} without, {n} errors")
    sys.exit(1 if n else 0)
