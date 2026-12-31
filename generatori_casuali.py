#!/usr/bin/env python3
# Programmi casuali con i generatori (change generatori), confrontati con un modello in Python:
#   generatori_casuali.py <primo seme> <quanti> <directory> [--verify] [nativo]
# Per ogni seme scrive p<seme>.cpl, lo esegue con ./cpl2 -c e ne confronta l'uscita con quella del modello (un
# programma che nel modello fa troppi passi si salta). Con --verify guarda anche che nessun assert, Next o pre dichiarato
# proved da ./cpl2-verify sia la riga in cui l'esecuzione si ferma. Con nativo il programma e' tradotto in C++. Si lancia dalla radice del progetto.
import random,subprocess,sys,os
primo,quanti,cart=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]
qui=os.path.dirname(os.path.abspath(__file__))
VER='--verify' in sys.argv
NAT='nativo' in sys.argv[4:]                 # change generatori-in-cpp
INT=os.environ.get('CPL2',qui+'/cpl2')       # un altro interprete
MODELLO='''
class Err(Exception):
    def __init__(s,r,m): s.r=r;s.m=m
class Fuel(BaseException): pass
passi=[0]
def T():
    passi[0]+=1
    if passi[0]>4000: raise Fuel()
class Gen:
    def __init__(s,it): s.it=it;s.fine=False;s.corre=False;s.pronto=[]
    def avanti(s):
        T()
        s.corre=True
        try: s.pronto.append(next(s.it))
        except StopIteration: s.fine=True
        except BaseException: s.fine=True;raise
        finally: s.corre=False
    def chk(s,r,n):
        if s.corre: raise Err(r,n+": the generator is running")
    def Eof(s,r):
        s.chk(r,"Eof")
        if s.pronto: return False
        if not s.fine: s.avanti()
        return not s.pronto
    def Next(s,r):
        s.chk(r,"Next")
        if s.Eof(r): raise Err(r,"Next: the generator is finished")
        return s.pronto.pop()
    def Close(s,r):
        s.chk(r,"Close");s.fine=True;s.pronto=[]
def giri(c,r):
    if isinstance(c,list):
        i=0
        while i<len(c): yield c[i];i+=1
        return
    while True:
        T()
        if c.corre: raise Err(r,"for each: the generator is running")
        if c.Eof(r): return
        yield c.Next(r)
def A(c,r):
    if not c: raise Err(r,"assert failed")
def P(v): out.append("true" if v is True else "false" if v is False else str(v))
'''
class Prog:
    def __init__(s,seme):
        s.R=random.Random(seme); s.c=[]; s.p=[]; s.n=0; s.nv=0; s.interes=[]
    def cp(s,ind,t): s.c.append('  '*ind+t); return len(s.c)
    def py(s,ind,t): s.p.append('    '*ind+t)
    def nuovo(s,k): s.nv+=1; return k+str(s.nv)
    def expr(s,a,d=0):                       # (cpl2, python), interi 0..96
        R=s.R; k=R.random()
        if d>1 or k<0.3: v=str(R.randint(0,9)); return v,v
        if k<0.65 and a: v=R.choice(a); return v,v
        if k<0.75: v=R.choice(s.glob); return v,"G['"+v+"']"
        x,y=s.expr(a,d+1),s.expr(a,d+1); o=R.choice('+*')
        return '((%s %s %s) mod 97)'%(x[0],o,y[0]),'((%s %s %s) %% 97)'%(x[1],o,y[1])
    def cond(s,a):
        x,y=s.expr(a,1),s.expr(a,1); o=s.R.choice(['<','<=','=','<>','>'])
        return '%s %s %s'%(x[0],o,y[0]),'%s %s %s'%(x[1],{'=':'==','<>':'!='}.get(o,o),y[1])
    def creaGen(s,a,ci):                     # la chiamata di un generatore gia' scritto
        if not s.gen: return None
        n=s.R.choice(s.gen); x,y=s.expr(a),s.expr(a)
        return '%s(%s, %s)'%(n,x[0],y[0]),'%s(%s,%s,%d)'%(n,x[1],y[1],len(s.c)+1)
    # a: variabili int scrivibili, ro: solo leggibili, g: generatori locali, ingen: nel corpo di un generatore, prova: in un try
    def blocco(s,ic,ip,a,ro,g,ingen,prova,prof,n):
        a=list(a);ro=list(ro);g=list(g); s.py(ip,'T()')
        for _ in range(n): s.stm(ic,ip,a,ro,g,ingen,prova,prof)
    def stm(s,ic,ip,a,ro,g,ingen,prova,prof):
        R=s.R; k=R.random(); L=a+ro
        if ingen and not prova and k<0.30:
            e=s.expr(L); s.cp(ic,'yield '+e[0]); s.py(ip,'yield '+e[1]); return
        k=R.random()
        if k<0.12:
            e=s.expr(L); v=s.nuovo('v'); s.cp(ic,'var int! %s := %s'%(v,e[0])); s.py(ip,'%s=%s'%(v,e[1])); a.append(v)
        elif k<0.22 and a:
            v=R.choice(a); e=s.expr(L); s.cp(ic,'%s := %s'%(v,e[0])); s.py(ip,'%s=%s'%(v,e[1]))
        elif k<0.32:
            v=R.choice(s.glob); e=s.expr(L); s.cp(ic,'%s := %s'%(v,e[0])); s.py(ip,"G['%s']=%s"%(v,e[1]))
        elif k<0.40:
            e=s.expr(L); s.cp(ic,'? '+e[0]); s.py(ip,'P(%s)'%e[1])
        elif k<0.50:
            c=s.cond(L)
            if R.random()<0.6:               # spesso vera: il valore appena scritto
                v=R.choice(s.glob+a); w=str(R.randint(0,9)); pv="G['%s']"%v if v in s.glob else v
                if R.random()<0.7: s.cp(ic,'%s := %s'%(v,w)); s.py(ip,'%s=%s'%(pv,w))
                if R.random()<0.6: s.stm(ic,ip,a,ro,g,ingen,prova,prof)
                c=('%s = %s'%(v,w),'%s==%s'%(pv,w))
            # in un programma vero gli assert falsi fermano tutto: pochi
            r=s.cp(ic,'assert '+c[0]); s.py(ip,'A(%s,%d)'%(c[1],r)); 
        elif k<0.62:
            q=s.creaGen(L,ic); 
            if q:
                v=s.nuovo('g')
                if R.random()<0.25: s.cp(ic,'gm := '+q[0]); s.py(ip,"G['gm']="+q[1])
                else: s.cp(ic,'var generator[int]! %s := %s'%(v,q[0])); s.py(ip,v+'='+q[1]); g.append(v)
        elif k<0.80:
            v,pv=(R.choice(g),None) if g and R.random()<0.8 else ('gm',"G['gm']")
            pv=pv or v; m=R.random()
            if m<0.35:
                r=s.cp(ic,'if not %s.Eof()'%v); s.py(ip,'if not %s.Eof(%d):'%(pv,r))
                r=s.cp(ic+1,'? %s.Next()'%v); s.py(ip+1,'P(%s.Next(%d))'%(pv,r)); s.cp(ic,'end')
            elif m<0.6: r=s.cp(ic,'? %s.Next()'%v); s.py(ip,'P(%s.Next(%d))'%(pv,r))
            elif m<0.75: r=s.cp(ic,'? %s.Eof()'%v); s.py(ip,'P(%s.Eof(%d))'%(pv,r))
            elif m<0.85: r=s.cp(ic,'%s.Close()'%v); s.py(ip,'%s.Close(%d)'%(pv,r))
            elif prof<2:
                r=s.cp(ic,'while not %s.Eof()'%v); s.py(ip,'while not %s.Eof(%d):'%(pv,r))
                r=s.cp(ic+1,'? %s.Next()'%v); s.py(ip+1,'P(%s.Next(%d))'%(pv,r))
                s.blocco(ic+1,ip+1,a,ro,g,ingen,prova,prof+1,R.randint(0,2)); s.cp(ic,'end')
        elif k<0.92 and prof<2:
            w=s.nuovo('w'); t=R.random()
            if t<0.55 and s.gen: c=s.creaGen(L,ic)
            elif t<0.75: 
                v=R.choice(g) if g and R.random()<0.7 else 'gm'; c=(v,"G['gm']" if v=='gm' else v)
            else:
                xs=[s.expr(L) for _ in range(R.randint(0,3))]; c=('['+', '.join(x[0] for x in xs)+']','['+','.join(x[1] for x in xs)+']')
            cl=[]; co=[]
            for q in R.sample(['with','while','until'],R.choice([0,1,1,2])):
                b=s.cond([w]+L); cl.append(q+' '+b[0]); co.append((q,b[1]))
            r=s.cp(ic,'for each int %s in %s %s'%(w,c[0],' '.join(cl))); s.py(ip,'for %s in giri(%s,%d):'%(w,c[1],r))
            d=dict(co)
            if 'while' in d and 'with' in d:  # l'ordine: while prima di with
                pass
            if 'while' in d: s.py(ip+1,'if not (%s): break'%d['while'])
            if 'with' in d: s.py(ip+1,'if not (%s): continue'%d['with'])
            s.blocco(ic+1,ip+1,a,ro+[w],g,ingen,prova,prof+1,R.randint(1,3))
            if 'until' in d: s.py(ip+1,'if %s: break'%d['until'])
            s.cp(ic,'end')
        elif prof<2:
            if R.random()<0.5 or ingen and prova==0 and R.random()<0.3:
                c=s.cond(L); s.cp(ic,'if '+c[0]); s.py(ip,'if %s:'%c[1])
                s.blocco(ic+1,ip+1,a,ro,g,ingen,prova,prof+1,R.randint(1,3)); s.cp(ic,'end')
            else:
                e=s.nuovo('e'); s.cp(ic,'try'); s.py(ip,'try:')
                s.blocco(ic+1,ip+1,a,ro,g,ingen,1,prof+1,R.randint(1,3)); s.cp(ic,'catch (error %s)'%e); s.py(ip,'except Err as %s:'%e)
                s.cp(ic+1,'? %s.Line(), ":", %s.Message()'%(e,e)); s.py(ip+1,'out.append(str(%s.r)+":"+%s.m)'%(e,e)); s.cp(ic,'end')
    def programma(s):
        R=s.R; s.glob=['x0','x1','x2']; s.gen=[]
        s.cp(0,'module native auto' if NAT else ''); s.cp(0,'var int! x0 := 1, x1 := 2, x2 := 3'); s.cp(0,'func int vuoto(int! a, int! b) generator'); s.cp(0,'end')
        s.py(0,"G={'x0':1,'x1':2,'x2':3}"); s.py(0,'def vuoto_(a,b):'); s.py(1,'return'); s.py(1,'yield'); 
        s.py(0,'def vuoto(a,b,r): return Gen(vuoto_(a,b))'); s.py(0,"G['gm']=vuoto(0,0,0)")
        s.cp(0,'var generator[int]! gm := vuoto(0, 0)'); s.gen.append('vuoto')
        for i in range(R.randint(1,4)):
            n='f%d'%i; s.cp(0,'func int %s(int! a, int! b) generator'%n)
            pre=R.random()<0.3
            if pre: s.cp(1,'pre a <> 1')
            s.py(0,'def %s_(a,b):'%n); s.py(1,'if False: yield')
            s.ing=1; ciclo=R.random()
            if ciclo<0.35:
                s.cp(1,'while true'); s.py(1,'while True:'); s.blocco(2,2,['a','b'],[],[],1,0,1,R.randint(1,3))
                e=s.expr(['a','b']); s.cp(2,'yield '+e[0]); s.py(2,'yield '+e[1]); s.cp(2,'a := (a + 1) mod 97'); s.py(2,'a=(a+1)%97'); s.cp(1,'end')
            else: s.blocco(1,1,['a','b'],[],[],1,0,0,R.randint(2,6))
            s.cp(0,'end'); s.py(0,'def %s(a,b,r):'%n)
            if pre: s.py(1,'if a==1: raise Err(PRE[%r],"pre failed")'%n); s.pre[n]=[i for i,l in enumerate(s.c,1) if l.startswith('func int %s('%n)][0]+1
            s.py(1,'return Gen(%s_(a,b))'%n); s.gen.append(n)
        for i in range(R.randint(1,3)):
            s.cp(0,'proc p%d(int! a, int! b)'%i); s.py(0,'def p%d(a,b):'%i); s.blocco(1,1,['a','b'],[],[],0,0,0,R.randint(3,8)); s.cp(0,'end')
            s.cp(0,'try'); s.cp(1,'p%d(%d, 4)'%(i,R.randint(0,5))); a=s.c[-1].split('(')[1].split(',')[0]
            s.cp(0,'catch (error e)'); s.cp(1,'? "KO", e.Line(), ":", e.Message()'); s.cp(0,'end')
            s.py(0,'try: p%d(%s,4)'%(i,a)); s.py(0,'except Err as e: out.append("KO"+str(e.r)+":"+e.m)')
    pre=None
fatti=saltati=male=provati=0
for seme in range(primo,primo+quanti):
    P=Prog(seme); P.pre={}; P.programma()
    out=[]; amb={'out':out}
    try: exec(MODELLO+'\nPRE=%r\n'%P.pre+'\n'.join(P.p),amb)
    except amb['Fuel']: saltati+=1; continue
    f=os.path.join(cart,'p%d'%seme); open(f+'.cpl','w').write('\n'.join(P.c)+'\n')
    q=subprocess.run([qui+'/cpl2-comp']+['--build']*NAT+[f+'.cpl'],capture_output=True,env=dict(os.environ,CPL2_CXXFLAGS='-O0',CPL2_STACK_CHECK='1'))
    if NAT and not os.path.exists(f+'.so'): male+=1; print('SENZA LIBRERIA',seme,q.stderr.decode()); continue
    q=q if q.returncode else subprocess.run([INT,'-c',f],capture_output=True,timeout=60)
    u=(q.stdout+q.stderr).decode()
    if u!=''.join(x+'\n' for x in out): male+=1; print('DIVERSO',seme); open(f+'.py.out','w').write('\n'.join(out)+'\n'); open(f+'.cpl.out','w').write(u)
    fatti+=1
    if VER:
        v=subprocess.run([qui+'/cpl2-verify','--all',f+'.pcd'],capture_output=True,text=True).stdout.split('\n')
        ok=set()
        no=set()
        for l in v:
            w=l.split(':')
            if len(w)>2 and w[1].isdigit():
                for o in ('assert ','pre of generator.Next '):
                    if w[2].strip().startswith(o): (ok if w[2].strip()[len(o):].startswith('proved') else no).add((int(w[1]),o))
        provati+=len(ok)
        for x in out:
            y=x[2:] if x.startswith('KO') else x
            r=y.split(':')[0]
            if ':' in y and r.isdigit():
                o='assert ' if y.endswith('assert failed') else 'pre of generator.Next ' if y.endswith('is finished') else None
                if o and (int(r),o) in ok and (int(r),o) not in no: male+=1; print('PROVATO A TORTO',seme,x)
print('generatori_casuali: %d programs, %d skipped, %d wrong%s'%(fatti,saltati,male,', %d proved'%provati if VER else ''))
sys.exit(1 if male else 0)
