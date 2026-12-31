#!/usr/bin/env python3
# Programmi casuali con start sui generatori (change start-sui-generatori):
#   start_casuali.py <primo seme> <quanti> <directory> <interprete> [nativo]
# Lo stesso programma si esegue senza start, dove ogni generatore va avanti quando glielo si chiede, e con start davanti ad
# alcune o a tutte le chiamate: catene di func, metodi e generici, errori nel corpo, letture lasciate a meta' con e senza
# Close. L'uscita di chi legge deve essere la stessa, righe degli errori comprese. Con nativo i corpi sono tradotti in C++.
import os,random,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
primo,quanti,cart,interprete=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3],os.path.abspath(sys.argv[4])
nativo='nativo' in sys.argv[5:]
qui=os.path.dirname(os.path.abspath(__file__))
os.makedirs(cart,exist_ok=True)
TESTA='''const int PASSO := 3
func array[int] conta(int! n, int! rompe) generator
  pre n >= 0
  for int i := 1 to n
    if i = rompe
      raise(i, "rotto " + Str(i))
    end
    var array[int] a := [i]
    yield a
  end
end
func array[int] infinito(int! da) generator
  var int i := da
  while true
    yield [i, i + PASSO]
    i := i + 1
  end
end
func [T] T salta(Iterable[T]! x, int! q) generator
  var int k := 0
  for each T y in x
    k := k + 1
    if k > q
      yield y
    end
  end
end
func array[int] doppio(Iterable[array[int]]! x) generator
  for each array[int] y in x
    yield y.Clone()
    y.Append(y.Len)
    yield y
  end
end
func array[int] coppie(Iterable[array[int]]! x) generator
  while not x.Eof()
    var array[int] a := x.Next()
    if not x.Eof()
      a.Append(x.Next()[0])
    end
    yield a
  end
end
class Filtro
  var int! resto := 0
  var int visti := 0
  invariant visti >= 0
  proc Init(int! r)
    resto := r
  end
  func array[int] passa(Iterable[array[int]]! x, int! rompe) generator
    for each array[int] y in x
      visti := visti + 1
      if visti = rompe
        raise(visti, "filtro " + Str(visti))
      end
      if y[0] mod 2 = resto
        yield y
      end
    end
  end
end
func array[int] dentro(int! n) generator
  for each array[int] a in infinito(n) while a[0] < n + 4
    for each array[int] b in conta(a[0] mod 3, 0)
      b.Append(a[1])
      yield b
    end
  end
end
'''
def genera(seme):
    R=random.Random(seme); c=[0]
    def st():
        c[0]+=1; return '@%d@ '%c[0]
    def sorgente():
        q=R.random()
        if q<0.5: n=R.choice([0,1,3,8,30,250]); return st()+'conta(%d, %d)'%(n,R.choice([0,0,1,4,n])),True
        if q<0.75: return st()+'dentro(%d)'%R.randint(0,5),True
        return st()+'infinito(%d)'%R.randint(0,9),False
    def catena():
        e,fine=sorgente(); pari=not fine                   # su una sequenza infinita un filtro solo, e non dopo coppie: puo' non
        for _ in range(R.randint(0,3)):                    # trovare mai niente, anche senza start
            q=R.randint(0,4)
            if not fine and q>=2:
                if not pari: q=0
                pari=False
            if q==0: e=st()+'salta(%s, %d)'%(e,R.randint(0,4))
            elif q==1: e=st()+'doppio(%s)'%e
            elif q==2: e=st()+'coppie(%s)'%e
            else: e=st()+'Filtro(%d).passa(%s, %d)'%(R.randint(0,1),e,R.choice([0,0,0,2,9]))
        return e,fine
    t=TESTA.rstrip('\n').split('\n')
    if nativo: t.insert(0,'module native auto')
    for i in range(R.randint(2,5)):
        e,fine=catena(); q=R.randint(0,3); lim=R.randint(0,12)
        t.append('try')
        if q==0 and fine: t+=['  for each array[int] v in '+e,'    ? v','  end']
        elif q==1: t+=['  var int k%d := 0'%i,'  for each array[int] v in %s while k%d < %d'%(e,i,lim),'    ? v','    k%d := k%d + 1'%(i,i),'  end']
        else:
            t+=['  var any g%d := %s'%(i,e),'  for int j := 1 to %d'%(lim+1),'    if not g%d.Eof()'%i,'      ? j, " ", g%d.Next()'%i,'    end','  end']
            if R.random()<0.5: t.append('  g%d.Close()'%i)
        t+=['catch (error e)','  ? "E ", e.Line(), " ", e','end']
    s='\n'.join(t)+'\n'
    scelti=set(k for k in range(1,c[0]+1) if R.random()<0.7) if R.random()<0.5 else set(range(1,c[0]+1))
    con=senza=s
    for k in range(1,c[0]+1): con=con.replace('@%d@ '%k,'start ' if k in scelti else ''); senza=senza.replace('@%d@ '%k,'')
    return con,senza
def esegui(nome,testo,traduci):
    open(os.path.join(cart,nome+'.cpl'),'w').write(testo)
    p=subprocess.run([qui+'/cpl2-comp']+(['--build'] if traduci else [])+[nome+'.cpl'],cwd=cart,capture_output=True,text=True)
    if p.returncode: return 'compile: '+p.stderr[:600]
    try: p=subprocess.run([interprete,'-c',nome],cwd=cart,capture_output=True,text=True,timeout=20)
    except subprocess.TimeoutExpired: return 'timeout'
    return '%d %s\n%s'%(p.returncode,p.stderr,p.stdout)
def giro(seme):
    con,senza=genera(seme)
    a=esegui('s%d'%seme,senza,False); b=esegui('t%d'%seme,con,nativo)
    if a==b and a[:3]=='0 \n': return seme,None
    x,y=a.split('\n'),b.split('\n'); k=next((i for i in range(min(len(x),len(y))) if x[i]!=y[i]),min(len(x),len(y)))
    return seme,'line %d\n--- without start\n%s\n--- with start\n%s'%(k,'\n'.join(x[max(0,k-2):k+4]),'\n'.join(y[max(0,k-2):k+4]))
male=0
with ThreadPoolExecutor(3 if nativo else 6) as ex:
    for s,e in ex.map(giro,range(primo,primo+quanti)):
        if e: male+=1; print('seed %d: %s'%(s,e))
print('%d programs with started generators%s, %d wrong'%(quanti,' translated' if nativo else '',male))
sys.exit(1 if male else 0)
