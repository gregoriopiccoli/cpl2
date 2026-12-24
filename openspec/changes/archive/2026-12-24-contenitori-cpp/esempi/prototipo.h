// prototipo: tre modi di dare un array dell'interprete al C++
namespace proto {
typedef cpl2::rt::nv<int64_t> E;
struct tab { void (*read)(void*,int64_t,int64_t,int64_t*,uint8_t*); void (*write)(void*,int64_t,int64_t,const int64_t*,const uint8_t*); int64_t (*len)(void*); };
struct pag {
  const tab* t; void* h; E* d; int64_t n; uint8_t* st; std::vector<int64_t> toc;
  pag(const tab* t,void* h,int modo):t(t),h(h){n=t->len(h);d=(E*)malloc(n*sizeof(E)+16);st=(uint8_t*)calloc((n>>6)+1,1);if (modo==0) for(int64_t p=0;p<=(n-1)>>6;p++) load(p);}
  __attribute__((noinline)) void load(int64_t p){int64_t b[64];uint8_t z[64];int64_t k=std::min<int64_t>(64,n-(p<<6));t->read(h,p<<6,k,b,z);for(int i=0;i<k;i++){E& e=d[(p<<6)+i];e.ok=!z[i];e.v=b[i];}st[p]=1;toc.push_back(p);}
  E get(int64_t i){if ((uint64_t)i>=(uint64_t)n) cpl2::rt::err(1,"array: index out of range");if (__builtin_expect(!st[i>>6],0)) load(i>>6);return d[i];}
  void set(int64_t i,const E& v){if ((uint64_t)i>=(uint64_t)n) cpl2::rt::err(1,"array: index out of range");if (__builtin_expect(!st[i>>6],0)) load(i>>6);st[i>>6]=3;d[i]=v;}
  ~pag(){for(int64_t p:toc) if (st[p]&2) {int64_t b[64];uint8_t z[64];int64_t k=std::min<int64_t>(64,n-(p<<6));for(int i=0;i<k;i++){b[i]=d[(p<<6)+i].v;z[i]=!d[(p<<6)+i].ok;}t->write(h,p<<6,k,b,z);}free(d);free(st);}
};
struct pag4 {
  const tab* t; void* h; E* d; int64_t n; uint8_t* st; std::vector<int64_t> toc;
  pag4(const tab* t,void* h,int modo):t(t),h(h){n=t->len(h);d=(E*)malloc(n*sizeof(E)+16);st=(uint8_t*)calloc((n>>4)+1,1);if (modo==0) for(int64_t p=0;p<=(n-1)>>4;p++) load(p);}
  __attribute__((noinline)) void load(int64_t p){int64_t b[16];uint8_t z[16];int64_t k=std::min<int64_t>(16,n-(p<<4));t->read(h,p<<4,k,b,z);for(int i=0;i<k;i++){E& e=d[(p<<4)+i];e.ok=!z[i];e.v=b[i];}st[p]=1;toc.push_back(p);}
  E get(int64_t i){if ((uint64_t)i>=(uint64_t)n) cpl2::rt::err(1,"array: index out of range");if (__builtin_expect(!st[i>>4],0)) load(i>>4);return d[i];}
  void set(int64_t i,const E& v){if ((uint64_t)i>=(uint64_t)n) cpl2::rt::err(1,"array: index out of range");if (__builtin_expect(!st[i>>4],0)) load(i>>4);st[i>>4]=3;d[i]=v;}
  ~pag4(){for(int64_t p:toc) if (st[p]&2) {int64_t b[16];uint8_t z[16];int64_t k=std::min<int64_t>(16,n-(p<<4));for(int i=0;i<k;i++){b[i]=d[(p<<4)+i].v;z[i]=!d[(p<<4)+i].ok;}t->write(h,p<<4,k,b,z);}free(d);free(st);}
};
struct cb {                                    // modo 2 = una chiamata per elemento
  const tab* t; void* h; int64_t n;
  cb(const tab* t,void* h,int):t(t),h(h){n=t->len(h);}
  E get(int64_t i){if ((uint64_t)i>=(uint64_t)n) cpl2::rt::err(1,"x");int64_t b;uint8_t z;t->read(h,i,1,&b,&z);E e;e.ok=!z;e.v=b;return e;}
  void set(int64_t i,const E& v){if ((uint64_t)i>=(uint64_t)n) cpl2::rt::err(1,"x");int64_t b=v.v;uint8_t z=!v.ok;t->write(h,i,1,&b,&z);}
};
template<class A> void quick(A& a,int64_t lo,int64_t hi){
  int64_t i=lo,j=hi;E p=a.get((lo+hi)/2);
  while (i<=j) {
    for(;;){E x=a.get(i);cpl2::rt::chk(x,1,"n");if (!(x.v<p.v)) break;i=cpl2::rt::add(i,1,1);}
    for(;;){E x=a.get(j);cpl2::rt::chk(x,1,"n");if (!(x.v>p.v)) break;j=cpl2::rt::sub(j,1,1);}
    if (i<=j){E t=a.get(i);a.set(i,a.get(j));a.set(j,t);i=cpl2::rt::add(i,1,1);j=cpl2::rt::sub(j,1,1);}
  }
  if (lo<j) quick(a,lo,j);
  if (i<hi) quick(a,i,hi);
}
template<class A> int64_t cerca(A& a,int64_t v){int64_t lo=0,hi=a.n-1;while(lo<=hi){int64_t m=(lo+hi)/2;E x=a.get(m);cpl2::rt::chk(x,1,"n");if(x.v==v)return m;if(x.v<v)lo=m+1;else hi=m-1;}return -1;}
template<class A> int64_t somma(A& a){int64_t s=0;for(int64_t i=0;i<a.n;i++){E x=a.get(i);cpl2::rt::chk(x,1,"n");s=cpl2::rt::add(s,x.v,1);}return s;}
template<class A> int64_t uno(const tab* t,void* h,int modo,int op,int64_t v){A a(t,h,modo);if(op==0){quick(a,0,a.n-1);return 0;}if(op==1)return cerca(a,v);return somma(a);}
int64_t vai(const tab* t,void* h,int modo,int op,int64_t v){return modo==2?uno<cb>(t,h,modo,op,v):modo==3?uno<pag4>(t,h,modo,op,v):uno<pag>(t,h,modo,op,v);}
int64_t crivello(int64_t n){std::vector<uint8_t> a(n+1,1);int64_t c=0;for(int64_t i=2;i<=n;i++) if (a.at(i)){c++;for(int64_t j=i*i;j<=n;j+=i) a.at(j)=0;}return c;}
// contare parole con un dict locale
int64_t parole(const std::string& s){ankerl::unordered_dense::map<std::string,int64_t> d;std::string w;int64_t n=cpl2::testo::Len(s);for(int64_t i=0;i<n;i++){std::string c=s.substr(i,1);if(c==" "){auto f=d.find(w);if(f!=d.end())f->second=cpl2::rt::add(f->second,1,1);else d[w]=1;w="";}else w+=c;}return d.size();}
}
