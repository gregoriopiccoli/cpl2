#!/usr/bin/env python3
# Programmi casuali che scorrono cose diverse (change iterable), confrontati con un modello in Python:
#   iterable_casuali.py <primo seme> <quanti> <directory> <interprete> [<verify>]
# La stessa sequenza viene da una classe <Iterable[int]>, da una sua derivata, da un decoratore, da un generatore o da un
# MemFile, con cicli interrotti, ripresi, annidati e paralleli. Con verify guarda che nessun assert "proved" fallisca.
import os,random,subprocess,sys
primo,quanti,cart,INT=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3],os.path.abspath(sys.argv[4])
VER=os.path.abspath(sys.argv[5]) if len(sys.argv)>5 else None
qui=os.path.dirname(os.path.abspath(__file__))
TESTA='''import file
var int! g := 0
class Lista <Iterable[int]>
  var array[int]! v
  var int! p := 0
  proc Init(array[int]! a)
    v := a
  end
  func int! Next()
    g := g + 1
    result := v[p]
    p := p + 1
  end
  func bool! Eof()
    result := p >= v.Len
  end
  proc Close()
    p := v.Len
  end
end
class Doppia(Lista)
  func int! Next()
    result := inherited.Next() * 2
  end
end
class Decora <Iterable[int]>
  var Lista! dentro delegate
  proc Init(Lista! l)
    dentro := l
  end
end
func int! gen(array[int]! a) generator
  for each int! x in a
    g := g + 1
    yield x
  end
end
func file.MemFile! mem(array[int]! a)
  result := file.MemFile()
  for each int! x in a
    result.Write(Str(x))
  end
end
func int! num(any x) pure
  result := IntVal(Str(x), 0)
end
func [T] int! conta(Iterable[T]! r)
  result := 0
  for each T x in r
    result := result + 1
  end
end
proc prova()
'''
class Err(Exception): pass
G=[0]
class Fonte:
    def __init__(s,tipo,v): s.t=tipo; s.v=v; s.p=0; s.chiuso=False; s.pronto=False
    def inizio(s):
        if s.t=='mem' and s.chiuso: raise Err('for each: the file is not open for reading')
    # il corpo di un generatore gira fino allo yield quando si chiede se c'e' altro
    def eof(s):
        if s.t=='mem' and s.chiuso: raise Err('Eof: the file is not open for reading')
        if s.p>=len(s.v): return True
        if s.t=='gen' and not s.pronto: G[0]+=1; s.pronto=True
        return False
    def next(s):
        if s.t=='mem':
            if s.chiuso: raise Err('Next: the file is not open for reading')
            if s.p>=len(s.v): raise Err('Next: end of file')
        elif s.t=='gen':
            if s.eof(): raise Err('Next: the generator is finished')
            s.pronto=False
        else:
            G[0]+=1
            if s.p>=len(s.v): raise Err('array: index %d out of range'%s.p)
        s.p+=1
        return s.v[s.p-1]*(2 if s.t=='Doppia' else 1)
    def giro(s):                                    # un passo del for each: None alla fine
        if s.t=='mem' and s.chiuso: return None
        return None if s.eof() else s.next()
    def close(s): s.chiuso=True; s.p=len(s.v)
def programma(seme):
    R=random.Random(seme); c=[]; out=[]; G[0]=0; asserti=[]
    base=TESTA.count('\n'); nv=[0]
    def w(i,t): c.append('  '*i+t); return base+len(c)
    fonti=[]
    for k in range(R.randint(1,3)):
        v=[R.randint(-3,9) for _ in range(R.randint(0,6))]
        t=R.choice(['Lista','Doppia','Decora','gen','mem'])
        lit='['+','.join(map(str,v))+']'
        w(1,{'Lista':R.choice(['var any','var Lista!'])+' f%d := Lista(%s)','Doppia':'var Lista! f%d := Doppia(%s)','Decora':'var Decora! f%d := Decora(Lista(%s))',
             'gen':'var generator[int!]! f%d := gen(%s)','mem':'var file.MemFile! f%d := mem(%s)'}[t]%(k,lit))
        fonti.append(Fonte(t,v))
    # un ciclo genera insieme il testo e una funzione che lo esegue nel modello
    def corpo(i,x,prof):
        az=[]
        for _ in range(R.randint(1,2)):
            q=R.random()
            if q<.45:
                w(i,'?? num(%s), " "'%x); az.append(lambda e:out.append('%d '%e))
            elif q<.6:
                n,k=R.randint(-3,9),R.randrange(len(fonti)); f=fonti[k]
                w(i,'if num(%s) = %d'%(x,n)); w(i+1,'f%d.Close()'%k); w(i,'end')
                az.append(lambda e,n=n,f=f:f.close() if e==n else None)
            elif q<.72:
                k=R.randrange(len(fonti)); f=fonti[k]
                w(i,'?? num(f%d.Next()), "n "'%k); az.append(lambda e,f=f:out.append('%dn '%f.next()))
            elif q<.85 and prof<2: az.append(ciclo(i,prof+1))
            else:
                w(i,'g := 5'); n=R.choice([5,5,6]); r=w(i,'assert g = %d'%n)
                def a(e,n=n,r=r):
                    G[0]=5
                    if n!=5: asserti.append(r); raise Err('assert failed')
                az.append(a)
        def fa(e):
            for a in az: a(e)
        return fa
    def ciclo(i,prof):
        k=R.randrange(len(fonti)); f=fonti[k]; nv[0]+=1; x='x%d'%nv[0]
        cl={}
        for n in ('with','while','until'):
            if R.random()<.25: cl[n]=(R.choice(['>','<','<>']),R.randint(-3,9))
        w(i,'for each any %s in f%d%s'%(x,k,''.join(' %s num(%s) %s %d'%(n,x,o,m) for n,(o,m) in cl.items())))
        fa=corpo(i+1,x,prof); w(i,'end')
        vale=lambda n,e:{'>':e>cl[n][1],'<':e<cl[n][1],'<>':e!=cl[n][1]}[cl[n][0]]
        def esegui(_=None):
            f.inizio()
            while True:
                e=f.giro()
                if e is None: return
                if 'while' in cl and not vale('while',e): return
                if 'with' in cl and not vale('with',e): continue
                fa(e)
                if 'until' in cl and vale('until',e): return
        return esegui
    def scorri(f):
        f.inizio()
        while True:
            e=f.giro()
            if e is None: return
            yield e
    for _ in range(R.randint(3,7)):
        w(1,'try'); q=R.random(); k=R.randrange(len(fonti)); f=fonti[k]; n=R.randint(-3,9)
        if q<.5: a=ciclo(2,0)
        elif q<.6:
            w(2,'?? [num(x) for each any x in f%d with num(x) <> %d]'%(k,n))
            a=lambda:out.append('['+','.join(str(e) for e in list(scorri(f)) if e!=n)+']')
        elif q<.7:
            es=R.random()<.5
            w(2,'?? %s any x in f%d : num(x) > %d'%('exists' if es else 'all',k,n))
            def a():
                r=not es
                for e in scorri(f):
                    if (e>n)==es: r=es; break
                out.append(str(r).lower())
        elif q<.78:
            w(2,'?? conta(f%d)'%k); a=lambda:out.append(str(len(list(scorri(f)))))
        elif q<.86:
            j=R.randrange(len(fonti)); h=fonti[j]
            w(2,'?? ({Str(x) + "/" + Str(y):1 for each any x:any y in f%d : f%d}).Len'%(k,j))
            def a():
                f.inizio(); h.inizio(); s=set()
                while True:
                    e=f.giro(); d=h.giro()
                    if (e is None)!=(d is None): raise Err('parallel for each on collections of different lengths')
                    if e is None: break
                    s.add((e,d))
                out.append(str(len(s)))
        elif q<.9:
            w(2,'?? f%d.Eof()'%k); a=lambda:out.append(str(f.eof()).lower())
        else:
            w(2,'g := 1')
            if f.t!='mem' and R.random()<.7:           # senza chiamate nel corpo: verify deve sapere che il ciclo ne fa
                nv[0]+=1; w(2,'var int! s%d := 0'%nv[0]); w(2,'for each int! x%d in f%d'%(nv[0],k)); w(3,'s%d := x%d'%(nv[0],nv[0])); w(2,'end')
                a0=lambda:[0 for _ in scorri(f)]
            else: a0=ciclo(2,1)
            m=R.choice([1,2]); r=w(2,'assert g = %d'%m)
            def a():
                G[0]=1; a0()
                if G[0]!=m: asserti.append(r); raise Err('assert failed')
        w(2,'? ""'); w(1,'catch (error e)'); w(2,'? "E ", e'); w(1,'end')
        try: a(); out.append('\n')
        except Err as e: out.append('E %s\n'%e)
    w(1,'? g'); out.append('%d\n'%G[0])
    return TESTA+'\n'.join(c)+'\nend\nprova()\n',''.join(out),asserti
male=0
for seme in range(primo,primo+quanti):
    src,atteso,asserti=programma(seme)
    n='it%d'%seme
    open(os.path.join(cart,n+'.cpl'),'w').write(src)
    r=subprocess.run([os.path.join(qui,'cpl2-comp'),n+'.cpl'],cwd=cart,capture_output=True,text=True)
    if r.returncode: print(n,'compilazione',r.stderr); male+=1; continue
    r=subprocess.run([INT,'-c',n],cwd=cart,capture_output=True,text=True)
    if r.returncode or r.stdout!=atteso:
        print(n,'diverso\n--- atteso\n'+atteso+'--- avuto\n'+r.stdout+r.stderr[:2000]); male+=1; continue
    if VER:
        v=subprocess.run([VER,'--all',n],cwd=cart,capture_output=True,text=True).stdout
        for l in asserti:
            if '%s:%d: assert proved'%(n,l) in v: print(n,'riga',l,'dimostrata e falsa'); male+=1
print('iterable_casuali: %d programmi, %d errori'%(quanti,male),file=sys.stderr)
sys.exit(1 if male else 0)
