#!/usr/bin/env python3
# Programmi casuali per la traduzione in C++ (change traduzione-cpp), usato da native_test.sh:
#   traduci_casuali.py <seme> <directory> [func]
# scrive in <directory> r<seme>.cpl (func "native auto" casuali) e u<seme>.cpl (le chiama con molti
# argomenti, nil compreso, e stampa valore oppure riga e messaggio dell'errore). L'uscita con la libreria
# deve essere uguale a quella dei corpi cpl2 (--no-native) con -c. Stesso seme, stessi programmi.
import random,sys
seme=int(sys.argv[1]);cart=sys.argv[2];NF=int(sys.argv[3]) if len(sys.argv)>3 else 25
R=random.Random(seme)
T=['int','float','bool','str']
righe=['import math','const int! COST := 7, NEG := -3','const float! META := 0.1','const str! SALUTO := "ciao è"','const float DUE := 2','']
funcs=[]                       # (nome, tipi dei parametri, tipo del risultato)
cont=[0]
def nuovo(p):
    cont[0]+=1
    return p+str(cont[0])
class F:
    def __init__(s,ris):
        s.vars=[[]];s.ris=ris;s.righe=[];s.ind=1;s.cicli=0;s.fissi=set();s.param=[];s.puri=0
    def w(s,t): s.righe.append('  '*s.ind+t)
    def tutte(s,base,scriv=False):
        return [n for b in s.vars for n,t in b if t.rstrip('!')==base and not (scriv and n in s.fissi)]
    def tipo(s,n): return [t for b in s.vars for m,t in b if m==n][0]
    def lit(s,b):
        if b=='int': return R.choice(['0','1','2','3','5','10','(-1)','(-4)','COST','NEG','100','4','6','8'] if R.random()<0.98 else ['9223372036854775807'])
        if b=='float': return R.choice(['0.0','0.5','1.5','2.0','3.25','(-1.5)','META','DUE','1000000.0','0.1'])
        if b=='bool': return R.choice(['true','false'])
        return R.choice(['""','"a"','"abc"','"perché?"','"x y"','SALUTO','"\\\\n??/"','"zz"'])
    def e(s,b,d):
        r=s.e0(b,d)
        return '(%s).Left(20)'%r if b=='str' and '+' in r else r      # in un ciclo una stringa non deve esplodere
    def e0(s,b,d):
        c=R.random()
        if d<=0 or c<0.22:
            v=s.tutte(b)
            if v and R.random()<0.75: return R.choice(v)
            return s.lit(b)
        d-=1
        if c<0.25: return 'iif(%s, %s, %s)'%(s.e('bool',d),s.e(b,d),s.e(b,d))
        if c<0.27 and not s.puri:
            v=s.tutte(b,True)
            if v: return '(%s := %s)'%(R.choice(v),s.e(b,d))
        if c<0.33 and s.cicli==0:
            f=[g for g in funcs if g[2] and g[2].rstrip('!')==b]
            if f: return s.chiama(R.choice(f),d)
        if b=='int':
            k=R.randrange(12)
            if k<5: return '(%s %s %s)'%(s.e('int',d),R.choice('+-*'),s.e('int',d))
            if k<7: return '(%s %s %s)'%(s.e('int',d),R.choice(['div','mod']),s.e('int',d) if R.random()<0.3 else R.choice(['2','3','(-1)','COST']))
            if k==7: return '(- %s)'%s.e('int',d)
            if k==8: return '(%s).Len'%s.e('str',d)
            if k==9: return R.choice(['math.Abs(%s)','math.Sign(%s)','math.Floor(%s)','math.Round(%s)','math.Sqr(%s)'])%s.e('int',d)
            if k==10: return R.choice(['math.Gcd(%s, %s)','math.Min(%s, %s)','math.Max(%s, %s)','math.Lcm(%s, %s)'])%(s.e('int',d),s.e('int',d))
            return R.choice(['At(%s, %s)','RAt(%s, %s, 2)','(%s).At(%s)'])%((s.e('str',d),s.e('str',d)) if R.random()<0.3 else R.choice([('"a"',s.e('str',d)),('" "',s.e('str',d))]))
        if b=='float':
            k=R.randrange(8)
            x,y=s.e('float',d),s.e(R.choice(['float','float','int']),d)
            if R.random()<0.3: x,y=y,x
            if k<4: return '(%s %s %s)'%(x if k else s.e('float',d),R.choice(['+','-','*','/','mod']),y if k else s.e('float',d))
            if k==4 and R.random()<0.5: return R.choice(['(%s / %s)','math.Round(%s, %s)'])%(s.e('int',d),s.e('int',d)) if R.random()<0.6 else 'math.Round(%s, %d)'%(s.e('float',d),R.randrange(-2,5))
            if k==4: return '(- %s)'%s.e('float',d)
            if k==5: return R.choice(['math.Sqrt(%s)','math.Sin(%s)','math.Exp(%s)','math.Ln(%s)','math.Cbrt(%s)','math.Arcsin(%s)','math.ArcCos(%s)','math.ArcTan(%s)','math.Log(%s)','math.Tanh(%s)'])%s.e(R.choice(['float','int']),d)
            if k==6: return R.choice(['math.Hypot(%s, %s)','math.Pow(%s, %s)','math.Power(%s, %s)','math.Root(%s, %s)','math.Min(%s, %s)','math.Max(%s, %s)','math.Log(%s, %s)'])%(s.e('float',d),s.e('float',d))
            return 'math.Clamp(%s, %s, 5.5)'%(s.e('float',d),R.choice(['1','META',s.e('int',0)]))
        if b=='bool':
            k=R.randrange(12)
            t=R.choice(['int','int','float','str'])
            if k<4: return '(%s %s %s)'%(s.e(t,d),R.choice(['<','<=','>','>=']),s.e(R.choice(['int','float']) if t!='str' else 'str',d))
            if k<6:
                t=R.choice(T)
                return '(%s %s %s)'%(s.e(t,d),R.choice(['=','<>']),R.choice([s.e(t,d),s.e(t,d),'nil']))
            if k==6: return '(%s < %s <= %s)'%(s.e('int',d),s.e('int',d),s.e('float',d))
            if k==7: return '(not %s)'%s.e('bool',d)
            if k==8:
                t=R.choice(T)
                return '(%s is %s)'%(s.e(t,d),R.choice(['int','str!','float','any','bool']))
            if k==9:
                n=nuovo('q');s.vars.append([(n,'int!')]);s.fissi.add(n)
                r='(%s int %s := %s : %s)'%(R.choice(['all','exists']),n,R.choice(['1 to 4','3 downto -1','2 to 1','0 to 6 step 2']),s.e('bool',d))
                s.vars.pop();return r
            return '(%s %s %s)'%(s.e('bool',d),R.choice(['and','or','implies']),s.e('bool',d))
        k=R.randrange(8)
        if k==7: return 'Str(%s)'%s.e(R.choice(T),d)
        if k<3: return '(%s + %s)'%(s.e('str',d),s.e('str',d))
        if k==3: return '(%s).%s()'%(s.e('str',d),R.choice(['Upper','Lower','Trim']))
        if k==4: return '(%s).%s(%s)'%(s.e('str',d),R.choice(['Left','Right']),s.e('int',d) if R.random()<0.3 else R.randint(0,4))
        if k==5: return R.choice(['(%s).Substr(%d)'%(s.e('str',d),R.randint(0,3)),'(%s).Substr(%s, %s)'%(s.e('str',d),R.choice(['1',s.e('int',0)]),R.choice(['2',s.e('int',d)]))])
        return 'Chr(%s)'%(s.e('int',d) if R.random()<0.2 else R.choice(['65','233','8364','10']))
    def chiama(s,f,d):
        a=[s.e(t.rstrip('!'),d if R.random()<0.3 else 0) for t in f[1]]
        if len(a)>1 and R.random()<0.3: return '%s(%s, p%d := %s)'%(f[0],', '.join(a[:-1]),len(a)-1,a[-1])
        return '%s(%s)'%(f[0],', '.join(a))
    def blocco(s,n):
        s.ind+=1;s.vars.append([])
        for _ in range(R.randint(1,n)): s.stm()
        s.vars.pop();s.ind-=1
    def stm(s):
        c=R.randrange(22)
        if s.ind>4 and c>8: c=R.randrange(8)
        if c<3:
            t=R.choice(T);n=nuovo('v');q=R.choice(['','!'])
            if R.random()<0.05: s.w('var %s%s %s'%(t,q,n))
            else: s.w('var %s%s %s := %s'%(t,q,n,'nil' if not q and R.random()<0.08 else s.e('int' if t=='float' and R.random()<0.2 else t,2)))
            s.vars[-1].append((n,t+q))
        elif c<8:
            t=R.choice(T);v=s.tutte(t,True)
            if v:
                n=R.choice(v)
                s.w('%s := %s'%(n,'nil' if R.random()<0.02 else s.e(t,3)))
            elif s.ris: s.w('result := %s'%s.e(s.ris.rstrip('!'),3))
        elif c<11 and s.ris: s.w('result := %s'%s.e(s.ris.rstrip('!'),3))
        elif c<14:
            s.w('if %s'%s.e('bool',2));s.blocco(3)
            if R.random()<0.4: s.w('elseif %s'%s.e('bool',2));s.blocco(2)
            if R.random()<0.5: s.w('else');s.blocco(2)
            s.w('end')
        elif c<16 and s.cicli<2:
            s.cicli+=1
            n=nuovo('i')
            s.w('for int %s := %s %s'%(n,s.e('int',0) if R.random()<0.1 else R.randint(-2,3),R.choice(['to 5','to 9 step 3','downto -3','to 3','downto -8 step -2'])))
            if R.random()<0.3: s.w('  invariant %s < 20 : "inv " + SALUTO'%n)
            s.vars.append([(n,'int!')]);s.fissi.add(n)
            s.blocco(3);s.vars.pop();s.w('end');s.cicli-=1
        elif c<18 and s.cicli<2:
            s.cicli+=1
            n=nuovo('w');s.w('var int! %s := 0'%n);s.fissi.add(n);s.vars[-1].append((n,'int!'))
            if R.random()<0.5:
                s.w('while %s < 4 and %s'%(n,s.e('bool',1)));s.w('  %s := %s + 1'%(n,n));s.blocco(3);s.w('end')
            else:
                s.w('repeat');s.w('  %s := %s + 1'%(n,n));s.blocco(3);s.w('until %s >= 3 or %s'%(n,s.e('bool',1)))
            s.cicli-=1
        elif c==18:
            t=R.choice(['int','str'])
            s.w('switch %s'%s.e(t,1))
            for k in (['0, 1','-1','3, 7'] if t=='int' else ['"a", ""','"abc"']): s.w('case '+k);s.blocco(2)
            if R.random()<0.6: s.w('else');s.blocco(2)
            s.w('end')
        elif c==19:
            s.w('switch type %s'%s.e(R.choice(T),1))
            for k in ['int, bool','str','nil']: s.w('case '+k);s.blocco(1)
            s.w('else');s.blocco(1);s.w('end')
        elif c==20:
            k=R.randrange(5)
            if k<2: s.w('assert %s%s'%(s.p('bool',2)+R.choice([' or true',' or true','']),R.choice(['',' : "m " + '+s.p('str',1),' : '+s.p('float',1)])))
            elif k==2: s.w('assume %s or COST > 1'%s.p('bool',1))
            else:
                s.w('if %s and %s'%(s.e('bool',1),s.e('bool',1)))
                s.w('  raise(%s%s)'%(s.e(R.choice(T),1),R.choice(['',', "msg"',', '+s.e('int',0)])))
                s.w('end')
        else:
            v=s.tutte('int')
            s.w('begin "b"')
            if v:
                n=R.choice(v);s.w('  pre %s <> 77'%n);s.w('  post old.%s = %s or true'%(n,n))
            s.blocco(3);s.w('end')
    def p(s,t,d):                  # un'espressione in un contratto: solo chiamate pure
        global funcs
        t0=funcs;funcs=[];s.puri=1
        r=s.e(t,d);funcs=t0;s.puri=0
        return r
for k in range(NF):
    ris=R.choice(['int!','int','float!','float','bool!','str!','str','int!',''])
    f=F(ris);nome=nuovo('f')
    par=[R.choice(T)+R.choice(['','!']) for _ in range(R.randint(0,3))]
    f.vars[0]=[('p%d'%j,t) for j,t in enumerate(par)]
    assegnabili=R.random()<0.6
    if not assegnabili: f.fissi|={'p%d'%j for j in range(len(par))}
    freccia=''
    if R.random()<0.35: freccia=' %s%s >>'%(f.p('bool',1),R.choice(['',' or true',' or true',' or true']))
    if R.random()<0.35 and (ris or not assegnabili):
        g=F(ris);g.vars=[[('result',ris)]] if ris else [list(f.vars[0])]
        freccia=(freccia or ' >>')+' '+g.p('bool',2)+R.choice(['',' or true',' or true',' or true'])
    f.w('var int! z%d := 1'%k);f.vars[0].append(('z%d'%k,'int!'))
    for _ in range(R.randint(1,5)): f.stm()
    if ris and R.random()<0.97: f.w('result := %s'%f.e(ris.rstrip('!'),3))
    separato=R.random()<0.2
    testa='%s %s(%s)%s native auto'%('func '+ris if ris else 'proc',nome,', '.join('%s p%d'%(t,j) for j,t in enumerate(par)),freccia)
    if separato: righe+=[testa+' ...','','... %s %s'%('func' if ris else 'proc',nome)]+f.righe+['end','']
    else: righe+=[testa]+f.righe+['end','']
    funcs.append((nome,par,ris))
open('%s/r%d.cpl'%(cart,seme),'w').write('\n'.join(righe)+'\n')
val={'int':['0','1','2','-3','7','12','9223372036854775807','nil'],'float':['0.0','1.5','-2.25','100.0','3','nil'],
     'bool':['true','false','nil'],'str':['"abc"','""','"così fan"','"a"','nil']}
u=['import r%d'%seme]
for nome,par,ris in funcs:
    for _ in range(12 if par else 1):
        a=[R.choice(val[t.rstrip('!')][:-1] if R.random()<0.95 else val[t.rstrip('!')]) for t in par]
        u+=['try','  ? "%s ", r%d.%s(%s)'%(nome,seme,nome,', '.join(a)),'catch (int i)','  ? "%s int ", i'%nome,'catch (str s)','  ? "%s str ", s'%nome,
            'catch (error e)','  ? "%s ", e.Module(), ":", e.Line(), ": ", e.Message(), " ", e.Value()'%nome,'end']
open('%s/u%d.cpl'%(cart,seme),'w').write('\n'.join(u)+'\n')
