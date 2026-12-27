#!/usr/bin/env python3
# Programmi a caso con nomi T! senza valore iniziale (change uso-prima-assegnazione): un modello in Python dice dove ci si
# ferma; l'interprete con -c (e, con una cartella con le intestazioni, il codice tradotto) deve dire lo stesso, e un obbligo
# "proved" di verify non deve mai fallire.
# Uso: uso_prima_casuali.py <primo seme> <quanti> <cartella> <interprete> [<verify>] [nativo]
import os,random,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
primo,quanti,cartella,interprete=int(sys.argv[1]),int(sys.argv[2]),os.path.abspath(sys.argv[3]),os.path.abspath(sys.argv[4])
verify=os.path.abspath(sys.argv[5]) if len(sys.argv)>5 and sys.argv[5]!='-' else None
nativo='nativo' in sys.argv[6:]
comp=os.path.join(os.path.dirname(interprete),'cpl2-comp')
class Errore(Exception): pass
TESTA='''proc scrive(int!@ x)
  x := 5
end
proc forse(bool! b, int!@ x)
  if b
    x := 6
  end
end
proc cresce(int!@ x)
  x := x + 1
end
'''
class Prog:
    def __init__(s,seme):
        s.r=random.Random(seme); s.righe=[]; s.attr=['a','b','c'][:s.r.randint(1,3)]
    def riga(s,t): s.righe.append(t); return len(s.righe)
    # un'istruzione e' una funzione che gira sul modello
    def blocco(s,ind,nomi,prof,n):
        return [s.istr(ind,nomi,prof) for _ in range(n)]
    def istr(s,ind,nomi,prof):
        r=s.r; k=r.random(); p='  '*ind; x=r.choice(nomi)
        def leggi(a,l,o=None):
            v=a['v'][x if o is None else o]
            if v is None: raise Errore((l,(x if o is None else o).split('.')[-1]))
            return v
        if k<.3:
            c=r.randint(0,9); s.riga(f'{p}{x} := {c}')
            return lambda a: a['v'].__setitem__(x,c)
        if k<.45:
            l=s.riga(f'{p}? {x}')
            return lambda a: a['out'].append(str(leggi(a,l)))
        if k<.55:
            y=r.choice(nomi); l=s.riga(f'{p}{x} := {y} + 1')
            return lambda a: a['v'].__setitem__(x,leggi(a,l,y)+1)
        if k<.65 and '.' not in x and not (x in s.attr):
            f=r.choice(['scrive','forse','cresce']); b=r.choice(['true','false','p'])
            l=s.riga(f'{p}{f}({b+", " if f=="forse" else ""}@{x})')
            def chiama(a):
                if f=='scrive': a['v'][x]=5
                elif f=='forse':
                    if b=='true' or (b=='p' and a['p']): a['v'][x]=6
                else:
                    if a['v'][x] is None: raise Errore((10,'x'))
                    a['v'][x]+=1
            return chiama
        if k<.65 and x in s.attr:                       # codice che verify non segue: un attributo gia' assegnato resta tale
            s.riga(p+'tocca()')
            return lambda a: a['v'].__setitem__('a',7)
        if k<.82 and prof<2:
            q=r.choice(['p','q','not p']); s.riga(f'{p}if {q}')
            A=s.blocco(ind+1,nomi,prof+1,r.randint(1,2)); B=[]
            if r.random()<.6: s.riga(p+'else'); B=s.blocco(ind+1,nomi,prof+1,r.randint(1,2))
            s.riga(p+'end')
            def se(a):
                c={'p':a['p'],'q':a['q'],'not p':not a['p']}[q]
                for i in (A if c else B): i(a)
            return se
        if k<.92 and prof<2:
            s.riga(f'{p}for int i{len(s.righe)} := 1 to n'); A=s.blocco(ind+1,nomi,prof+1,r.randint(1,2)); s.riga(p+'end')
            def ciclo(a):
                for _ in range(a['n']):
                    for i in A: i(a)
            return ciclo
        if prof<2:
            s.riga(p+'try'); A=s.blocco(ind+1,nomi,prof+1,r.randint(1,2))
            s.riga(f'{p}catch (error e{len(s.righe)})'); B=s.blocco(ind+1,nomi,prof+1,1); s.riga(p+'end')
            def prova(a):
                try:
                    for i in A: i(a)
                except Errore:
                    for i in B: i(a)
            return prova
        l=s.riga(f'{p}? {x}')
        return lambda a: a['out'].append(str(leggi(a,l)))
def crea(seme):
    g=Prog(seme); r=g.r; N=' native auto' if nativo else ''
    for l in TESTA.rstrip('\n').split('\n'): g.riga(l)
    loc=['x','y','z'][:r.randint(1,3)]; par='(bool! p, bool! q, int! n)'
    funz=[]
    for f in range(2):
        g.riga(f'proc f{f}{par}{N}'); g.riga('  var int! '+', '.join(loc))
        funz.append(g.blocco(1,loc,0,r.randint(3,6))); g.riga('end')
    g.riga('class C'); g.riga('  var int! '+', '.join(g.attr)); g.riga(f'  proc Init{par}'+N)
    ini=g.blocco(2,g.attr,0,r.randint(2,5)); g.riga('  end'); g.riga(f'  proc m{par}'+N)
    met=g.blocco(2,g.attr,0,r.randint(1,3)); g.riga('  end'); g.riga('  proc tocca()'); g.riga('    a := 7'); g.riga('  end'); g.riga('end')
    att=[]; loq=[]
    def prova(testo,cosa):
        g.riga('try'); L=g.riga('  '+testo); g.riga('catch (error err)'); g.riga('  ? "E ", err.Line(), ": ", err.Message()'); g.riga('end')
        try: cosa(L)
        except Errore as e: att.append(f'E {e.args[0][0]}: '+(e.args[0][1] if ' ' in e.args[0][1] else e.args[0][1]+': used before being assigned'))
    def caso(): return r.random()<.5,r.random()<.5,r.randint(0,2)
    t=lambda b:'true' if b else 'false'
    for f in range(2):
        for _ in range(3):
            p,q,n=caso(); a={'v':dict.fromkeys(loc),'p':p,'q':q,'n':n,'out':att}
            prova(f'f{f}({t(p)}, {t(q)}, {n})',lambda L:[i(a) for i in funz[f]])
    for _ in range(4):
        p,q,n=caso(); a={'v':dict.fromkeys(g.attr),'p':p,'q':q,'n':n,'out':att}
        def fa(L):
            for i in ini: i(a)
            for x in g.attr:
                if a['v'][x] is None: raise Errore((L,f'C: attribute {x} has no value'))
            for i in met: i(a)
        prova(f'C({t(p)}, {t(q)}, {n}).m({t(p)}, {t(q)}, {n})',fa)
    return '\n'.join(g.righe)+'\n',att
def uno(seme):
    d=os.path.join(cartella,str(seme)); os.makedirs(d,exist_ok=True)
    src,att=crea(seme); open(d+'/m.cpl','w').write(src)
    c=subprocess.run([comp]+(['--build'] if nativo else [])+['m.cpl'],cwd=d,capture_output=True,text=True)
    if c.returncode: return f'{seme}: compile: {c.stderr[:300]}',0,0
    o=subprocess.run([interprete,'-c','m'],cwd=d,capture_output=True,text=True).stdout.split('\n')[:-1]
    if o!=att:
        i=next((i for i,(a,b) in enumerate(zip(o,att)) if a!=b),min(len(o),len(att)))
        return f'{seme}: found {o[i:i+1]}, expected {att[i:i+1]}',0,0
    if not verify: return None,0,0
    v=subprocess.run([verify,'--all','m'],cwd=d,capture_output=True,text=True)
    if v.returncode not in (0,1): return f'{seme}: verify: {v.stderr[:200]}',0,0
    es={}
    for m in re.finditer(r'^m:(\d+): (.*?) (proved assuming.*|proved|refuted|not proved)$',v.stdout,re.M): es.setdefault(int(m[1]),[]).append((m[2],m[3]))
    prov=sum(e.startswith('proved') for l in es.values() for n,e in l if n[:6] in ('use of','value '))
    for e in att:
        m=re.match(r'E (\d+): (.*)',e)
        if not m: continue
        l=int(m[1])
        if 'has no value' in m[2]:
            x=m[2].split()[2]
            if any(n=='value of C.'+x and s.startswith('proved') for q in es.values() for n,s in q): return f'{seme}: value of C.{x} proved, but {e}',0,0
        elif l==10: continue                        # cresce legge x: l'obbligo e' di chi la chiama
        else:
            x=m[2].split(':')[0]; q=[s for n,s in es.get(l,[]) if n=='use of '+x]
            if q and all(s=='proved' for s in q): return f'{seme}: line {l}, use of {x} proved, but {e}',0,0
            if not q: return f'{seme}: line {l}, no obligation use of {x}, but {e}',0,0
    ref=sum(e=='refuted' for l in es.values() for n,e in l if n[:6] in ('use of','value '))
    return None,prov,ref
with ThreadPoolExecutor(6) as ex: R=list(ex.map(uno,range(primo,primo+quanti)))
male=[x[0] for x in R if x[0]]
for x in male[:8]: print(x)
print(f'uso_prima_casuali: {len(R)-len(male)} passed, {len(male)} failed'+(f' ({sum(x[1] for x in R)} proved, {sum(x[2] for x in R)} refuted)' if verify else ''))
sys.exit(1 if male else 0)
