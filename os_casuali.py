# Programmi casuali con os.Exec e file.Pipe (change modulo-os): quello che dice verify confrontato con ./interpreter -c.
#   make && python3 os_casuali.py <primo seme> <quanti> <cartella> <interprete> [<verify>]
# Un obbligo proved non deve fallire, uno refuted non deve passare, e un errore deve avere il suo obbligo. L'interprete
# che raccoglie a ogni allocazione controlla anche il GC:
#   c++ -g -O1 -DGC_MIN_OBJS=1 -DGC_PERCENT=0 interpreter.cpp rete.cpp archivio.cpp sistema.cpp terminale.cpp zlib/libzcpl2.a -o <igc>
import random,sys,subprocess,os,re
from concurrent.futures import ThreadPoolExecutor
import threading
R=os.path.dirname(os.path.abspath(__file__))+'/'; D=os.path.abspath(sys.argv[3]); os.makedirs(D,exist_ok=True)
INT=os.path.abspath(sys.argv[4]) if len(sys.argv)>4 else R+'interpreter'
VER=os.path.abspath(sys.argv[5]) if len(sys.argv)>5 else R+'verify'
lock=threading.Lock()
def prog(seed):
    r=random.Random(seed)
    V=['p','q','e']; F=['f','m']
    out=[]
    def segno(ind):
        out.append(ind+'? "@%d"'%(len(out)+2+OFF))
    def cap(ing):
        x=r.random()
        if x<.3: return None
        if x<.8: return r.choice(V)
        if x<.9: return 'nil'
        return r.choice(F)
    def exe():
        c=r.choice(['"cat <&- 2>/dev/null"','"echo a"','["echo","a"]','["manca-x"]','"kill -9 $$"','"exit 2"','[]' if r.random()<.15 else '"true"'])
        a=[c]
        if r.random()<.6: a.append('wait := '+r.choice(['true','true','false','os.Exist(".")']))
        for k in ['input','output','error']:
            x=cap(k=='input')
            if x and r.random()<(.35 if k=='input' else .6): a.append(k+' := '+x)
        return 'os.Exec(%s)'%', '.join(a)
    def stm(ind,liv):
        x=r.random()
        if x<.3: segno(ind); out.append(ind+exe())
        elif x<.55: segno(ind); out.append(ind+r.choice(V)+'.Close()')
        elif x<.65: segno(ind); out.append(ind+'? '+r.choice(V)+'.'+r.choice(['ReadAll()','Eof()']))
        elif x<.7: segno(ind); v=r.choice(V); out.append(ind+'? %s.Open()'%v)
        elif x<.78: segno(ind); out.append(ind+'state %s.%s'%(r.choice(V),r.choice(['Opened','Closed','Readable','Writable'])))
        elif x<.82: segno(ind); out.append(ind+r.choice(['f.Open("ff%d","w")'%seed,'f.Close()','m.Close()','%s := %s'%tuple(r.sample(V,2)),'%s := file.Pipe()'%r.choice(V)]))
        elif x<.97 and liv<3:
            segno(ind)
            c=r.choice([exe()+r.choice([' <> nil',' = nil',' = 0']),'%s.%s'%(r.choice(V),r.choice(['Opened','Closed','Readable','Writable'])),'os.Exist(".")','os.Exist("x")'])
            out.append(ind+'if '+c)
            for _ in range(r.randint(1,3)): stm(ind+'  ',liv+1)
            if r.random()<.5:
                out.append(ind+'else')
                for _ in range(r.randint(1,2)): stm(ind+'  ',liv+1)
            out.append(ind+'end')
        elif liv<2:
            segno(ind); out.append(ind+'for int i%d := 1 to 2'%len(out))
            for _ in range(r.randint(1,3)): stm(ind+'  ',liv+1)
            out.append(ind+'end')
    testa=['import os, file','proc prova()','  var file.Pipe! p := file.Pipe(), q := file.Pipe(), e := file.Pipe()','  var file.File! f := file.File()','  var file.MemFile! m := file.MemFile()']
    global OFF
    OFF=len(testa)
    for _ in range(r.randint(4,12)): stm('  ',0)
    return testa+out+['end','prova()']
def uno(seed):
    n='o%d'%seed; b=D+'/'+n
    with lock: t=prog(seed)
    open(b+'.cpl','w').write('\n'.join(t)+'\n')
    c=subprocess.run([R+'compiler',b+'.cpl'],capture_output=True,text=True)
    if c.returncode: return seed,'COMP '+c.stderr,0,0
    x=subprocess.run([INT,'-c',n],cwd=D,capture_output=True,text=True,timeout=20,stdin=subprocess.DEVNULL,errors='replace')
    v=subprocess.run([VER,'--all',b+'.pcd'],capture_output=True,text=True)
    es={}
    for l in v.stdout.splitlines():
        m=re.match(n+r':(\d+): (.*?) (proved|refuted|not proved)$',l)
        if m: es.setdefault(int(m[1]),[]).append((m[2],m[3]))
    segni=[int(k) for k in re.findall(r'@(\d+)',x.stdout)]
    male=''
    m=re.search(r'(?m)^'+n+r':(\d+): (.*)',x.stderr) if x.returncode else None
    fall=int(m[1]) if m else None
    if x.returncode and not m: male+='?? '+x.stderr
    if fall:
        o=es.get(fall,[])
        if o and all(e=='proved' for _,e in o): male+='PROVED ma fallisce %d %s %s; '%(fall,m[2],o)
        if not o: male+='nessun obbligo %d %s; '%(fall,m[2])
    # refuted: le righe raggiunte e superate
    pas=[s for s in segni if s!=fall]
    for s in set(pas):
        for o,e in es.get(s,[]):
            if e=='refuted': male+='REFUTED ma passa %d %s; '%(s,o)
    return seed,male,sum(e=='proved' for l in es.values() for _,e in l),sum(e=='refuted' for l in es.values() for _,e in l)
a,k=int(sys.argv[1]),int(sys.argv[2]); P=Q=M=0
with ThreadPoolExecutor(5) as ex:
    for s,m,p,q in ex.map(uno,range(a,a+k)):
        P+=p;Q+=q
        if m: M+=1; print(s,m) if M<12 else None
print('os_casuali: %d programmi, %d proved, %d refuted, %d sbagliati'%(k,P,Q,M))
sys.exit(M!=0)
