import sys,json
mod=sys.argv[1]
code=[l.rstrip('\n').split(' ',1) for l in open(sys.argv[2])]
code=[(a[0],a[1] if len(a)>1 else '') for a in code]
CT={'i':'int64_t','f':'double','b':'bool','s':'std::string'}
class No(Exception): pass
def ct(t): return CT[t[0]] if len(t)==1 else 'cpl2::rt::nv<%s>'%CT[t[0]]
def join(a,b):
    if a==b: return a
    if a=='N': return b[0]+'?'
    if b=='N': return a[0]+'?'
    if a[0]==b[0]: return a[0]+'?'
    raise No('two branches give %s and %s'%(a,b))
def typ(i):  # tipo che finisce in i (compreso)
    n=code[i][0]=='NOT_TYPE'
    if n: i-=1
    m={'INT_TYPE':'i','FLOAT_TYPE':'f','BOOL_TYPE':'b','STR_TYPE':'s','ANY_TYPE':'a'}
    if code[i][0] not in m: raise No('type')
    return m[code[i][0]]+('' if n else '?')
funcs={};consts={}
line=0
for i,(o,a) in enumerate(code):
    if o=='FUNC':
        ps=[];j=i+1
        while code[j][0]!='ENDPARM':
            if code[j][0]=='PARM': ps.append((code[j][1],typ(j-1)))
            j+=1
        na=j
        while code[na][0]!='NATIVE_ARGS': na+=1
        nt=na
        while code[nt][0]!='NATIVE': nt+=1
        lb=code[nt][1].split()[0]; e=nt
        while code[e]!=('LABEL',lb): e+=1
        z=e
        while code[z][0]!='ENDFUNC': z+=1
        funcs[a]=dict(ps=ps,ris=typ(i-1),pre=(na+1,nt),body=(nt+1,e),post=(e+1,z),n=a)
    if o=='CONST' and code[i-2][0].endswith('_CONST'): consts[a]=code[i-2]
def mang(n): return 'v_'+n.replace('.','_')
class T:
    def __init__(s,f): s.f=f;s.lab={};s.vars=dict(f['ps']);s.decl={}
    def run(s,a,b,emit):
        s.out=[];st=[];alive=True;line=0
        def w(x): s.out.append(x)
        def tmp(t,x):
            v='s%d_%s'%(len(st),{'?':'n'}.get(t[1:],'')+t[0]); s.decl[v]=ct(t); w('%s = %s;'%(v,x)); st.append((v,t,None))
        def conv(v,t,to):
            if t==to: return v
            if t=='N': return ct(to)+'()'
            if t[0]=='i' and to[0]=='f':
                if len(t)==1: return conv('double(%s)'%v,'f',to)
                raise No('nullable int in a float')
            if t[0]!=to[0]: raise No('%s in %s'%(t,to))
            return '%s(%s)'%(ct(to),v) if len(t)==1 else 'cpl2::rt::need(%s,"nil in %s!",%d)'%(v,CT[to[0]],line)
        def side(v,t,op,w_):
            if t=='N': raise No('nil operand')
            return v if len(t)==1 else 'cpl2::rt::need(%s,"the %s operand of %s is nil",%d)'%(v,w_,op,line)
        def spill(n):
            for k,(v,t,r) in enumerate(st):
                if r==n:
                    x='s%d_%s'%(k,('n' if len(t)>1 else '')+t[0]); s.decl[x]=ct(t); w('%s = %s;'%(x,v)); st[k]=(x,t,None)
        def jump(l):
            ts=[t for _,t,_ in st]
            old=s.lab.get(l)
            s.lab[l]=ts if old is None else [join(p,q) for p,q in zip(old,ts)]
            for k,(v,t,r) in enumerate(st):
                to=s.lab[l][k]
                if to=='N': continue
                x='s%d_%s'%(k,('n' if len(to)>1 else '')+to[0]); s.decl[x]=ct(to)
                if x!=v: w('%s = %s;'%(x,conv(v,t,to)))
        def land(l):
            r=[]
            for k,t in enumerate(s.lab[l]): r.append(('s%d_%s'%(k,('n' if len(t)>1 else '')+t[0]),t,None))
            return r
        def store(n,v,t):
            to=s.vars[n];spill(n);w('%s = %s;'%(mang(n),conv(v,t,to)))
        i=a
        while i<b:
            o,x=code[i];i+=1
            if o=='LINE': line=int(x);continue
            if o=='LABEL':
                if alive and x in s.lab or alive: jump(x)
                if x not in s.lab: alive=False;st=[];continue
                st=land(x);alive=True;w('L%s:;'%x);continue
            if not alive: continue
            if o.endswith('_TYPE'): continue
            if o=='INT_CONST': st.append(('int64_t(%s)'%x if x!='-9223372036854775808' else 'INT64_MIN','i',None))
            elif o=='FLOAT_CONST': st.append((x if '.' in x else x+'.0','f',None))
            elif o=='STR_CONST': st.append(('std::string(%s)'%json.dumps(x,ensure_ascii=False),'s',None))
            elif o in('TRUE','FALSE'): st.append((o.lower(),'b',None))
            elif o=='NIL': st.append(('nil','N',None))
            elif o=='LOAD_LOCAL': n=x.split()[0];st.append((mang(n),s.vars[n],n))
            elif o=='LOAD_RESULT': st.append(('v_result',s.vars['result'],'result'))
            elif o=='LOAD_MODULE':
                n=x.split()[0]
                if n in funcs: st.append((n,'F',None))
                elif n in consts:
                    k,c=consts[n];code[i-1]=(k,c);i-=1
                else: raise No('%s is a module variable'%n)
            elif o=='POP': st.pop()
            elif o in('VAR','BLOCK_VAR'): s.vars[x]=typ(i-2)[0]+'?';s.decl[mang(x)]=ct(s.vars[x]);w('%s = {};'%mang(x));st.append(('0','i',None))
            elif o in('VAR_STORE','BLOCK_VAR_STORE'):
                v,t,_=st.pop()
                if x.startswith('old.'): ty=t
                else:
                    # il tipo sta prima dell'espressione: nel prototipo si cerca all'indietro
                    d=0;j=i-2
                    while not code[j][0].endswith('_TYPE'): j-=1
                    ty=typ(j)
                s.vars[x]=ty;s.decl[mang(x)]=ct(ty);store(x,v,t);st.append((mang(x),ty,x))
            elif o in('STORE_LOCAL','STORE_RESULT'):
                n=x.split()[0] if o=='STORE_LOCAL' else 'result'
                v,t,_=st.pop();store(n,v,t);st.append((mang(n),s.vars[n],n))
            elif o in('PLUS','MINUS','MULT','DIV','MOD','IDIV'):
                op={'PLUS':'+','MINUS':'-','MULT':'*','DIV':'/','MOD':'mod','IDIV':'div'}[o]
                v2,t2,_=st.pop();v1,t1,_=st.pop();v1=side(v1,t1,op,'left');v2=side(v2,t2,op,'right')
                k=t1[0]+t2[0]
                if k=='ii': tmp('i','cpl2::rt::%s(%s,%s,%d)'%({'+':'add','-':'sub','*':'mul','/':'quo','div':'quo','mod':'rem'}[op],v1,v2,line))
                elif set(k)<=set('if') and op in '+-*/': tmp('f','double(%s) %s double(%s)'%(v1,op,v2))
                elif k=='ss' and op=='+': tmp('s','%s + %s'%(v1,v2))
                else: raise No('%s between %s and %s'%(op,t1,t2))
            elif o in('LT','LE','GT','GE','EQ','NE'):
                op={'LT':'<','LE':'<=','GT':'>','GE':'>=','EQ':'==','NE':'!='}[o]
                v2,t2,_=st.pop();v1,t1,_=st.pop()
                if 'N' in(t1,t2) or len(t1+t2)>2 and o in('EQ','NE'): raise No('= with nil (prototype)')
                nm={'==':'=','!=':'<>'}.get(op,op)
                v1=side(v1,t1,nm,'left');v2=side(v2,t2,nm,'right')
                if t1[0]!=t2[0] and set(t1[0]+t2[0])!=set('if'): raise No('%s between %s and %s'%(nm,t1,t2))
                c='double(%s)' if t1[0]!=t2[0] else '%s'
                tmp('b',(c+' %s '+c)%(v1,op,v2))
            elif o in('LE_LE','LT_LT','LE_LT','LT_LE'):
                p,q=[{'LT':'<','LE':'<='}[z] for z in o.split('_')]
                v3,t3,_=st.pop();v2,t2,_=st.pop();v1,t1,_=st.pop()
                if {t1,t2,t3}!={'i'}: raise No('chain')
                tmp('b','%s %s %s && %s %s %s'%(v1,p,v2,v2,q,v3))
            elif o=='NOT': v,t,_=st.pop();tmp('b','!%s'%v)
            elif o=='UMINUS': v,t,_=st.pop();tmp(t,'cpl2::rt::sub(0,%s,%d)'%(v,line) if t=='i' else '-%s'%v)
            elif o in('IF_AND','IF_OR'):
                v,t,_=st[-1]
                if t!='b': raise No('condition')
                w('if (%s%s) {'%('!' if o=='IF_AND' else '',v));jump(x);w('goto L%s; }'%x);st.pop()
            elif o=='IF_FALSE': v,t,_=st.pop();w('if (!(%s)) {'%v);jump(x);w('goto L%s; }'%x)
            elif o=='CASE':
                v,t,_=st.pop()
                if st[-1][1]!=t: raise No('case')
                w('if (%s == %s) {'%(st[-1][0],v));jump(x);w('goto L%s; }'%x)
            elif o=='GOTO': jump(x);w('goto L%s;'%x);alive=False
            elif o in('FOR_TO','FOR_DOWNTO'):
                p,e,q=st.pop(),st.pop(),st.pop()
                if [z[1] for z in(p,e,q)]!=['i']*3: raise No('for')
                w('%s = %s;'%(mang(x),conv(q[0],'i',s.vars[x])))
                tmp('i',e[0]);tmp('i',p[0])
            elif o=='FOR_TEST':
                v,t,_=st.pop();e,p=st[-2][0],st[-1][0]
                w('if (%s > 0 ? %s > %s : %s < %s) {'%(p,side(v,t,'<=','left'),e,side(v,t,'>=','left'),e));jump(x);w('goto L%s; }'%x)
            elif o=='FOR_NEXT': n=mang(x);w('%s = cpl2::rt::add(cpl2::rt::need(%s,"%s is nil",%d),%s,%d);'%(n,n,x,line,st[-1][0],line))
            elif o=='LOADX':
                v,t,_=st.pop()
                if t[0]!='s': raise No('.%s'%x)
                if x=='Len': tmp('i','cpl2::rt::len(%s)'%v)
                else: st.append((v,'M'+x,None))
            elif o=='CALL':
                n=int(x.split()[0]);args=st[len(st)-n:] if n else [];del st[len(st)-n:]
                v,t,_=st.pop()
                if t=='F':
                    f=funcs[v];r=['c_%s('%v,','.join(conv(q[0],q[1],p[1]) for q,p in zip(args,f['ps'])),')'];tmp(f['ris'],''.join(r))
                elif t=='MSubstr': tmp('s','cpl2::rt::substr(%s,%s,%s,%d)'%(v,conv(args[0][0],args[0][1],'i'),conv(args[1][0],args[1][1],'i'),line))
                elif t=='MAt': tmp('i','cpl2::rt::at(%s,%s,%d)'%(v,args[0][0],line))
                else: raise No('call')
            elif o=='RAISE': v,t,_=st.pop();w('cpl2::rt::err(%s,%d);'%(v,line));alive=False
            elif o in('PRE','POST'):
                m=st.pop()[0] if x=='2' else None;v=st.pop()[0]
                w('if (!(%s)) cpl2::rt::err(%s,%d);'%(v,'"%s: "+%s'%(o.lower(),m) if m else '"%s failed"'%o.lower(),line))
            else: raise No('pcode '+o)
        return s.out
out=['#include "%s_native.h"'%mod,'#include "cpl2_auto.h"','namespace %s {'%mod]
def sig(f,p): 
    d=lambda t:(('std::optional<%s>' if len(t)>1 else '%s') if t[0]!='s' else ('const std::optional<%s>&' if len(t)>1 else 'const %s&'))%CT[t[0]]
    r=CT[f['ris'][0]]
    return '%s %s%s(%s)'%(r,p,f['n'],', '.join('%s %s'%(d(t) if p=='' else ('const '+ct(t)+'&'),'p_'+n) for n,t in f['ps']))
bodies=[]
for f in funcs.values():
    try:
        for p in('','c_'):
            t=T(f);t.vars['result']=f['ris'][0]+'?'
            for _ in range(3):
                t.vars=dict(f['ps'],result=f['ris'][0]+'?') if p=='' else t.vars
                if p=='': L=t.run(*f['body'],True)
                else:
                    a=t.run(*f['pre'],True)
                    t.vars['result']=f['ris'];b=t.run(*f['post'],True)
                    L=a+['v_result = %s(%s);'%(f['n'],','.join(('p_'+n) if len(ty)==1 else 'p_%s.ok ? std::optional<%s>(p_%s.v) : std::nullopt'%(n,CT[ty[0]],n) for n,ty in f['ps']))]+b
            R=['static '*bool(p)+sig(f,p)+' {']
            for n,ty in f['ps']: R.append('  %s %s = %s;'%(ct(ty),mang(n),('p_'+n) if len(ty)==1 or p else 'p_%s ? %s(*p_%s) : %s()'%(n,ct(ty),n,ct(ty))))
            R.append('  %s v_result{};'%ct(t.vars['result']))
            R+=['  %s %s{};'%(c,v) for v,c in t.decl.items() if v not in [mang(n) for n,_ in f['ps']]]
            R+=['  '+x for x in L]
            R.append('  return %s;'%('cpl2::rt::need(v_result,"result: value nil",0)' if p=='' else 'v_result')); R.append('}')
            bodies.append('\n'.join(R))
            if p: out.append('static '+sig(f,p)+';')
        print('ok   ',f['n'],file=sys.stderr)
    except No as e: print('NO   ',f['n'],e,file=sys.stderr)
print('\n'.join(out+bodies+['}']))
