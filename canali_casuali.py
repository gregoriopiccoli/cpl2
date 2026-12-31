#!/usr/bin/env python3
# Programmi casuali con i canali (change canali), confrontati con un modello in Python:
#   canali_casuali.py <primo seme> <quanti> <directory> <interprete> [nativo]
# Una catena di stadi: alcuni thread producono, ogni stadio ha uno o piu' thread che leggono in uno dei modi possibili e
# spediscono allo stadio dopo, il principale raccoglie. Con un solo thread per stadio si controlla anche l'ordine, altrimenti
# l'insieme dei valori: nessuno si perde e nessuno arriva due volte. Chi spedisce prova a usare ancora l'array spedito; a
# volte chi raccoglie smette prima e chiude tutto. Con nativo il programma e' tradotto in C++.
import os,random,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
primo,quanti,cart,interprete=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3],os.path.abspath(sys.argv[4])
nativo='nativo' in sys.argv[5:]
qui=os.path.dirname(os.path.abspath(__file__))
os.makedirs(cart,exist_ok=True)

LEGGI={                                      # {c} il canale, {v} la variabile, {usa} il corpo
 'for':  ['for each array[int] v in c','  {usa}','end'],
 'eof':  ['while not c.Eof()','  var array[int] v := c.Next()','  {usa}','end'],
 'eof2': ['while not c.Eof() and not c.Eof()','  var array[int] v := c.Next()','  if v.Len > 100','    ? c.Eof()','  end','  {usa}','end'],
 'misto':['while not c.Eof()','  for each array[int] v in c','    {usa}','  end','end'],
 'iter': ['for each array[int] v in passa(c)','  {usa}','end'],
}
def genera(seme):
    R=random.Random(seme); t=[]
    if nativo: t.append('module native auto')
    t+=['var int persi := 0 shared','func [T] T passa(Iterable[T]! x) generator','  for each T y in x','    yield y','  end','end',
        'proc chiudi(array[thread]! tt, channel[array[int]]! c)','  Join(tt)','  c.Close()','end']
    prod=R.randint(1,3); stadi=R.randint(0,3); presto=R.random()<0.25
    unico=prod==1
    # i produttori
    riusa=R.random()<0.5; finale=R.random()<0.3
    t+=['proc produci(channel[array[int]]! c, int! da, int! n)','  for int i := da to da + n - 1','    var array[int] a := [i]']
    if R.random()<0.5: t.append('    a.Append(i * 2)'); lun=2
    else: lun=1
    t.append('    c.Send(a)'); riga=len(t)
    if riusa:
        k=R.choice(['a.Append(1)','persa(a.Len)','persa(a[0])'])
        t+=['    try','      '+k,'      ? "NON FALLITO"','    catch (error e)','      if e.Message() <> "the value was sent to a channel at p%d:%d"'%(seme,riga),'        ? e','      end','    end']
    t+=['  end','end','proc persa(int x)','end']
    att=[]; canali=[]
    cap=lambda:R.choice([1,1,2,3,10])
    corpo=['var channel[array[int]]! c0 := channel[array[int]](%d)'%cap()]
    canali.append('c0'); base=0; lanci=[]
    for i in range(prod):
        n=R.randint(0,12); lanci.append('start produci(c0, %d, %d)'%(base,n)); att+=[[j,j*2][:lun] for j in range(base,base+n)]; base+=100
    corpo.append('start chiudi([%s], c0)'%', '.join(lanci))
    for s in range(1,stadi+1):
        q=R.randint(1,4); unico=unico and q==1
        modo=R.choice(list(LEGGI)); k=R.randint(1,9); op=R.choice(['v[0] := v[0] + %d'%k,'v.Append(%d)'%k,'v := [v[0] * %d, v.Len]'%k])
        t.append('proc stadio%d(channel[array[int]]! c, channel[array[int]]! d)'%s)
        for r in LEGGI[modo]:
            if '{usa}' in r:
                m=r[:len(r)-len(r.lstrip())]; t+=[m+op,m+'d.Send(v)']
            else: t.append('  '+r)
        t.append('end')
        for v in att:
            if ':= v[0]' in op: v[0]+=k
            elif 'Append' in op: v.append(k)
            else: v[:]=[v[0]*k,len(v)]
        corpo.append('var channel[array[int]]! c%d := channel[array[int]](%d)'%(s,cap()))
        corpo.append('start chiudi([%s], c%d)'%(', '.join(['start stadio%d(c%d, c%d)'%(s,s-1,s)]*q),s))
    c='c%d'%stadi
    if presto:                               # chi raccoglie smette: chi spedisce ha l'errore, e nessuno resta fermo
        for i,x in enumerate(corpo): corpo[i]=re.sub(r'^start chiudi','start provaChiudi',x)
        t+=['proc provaChiudi(array[thread]! tt, channel[array[int]]! c)','  for each thread t in tt','    try','      t.Join()','    catch (error e)','      if e.Message() <> "Send: the channel is closed"','        ? e','      end','    end','  end','  c.Close()','end']
        corpo+=['var int visti := 0','while visti < 2 and not %s.Eof()'%c,'  %s.Next()'%c,'  visti := visti + 1','end']
        corpo+=['c%d.Close()'%i for i in range(stadi+1)]
        corpo.append('? visti')
        return t+corpo,('esatto',str(min(2,len(att))))
    corpo+=['for each array[int] v in %s'%c,'  ? v','end','? %s.Len, %s.Eof()'%(c,c)]
    righe=['['+','.join(map(str,v))+']' for v in att]
    return t+corpo,('esatto' if unico else 'insieme','\n'.join(righe+['0true']))
def giro(seme):
    t,(come,att)=genera(seme); n='p%d'%seme; f=os.path.join(cart,n)
    open(f+'.cpl','w').write('\n'.join(t)+'\n')
    p=subprocess.run([qui+'/cpl2-comp']+(['--build'] if nativo else [])+[n+'.cpl'],cwd=cart,capture_output=True,text=True)
    if p.returncode: return seme,'compile: '+p.stderr[:600]
    try: p=subprocess.run([interprete,'-c',n],cwd=cart,capture_output=True,text=True,timeout=60)
    except subprocess.TimeoutExpired: return seme,'timeout'
    out=p.stdout.rstrip('\n').split('\n'); a=att.split('\n')
    if come=='insieme': out=sorted(out); a=sorted(a)
    if p.returncode or p.stderr or out!=a: return seme,'rc %d\n%s\n--- got\n%s\n--- expected\n%s'%(p.returncode,p.stderr[:600],'\n'.join(out)[:800],'\n'.join(a)[:800])
    return seme,None
male=0
with ThreadPoolExecutor(3 if nativo else 6) as ex:
    for s,e in ex.map(giro,range(primo,primo+quanti)):
        if e: male+=1; print('seed %d: %s'%(s,e))
print('%d programs with channels%s, %d wrong'%(quanti,' translated' if nativo else '',male))
sys.exit(1 if male else 0)
