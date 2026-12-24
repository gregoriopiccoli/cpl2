#!/usr/bin/env python3
# Programmi casuali con classi per la traduzione in C++ (change oggetti-cpp), usato da native_test.sh:
#   oggetti_casuali.py <seme> <directory> [metodi]
# scrive r<seme>.cpl, un "module native auto" con una gerarchia di classi (attributi, metodi ridefiniti, liste
# collegate, try, errori), e u<seme>.cpl, che ne chiama i metodi e dopo ogni chiamata stampa il risultato o
# l'errore e lo stato di tutti gli oggetti. L'uscita con la libreria deve essere quella con --no-native, con -c.
import random,sys
seme=int(sys.argv[1]);cart=sys.argv[2];NM=int(sys.argv[3]) if len(sys.argv)>3 else 5
R=random.Random(seme*104729+3)
SC=['int','float','bool','str']
righe=['module native auto','import math','var int giri := 0','var int chiamate := 0        -- un tetto: le chiamate nei cicli si moltiplicano','var str diario := ""','']
cont=[0]
def nuovo(p):
    cont[0]+=1;return p+str(cont[0])
# attributi della base e delle derivate: nome -> tipo
ATT={'A':[('i','int'),('f','float'),('s','str'),('b','bool'),('prox','A'),('v','array[int]'),('d','dict[str]'),('q','any')]}
ATT['B']=ATT['A']+[('j','int!'),('amico','A')]
ATT['C']=ATT['B']+[('t','str!'),('g','float!')]
BASE={'B':'A','C':'B'}
MET=[]                                          # (nome, parametri, risultato): di A, ridefiniti a caso in B e C
for k in range(NM):
    MET.append(('m%d'%k,[(chr(ord('x')+j),R.choice(SC+['int','A'])) for j in range(R.randrange(3))],R.choice(SC+['int','int','A',''])))
FUN=[('f%d'%k,[('a','A')]+[(chr(ord('x')+j),R.choice(['int','int','str','float'])) for j in range(R.randrange(3))],R.choice(['int','str','','float'])) for k in range(3)]
class G:
    def __init__(s,cls,liv,par,ris):
        s.cls=cls;s.liv=liv;s.vars=[list(par)];s.ris=ris;s.r=[];s.ind=2 if cls else 1;s.cicli=0;s.fissi=set();s.prof=0;s.catch=0
    def w(s,t): s.r.append('  '*s.ind+t)
    def nomi(s,t,scriv=False):
        v=[n for b in s.vars for n,u in b if u.rstrip('!')==t and not(scriv and n in s.fissi)]
        if s.cls: v+=[n for n,u in ATT[s.cls] if u.rstrip('!')==t]
        if t=='int' and R.random()<0.15: v.append('giri')
        if t=='str' and not scriv and R.random()<0.1: v.append('diario')
        return v
    def ogg(s,d=1):                             # un'espressione di classe A (anche nil, di rado)
        c=R.random()
        v=s.nomi('A')
        if c<0.55 and v: return R.choice(v)
        if c<0.75 and s.cls: return 'this'
        if c<0.85 and d>0: return s.ogg(d-1)+'.prox' if s.ogg else 'this'
        if c<0.92 and d>0:
            m=s.chiam('A',d-1)
            if m: return m
        return R.choice(['A(%s)','A(%s)','B(%s)','C(%s)'])%s.e('int',0) if s.cicli<2 else (R.choice(v) if v else 'nil')
    def args(s,par,d): return ', '.join(s.ogg(0) if t=='A' else s.e(t,d) for n,t in par)
    def chiam(s,t,d):
        if s.liv<=0 or s.cicli>1: return None
        m=[x for x in MET[:s.liv] if x[2]==t]
        f=[x for x in FUN if x[2]==t] if s.cls is None and s.liv>50 else []
        if not m: return None
        x=R.choice(m)
        a=s.args(x[1],d)
        o=s.ogg(0)
        if s.cls and R.random()<0.3: return '%s(%s)'%(x[0],a)
        return '%s.%s(%s)'%(o if not o.endswith('nil') else 'A(1)',x[0],a)
    def e(s,t,d):
        r=s.e0(t,d)
        return '(%s).Left(20)'%r if t=='str' and '+' in r else r
    def e0(s,t,d):
        c=R.random()
        if d<=0 or c<0.25:
            v=s.nomi(t)
            if v and R.random()<0.7: return R.choice(v)
            return {'int':['0','1','2','3','7','(-2)','10'],'float':['0.5','1.5','(-2.0)','0.0'],'bool':['true','false'],'str':['"a"','""','"è"','"bc"']}[t][R.randrange(4 if t in('int','float','str') else 2)]
        d-=1
        if c<0.45:                              # attributo di un oggetto
            a=[n for n,u in ATT['A'] if u==t]
            return '%s.%s'%(s.ogg(1),R.choice(a))
        if c<0.6:
            m=s.chiam(t,d)
            if m: return m
        if t=='int':
            k=R.randrange(9)
            if k<4: return '(%s %s %s)'%(s.e('int',d),R.choice('+-*'),s.e('int',d))
            if k==4: return '(%s %s %s)'%(s.e('int',d),R.choice(['div','mod']),R.choice(['2','3',s.e('int',0)]))
            if k==5: return '%s.Len'%s.e('str',d)
            if k==6: return R.choice(['%s.v.Len','%s.v[0]','%s.d.Len'])%s.ogg(0)
            if k==7: return 'iif(%s, %s, %s)'%(s.e('bool',d),s.e('int',d),s.e('int',d))
            return 'math.Abs(%s)'%s.e('int',d)
        if t=='float': return R.choice(['(%s + %s)','(%s * %s)','(%s - %s)'])%(s.e('float',d),s.e(R.choice(['float','int']),d))
        if t=='bool':
            k=R.randrange(8)
            if k<2: return '(%s %s %s)'%(s.e('int',d),R.choice(['<','<=','>','=','<>']),s.e('int',d))
            if k==2: return '(%s %s nil)'%(s.ogg(1),R.choice(['=','<>']))
            if k==3: return '(%s is %s)'%(s.ogg(0),R.choice(['A','B','C']))
            if k==4: return '(%s %s %s)'%(s.e('bool',d),R.choice(['and','or']),s.e('bool',d))
            if k==5: return '(not %s)'%s.e('bool',d)
            if k==6: return '(%s = %s)'%(s.ogg(0),s.ogg(0))
            return '(%s = %s)'%(s.e('str',d),s.e('str',d))
        k=R.randrange(5)
        if k<2: return '(%s + %s)'%(s.e('str',d),s.e('str',d))
        if k==2: return 'Str(%s)'%s.e(R.choice(['int','float','bool']),d)
        if k==3: return '%s.Upper()'%s.e('str',d)
        return 'Str(%s.%s)'%(s.ogg(0),R.choice(['v','q']))
    def blocco(s,n,ciclo=False):                # in un ciclo anche i giri hanno il tetto: un Append puo' allungare l'array visitato
        s.vars.append([]);s.ind+=1;s.prof+=1
        if ciclo: s.w('chiamate := chiamate + 1');s.w('if chiamate > 2000');s.w('  raise("troppi giri")');s.w('end')
        for _ in range(n): s.stm()
        s.vars.pop();s.ind-=1;s.prof-=1
    def valore(s,t): return s.ogg(1) if t=='A' else s.e(t,2) if t in SC else s.e(R.choice(SC),1)
    def stm(s):
        c=R.random()
        if c<0.16:
            t=R.choice(SC+['int','A','A']);n=nuovo('l');v=s.valore(t);s.w('var %s %s := %s'%(t,n,v));s.vars[-1].append((n,t));return
        if c<0.30:                              # variabile o attributo nudo
            t=R.choice(SC+['A']);v=s.nomi(t,True)
            if v: s.w('%s := %s'%(R.choice(v),s.valore(t)));return
        if c<0.48:
            n,t=R.choice(ATT['A']);o=s.ogg(1)
            if t.startswith('array'): s.w('%s.v.Append(%s)'%(o,s.e('int',1)))
            elif t.startswith('dict'): s.w('%s.d[%s] := %s'%(o,s.e('str',0),s.e('str',1)))
            elif t=='any': s.w('%s.q := %s'%(o,R.choice(['|%s, %s|','[%s, %s]'])%(s.e('int',1),s.e('str',1))))
            else: s.w('%s.%s := %s'%(o,n,s.valore(t)))
            return
        if c<0.56 and s.liv>0 and s.cicli<2:
            m=s.chiam('',1)
            if m: s.w(m);return
        if c<0.62 and s.ris:
            s.w('result := %s'%s.valore(s.ris));return
        if s.prof>=3: s.w('giri := giri + 1');return
        if c<0.72:
            s.w('if %s'%s.e('bool',2));s.blocco(R.randrange(1,3))
            if R.random()<0.5: s.w('else');s.blocco(R.randrange(1,3))
            s.w('end');return
        if c<0.79 and s.cicli<2:
            n=nuovo('k');s.fissi.add(n);s.w('for int %s := %s to %d'%(n,R.choice(['0','1']),R.randrange(1,4)));s.cicli+=1;s.vars.append([(n,'int')]);s.blocco(R.randrange(1,3),True);s.vars.pop();s.cicli-=1;s.w('end');return
        if c<0.85 and s.cicli<2:
            n=nuovo('w');s.w('for each int %s in %s.v%s'%(n,s.ogg(0),R.choice(['',' with %s > 1'%n])));s.cicli+=1;s.vars.append([(n,'int')]);s.blocco(1,True);s.vars.pop();s.cicli-=1;s.w('end');return
        if c<0.89 and s.cicli<2:                # visita della lista
            n=nuovo('p');z=nuovo('z');s.w('var A %s := %s'%(n,s.ogg(0)));s.w('var int %s := 0'%z);s.w('while %s <> nil and %s < 4'%(n,z))
            s.fissi|={n,z};s.vars[-1]+=[(n,'A'),(z,'int')];s.cicli+=1;s.blocco(1,True);s.cicli-=1
            s.ind+=1;s.w('%s := %s.prox'%(n,n));s.w('%s := %s + 1'%(z,z));s.ind-=1;s.w('end');return
        if c<0.96:
            s.w('try');s.blocco(R.randrange(1,4))
            if R.random()<0.3:
                n=nuovo('e');s.w('catch (int %s)'%n);s.vars.append([(n,'int')]);s.blocco(1);s.vars.pop()
            n=nuovo('e');s.w('catch (error %s)'%n);s.ind+=1;s.w('diario := Str(%s.Line()) + " " + %s.Message()'%(n,n));s.ind-=1;s.catch+=1;s.blocco(1)
            if R.random()<0.2: s.ind+=1;s.w('raise');s.ind-=1
            s.catch-=1
            if R.random()<0.4: s.w('finally');s.blocco(1)
            s.w('end');return
        if R.random()<0.5: s.w('switch type %s.q'%s.ogg(0));s.ind+=1;s.w('case array[int]');s.blocco(1);s.w('case tuple[int, str]');s.blocco(1);s.w('else');s.blocco(1);s.ind-=1;s.w('end')
        else: s.w('raise(%s)'%s.e(R.choice(['int','str']),1))
def firma(par): return ', '.join('%s %s'%(t,n) for n,t in par)
def corpo(testa,g,n,coda=[]):
    righe.append('  '*(g.ind-1)+testa)
    if g.liv>0: g.w('chiamate := chiamate + 1');g.w('if chiamate > 2000');g.w('  raise("troppe chiamate")');g.w('end')
    for _ in range(n): g.stm()
    if g.ris: g.w('if result = nil');g.w('  result := %s'%('this' if g.ris=='A' and g.cls else 'a' if g.ris=='A' else g.e(g.ris,0)));g.w('end')
    righe.extend(g.r);righe.append('  '*(g.ind-1)+'end')
for c in 'ABC':
    righe.append('class %s%s'%(c,'(%s)'%BASE[c] if c in BASE else ''))
    gia=ATT[BASE[c]] if c in BASE else []
    for n,t in ATT[c]:
        if (n,t) in gia: continue
        ini={'v':' := [1, 2]','d':' := {"a": "b"}','j':' := 4','t':' := "t"','g':' := 1'}.get(n,'')
        righe.append('  var %s %s%s'%(t,n,ini))
    if c=='A': righe+=['  proc Init(int x)','    i := x','    f := x','    s := Str(x)','    b := x > 1','  end']
    for k,(n,par,ris) in enumerate(MET):
        if c!='A' and R.random()<0.55: continue
        g=G(c,k,par,ris)
        if c!='A' and R.random()<0.4: (g.w('result := inherited(%s)'%', '.join(p for p,_ in par)) if ris else g.w('inherited(%s)'%', '.join(p for p,_ in par)))
        corpo('%s%s(%s)'%('func %s '%ris if ris else 'proc ',n,firma(par)),g,R.randrange(1,6))
    righe+=['end','']
for n,par,ris in FUN:
    corpo('%s%s(%s)'%('func %s '%ris if ris else 'proc ',n,firma(par)),G(None,NM,par,ris),R.randrange(2,7));righe.append('')
open('%s/r%d.cpl'%(cart,seme),'w').write('\n'.join(righe)+'\n')
m='r%d'%seme
u=['import '+m,'var any o := [%s.A(1), %s.B(2), %s.C(3), %s.C(0)]'%(m,m,m,m),
'o[0].prox := o[1]','o[1].prox := o[2]','o[2].amico := o[0]','o[3].prox := o[3]',
'proc stato()','  ? %s.giri, " ", %s.diario'%(m,m),'  for each any x in o','    ? x.i, " ", x.f, " ", x.s, " ", x.b, " ", x.v, " ", x.d.Len, " ", x.q, " ", x.prox = nil, x.prox = x',
'  end','  ? o[1].j, " ", o[2].t, " ", o[2].g','end',
'proc prova(any f, any a ...)','  %s.chiamate := 0'%m,'  try','    var any r := f(a!)','    ? iif((r is %s.A), "oggetto", r)'%m,'  catch (error e)','    ? e.Module(), ":", e.Line(), ": ", e.Message(), " [", iif((e.Value() is %s.A), "oggetto", e.Value()), "]"'%m,'  end','  stato()','end']
VAL={'int':['0','1','3','(-5)','nil','9223372036854775807'],'float':['0.5','2','nil','(-1.5)'],'bool':['true','false','nil'],'str':['"a"','""','"perché"','nil'],'A':['o[0]','o[1]','o[2]','o[3]','nil']}
def arg(t): return R.choice(VAL[t][:-1] if R.random()<0.8 else VAL[t])
for _ in range(3):
    for n,par,ris in MET:
        for k in range(4): u.append('prova(%s)'%', '.join(['o[%d].%s'%(k,n)]+[arg(t) for _,t in par]))
    for n,par,ris in FUN: u.append('prova(%s)'%', '.join(['%s.%s'%(m,n)]+[arg(t) for _,t in par]))
open('%s/u%d.cpl'%(cart,seme),'w').write('\n'.join(u)+'\n')
