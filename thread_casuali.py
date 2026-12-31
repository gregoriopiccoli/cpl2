#!/usr/bin/env python3
# Programmi casuali con i thread (change thread-a-turno), confrontati con un modello in Python:
#   thread_casuali.py <primo seme> <quanti> <directory> <interprete> [<verify>|-] [nativo] [max|pool]
# Il principale crea array annidati, altri nomi per lo stesso oggetto, thread, own; i thread cambiano gli array che ricevono e
# le variabili shared, in modo che il risultato non dipenda da chi arriva prima. Il modello esegue il thread allo start e
# sa quali oggetti sono stati ceduti: chi li usa ancora deve ricevere l'errore, con la riga dello start o dell'own. Con verify
# nessun assert dichiarato proved puo' essere quello che si ferma. Con nativo il programma sta tutto in una proc tradotta in C++
# (change own-in-cpp): le righe restano quelle. Con max ogni start diventa start max 0, 1, 3 o 8, un numero o una costante, e il
# risultato dev'essere lo stesso (change start-max). Con pool ognuno diventa start pool 1, 2 o 8, e qualcuno start max o start
# (change start-pool).
import random,subprocess,sys,os,re
from concurrent.futures import ThreadPoolExecutor
primo,quanti,cart,interprete=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3],os.path.abspath(sys.argv[4])
verify=os.path.abspath(sys.argv[5]) if len(sys.argv)>5 and sys.argv[5]!='-' else None
nativo='nativo' in sys.argv[6:]
conMax='max' in sys.argv[6:]; conPool='pool' in sys.argv[6:]
qui=os.path.dirname(os.path.abspath(__file__))
os.makedirs(cart,exist_ok=True)

class Arr:                                   # un array[any]; guscio: il messaggio di chi lo usa ancora
    def __init__(s,a): s.a=a; s.guscio=None
class Err(Exception):
    def __init__(s,m,r): s.m=m; s.r=r
def rotti(v,visti,m):                        # i messaggi dei gusci che si raggiungono: l'interprete ne dice uno qualunque
    if isinstance(v,Arr) and id(v) not in visti:
        visti.add(id(v))
        if v.guscio: m.add(v.guscio)
        else:
            for x in v.a: rotti(x,visti,m)
    return m
def cedi(v,msg,visti,dentro=False):          # il valore per chi lo riceve; l'oggetto di prima resta un guscio
    if not isinstance(v,Arr): return v
    if not dentro:
        m=rotti(v,set(),set())
        if m: raise Err('|'.join(sorted(m)),None)
    if id(v) in visti: return visti[id(v)][1]
    n=Arr(None); visti[id(v)]=(v,n); n.a=[cedi(x,msg,visti,True) for x in v.a]
    return n
def gusci(visti,msg):
    for v,n in visti.values(): v.guscio=msg; v.a=None
def usa(v):
    if v.guscio: raise Err(v.guscio,None)
    return v.a
def stampa(v):
    return "["+",".join(stampa(x) for x in usa(v))+"]" if isinstance(v,Arr) else str(v)
def somma(v): return sum(somma(x) for x in usa(v)) if isinstance(v,Arr) else v

TESTA='''func int somma(any v)
  result := 0
  if (v is int)
    result := v
  else
    for each any x in v
      result := result + somma(x)
    end
  end
end
func int fSomma(array[any]! a, int! k)
  result := somma(a) + k
end
func array[any]! fCambia(array[any]! a, int! k)
  a.Append(k)
  result := [a, k]
end
func int! fRompe(array[any]! a, int! k)
  a.Append(k)
  raise(k, "rotto " + Str(k))
end
proc pConta(array[any]! a, int! k)
  for int i := 1 to 5
    own n
      n := n + k
    end
  end
end
proc pMette(array[any]! a, int! k)
  pConta([], k)
  own coda
    coda.Append(a)
  end
end
func int fNido(array[any]! a, int! k)
  var array[any] mio := [a.Len]
  var thread[int] t := start fSomma(a, k), u := start fSomma(mio, 1)
  result := t.Result() * 2 + u.Result()
end
proc pPrende(array[any]! a, int! k)
  own coda, n when coda.Len > 0
    a := coda.Remove(0)
    n := n + somma(a)
  end
end
'''
RF=TESTA.split('\n').index('  raise(k, "rotto " + Str(k))')+3
class Prog:
    def __init__(s,seme):
        s.R=random.Random(seme); s.nome='p%d'%seme
        s.t=('var int n := 0 shared\nvar array[any] coda := [] shared\n'+TESTA).rstrip('\n').split('\n')
        s.out=[]; s.v={}; s.th={}; s.n=0; s.coda=Arr([]); s.k=0; s.inizio=len(s.t)
        s.ferma=None
    def riga(s,x): s.t.append(x); return len(s.t)
    def nuovo(s,p): s.k+=1; return p+str(s.k)
    def lett(s,d=0):
        q=s.R.randint(0 if d else 1,3); e=[]; m=[]
        for _ in range(q):
            if d<2 and s.R.random()<0.35: a,b=s.lett(d+1)
            elif s.v and s.R.random()<0.25: a=s.R.choice(list(s.v)); b=s.v[a]
            else: b=s.R.randint(0,9); a=str(b)
            e.append(a); m.append(b)
        return "["+", ".join(e)+"]",Arr(m)
    def prova(s,testo,f):                    # testo in un try; f(riga) il modello
        s.riga('try'); r=s.riga('  '+testo)
        try: f(r)
        except Err as e: s.out.append('E %d %s'%(e.r or r,e.m))
        s.riga('catch (error e)'); s.riga('  ? "E ", e.Line(), " ", e'); s.riga('end')
    def lancia(s,f,a,k,r):
        msg='the value was handed over to a thread at %s:%d'%(s.nome,r)
        visti={}; x=cedi(a,msg,visti); gusci(visti,msg)
        m={'v':None,'e':None,'preso':False}
        def corpo(f,x,k):
            if f=='fSomma': return somma(x)+k
            if f=='fNido': return 2*(somma(x)+k)+len(x.a)+1
            if f=='fCambia': x.a.append(k); return Arr([x,k])
            if f=='fRompe': raise Err('rotto %d'%k,RF)
            if f=='pConta': s.n+=5*k; return None
            if f=='pMette': s.n+=5*k; s.coda.a.append(x); return None
            if f=='pPrende': y=s.coda.a.pop(0); s.n+=somma(y); return None
        try: m['v']=corpo(f,x,k)
        except Err as e: m['e']=e
        return m
    def genera(s):
        R=s.R
        for _ in range(R.randint(12,28)):
            q=R.random(); nomi=list(s.v)
            if q<0.2 or not nomi:
                a,m=s.lett(); x=s.nuovo('a'); s.riga('var array[any] %s := %s'%(x,a)); s.v[x]=m
            elif q<0.28: x=s.nuovo('a'); y=R.choice(nomi); s.riga('var array[any] %s := %s'%(x,y)); s.v[x]=s.v[y]
            elif q<0.42:
                x=R.choice(nomi); s.prova('? '+x+', " ", '+x+'.Len',lambda r:s.out.append(stampa(s.v[x])+' '+str(len(s.v[x].a))))
            elif q<0.5:
                x=R.choice(nomi); k=R.randint(0,9); s.prova('%s.Append(%d)'%(x,k),lambda r:usa(s.v[x]).append(k))
            elif q<0.72:
                x=R.choice(nomi); k=R.randint(1,9); f=R.choice(['fSomma','fNido','fCambia','fRompe','pConta','fCambia','pConta','pMette','pPrende'])
                if f in ('pMette','pPrende'): s.attendi()         # l'ordine della coda conta
                if f=='pPrende' and not s.coda.a: f='pConta'
                t=s.nuovo('t'); s.riga('var thread '+t)
                def go(r):
                    s.th[t]=(f,s.lancia(f,s.v[x],k,r))
                s.prova('%s := start %s(%s, %d)'%(t,f,x,k),go)
            elif q<0.84 and s.th:
                t=R.choice(list(s.th)); f,m=s.th[t]
                if f[0]=='p' or R.random()<0.4:
                    def go(r):
                        if m['e']: raise m['e']
                    s.prova(t+'.Join()',go)
                elif f=='fCambia':
                    x=s.nuovo('a'); s.riga('var array[any] %s := [0]'%x); s.v[x]=Arr([0])
                    def go(r): s.v[x]=m['v']
                    s.prova('%s := %s.Result()'%(x,t),go)
                else:
                    def go(r):
                        if m['e']: raise m['e']
                        s.out.append(str(m['v']))
                    s.prova('? %s.Result()'%t,go)
            elif q<0.94:                     # own: un valore nuovo, uno che resta fuori, uno tolto. Prima finiscono tutti
                s.attendi()
                interi=[z for z in nomi if intero(s.v[z],set())]
                if not interi: x=R.choice(nomi); s.riga(x+' := [2]'); s.v[x]=Arr([2]); interi=[x]
                x=R.choice(interi); m=s.v[x]; y=s.nuovo('a'); togli=R.random()<0.5
                s.riga('var array[any] %s := [1]'%y); s.v[y]=Arr([1])
                s.riga('try'); r0=s.riga('  own coda'); r1=s.riga('    coda.Append(%s)'%x); s.riga('    ? "coda ", somma(coda)')
                r2=s.riga('    %s := coda.%s'%(y,'Remove(0)' if togli else 'Clone()') )
                s.riga('  end'); s.riga('catch (error e)'); s.riga('  ? "E ", e.Line(), " ", e'); s.riga('end')
                msg='the value was kept by a shared variable at %s:%d'%(s.nome,r0)
                def fine():
                    visti={}; tutto=[z for z in s.coda.a]; c=Arr(None); visti[id(s.coda)]=(s.coda,c)
                    c.a=[cedi(z,msg,visti) for z in tutto]; s.coda.a=None; gusci(visti,msg); s.coda=c
                try:
                    s.coda.a.append(m)
                    s.out.append('coda %d'%somma(s.coda))
                    s.v[y]=s.coda.a.pop(0) if togli else copia(s.coda)
                    fine()
                except Err as e: return 'salta'
            elif s.n is not None:
                s.attendi(); k=R.randint(0,1); w=s.nuovo('i')
                s.riga('var int %s := 0'%w); s.riga('own n'); s.riga('  %s := n'%w); s.riga('end')
                r=s.riga('assert %s = %d'%(w,s.n+k*R.randint(0,1)))
                if not s.t[-1].endswith(' %d'%s.n): s.ferma='%s:%d: assert failed'%(s.nome,r); break
        if not s.ferma:
            s.attendi(); s.riga('own n, coda'); s.riga('  ? n, " ", somma(coda)'); s.riga('end')
            s.out.append('%d %d'%(s.n,somma(s.coda)))
        return ''
    def attendi(s):
        for t,(f,m) in s.th.items():
            def go(r):
                if m['e']: raise m['e']
            s.prova(t+'.Join()',go)
def intero(v,visti):                         # niente di ceduto dentro
    if not isinstance(v,Arr) or id(v) in visti: return True
    visti.add(id(v))
    return not v.guscio and all(intero(x,visti) for x in v.a)
def copia(v,f=None):
    f={} if f is None else f
    if not isinstance(v,Arr): return v
    if id(v) not in f: n=f[id(v)]=Arr(None); n.a=[copia(x,f) for x in usa(v)]
    return f[id(v)]
def uno(seme):
    p=Prog(seme)
    if p.genera()=='salta': return None
    if conMax:
        R=random.Random(-seme-1)
        p.t=[re.sub(r'\bstart (?=[fp][A-Z])',lambda m:'start max %s '%R.choice(['0','1','3','8','MAX']),x) for x in p.t]
        p.t[0]='const int MAX := %d; '%R.choice([0,2,5])+p.t[0]
    if conPool:
        R=random.Random(-seme-1); solo=R.random()<0.5
        def come(m): return 'start '+(R.choice(['pool ','pool ','pool ','max ',''] if not solo else ['pool ']))
        p.t=[re.sub(r'\bstart (?=[fp][A-Z])',come,x) for x in p.t]
        p.t=[re.sub(r'\bstart pool (?=[fp][A-Z])',lambda m:'start pool %s '%R.choice(['1','2','8','POSTI']),x) for x in p.t]
        p.t=[re.sub(r'\bstart max (?=[fp][A-Z])',lambda m:'start max %s '%R.choice(['0','1','3']),x) for x in p.t]
        p.t[0]='const int POSTI := %d; '%R.choice([1,2,5])+p.t[0]
    if nativo:
        p.t[0]='module native auto; '+p.t[0]; p.t[p.inizio]='proc tutto(); '+p.t[p.inizio]; p.t+=['end','tutto()']
    f=os.path.join(cart,p.nome+'.cpl'); open(f,'w').write('\n'.join(p.t)+'\n')
    c=subprocess.run([os.path.join(os.path.dirname(interprete),'cpl2-comp')]+['--build']*nativo+[f],capture_output=True,text=True,env=dict(os.environ,CPL2_CXXFLAGS=os.environ.get('CPL2_CXXFLAGS','-O0'),CPL2_STACK_CHECK='1'))
    if c.returncode: return '%s: non si compila: %s'%(f,c.stderr[:300])
    if nativo and not os.path.exists(f[:-4]+'.so'): return f+': manca la libreria'
    e=subprocess.run([interprete,'-c',f[:-4]],capture_output=True,text=True,timeout=300)
    a,b=e.stdout.split('\n')[:-1],p.out
    def uguali(x,y):
        t=re.match('(E \\d+ )',y)
        return x==y or bool(t and x.startswith(t[1]) and x[len(t[1]):] in y[len(t[1]):].split('|'))
    i=next((i for i in range(max(len(a),len(b))) if i>=len(a) or i>=len(b) or not uguali(a[i],b[i])),-1)
    if i>=0:
        return '%s: riga %d dell\'uscita: %r, il modello %r\n%s'%(f,i+1,(a+['']*99)[i],(b+['']*99)[i],e.stderr[:600])
    # gli errori non chiesti si scrivono alla fine: qui restano solo quello del principale, o niente
    if (p.ferma or '') not in e.stderr or (p.ferma is None and e.returncode!=0): return '%s: %d %s'%(f,e.returncode,e.stderr[:600])
    if verify and p.ferma:
        v=subprocess.run([verify,'--all',f[:-4]],capture_output=True,text=True,timeout=300)
        r=p.ferma.split(' ')[0]
        if re.search('^%s assert proved'%re.escape(r),v.stdout,re.M): return '%s: proved, ma si ferma: %s'%(f,p.ferma)
        if v.returncode not in (0,1): return '%s: verify %s'%(f,v.stderr[:300])
    return ''
with ThreadPoolExecutor(4) as ex: esiti=list(ex.map(uno,range(primo,primo+quanti)))
male=[x for x in esiti if x]
for x in male[:5]: print(x)
print('thread_casuali'+' max'*conMax+' pool'*conPool+': %d programmi, %d saltati, %d diversi'%(quanti,esiti.count(None),len(male)))
sys.exit(1 if male else 0)
