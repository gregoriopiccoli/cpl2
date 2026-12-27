#!/usr/bin/env python3
# change eventi: programmi a caso con un emittente (modifies, pre, until, invariante), osservatori di classe, derivati e del modulo, che
# si collegano e scollegano. L'interprete contro un modello in Python; poi verify: quello che dice "proved" (senza ipotesi) non deve
# fallire nell'esecuzione: assert, pre, invarianti, e per ogni osservatore il modifies dell'evento e il suo pre alla fine.
# uso: eventi_casuali.py <primo seme> <quanti> <dir> <interprete> [<verify>]
import random,subprocess,sys,os,re
from concurrent.futures import ThreadPoolExecutor
primo,quanti,dirp,interp=int(sys.argv[1]),int(sys.argv[2]),*map(os.path.abspath,sys.argv[3:5])
ver=os.path.abspath(sys.argv[5]) if len(sys.argv)>5 else None
comp=os.path.join(os.path.dirname(os.path.abspath(__file__)),"cpl2-comp")
os.makedirs(dirp,exist_ok=True)
class Err(Exception):
    def __init__(s,riga,msg): s.riga,s.msg=riga,msg
class Ogg:
    def __init__(s,cls): s.cls=cls; s.a=1; s.b=2; s.n=0; s.t=None; s.oss={"e0":[],"e1":[]}
class Prog:
    def __init__(s,seme):
        r=s.r=random.Random(seme); s.nome=f"ev{seme}"; s.righe=[]; s.viol=[]; s.out=[]
        s.g={"g1":1,"g2":2}
        s.mod={e:r.choice([None,[],[],["this.a"],["this.b"],["g1"],["this.a","g1"],["this"]]) for e in ("e0","e1")}
        s.pre={"e0":r.choice([None,"v = a","v >= 0","a >= 0","v < g2 + 4"]),"e1":r.choice([None,"a >= 0","b < 9"])}
        s.unt={"e0":r.choice([None,None,"a > 5","v > 3"]),"e1":r.choice([None,"r > 3","r > 3 or a > 5"])}
        s.inv=r.random()<.4
        s.campo=r.choice(["n","n","a"])               # l'attributo dell'osservatore: anche con il nome di uno dell'emittente
        s.genera()
    def riga(s,t): s.righe.append(t); return len(s.righe)
    # ---- espressioni: testo, valutate in Python con gli stessi nomi
    def val(s,e,amb):
        e=re.sub(r"(?<![<>])=","==",e)
        return eval(e.replace("t.a","t_a").replace("t.b","t_b"),{},amb)
    def corpo(s,dove,nomi,evento=None):
        r=s.r; out=[]
        ex=lambda: r.choice([r.choice(nomi),str(r.randint(-1,6)),r.choice(nomi)+" + 1","g1","g2"])
        for _ in range(r.randint(1,4)):
            c=r.randrange(12)
            if dove=="E":
                if c<3: x=r.choice(["a","b"]); e=ex(); out.append(("att",s.riga(f"    {x} := {e}"),x,e))
                elif c<6: e=ex(); out.append(("emette",s.riga(f"    e0({e})"),"e0",e))
                elif c<8: out.append(("emette",s.riga("    e1(@l)"),"e1",None))
            else:
                if c<2: e=ex(); out.append(("suo",s.riga(f"    {s.campo} := {e}") if dove=="O" else s.riga(f"    g2 := {e}"),"g2" if dove=="M" else None,e))
                elif c<4: x=r.choice(["a","b"]); e=ex(); out.append(("scrive",s.riga(f"    {'t' if dove=='O' else 'w'}.{x} := {e}"),x,e))
                elif c<5: e=ex(); out.append(("set",s.riga(f"    {'t' if dove=='O' else 'w'}.metti({e})"),None,e))
                elif c<6 and evento=="e1": out.append(("rif",s.riga("    r := r + 2"),None,None))
                elif c<7 and dove=="O": out.append(("stacca",s.riga("    t := nil"),None,None)); break
                elif c<8 and r.random()<.4: out.append(("raise",s.riga('    raise("no")'),None,None)); break
            if c==8: x=r.choice(["g1","g2"]); e=ex(); out.append(("glob",s.riga(f"    {x} := {e}"),x,e))
            if dove=="E" and r.random()<.35:               # quello che resta noto dopo un'emissione
                x=r.choice(["a","b","g1"]); k=str(r.randint(0,5)); ev=r.choice(["e0","e1"])
                out.append(("glob" if x=="g1" else "att",s.riga(f"    {x} := {k}"),x,k))
                out.append(("emette",s.riga(f"    e0({k})" if ev=="e0" else "    e1(@l)"),ev,k if ev=="e0" else None))
                out.append(("assert",s.riga(f"    assert {x} = {k}"),f"{x} = {k}",None))
            if c>8:
                k=r.choice(nomi); e=r.choice([ex(),k]); op=r.choice(["=","=","<=",">="])
                out.append(("assert",s.riga(f"    assert {k} {op} {e}"),f"{k} {op} {e}",None))
        return out
    def genera(s):
        r=s.r; R=s.riga
        R("var int! g1 := 1"); R("var int! g2 := 2"); R("class E"); R("  var int! a := 1"); R("  var int! b := 2")
        s.rinv=R("  invariant b >= 0") if s.inv else 0
        s.rev={}
        for e,p in (("e0","int! v"),("e1","int!@ r")):
            m=s.mod[e]
            s.rev[e]=R(f"  event {e}({p})"+("" if m is None else " modifies "+(", ".join(m) or "nil"))+(f" {s.pre[e]} >>" if s.pre[e] else "")+(f" until {s.unt[e]}" if s.unt[e] else ""))
        R("  proc metti(int! x)"); R("    a := x"); R("  end")
        s.met={}
        for i in range(3):
            R(f"  proc m{i}(int! x)"); R("    var int! l := 1")
            s.met[f"m{i}"]=s.corpo("E",["a","b","x","l"]); R("  end")
        R("end")
        s.cor={}
        def osserva(cls,p,ev,dich,corto):
            par="" if corto else ("int! v" if ev=="e0" else "int!@ r")
            rg=R(f"  proc {p}({par})"+(f" observer t.{ev}" if dich else ""))
            pp=None
            if r.random()<.15: pp=(R(f"    pre {s.campo} < 5"),f"{s.campo} < 5")
            R(f'    ? "{cls}.{p} ", {s.campo}')
            nomi=[s.campo,"t.a","t.b"]+([] if corto else ["v" if ev=="e0" else "r"])
            c=s.corpo("O",nomi,None if corto else ev); fine=R("  end")
            s.cor[(cls,p)]=(rg,fine,pp,c,ev,corto)
        R("class O"); R("  var E t"); R(f"  var int! {s.campo} := 0")
        s.ossO=[]
        for p in ["p","q"][:r.randint(1,2)]:
            ev=r.choice(["e0","e1"]); corto=r.random()<.2; osserva("O",p,ev,True,corto); s.ossO.append((p,ev,corto))
        R("end"); R("class D(O)")
        for p,ev,corto in s.ossO:
            if r.random()<.6: osserva("D",p,ev,False,corto)
        R("end")
        s.modu=r.random()<.5
        R("var E w")
        if s.modu:
            ev=r.choice(["e0","e1"]); rg=R(f"proc z({'int! v' if ev=='e0' else 'int!@ r'}) observer w.{ev}"); R('    ? "z"')
            c=s.corpo("M",["w.a","w.b","v" if ev=="e0" else "r"],ev); s.cor[("M","z")]=(rg,R("end"),None,c,ev,False)
        s.az=[]
        R("var E! x0 := E()"); R("var E! x1 := E()")
        s.oggs=[r.choice("OD") for _ in range(3)]
        for i,c in enumerate(s.oggs): R(f"var {c}! o{i} := {c}()")
        for _ in range(12):
            c=r.randrange(10)
            if c<4: i=r.randrange(3); x=r.choice(["x0","x0","x1","nil"]); s.az.append(("lega",R(f"o{i}.t := {x}"),i,x))
            elif c==4: x=r.choice(["x0","x1"]); s.az.append(("w",R(f"w := {x}"),None,x))
            else:
                x,m,v=r.choice(["x0","x0","x1"]),r.choice(["m0","m1","m2"]),r.randint(-1,6)
                R("try"); l=R(f"  {x}.{m}({v})"); R("catch (error err)"); R('  ? err.Line(), " ", err.Message()'); R("end")
                R(f'? {x}.a, " ", {x}.b, " ", g1, " ", g2'); s.az.append(("chiama",l,x,m,v))
    # ---- il modello
    def collega(s,o,x):
        if x is o.t: return
        if o.t is not None:
            for l in o.t.oss.values(): l[:]=[y for y in l if y[0] is not o]
        o.t=x
        if x is not None:
            for p,ev,_ in s.ossO: x.oss[ev].append((o,p))
    def invariante(s,x,riga,chi):
        if s.inv and x.b<0:
            s.viol.append((riga,"invariant of E")); raise Err(riga,f"{chi}: the invariant of line {s.rinv} of {s.nome}.E is false")
    def precond(s,x,ev,arg):
        return s.pre[ev] is None or s.val(s.pre[ev],{"a":x.a,"b":x.b,"v":arg[0],"r":arg[0],**s.g})
    def emetti(s,x,ev,arg,riga):
        s.invariante(x,riga,ev)
        primo=True
        for o,p in list(x.oss[ev])+[None]*0:
            if not s.precond(x,ev,arg): s.falso(ev,riga if primo else None)
            if not any(y[0] is o and y[1]==p for y in x.oss[ev]): continue
            chi="M" if o is None else o.cls if (o.cls,p) in s.cor else "O"
            c=s.cor[(chi,p)]; prima=(x.a,x.b,s.g["g1"],s.g["g2"])
            try: s.osservatore(o,x,c,list(arg) if ev=="e0" else arg)
            finally:
                dopo=(x.a,x.b,s.g["g1"],s.g["g2"]); m=s.mod[ev]
                if m is not None:
                    for i,n in enumerate(("this.a","this.b","g1","g2")):
                        if prima[i]!=dopo[i] and n not in m and not ("this" in m and i<2): s.viol.append((c[0],f"modifies of E.{ev}"))
            if not s.precond(x,ev,arg): s.viol.append((c[1],f"pre of E.{ev} at the end"))
            primo=False
            if s.unt[ev] and s.val(s.unt[ev],{"a":x.a,"b":x.b,"v":arg[0],"r":arg[0],**s.g}): return
        if not s.precond(x,ev,arg): s.falso(ev,riga if primo else None)
    def falso(s,ev,riga):
        if riga: s.viol.append((riga,f"pre of E.{ev}"))
        raise Err(s.rev[ev],f"pre: {s.pre[ev]}")
    def osservatore(s,o,x,c,arg):
        rg,fine,pp,corpo,ev,corto=c
        def amb():
            d=dict(s.g); d["v"]=d["r"]=arg[0]
            t=o.t if o else x
            if o: d[s.campo]=o.n
            if t: d["t_a"],d["t_b"]=t.a,t.b
            return d
        if pp and not s.val(pp[1],amb()): s.viol.append((pp[0],"when observing")); raise Err(pp[0],"pre failed")
        s.out.append("z" if o is None else f"{'D' if c is s.cor.get(('D','p')) or c is s.cor.get(('D','q')) else 'O'}.{'p' if c in (s.cor.get(('O','p')),s.cor.get(('D','p'))) else 'q'} {o.n}")
        for k,riga,a,e in corpo:
            v=lambda: s.val(e.replace("w.","t."),amb())
            if k=="suo":
                if o: o.n=v()
                else: s.g["g2"]=v()
            elif k=="scrive": setattr(x,a,v()); s.invariante(x,riga,a)
            elif k=="set": x.a=v(); s.invariante(x,riga,"metti")
            elif k=="rif": arg[0]+=2
            elif k=="stacca": s.collega(o,None)
            elif k=="raise": raise Err(riga,"no")
            elif k=="glob": s.g[a]=v()
            elif not s.val(a.replace("w.","t."),amb()): s.viol.append((riga,"assert")); raise Err(riga,"assert failed")
    def esegui(s):
        X={"x0":Ogg("E"),"x1":Ogg("E"),"nil":None}; O=[Ogg(c) for c in s.oggs]; w=None
        for z in s.az:
            if z[0]=="lega": s.collega(O[z[2]],X[z[3]]); continue
            if z[0]=="w":
                if X[z[3]] is w: continue
                if s.modu:
                    ev=s.cor[("M","z")][4]
                    if w: w.oss[ev]=[y for y in w.oss[ev] if y[0] is not None]
                    X[z[3]].oss[ev].append((None,"z"))
                w=X[z[3]]; continue
            _,riga,xn,m,v=z; x=X[xn]; l=[1]
            try:
                for k,rg,a,e in s.met[m]:
                    amb=lambda: {"a":x.a,"b":x.b,"x":v,"l":l[0],**s.g}
                    if k=="att": setattr(x,a,s.val(e,amb()))
                    elif k=="glob": s.g[a]=s.val(e,amb())
                    elif k=="emette": s.emetti(x,a,l if a=="e1" else [s.val(e,amb())],rg)
                    elif k=="assert" and not s.val(a,amb()): s.viol.append((rg,"assert")); raise Err(rg,"assert failed")
                s.invariante(x,riga,m)
            except Err as q: s.out.append(f"{q.riga} {q.msg}")
            s.out.append(f"{x.a} {x.b} {s.g['g1']} {s.g['g2']}")
def lancia(c): return subprocess.run(c,cwd=dirp,capture_output=True,text=True,timeout=120)
def prova(seme):
    p=Prog(seme); f=os.path.join(dirp,p.nome)
    open(f+".cpl","w").write("\n".join(p.righe)+"\n")
    c=lancia([comp,p.nome+".cpl"])
    if c.returncode: return [f"{p.nome}: compiler: {c.stderr}"],0,0
    p.esegui()
    x=lancia([interp,"-c",p.nome+".pcd"])
    att="\n".join(p.out)
    if x.returncode or x.stdout.strip()!=att:
        a,b=x.stdout.strip().split("\n"),p.out
        i=next((i for i in range(min(len(a),len(b))) if a[i]!=b[i]),min(len(a),len(b)))
        return [f"{p.nome}: output line {i+1}: {a[i:i+1]} expected {b[i:i+1]} {x.stderr}"],0,0
    if not ver: return [],0,0
    v=lancia([ver,"--all",p.nome+".pcd"])
    if not v.stdout.rstrip().split("\n")[-1].startswith("verify:"): return [f"{p.nome}: verify: {v.stdout[-200:]} {v.stderr}"],0,0
    pro=re.findall(r"^\w+:(\d+): (.*) proved$",v.stdout,re.M); pro=[(int(a),b) for a,b in pro if not b.endswith("not")]
    # un "invariant of" proved solo senza ipotesi; piu' obblighi uguali sulla stessa riga: contano se sono tutti proved
    altri={(int(a),b) for a,b in re.findall(r"^\w+:(\d+): (.*?) (?:not proved|refuted|proved assuming .*)$",v.stdout,re.M)}
    err=[]
    for riga,che in sorted(set(p.viol)):
        for a,b in set(pro):
            if a==riga and (b==che or (che=="when observing" and che in b)) and (a,b) not in altri: err.append(f"{p.nome}:{riga}: {b} proved, but it fails")
    utili=[b for a,b in pro if b=="assert" or b.startswith(("pre of","modifies of","invariant of"))]
    return err,len(utili),len(p.viol)
with ThreadPoolExecutor(4) as q: ris=list(q.map(prova,range(primo,primo+quanti)))
for r in ris:
    for e in r[0]: print(e)
n=sum(len(r[0]) for r in ris)
print(f"eventi: {quanti} programs, {sum(r[1] for r in ris)} obligations proved, {sum(r[2] for r in ris)} failures at run time, {n} errors")
sys.exit(1 if n else 0)
