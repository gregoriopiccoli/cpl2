// cpl2_contenitori.h: array e dict delle func "native auto" (change contenitori-cpp). Lo include solo
// <x>_native.cpp, dopo cpl2_auto.h, quando un corpo tradotto usa un array o un dict.
//
// Una variabile contenitore e' un riferimento contato (rif) a un oggetto, come in cpl2: due variabili
// possono avere lo stesso array. L'oggetto ricorda il suo tipo esatto: un array[int!] puo' stare in una
// variabile array[int] e continua a rifiutare nil. Un letterale e' aperto (tipo nullptr) finche' non
// arriva a una variabile, un parametro, un risultato o un altro contenitore, che lo marca.
//
// Un array ricevuto dall'interprete si copia a pagine di 16 elementi, al primo tocco; le pagine cambiate
// tornano indietro alla fine della chiamata, anche con un errore. Un dict ricevuto non si copia: ogni
// operazione chiama l'interprete.
#ifndef CPL2_CONTENITORI_H
#define CPL2_CONTENITORI_H
#include "cpl2_auto.h"
#include "ankler/unordered_dense.h"        // la tabella dell'interprete: stesso ordine di visita
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <memory>
#include <new>
#include <unordered_map>
#include <vector>
namespace cpl2 { namespace rt {

// --- il tipo esatto, dal testo "array[dict[int!]]": uno solo per testo

struct tipoR {
  char g;                              // i f b s, a (array), d (dict)
  bool nil;                            // accetta nil
  const tipoR* el=nullptr;             // il tipo degli elementi
  const tipoR* nudo=nullptr;           // lo stesso senza "!": quello che porta un contenitore
  std::string testo;
};
// li usano piu' thread insieme (change thread-insieme): un tipo gia' fatto non cambia piu', l'elenco ha un lucchetto
inline const tipoR* tipo(const std::string& s){
  static std::recursive_mutex m;
  std::lock_guard<std::recursive_mutex> l(m);
  static std::map<std::string,std::unique_ptr<tipoR>> visti;
  auto f=visti.find(s);
  if (f!=visti.end()) return f->second.get();
  std::unique_ptr<tipoR> t(new tipoR());
  t->g=s[0];
  t->nil=s.back()!='!';
  t->testo=s;
  std::string n=t->nil?s:s.substr(0,s.size()-1);
  if (n.back()==']') {size_t p=n.find('[');t->el=tipo(n.substr(p+1,n.size()-p-2));}
  t->nudo=t->nil?t.get():tipo(n);
  return (visti[s]=std::move(t)).get();
}
// un valore di tipo a sta in un b
inline bool sotto(const tipoR* a,const tipoR* b){
  if (a==b) return true;
  if (a->g!=b->g || (a->nil && !b->nil)) return false;
  return a->el==nullptr || sotto(a->el,b->el);
}

// --- gli oggetti

struct confine;
struct ogg {
  int64_t cont=0;                      // i riferimenti
  int64_t h=-1;                        // il numero per l'interprete, -1: solo in C++
  const tipoR* tipo=nullptr;           // nullptr: aperto
  const tipoR* atteso=nullptr;         // di un aperto ricevuto (solo da una costante): per i messaggi
  bool congelato=false,controllo=false;// controllo: elementi di un tipo con with, le scritture si chiedono all'interprete
  ogg(){}
  ogg(const ogg&)=delete;
  ogg& operator=(const ogg&)=delete;
  virtual ~ogg(){}
  virtual void scarica(confine&){}     // porta all'interprete le modifiche
  virtual int32_t etich() const {return 0;}
};
template<class O> struct rif {
  typedef O oggetto;
  O* p=nullptr;
  rif(){}
  explicit rif(O* x):p(x){if (p) p->cont++;}
  rif(const rif& x):p(x.p){if (p) p->cont++;}
  rif(rif&& x) noexcept:p(x.p){x.p=nullptr;}
  ~rif(){if (p && --p->cont==0) delete p;}
  rif& operator=(const rif& x){O* v=p;p=x.p;if (p) p->cont++;if (v && --v->cont==0) delete v;return *this;}
  rif& operator=(rif&& x) noexcept {std::swap(p,x.p);return *this;}
  O* operator->() const {return p;}
};
template<class T> struct arr;
template<class T> struct diz;
template<class T> using array=rif<arr<T>>;
template<class T> using dict=rif<diz<T>>;
template<class R> inline R nuovo(const tipoR* t=nullptr){return R(new typename R::oggetto(t));}

// gli elementi di [] e [nil], e quelli di un letterale con int e float insieme: solo in un aperto
struct niente {};
struct numero {
  bool fl=false;int64_t i=0;double f=0;
  numero(){}
  numero(int64_t x):i(x){}
  numero(double x):fl(true),f(x){}
  explicit operator double() const {return fl?f:(double)i;}
};
inline std::string print(const niente&){return "nil";}
inline std::string print(const numero& x){return x.fl?print(x.f):print(x.i);}
inline cpl2_value valore(const niente&){return cpl2_value{};}
inline cpl2_value valore(const numero& x){return x.fl?valore(x.f):valore(x.i);}
inline nv<double> fl(const nv<numero>& x){return x.ok?nv<double>((double)x.v):nv<double>();}
template<class T> std::string print(const array<T>& a);
template<class T> std::string print(const dict<T>& a);

// la chiave di un dict e' la forma stampata
inline const std::string& chiave(const std::string& s){return s;}
template<class T> inline std::string chiave(const T& x){return print(x);}

[[noreturn]] __attribute__((noinline,cold)) inline void costante(const char* chi,int riga){
  err(riga,std::string(chi)+": the value is constant and cannot be modified");
}
[[noreturn]] __attribute__((noinline,cold)) inline void nonEntra(int riga,const std::string& dove,const std::string& v,const std::string& t){
  err(riga,dove+": value "+v+" is not compatible with type "+t);
}

// --- dal tipo C++ di un letterale a quello di dove arriva

template<class D,class S> struct verso;
template<class T> struct verso<T,T> {static const T& cast(const T& x){return x;}static const T& porta(const T& x,const tipoR*){return x;}};
template<> struct verso<double,int64_t> {static double cast(int64_t x){return (double)x;}static double porta(int64_t x,const tipoR*){return (double)x;}};
template<> struct verso<double,numero> {static double cast(const numero& x){return (double)x;}static double porta(const numero& x,const tipoR*){return (double)x;}};
template<> struct verso<numero,int64_t> {static numero cast(int64_t x){return numero(x);}};
template<> struct verso<numero,double> {static numero cast(double x){return numero(x);}};
template<class D> struct verso<D,niente> {static D cast(const niente&){return D();}static D porta(const niente&,const tipoR*){return D();}};
template<> struct verso<niente,niente> {static niente cast(const niente&){return niente();}static niente porta(const niente&,const tipoR*){return niente();}};
template<class T> struct verso<array<T>,array<T>> {
  static const array<T>& cast(const array<T>& a){return a;}
  static const array<T>& porta(const array<T>& a,const tipoR* t){a->marca(t->nudo);return a;}
};
template<class T> struct verso<dict<T>,dict<T>> {
  static const dict<T>& cast(const dict<T>& a){return a;}
  static const dict<T>& porta(const dict<T>& a,const tipoR* t){a->marca(t->nudo);return a;}
};
template<class D,class S> struct verso<array<D>,array<S>> {
  static array<D> cast(const array<S>& a){
	array<D> r(new arr<D>());
	for (int64_t i=0;i<a->n;i++) r->fondo(a->d[i].ok?nv<D>(verso<D,S>::cast(a->d[i].v)):nv<D>());
	return r;
  }
  static array<D> porta(const array<S>& a,const tipoR* t){
	array<D> r(new arr<D>(t->nudo));
	for (int64_t i=0;i<a->n;i++) r->fondo(a->d[i].ok?nv<D>(verso<D,S>::porta(a->d[i].v,t->el)):nv<D>());
	return r;
  }
};
template<class D,class S> struct verso<dict<D>,dict<S>> {
  static dict<D> cast(const dict<S>& a){
	dict<D> r(new diz<D>());
	for (auto& k:a->map) r->map[k.first]=k.second.ok?nv<D>(verso<D,S>::cast(k.second.v)):nv<D>();
	return r;
  }
  static dict<D> porta(const dict<S>& a,const tipoR* t){
	dict<D> r(new diz<D>(t->nudo));
	for (auto& k:a->map) r->map[k.first]=k.second.ok?nv<D>(verso<D,S>::porta(k.second.v,t->el)):nv<D>();
	return r;
  }
};
// un letterale in un tipo C++ piu' largo, ancora aperto
template<class D,class S> inline D cast(const S& x){return verso<D,S>::cast(x);}
template<class D,class S> inline nv<D> cast(const nv<S>& x){return x.ok?nv<D>(verso<D,S>::cast(x.v)):nv<D>();}

// il valore starebbe in t dopo la marcatura (entra() dell'interprete)
template<class T> inline bool entraV(const T&,const tipoR*){return true;}
template<class T> inline bool entra(const nv<T>& x,const tipoR* t);
template<class T> inline bool entraV(const array<T>& a,const tipoR* t){
  if (a->tipo!=nullptr) return sotto(a->tipo,t->nudo);
  for (int64_t i=0;i<a->n;i++) if (!entra(a->leggi(i,0),t->el)) return false;
  return true;
}
template<class T> inline bool entraV(const dict<T>& a,const tipoR* t){
  if (a->tipo!=nullptr) return sotto(a->tipo,t->nudo);
  bool ok=true;
  a->ognuno(0,[&](const std::string&,const nv<T>& x){if (!entra(x,t->el)) ok=false;});
  return ok;
}
template<class T> inline bool entra(const nv<T>& x,const tipoR* t){return x.ok?entraV(x.v,t):t->nil;}

// un contenitore arriva in un posto di tipo t: controllo, marcatura, promozione
template<class D,class S> inline D adatta(const S& x,const tipoR* t,int riga,const char* dove){
  if (!entraV(x,t)) nonEntra(riga,dove,print(x),t->testo);
  return verso<D,S>::porta(x,t);
}
template<class D,class S> inline nv<D> adatta(const nv<S>& x,const tipoR* t,int riga,const char* dove){
  if (!x.ok) {if (!t->nil) nonEntra(riga,dove,"nil",t->testo);return nv<D>();}
  return nv<D>(adatta<D,S>(x.v,t,riga,dove));
}

// il valore x da scrivere in un contenitore c, come arrayObj::elemento
template<class T> struct eCont: std::false_type {};
template<class O> struct eCont<rif<O>>: std::true_type {};
template<class T,class S> inline nv<T> elemento(const ogg* c,const nv<S>& x,int riga){
  if (c->tipo==nullptr) {
	if constexpr (std::is_same_v<T,S>) return x;
	else return cast<T>(x);
  }
  const tipoR* e=c->tipo->el;
  if (!x.ok) {if (!e->nil) nonEntra(riga,c->tipo->testo,"nil",e->testo);return nv<T>();}
  if constexpr (eCont<T>::value) {
	if (!entraV(x.v,e)) nonEntra(riga,c->tipo->testo,print(x.v),e->testo);
	return nv<T>(verso<T,S>::porta(x.v,e));
  } else return x;
}
template<class T,class S> inline nv<T> elemento(const ogg* c,const S& x,int riga){return elemento<T,S>(c,nv<S>(x),riga);}

// --- la chiamata in corso: un oggetto dell'interprete ha un solo oggetto C++

struct confine {
  const cpl2_call3* c;
  std::vector<rif<ogg>> oggetti;       // per numero; vuoto: non ancora visto
  confine* prima;
  static confine*& corrente(){static thread_local confine* x=nullptr;return x;}
  explicit confine(const cpl2_call* k):c(reinterpret_cast<const cpl2_call3*>(k)),prima(corrente()){corrente()=this;}
  ~confine(){corrente()=prima;}
  void* ctx() const {return c->base.base.ctx;}
  const cpl2_containers* t() const {return c->containers;}
  void metti(int64_t h,ogg* o){if ((size_t)h>=oggetti.size()) oggetti.resize((size_t)h+1);oggetti[(size_t)h]=rif<ogg>(o);}
  // un letterale o un contenitore locale che va in uno dell'interprete, o e' il risultato
  int64_t esporta(ogg* o){
	if (o->h<0) {
	  const std::string s=o->tipo!=nullptr?o->tipo->testo:std::string(o->etich()==CPL2_DICT?"dict":"array");   // aperto: vedi controlla()
	  o->h=t()->create(ctx(),s.data(),(int64_t)s.size());
	  metti(o->h,o);
	}
	return o->h;
  }
  void chiudi(){for (size_t i=0;i<oggetti.size();i++) if (oggetti[i].p) {rif<ogg> o=oggetti[i];o->scarica(*this);}}
};

template<class T> inline cpl2_value esce(confine&,const T& x){return valore(x);}
template<class T> inline cpl2_value esce(confine& k,const array<T>& x){cpl2_value v{};v.type=CPL2_ARRAY;v.i=k.esporta(x.p);return v;}
template<class T> inline cpl2_value esce(confine& k,const dict<T>& x){cpl2_value v{};v.type=CPL2_DICT;v.i=k.esporta(x.p);return v;}
template<class T> inline cpl2_value esce(confine& k,const nv<T>& x){return x.ok?esce(k,x.v):cpl2_value{};}

// il contenitore numero v.i, in un posto di tipo t; false se non e' di quel tipo (senza --typecheck)
template<class O> inline bool prendi(confine& k,const cpl2_value& v,const tipoR* t,rif<O>& out){
  if (v.type!=O::etichetta) return false;
  size_t h=(size_t)v.i;
  if (h<k.oggetti.size() && k.oggetti[h].p) {
	ogg* o=k.oggetti[h].p;
	if (o->tipo!=nullptr) {
	  if (!sotto(o->tipo,t->nudo)) return false;
	  out=rif<O>(static_cast<O*>(o));
	  return true;
	}
	if (o->atteso->nudo==t->nudo) {out=rif<O>(static_cast<O*>(o));return true;}
  }
  cpl2_value testo{};
  int32_t f=k.t()->info(k.ctx(),v.i,&testo);
  const tipoR* suo=nullptr;
  if (testo.n>0) {
	static thread_local const tipoR* ultimo=nullptr;                    // quasi sempre lo stesso
	if (ultimo==nullptr || ultimo->testo.compare(0,std::string::npos,testo.s,(size_t)testo.n)!=0) ultimo=tipo(std::string(testo.s,(size_t)testo.n));
	suo=ultimo;
	if (!sotto(suo,t->nudo)) return false;
  }
  out=rif<O>(new O(suo,v.i,k));
  out->congelato=(f&CPL2_CONSTANT)!=0;
  out->controllo=(f&CPL2_CHECKED)!=0;
  out->atteso=t;
  if (h>=k.oggetti.size() || !k.oggetti[h].p) k.metti(v.i,out.p);      // un aperto costante puo' averne due
  return true;
}

// un valore letto da un contenitore (tipo atteso t): false se e' di un altro tipo
inline bool entraValore(confine&,const cpl2_value& v,const tipoR*,nv<int64_t>& x){if (v.type!=CPL2_INT) return false;x.v=v.i;return x.ok=true;}
inline bool entraValore(confine&,const cpl2_value& v,const tipoR*,nv<double>& x){if (v.type!=CPL2_FLOAT) return false;x.v=v.f;return x.ok=true;}
inline bool entraValore(confine&,const cpl2_value& v,const tipoR*,nv<bool>& x){if (v.type!=CPL2_BOOL) return false;x.v=v.i!=0;return x.ok=true;}
inline bool entraValore(confine&,const cpl2_value& v,const tipoR*,nv<std::string>& x){
  if (v.type!=CPL2_STR) return false;
  x.v.assign(v.s,(size_t)v.n);
  return x.ok=true;
}
inline bool entraValore(confine&,const cpl2_value&,const tipoR*,nv<niente>&){return false;}      // solo letterali: mai ricevuti
inline bool entraValore(confine&,const cpl2_value&,const tipoR*,nv<numero>&){return false;}
template<class O> inline bool entraValore(confine& k,const cpl2_value& v,const tipoR* t,nv<rif<O>>& x){return x.ok=prendi<O>(k,v,t,x.v);}
template<class T> inline void entraEl(confine& k,const ogg* c,const cpl2_value& v,nv<T>& x,int riga){
  const tipoR* t=(c->tipo!=nullptr?c->tipo:c->atteso)->nudo;
  if (v.type==CPL2_NIL) {
	if (t->el->nil) {x.ok=false;return;}
	nonEntra(riga,t->testo,"nil",t->el->testo);
  }
  if (entraValore(k,v,t->el,x)) return;
  cpl2_value s{};
  k.t()->text(k.ctx(),&v,&s);
  nonEntra(riga,t->testo,std::string(s.s,(size_t)s.n),t->el->testo);
}
// una scrittura in un contenitore con elementi di un tipo con with: decide l'interprete (il predicato
// vede le modifiche fatte fin qui)
template<class T> __attribute__((noinline,cold)) void controlla(const ogg* c,const nv<T>& x,int riga){
  confine& k=*confine::corrente();
  cpl2_value v=esce(k,x),m{};
  k.chiudi();
  if (!k.t()->check(k.ctx(),c->h,&v,&m)) err(riga,std::string(m.s,(size_t)m.n));
  for (size_t i=0;i<k.oggetti.size();i++) {            // un letterale, aperto fin qui: l'ha marcato l'interprete
	ogg* o=k.oggetti[i].p;
	if (o==nullptr || o->tipo!=nullptr || o->atteso!=nullptr) continue;
	cpl2_value s{};
	o->controllo=(k.t()->info(k.ctx(),(int64_t)i,&s)&CPL2_CHECKED)!=0;
	if (s.n>0) o->tipo=tipo(std::string(s.s,(size_t)s.n));
  }
}
template<class T,class S> inline nv<T> nuovoEl(const ogg* c,const S& x,int riga){
  if (__builtin_expect(c->controllo,0)) {
	nv<T> r;
	if constexpr (std::is_same_v<S,T> || std::is_same_v<S,nv<T>>) r=x;
	else r=cast<T>(x);
	controlla(c,r,riga);
	return r;
  }
  return elemento<T>(c,x,riga);
}

// --- array

template<class T> struct arr: ogg {
  static const int32_t etichetta=CPL2_ARRAY;
  int32_t etich() const override {return etichetta;}
  enum {PAG=16};
  nv<T>* d=nullptr;
  int64_t n=0,cap=0;
  uint8_t* st=nullptr;                 // di un array ricevuto, per pagina: 1 = copiata, 2 = cambiata
  std::vector<int64_t> copiate;        // le pagine copiate
  int64_t nIn=0,cambiatoDa=INT64_MAX;  // la lunghezza che conosce l'interprete; da qui in poi e' tutto cambiato
  explicit arr(const tipoR* t=nullptr){this->tipo=t;}
  arr(const tipoR* t,int64_t hh,confine& k){
	this->tipo=t;h=hh;
	n=nIn=cap=k.t()->length(k.ctx(),h);
	riserva(cap,true);
  }
  ~arr() override {
	if (!std::is_trivially_destructible<nv<T>>::value) {
	  if (st==nullptr) for (int64_t i=0;i<n;i++) d[i].~nv<T>();
	  else for (int64_t p:copiate) for (int64_t i=p*PAG;i<n && i<(p+1)*PAG;i++) d[i].~nv<T>();
	}
	free(d);
  }
  // in un blocco solo gli elementi e, dopo, lo stato delle pagine
  void riserva(int64_t c,bool pagine){
	size_t e=(size_t)c*sizeof(nv<T>),q=pagine?(size_t)(c/PAG+1):0;
	void* b=malloc(e+q+1);
	if (b==nullptr) {if (d==nullptr) n=0;throw std::bad_alloc();}
	d=(nv<T>*)b;
	st=pagine?(uint8_t*)b+e:nullptr;
	if (pagine) memset(st,0,q);
  }
  void marca(const tipoR* t){
	if (this->tipo!=nullptr || congelato) return;
	this->tipo=t;
	if constexpr (eCont<T>::value)
	  for (int64_t i=0;i<n;i++) if (d[i].ok) d[i].v->marca(t->el->nudo);
  }
  __attribute__((noinline)) void carica(int64_t p,int riga){
	confine& k=*confine::corrente();
	cpl2_value v[PAG];
	int64_t da=p*PAG,m=std::min<int64_t>(PAG,n-da);
	k.t()->read(k.ctx(),h,da,m,v);
	// prima costruiti tutti, poi letti: un errore a meta' lascia una pagina da distruggere come le altre
	copiate.push_back(p);
	for (int64_t i=0;i<m;i++) new (&d[da+i]) nv<T>();
	st[p]=1;
	for (int64_t i=0;i<m;i++) entraEl(k,this,v[i],d[da+i],riga);
  }
  int64_t len() const {return n;}
  void scrivibile(int riga) const {if (congelato) costante("array",riga);}
  void tutto(int riga){if (st!=nullptr) for (int64_t p=0;p*PAG<n;p++) if (!st[p]) carica(p,riga);}
  __attribute__((noinline)) void cresci(){
	int64_t c=cap<8?16:cap*2;
	nv<T>* v=d;
	uint8_t* s=st;
	riserva(c,s!=nullptr);
	auto sposta=[&](int64_t da,int64_t a){for (int64_t i=da;i<a;i++) {new (&d[i]) nv<T>(std::move(v[i]));v[i].~nv<T>();}};
	if (s==nullptr) sposta(0,n);
	else {for (int64_t p:copiate) sposta(p*PAG,std::min<int64_t>(n,(p+1)*PAG));memcpy(st,s,(size_t)(cap/PAG+1));}
	free(v);
	cap=c;
  }
  [[noreturn]] __attribute__((noinline,cold)) void fuori(int64_t i,int riga) const {err(riga,"array: index "+std::to_string(i)+" out of range");}
  inline const nv<T>& leggi(int64_t i,int riga){
	if (st!=nullptr && __builtin_expect(!st[i/PAG],0)) carica(i/PAG,riga);
	return d[i];
  }
  inline const nv<T>& get(int64_t i,int riga){
	if (__builtin_expect((uint64_t)i>=(uint64_t)n,0)) fuori(i,riga);
	return leggi((int64_t)(uint64_t)i,riga);
  }
  template<class S> inline void set(int64_t i,const S& x,int riga){
	if (__builtin_expect(congelato,0)) costante("array",riga);
	if (__builtin_expect((uint64_t)i>=(uint64_t)n,0)) fuori(i,riga);
	nv<T> y=nuovoEl<T>(this,x,riga);
	if (st!=nullptr) {if (__builtin_expect(!st[i/PAG],0)) carica(i/PAG,riga);st[i/PAG]=3;}
	d[i]=std::move(y);
  }
  // in fondo, senza controlli
  inline void fondo(nv<T>&& x){
	if (__builtin_expect(n==cap,0)) cresci();
	if (st!=nullptr) {
	  int64_t p=n/PAG;
	  if (!st[p]) {if (n%PAG) carica(p,0);else copiate.push_back(p);}
	  st[p]=3;
	}
	new (&d[n]) nv<T>(std::move(x));
	n++;
  }
  template<class S> inline void append(const S& x,int riga){
	if (__builtin_expect(congelato,0)) costante("Append",riga);
	fondo(nuovoEl<T>(this,x,riga));
  }
  template<class S> void insert(int64_t i,const S& x,int riga){
	if (congelato) costante("Insert",riga);
	if (i<0 || i>n) err(riga,"Insert: index out of range");
	nv<T> y=nuovoEl<T>(this,x,riga);
	tutto(riga);
	fondo(std::move(y));
	std::rotate(d+i,d+n-1,d+n);
	cambiatoDa=std::min(cambiatoDa,i);
  }
  nv<T> remove(int64_t i,int riga){
	if (congelato) costante("Remove",riga);
	if (i<0 || i>=n) err(riga,"Remove: index out of range");
	tutto(riga);
	nv<T> r=std::move(d[i]);
	std::move(d+i+1,d+n,d+i);
	n--;
	d[n].~nv<T>();
	// un fondo() seguente rimette un elemento in una pagina che risulta gia' copiata
	if (st!=nullptr && n%PAG==0) {st[n/PAG]=0;copiate.erase(std::find(copiate.begin(),copiate.end(),n/PAG));}
	cambiatoDa=std::min(cambiatoDa,i);
	return r;
  }
  void scarica(confine& k) override {
	if (congelato) return;
	auto pezzo=[&](int64_t da,int64_t a){
	  cpl2_value v[PAG];
	  for (int64_t i=da;i<a;i++) v[i-da]=esce(k,d[i]);
	  k.t()->write(k.ctx(),h,da,a-da,v);
	};
	if (n!=nIn) {k.t()->resize(k.ctx(),h,n);nIn=n;}
	if (st==nullptr) for (int64_t i=0;i<n;i+=PAG) pezzo(i,std::min<int64_t>(n,i+PAG));
	else for (size_t j=0;j<copiate.size();j++) {
	  int64_t p=copiate[j];
	  if (!(st[p]&2) && (p+1)*PAG<=cambiatoDa) continue;
	  pezzo(p*PAG,std::min<int64_t>(n,(p+1)*PAG));
	  st[p]=1;
	}
	cambiatoDa=INT64_MAX;
  }
};

// --- dict

template<class T> struct diz: ogg {
  static const int32_t etichetta=CPL2_DICT;
  int32_t etich() const override {return etichetta;}
  ankerl::unordered_dense::map<std::string,nv<T>> map;    // solo di un dict nato in C++
  bool remoto=false;
  explicit diz(const tipoR* t=nullptr){this->tipo=t;}
  diz(const tipoR* t,int64_t hh,confine&):remoto(true){this->tipo=t;h=hh;}
  void marca(const tipoR* t){
	if (this->tipo!=nullptr || congelato) return;
	this->tipo=t;
	if constexpr (eCont<T>::value)
	  for (auto& e:map) if (e.second.ok) e.second.v->marca(t->el->nudo);
  }
  int64_t len() const {
	if (!remoto) return (int64_t)map.size();
	confine& k=*confine::corrente();
	return k.t()->length(k.ctx(),h);
  }
  bool trova(const std::string& c,nv<T>& x,int riga) const {
	if (!remoto) {auto f=map.find(c);if (f==map.end()) return false;x=f->second;return true;}
	confine& k=*confine::corrente();
	cpl2_value v{};
	if (!k.t()->find(k.ctx(),h,c.data(),(int64_t)c.size(),&v)) return false;
	entraEl(k,this,v,x,riga);
	return true;
  }
  bool has(const std::string& c) const {
	if (!remoto) return map.find(c)!=map.end();
	confine& k=*confine::corrente();
	cpl2_value v{};
	return k.t()->find(k.ctx(),h,c.data(),(int64_t)c.size(),&v)!=0;
  }
  nv<T> get(const std::string& c,int riga) const {
	nv<T> x;
	if (!trova(c,x,riga)) err(riga,c+": key not found in dict");
	return x;
  }
  template<class S> nv<T> getOr(const std::string& c,const S& altro,int riga) const {
	nv<T> x;
	if (!trova(c,x,riga)) x=altro;
	return x;
  }
  void metti(const std::string& c,nv<T>&& x){
	if (!remoto) {map[c]=std::move(x);return;}
	confine& k=*confine::corrente();
	cpl2_value v=esce(k,x);
	k.t()->store(k.ctx(),h,c.data(),(int64_t)c.size(),&v);
  }
  template<class S> void set(const std::string& c,const S& x,int riga){
	if (congelato) costante("dict",riga);
	metti(c,nuovoEl<T>(this,x,riga));
  }
  nv<T> remove(const std::string& c,int riga){
	if (congelato) costante("Remove",riga);
	nv<T> x;
	if (!trova(c,x,riga)) err(riga,"Remove: "+c+": key not found in dict");
	if (!remoto) map.erase(c);
	else {confine& k=*confine::corrente();k.t()->erase(k.ctx(),h,c.data(),(int64_t)c.size());}
	return x;
  }
  void clear(int riga){
	if (congelato) costante("Clear",riga);
	if (!remoto) map.clear();
	else {confine& k=*confine::corrente();k.t()->clear(k.ctx(),h);}
  }
  // nell'ordine della tabella
  void chiavi(std::vector<std::string>& c) const {
	if (!remoto) {c.reserve(map.size());for (auto& e:map) c.push_back(e.first);return;}
	confine& k=*confine::corrente();
	int64_t m=len();
	c.reserve((size_t)m);
	for (int64_t i=0;i<m;i++) {cpl2_value v{};k.t()->key(k.ctx(),h,i,&v);c.emplace_back(v.s,(size_t)v.n);}
  }
  template<class F> void ognuno(int riga,F f) const {
	std::vector<std::string> c;
	chiavi(c);
	for (auto& s:c) {nv<T> x;if (trova(s,x,riga)) f(s,x);}
  }
  array<std::string> keys() const {
	std::vector<std::string> c;
	chiavi(c);
	std::sort(c.begin(),c.end());
	static const tipoR* const t=cpl2::rt::tipo("array[str]");
	array<std::string> r(new arr<std::string>(t));
	for (auto& s:c) r->fondo(nv<std::string>(std::move(s)));
	return r;
  }
  void scarica(confine& k) override {
	if (remoto) return;
	k.t()->clear(k.ctx(),h);
	for (auto& e:map) {cpl2_value v=esce(k,e.second);k.t()->store(k.ctx(),h,e.first.data(),(int64_t)e.first.size(),&v);}
  }
};

// --- stampa, copia profonda, for each

template<class T> inline std::string print(const array<T>& a){
  std::string r="[";
  for (int64_t i=0;i<a->n;i++) {if (i) r+=",";r+=print(a->leggi(i,0));}
  return r+"]";
}
template<class T> inline std::string print(const dict<T>& a){
  std::string r;
  a->ognuno(0,[&](const std::string& k,const nv<T>& x){r+=(r.empty()?"{":",")+k+":"+print(x);});
  return r.empty()?"{}":r+"}";
}

// un contenitore raggiunto due volte si copia una volta sola
typedef std::unordered_map<const ogg*,rif<ogg>> copie;
template<class T> inline T clona(const T& x,copie&,int){return x;}
template<class T> array<T> clona(const array<T>& a,copie& f,int riga);
template<class T> dict<T> clona(const dict<T>& a,copie& f,int riga);
template<class T> inline nv<T> clonaEl(const nv<T>& x,copie& f,int riga){return x.ok?nv<T>(clona(x.v,f,riga)):nv<T>();}
// con elementi di un tipo con with la copia la fa l'interprete: solo lui sa il tipo intero
template<class O> __attribute__((noinline,cold)) rif<O> clonaLa(const rif<O>& a){
  confine& k=*confine::corrente();
  k.chiudi();
  rif<O> r;
  cpl2_value v{};
  v.type=O::etichetta;
  v.i=k.t()->clone(k.ctx(),a->h);
  prendi<O>(k,v,a->tipo!=nullptr?a->tipo:a->atteso,r);
  return r;
}
// la copia di un aperto (una costante) resta aperta; dentro un contenitore marcato prende subito quel tipo
template<class T> inline nv<T> clonaIn(const ogg* c,const nv<T>& x,copie& f,int riga){
  nv<T> r=clonaEl(x,f,riga);
  if constexpr (eCont<T>::value) if (r.ok && c->tipo!=nullptr) r.v->marca(c->tipo->el->nudo);
  return r;
}
template<class T> array<T> clona(const array<T>& a,copie& f,int riga){
  auto g=f.find(a.p);
  if (g!=f.end()) return array<T>(static_cast<arr<T>*>(g->second.p));
  if (a->controllo) {array<T> r=clonaLa(a);f[a.p]=rif<ogg>(r.p);return r;}
  array<T> r(new arr<T>(a->tipo));
  f[a.p]=rif<ogg>(r.p);
  for (int64_t i=0;i<a->n;i++) r->fondo(clonaIn(r.p,a->leggi(i,riga),f,riga));
  return r;
}
template<class T> dict<T> clona(const dict<T>& a,copie& f,int riga){
  auto g=f.find(a.p);
  if (g!=f.end()) return dict<T>(static_cast<diz<T>*>(g->second.p));
  if (a->controllo) {dict<T> r=clonaLa(a);f[a.p]=rif<ogg>(r.p);return r;}
  dict<T> r(new diz<T>(a->tipo));
  f[a.p]=rif<ogg>(r.p);
  a->ognuno(riga,[&](const std::string& k,const nv<T>& x){r->map[k]=clonaIn(r.p,x,f,riga);});
  return r;
}
template<class T> inline T clone(const T& a,int riga){copie f;return clona(a,f,riga);}

template<class T> struct giroA {        // l'array si segue dal vivo
  array<T> a;int64_t i=0,k=0;nv<T> v;
  void inizia(const array<T>& x){a=x;i=0;}
  bool avanti(int riga){if (i>=a->n) return false;v=a->leggi(i,riga);k=i++;return true;}
};
template<class T> struct giroD {        // le chiavi si copiano all'inizio, quelle tolte si saltano
  dict<T> a;std::vector<std::string> c;size_t i=0;std::string k;nv<T> v;
  void inizia(const dict<T>& x){a=x;c.clear();i=0;a->chiavi(c);}
  bool avanti(int riga){
	while (i<c.size()) {
	  k=c[i++];
	  if (a->trova(k,v,riga)) return true;
	}
	return false;
  }
};

// --- parametri, risultato, chiamata

template<class O> struct da<nv<rif<O>>> {
  static nv<rif<O>> get(const cpl2_value& v,const tipoR* t){
	nv<rif<O>> x;
	if (v.type!=CPL2_NIL && !prendi<O>(*confine::corrente(),v,t,x.v)) throw cpl2::error("invalid argument for a native func");
	x.ok=v.type!=CPL2_NIL;
	return x;
  }
};
template<class O> struct da<rif<O>> {static rif<O> get(const cpl2_value& v,const tipoR* t){return da<nv<rif<O>>>::get(v,t).v;}};
template<class T> inline void daiC(const cpl2_call* c,const T& x){
  confine& k=*confine::corrente();
  cpl2_value v=esce(k,x);
  c->result(c->ctx,&v);
}
template<class F> inline void guardiaC(const cpl2_call* c,F f){
  guardia(c,[&]{
	confine k(c);
	try { f(); } catch (...) { k.chiudi(); throw; }
	k.chiudi();
  });
}
} }
#endif
