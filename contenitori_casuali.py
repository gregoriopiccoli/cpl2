#!/usr/bin/env python3
# Programmi casuali con array e dict per la traduzione in C++ (change contenitori-cpp), usato da native_test.sh:
#   contenitori_casuali.py <seme> <directory> [func]
# scrive r<seme>.cpl (func "native auto" casuali) e u<seme>.cpl, che le chiama con contenitori condivisi (lo
# stesso array in due parametri, in due righe di una matrice, in un dict) e dopo ogni chiamata stampa il
# risultato o l'errore e tutti i contenitori. L'uscita con la libreria deve essere quella con --no-native, con -c.
import random,sys
seme=int(sys.argv[1]);cart=sys.argv[2];NF=int(sys.argv[3]) if len(sys.argv)>3 else 14
R=random.Random(seme*7919+1)
SC=['int','float','bool','str']
CT=['array[int]','array[int]','array[int!]','array[float]','array[str]','array[bool!]','dict[int]','dict[int]','dict[str!]','dict[float]',
    'array[array[int]]','array[array[int]]','dict[array[int]]','array[dict[int]]','array[array[float!]]','array[array[int!]!]']
righe=['import math','']
funcs=[];cont=[0]
def nudo(t): return t.rstrip('!')
def el(t):
    t=nudo(t);return t[t.index('[')+1:-1]
def classe(t): return t.replace('!','')
def ctn(t): return t[:1] in ('a','d')
def nuovo(p):
    cont[0]+=1;return p+str(cont[0])
class F:
    def __init__(s): s.vars=[[]];s.righe=[];s.ind=1;s.cicli=0;s.fissi=set();s.interi=True
    def w(s,t): s.righe.append('  '*s.ind+t)
    def tutte(s,c,scriv=False):                # le variabili della classe c (i ! li controlla il programma)
        return [n for b in s.vars for n,t in b if classe(t)==classe(c) and not (scriv and n in s.fissi)]
    def cont(s,g=None): return [(n,t) for b in s.vars for n,t in b if ctn(t) and (g is None or t[0]==g)]
    def idx(s,a,d):                            # un indice, quasi sempre buono
        c=R.random()
        if c<0.45: return R.choice(['0','0','1','2'])
        if c<0.85: return '(%s + 100) mod (1 + %s.Len) div 2'%(s.e('int',0),a) if R.random()<0.5 else '%s.Len - 1'%a
        return s.e('int',d)
    def chiave(s,d): return R.choice(['"a"','"b"','"è"','1','"zz"',s.e('str',0),s.e('int',0)])
    def leggi(s,c,d):                          # un'espressione che legge un elemento di classe c
        v=[(n,t) for n,t in s.cont() if classe(el(t))==classe(c)]
        w=[(n,t) for n,t in s.cont() if ctn(el(t)) and classe(el(el(t)))==classe(c)]
        if w and R.random()<0.2:
            n,t=R.choice(w)
            i=s.idx(n,d) if t[0]=='a' else s.chiave(d)
            j=R.choice(['0','1','0']) if el(t)[0]=='a' else s.chiave(d)
            return R.choice(['%s[%s, %s]','%s[%s][%s]'])%(n,i,j)
        if not v: return None
        n,t=R.choice(v)
        if t[0]=='a':
            if R.random()<0.12: return '%s.Remove(%s)'%(n,s.idx(n,0))
            if R.random()<0.7: return '(iif(%s.Len > 1, %s[1], %s))'%(n,n,s.e(c,0))
            return '%s[%s]'%(n,s.idx(n,d))
        k=R.random()
        if k<0.1: return '%s[%s]'%(n,s.chiave(d))
        if k<0.13: return '%s.Remove(%s)'%(n,s.chiave(d))
        return '%s.Get(%s%s)'%(n,s.chiave(d),', '+s.e(c,0) if ctn(c) or R.random()<0.9 else '')
    def lit(s,t,d,interi=True):                # un letterale di tipo t; interi: anche int fra i float
        p=s.interi;s.interi=p and interi
        r=s.lit1(t,d);s.interi=p
        return r
    def lit1(s,t,d):
        e=el(t);k=R.randrange(4)
        val=lambda: s.e(e if e[0]!='f' or not s.interi or R.random()<0.6 else 'int',d) if R.random()<(0.99 if ctn(e) else 0.95) else 'nil'
        if nudo(t)[0]=='a':
            c=R.random()
            if c<0.2 and s.cicli==0:
                g=s.cont('a')+s.cont('d')
                if g:
                    n,q=R.choice(g);v=nuovo('c')
                    s.vars.append([(v,el(q))]);s.fissi.add(v);s.cicli+=1
                    x=s.e(e,d);co=' with '+s.e('bool',0) if R.random()<0.3 else ''
                    s.vars.pop();s.cicli-=1
                    return '[%s for each %s %s in %s%s]'%(x,el(q),v,n,co)
            if c<0.35: return '%s(%s)'%(nudo(t),', '.join(val() for _ in range(k)))
            return '[%s]'%', '.join(val() for _ in range(k))
        if R.random()<0.15 and s.cicli==0:
            n=nuovo('c');q=nuovo('k');g=s.cont()
            if g:
                a,z=R.choice(g)
                kt='int' if z[0]=='a' else 'str'
                s.vars.append([(n,el(z)),(q,kt)]);s.fissi|={n,q};s.cicli+=1
                x=s.e(e,d);s.vars.pop();s.cicli-=1
                return '{%s: %s for each %s %s, %s %s in %s}'%(q,x,el(z),n,kt,q,a)
        c=', '.join('%s: %s'%(s.chiave(0),val()) for _ in range(k))
        return ('%s(%s)' if R.random()<0.2 else '{%.0s%s}')%(nudo(t),c)
    def e(s,t,d):
        c=R.random();t=nudo(t)
        if ctn(t):
            v=s.tutte(t)
            if v and (d<=0 or c<0.5): return R.choice(v)
            if c<0.65:
                x=s.leggi(t,d-1)
                if x: return x
            if c<0.75 and v: return '%s.Clone()'%R.choice(v)
            if c<0.8 and classe(t)=='array[str]':
                q=s.cont('d')
                if q: return '%s.Keys()'%R.choice(q)[0]
            if c<0.86 and v: return 'iif(%s, %s, %s)'%(s.e('bool',0),R.choice(v),s.lit(t,0,False))
            if c<0.92 and s.cicli==0 and d>0:
                f=[g for g in funcs if g[2] and classe(g[2])==classe(t)]
                if f: return s.chiama(R.choice(f),d-1)
            return s.lit(t,d-1,False) if d>0 else s.lit(t,0,False) if nudo(el(t)) in SC else ('[]' if t[0]=='a' else '{}')
        v=s.tutte(t)
        if d<=0 or c<0.2:
            if v and R.random()<0.7: return R.choice(v)
            return {'int':R.choice(['0','1','2','5','(-3)','7']),'float':R.choice(['0.5','2.0','(-1.25)']),'bool':R.choice(['true','false','true']),
                    'str':R.choice(['"a"','"b"','"è"','""','"zz"'])}[t]
        if c<0.6:
            x=s.leggi(t,d-1)
            if x: return x
        d-=1
        if t=='int':
            g=s.cont()
            if g and c<0.75: return '%s.Len'%R.choice(g)[0]
            return '(%s %s %s)'%(s.e('int',d),R.choice('+-*'),s.e('int',d))
        if t=='float': return '(%s %s %s)'%(s.e('float',d),R.choice('+-*/'),s.e(R.choice(['int','float']),d))
        if t=='str':
            g=s.cont()
            if R.random()<0.3: return 'Str(%s)'%(R.choice(g)[0] if g and R.random()<0.8 else s.e(R.choice(SC),d))
            return '(%s + %s).Left(9)'%(s.e('str',d),s.e('str',d))
        k=R.randrange(6);g=s.cont('d');q=s.cont()
        if k==0 and g: return '%s.Has(%s)'%(R.choice(g)[0],s.chiave(0))
        if k==1 and q: return '(%s %s nil)'%(R.choice(q)[0],R.choice(['=','<>']))
        if k==2 and q and s.cicli==0:
            n,z=R.choice(q);v=nuovo('q')
            s.vars.append([(v,el(z))]);s.fissi.add(v);s.cicli+=1
            x=s.e('bool',d);s.vars.pop();s.cicli-=1
            return '(%s %s %s in %s : %s)'%(R.choice(['all','exists']),el(z),v,n,x)
        if k==3: return '(%s = %s)'%(s.e('int',d),R.choice(['nil',s.e('int',d)]))
        return '(%s %s %s)'%(s.e('int',d),R.choice(['<','>=','<>']),s.e(R.choice(['int','float']),d))
    def chiama(s,f,d): return '%s(%s)'%(f[0],', '.join(s.e(t,d if R.random()<0.3 else 0) for t in f[1]))
    def blocco(s,n):
        s.ind+=1;s.vars.append([])
        for _ in range(R.randint(1,n)): s.stm()
        s.vars.pop();s.ind-=1
    def stm(s):
        c=R.randrange(24)
        if s.ind>4 and c>15: c=R.randrange(15)
        g=s.cont()
        if c<3 or not g:
            t=R.choice(CT+SC);n=nuovo('v');q=R.choice(['','','!'])
            s.w('var %s%s %s := %s'%(t,q,n,'nil' if not q and R.random()<0.015 else s.e(t,2)));s.vars[-1].append((n,t+q))
        elif c<6:                                  # una scrittura per indice
            n,t=R.choice(g);x=el(t);i=s.idx(n,1) if t[0]=='a' else s.chiave(1);sic=t[0]=='a' and R.random()<0.7
            if sic: s.w('if %s.Len > 1'%n);i=R.choice(['0','1'])
            if ctn(x) and R.random()<0.6: s.w('%s[%s, %s] := %s'%(n,i,R.choice(['0','1']) if x[0]=='a' else s.chiave(0),s.e(el(x),1)))
            else:
                y='nil' if R.random()<0.05 else s.e('int' if nudo(x)=='float' and R.random()<0.3 else x,2)
                if R.random()<0.12 and s.tutte(x,True): s.w('%s := %s[%s] := %s'%(R.choice(s.tutte(x,True)),n,i,y))
                else: s.w('%s[%s] := %s'%(n,i,y))
            if sic: s.w('end')
        elif c<11:
            n,t=R.choice(g);x=el(t)
            if t[0]=='d': s.w(R.choice(['%s.Clear()'%n if R.random()<0.3 else '%s["w"] := %s'%(n,s.e(x,1)),'if %s.Has("a")\n    %s.Remove("a")\n  end'%(n,n)]))
            elif R.random()<0.25: s.w('if %s.Len > 2'%n);s.w('  %s.Remove(1)'%n);s.w('end')
            else:                                      # mai piu' di 20 elementi: un for each li segue dal vivo
                s.w('if %s.Len < 20'%n)
                y='nil' if R.random()<0.05 else s.e(x,1)
                s.w('  %s.Append(%s)'%(n,y) if R.random()<0.7 else '  %s.Insert(%s, %s)'%(n,s.idx(n,0),y));s.w('end')
        elif c<16:
            v=[(n,t) for b in s.vars for n,t in b if n not in s.fissi]
            if v:
                n,t=R.choice(v);s.w('%s := %s'%(n,'nil' if R.random()<0.01 else s.e(t,2)))
        elif c<18:
            s.w('if %s'%s.e('bool',1));s.blocco(2)
            if R.random()<0.5: s.w('else');s.blocco(2)
            s.w('end')
        elif c<22 and s.cicli<2:
            s.cicli+=1;b=[]
            if R.random()<0.75:
                n,t=R.choice(g);v=nuovo('x');h='%s %s'%(el(t),v);b=[(v,el(t))]
                if R.random()<0.5: k=nuovo('k');kt='int' if t[0]=='a' else 'str';h+=', %s %s'%(kt,k);b.append((k,kt))
                s.w('for each %s in %s%s'%(h,n if R.random()<0.85 else s.e(t,1),''))
            else: v=nuovo('i');b=[(v,'int!')];s.w('for int %s := 0 to %d'%(v,R.randint(1,18)))
            s.vars.append(b);s.fissi|={n for n,_ in b}
            s.blocco(3);s.vars.pop();s.w('end');s.cicli-=1
        elif c==22: s.w('assert %s or true : %s'%(s.e('bool',0),R.choice(g)[0]) if R.random()<0.7 else 'assert %s : %s'%(s.e('bool',1),R.choice(g)[0]))
        else:
            f=[f for f in funcs if not f[2]]
            if f and s.cicli==0: s.w(s.chiama(R.choice(f),1))
for k in range(NF):
    ris=R.choice(CT+CT+SC+['','',''])
    f=F();nome=nuovo('f');par=[R.choice(CT if R.random()<0.85 else SC)+R.choice(['','!']) for _ in range(R.randint(1,3))]
    if len(par)>1 and R.random()<0.4: par[1]=par[0]
    f.vars[0]=[('p%d'%j,t) for j,t in enumerate(par)]
    if ris: f.vars[0].append(('result',ris));f.w('result := %s'%f.lit(ris,1) if ctn(ris) and R.random()<0.7 else 'result := %s'%f.e(ris,1))
    for _ in range(R.randint(2,8)): f.stm()
    if ris and R.random()<0.4: f.w('result := %s'%f.e(ris,2))
    righe+=['%s %s(%s) native auto'%('func '+ris if ris else 'proc',nome,', '.join('%s p%d'%(t,j) for j,t in enumerate(par)))]+f.righe+['end','']
    funcs.append((nome,par,ris))
open('%s/r%d.cpl'%(cart,seme),'w').write('\n'.join(righe)+'\n')
base={'array[int]':['[]','[1, 2, 3]','[5, nil, 7]','[%s]'%', '.join(str(i) for i in range(37))],'array[int!]':['[4, 5]','[]'],'array[float]':['[1, 2.5]','[nil]'],
      'array[str]':['["a", "è", ""]','["b"]'],'array[bool!]':['[true, false]'],'dict[int]':['{}','{"a": 1, "b": 2, "è": nil}'],'dict[str!]':['{"a": "x", "zz": "y"}'],'dict[float]':['{"a": 1, "1": 0.5}']}
pool=[]
u=['import r%d'%seme]
def dichiara(t,v):
    n='g%d'%len(pool);u.append('var %s %s := %s'%(t,n,v));pool.append((n,t));return n
for t,vs in base.items():
    for v in vs: dichiara(t,v)
ai=[n for n,t in pool if t=='array[int]'];an=[n for n,t in pool if t=='array[int!]'];di=[n for n,t in pool if t=='dict[int]'];af=[n for n,t in pool if t=='array[float]']
dichiara('array[array[int]]','[%s, %s, %s]'%(ai[1],ai[1],ai[2]));dichiara('array[array[int]]','[%s, %s, [9]]'%(ai[3],an[0]))
dichiara('dict[array[int]]','{"a": %s, "b": %s}'%(ai[1],ai[0]));dichiara('array[dict[int]]','[%s, %s, {}]'%(di[1],di[1]))
dichiara('array[array[float!]]','[[1.5], [2]]');dichiara('array[array[int!]!]','[%s, %s]'%(an[0],an[0]))
u+=['type int with this < 50 basso']
u+=['var array[basso] gw := [1, 2]','const array[int] GC := [3, 4]','const any GA := [6, [7]]','const any GB := [6, 7]']
def valori(t):
    v=[n for n,q in pool if classe(q)==classe(t)]
    if classe(t)=='array[int]': v+=['gw','GC','GB']
    return v+(['nil'] if R.random()<0.03 else [])
val={'int':['0','1','-3','4'],'float':['0.5','2','-1.0'],'bool':['true','false'],'str':['"a"','"zz"','""']}
tutti=', " ", '.join([n for n,_ in pool]+['gw','GC','GB'])
for nome,par,ris in funcs:
    for _ in range(6):
        a=[R.choice(valori(t) if ctn(t) else val[nudo(t)]) for t in par]
        if len(a)>1 and par[0]==par[1] and R.random()<0.6: a[1]=a[0]
        u+=['try','  var any ris := r%d.%s(%s)'%(seme,nome,', '.join(a)),'  ? "%s ", ris'%nome]
        if ctn(ris):
            w=[n for n,t in pool if t==nudo(ris)]
            if w and not ris.endswith('!') and R.random()<0.5: u+=['  if ris <> nil','    %s := ris'%R.choice(w),'  end']   # un risultato torna fra gli argomenti
        u+=['catch (error e)','  ? "%s ", e.Module(), ":", e.Line(), ": ", e.Message()'%nome,'end','? '+tutti]
open('%s/u%d.cpl'%(cart,seme),'w').write('\n'.join(u)+'\n')
