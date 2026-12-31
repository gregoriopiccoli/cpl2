// cpl2_auto.h: quello che serve al C++ generato per le func "native auto" (change traduzione-cpp). Lo
// include solo <x>_native.cpp, per primo. Ogni operazione e' quella dell'interprete con --typecheck:
// stessi valori, stessi messaggi, e la riga del sorgente cpl2.
#ifndef CPL2_AUTO_H
#define CPL2_AUTO_H
#ifdef __FAST_MATH__
#error "do not use -ffast-math or -Ofast: floats would differ from cpl2"
#endif
// a*b+c in un'istruzione sola cambia l'ultima cifra; un ciclo senza fine resta senza fine, come in cpl2
#ifdef __clang__
#pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#pragma GCC optimize("fp-contract=off","no-finite-loops")
#endif
#ifdef __GNUC__
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wtautological-compare"
#endif
#include <cfloat>
#if defined(FLT_EVAL_METHOD) && FLT_EVAL_METHOD!=0
#error "floats must be computed as double: on 32-bit x86 use -msse2 -mfpmath=sse"
#endif
#include "cpl2_native.h"
#include "cpl2_testo.h"
#include "cpl2_math.h"
#include <utility>
namespace cpl2 { namespace rt {

// i thread insieme (change thread-insieme): a ogni giro di un ciclo, e all'inizio di un corpo che ne chiama altri
inline const int64_t nessunoOccupato=0;
inline const cpl2_stop nessuno={0,nullptr,nullptr,nullptr,&nessunoOccupato,nullptr,nullptr,nullptr,nullptr};
inline void giro(const cpl2_stop* f){
#ifdef __GNUC__
  if (__builtin_expect(__atomic_load_n(&f->wanted,__ATOMIC_RELAXED)!=0,0)) f->wait();
#else
  if (*(const volatile int32_t*)&f->wanted!=0) f->wait();
#endif
}
// intorno a un corpo scritto a mano chiamato da uno tradotto
struct aMano {
  const cpl2_stop* f;
  const cpl2_library* l;
  aMano(const cpl2_stop* ff,const cpl2_library* ll):f{ff},l{ll}{if (f->enter!=nullptr) f->enter(l);}
  ~aMano(){if (f->leave!=nullptr) f->leave(l);}
};

// un valore che puo' essere nil
template<class T> struct nv {
  bool ok=false;
  T v{};
  nv(){}
  nv(const T& x):ok(true),v(x){}
  nv(T&& x):ok(true),v(std::move(x)){}
  nv(const std::optional<T>& x):ok(x.has_value()){if (x) v=*x;}
  nv(const nv&)=default;
  nv(nv&&)=default;
  nv& operator=(const nv&)=default;
  nv& operator=(nv&&)=default;
  nv& operator=(const T& x){v=x;ok=true;return *this;}
  nv& operator=(T&& x){v=std::move(x);ok=true;return *this;}
};

// un errore di un corpo tradotto: riga del sorgente, messaggio e, per raise(v), il valore
struct lancio: cpl2::error {
  int riga;
  bool conValore=false;
  cpl2_value val{};
  std::string testo;                   // il valore, se e' una str
  lancio(int r,const std::string& m):cpl2::error(m),riga(r){}
};
[[noreturn]] __attribute__((noinline,cold)) inline void err(int riga,const std::string& m){throw lancio(riga,m);}
[[noreturn]] __attribute__((noinline,cold)) inline void err(int riga,const char* m){throw lancio(riga,m);}

template<class T> inline void chk(const nv<T>& x,int riga,const char* m){if (__builtin_expect(!x.ok,0)) err(riga,m);}

inline std::string print(int64_t x){return std::to_string(x);}
inline std::string print(double x){return testo::daFloat(x);}
inline std::string print(bool x){return x?"true":"false";}
inline std::string print(const std::string& x){return x;}
template<class T> inline std::string print(const nv<T>& x){return x.ok?print(x.v):std::string("nil");}

inline cpl2_value valore(int64_t x){return conv<int64_t>::to(x);}
inline cpl2_value valore(double x){return conv<double>::to(x);}
inline cpl2_value valore(bool x){return conv<bool>::to(x);}
inline cpl2_value valore(const std::string& x){return conv<std::string>::to(x);}
template<class T> inline cpl2_value valore(const nv<T>& x){return x.ok?valore(x.v):cpl2_value{};}

// raise(v) e raise(v, msg)
[[noreturn]] __attribute__((noinline,cold)) inline void lancia(int riga,const cpl2_value& v,const std::string& m){
  lancio l(riga,m);
  l.conValore=true;
  l.val=v;
  if (v.type==CPL2_STR) l.testo.assign(v.s,(size_t)v.n);
  throw l;
}

// int: nessun trabocco silenzioso
[[noreturn]] __attribute__((noinline,cold)) inline void trabocco(int riga){err(riga,"integer overflow");}
[[noreturn]] __attribute__((noinline,cold)) inline void perZero(int riga){err(riga,"integer division by zero");}
inline int64_t add(int64_t a,int64_t b,int riga){int64_t r;if (__builtin_add_overflow(a,b,&r)) trabocco(riga);return r;}
inline int64_t sub(int64_t a,int64_t b,int riga){int64_t r;if (__builtin_sub_overflow(a,b,&r)) trabocco(riga);return r;}
inline int64_t mul(int64_t a,int64_t b,int riga){int64_t r;if (__builtin_mul_overflow(a,b,&r)) trabocco(riga);return r;}
inline int64_t quo(int64_t a,int64_t b,int riga){if (b==0) perZero(riga);if (b==-1) return sub(0,a,riga);return a/b;}
// a / b fra int (change divisione-float): il quoziente reale
inline double fquo(int64_t a,int64_t b,int riga){if (b==0) perZero(riga);return (double)a/(double)b;}
inline int64_t rem(int64_t a,int64_t b,int riga){if (b==0) perZero(riga);if (b==-1) return 0;return a%b;}

inline nv<double> fl(const nv<int64_t>& x){return x.ok?nv<double>((double)x.v):nv<double>();}

// = quando uno dei due puo' essere nil
template<class T> inline bool ok(const T&){return true;}
template<class T> inline bool ok(const nv<T>& x){return x.ok;}
template<class T> inline const T& val(const T& x){return x;}
template<class T> inline const T& val(const nv<T>& x){return x.v;}
inline bool uguali(int64_t a,double b){return (double)a==b;}
inline bool uguali(double a,int64_t b){return a==(double)b;}
template<class T> inline bool uguali(const T& a,const T& b){return a==b;}
template<class A,class B> inline bool eq(const A& a,const B& b){return ok(a) && ok(b)?uguali(val(a),val(b)):ok(a)==ok(b);}

// una funzione di cpl2_testo.h o cpl2_math.h, o una func scritta a mano: il suo errore prende la riga
template<class F> inline auto in(int riga,F f)->decltype(f()){
  try { return f(); }
  catch (const std::exception& e) { err(riga,std::string(e.what())); }
  catch (...) { err(riga,"unknown C++ exception"); }
}

template<class T> inline std::optional<T> opt(const nv<T>& x){return x.ok?std::optional<T>(x.v):std::nullopt;}
template<class T> inline const T& opt(const T& x){return x;}

// il confine con l'interprete
template<class T> struct da {static T get(const cpl2_value& v){return conv<T>::from(v);}};
template<class T> struct da<nv<T>> {static nv<T> get(const cpl2_value& v){return v.type==CPL2_NIL?nv<T>():nv<T>(conv<T>::from(v));}};
template<class T> inline void dai(const cpl2_call* c,const T& x){cpl2_value v=valore(x);c->result(c->ctx,&v);}

template<class F> inline void guardia(const cpl2_call* c,F f){
  try { f(); }
  catch (const lancio& l) {
    cpl2_value v=l.val;
    if (v.type==CPL2_STR) {v.s=l.testo.data();v.n=(int64_t)l.testo.size();}
    std::string m=l.what();
    reinterpret_cast<const cpl2_call2*>(c)->raise(c->ctx,l.riga,l.conValore?&v:nullptr,m.data(),(int64_t)m.size());
  }
  catch (const std::exception& e) { std::string m=e.what();c->error(c->ctx,m.data(),(int64_t)m.size()); }
  catch (...) { c->error(c->ctx,"unknown C++ exception",21); }
}

// start max (change start-max-veloce): il thread[T] di una variabile che serve solo per Result e Join. Se la chiamata si fa qui
// non nasce nessun oggetto dell'interprete; t c'e' solo per un thread vero, o per un errore
inline bool pieno(const cpl2_stop* f,int64_t max){
#ifdef __GNUC__
  return __builtin_expect(__atomic_load_n(f->busy,__ATOMIC_RELAXED)>=max,1);
#else
  return *(const volatile int64_t*)f->busy>=max;
#endif
}
// un pre falso e' un errore dello start, alla sua riga
[[noreturn]] __attribute__((noinline,cold)) inline void diTesta(int riga,const lancio& l){
  if (l.conValore) {
	cpl2_value v=l.val;
	if (v.type==CPL2_STR) {v.s=l.testo.data();v.n=(int64_t)l.testo.size();}
	lancia(riga,v,l.what());
  }
  throw lancio(riga,l.what());
}
template<class F> inline bool inTesta(int riga,F f){
  try {f();} catch (const lancio& l) {diTesta(riga,l);}
  return false;
}
template<class T> struct filo {
  const cpl2_stop* f=nullptr;
  void* t=nullptr;
  bool testa=false;                    // i pre sono passati: un errore e' del corpo
  bool pronto=false;
  nv<T> v;
  filo(){}
  filo(const filo&)=delete;
  filo& operator=(const filo&)=delete;
  ~filo(){azzera();}
  void azzera(){
	if (__builtin_expect(t!=nullptr,0)) f->drop(t);
	t=nullptr;testa=pronto=false;
  }
  __attribute__((noinline,cold)) bool avvia(const cpl2_stop* ff,int64_t max,cpl2_body corpo,std::initializer_list<cpl2_value> a){
	f=ff;
	t=f->start(max,corpo,(int32_t)a.size(),a.begin());
	return t!=nullptr;
  }
  __attribute__((noinline,cold)) void errore(const cpl2_stop* ff,const lancio& l){
	cpl2_value x=l.val;
	if (x.type==CPL2_STR) {x.s=l.testo.data();x.n=(int64_t)l.testo.size();}
	const std::string m=l.what();
	f=ff;
	t=f->failed(l.riga,l.conValore?&x:nullptr,m.data(),(int64_t)m.size());
  }
  __attribute__((noinline,cold)) void attendi(){
	cpl2_value x{},m{};
	int32_t r=0;
	const int32_t e=f->result(t,&x,&r,&m);
	if (e==1) {v=da<nv<T>>::get(x);pronto=true;return;}
	const std::string s(m.s,(size_t)m.n);
	if (e==2) lancia(r,x,s);
	throw lancio(r,s);
  }
  const nv<T>& risultato(){
	if (__builtin_expect(t!=nullptr && !pronto,0)) attendi();
	return v;
  }
};
} }
#endif
