// cpl2_oggetti.h: il C++ generato per i corpi misti (change oggetti-cpp): i valori semplici sono variabili C++,
// gli oggetti restano dell'interprete. Lo include solo <x>_native.cpp, quando serve.
#ifndef CPL2_OGGETTI_H
#define CPL2_OGGETTI_H
#include "cpl2_auto.h"
#include <cstdio>
#include <cstdlib>
namespace cpl2 { namespace rt {

// c'e' stato un errore e lo tiene l'interprete. riga: da dargli se non ne ha una (0: la sa gia')
struct guasto {int riga;};

struct M {
  const cpl2_objects* const o;
  void* const x;
  const cpl2_call* const c;
  explicit M(const cpl2_call* k):o(reinterpret_cast<const cpl2_call4*>(k)->objects),x(k->ctx),c(k){}
  [[noreturn]] __attribute__((noinline,cold)) static void via(int riga){throw guasto{riga};}
  static void se(int r,int riga){if (__builtin_expect(r<0,0)) via(riga);}

  // l'istruzione k del corpo, eseguita dall'interprete
  void passo(int k){se(o->step(x,k),0);}
  bool salta(int k){int r=o->step(x,k);se(r,0);return r!=0;}
  [[noreturn]] void mai(){via(0);}
  void interrotto(){o->step(x,-1);}    // in un catch(...): chiude own, poi l'errore prosegue

  // la pila dell'interprete; sotto: quanti valori restano sopra
  template<class T> void metti(const T& v,int sotto){cpl2_value y=valore(v);o->push(x,&y,sotto);}
  void oggetto(cpl2_object v,int sotto){o->push_object(x,v,sotto);}
  void togli(int n){o->drop(x,n);}
  cpl2_object cima(int d){return o->at(x,d);}
  void giu(int d){if (d>0) o->sink(x,d);}
  void altezza(int n,int riga){
	if (o->size(x)!=n) {fprintf(stderr,"line %d: %d values on the stack, expected %d\n",riga,(int)o->size(x),n);abort();}
  }
  // il valore a profondita' d come T. modo: CPL2_KEEP, CPL2_DROP, + CPL2_MESSAGE
  template<class T> void prendi(int d,int modo,int riga,const char* chi,const char* tipo,nv<T>& r){
	cpl2_value v;
	se(o->take(x,d,codice((T*)0),modo,chi,tipo,&v),riga);
	da_(v,r);
  }
  static int codice(int64_t*){return CPL2_INT;}
  static int codice(double*){return CPL2_FLOAT;}
  static int codice(bool*){return CPL2_BOOL;}
  static int codice(std::string*){return CPL2_STR;}
  template<class T> static void da_(const cpl2_value& v,nv<T>& r){
	r.ok=v.type!=CPL2_NIL;
	if (r.ok) r.v=conv<T>::from(v);
  }

  // variabili del frame
  template<class T> void locale(int k,int riga,nv<T>& r){cpl2_value v;se(o->local(x,k,codice((T*)0),&v),riga);da_(v,r);}
  cpl2_object variabile(int k){return o->variable(x,k);}
  cpl2_object scrivi(int k,int togli){cpl2_object r=o->store(x,k,togli);if (!r) via(0);return r;}

  // membri
  template<class T> void leggi(cpl2_object a,cpl2_site& s,int riga,nv<T>& r){
	cpl2_value v;
	se(o->get(x,a,&s,codice((T*)0),&v),riga);
	da_(v,r);
  }
  void leggiOgg(cpl2_object a,cpl2_site& s,int riga){se(o->get_object(x,a,&s),riga);}
  template<class T> void assegna(cpl2_object a,cpl2_site& s,const T& v,int riga,cpl2_object self){
	cpl2_value y=valore(v);
	se(o->set(x,a,&s,&y,self),riga);
  }
  void assegnaOgg(cpl2_object a,cpl2_site& s,int modo,int riga,cpl2_object self){se(o->set_object(x,a,&s,modo,self),riga);}
  int metodo(cpl2_object a,cpl2_site& s,int riga){int r=o->method(x,a,&s);se(r,riga);return r;}
  void lega(int d,cpl2_site& s,int riga){se(o->bind(x,d,&s),riga);}
  void chiama(int n,int riga,cpl2_object self){se(o->call(x,n,self),riga);}

  // a[i], d[k]
  template<class K,class T> void elemento(cpl2_object a,const K& k,int riga,nv<T>& r){
	cpl2_value y=valore(k),v;
	se(o->element(x,a,&y,codice((T*)0),&v),riga);
	da_(v,r);
  }
  template<class K> void elementoOgg(cpl2_object a,const K& k,int riga){
	cpl2_value y=valore(k),v;
	se(o->element(x,a,&y,0,&v),riga);
  }

  // dentro un catch(...): l'errore passa all'interprete, con la pila com'era al try
  void preso(int altezza,int daCatch){
	try {throw;}
	catch (const guasto& g) {
	  if (g.riga>0) o->fault(x,g.riga);
	  o->caught(x,altezza,daCatch,0,nullptr,nullptr,0);
	}
	catch (const lancio& l) {
	  cpl2_value v=l.val;
	  if (v.type==CPL2_STR) {v.s=l.testo.data();v.n=(int64_t)l.testo.size();}
	  std::string t=l.what();
	  o->caught(x,altezza,daCatch,l.riga,l.conValore?&v:nullptr,t.data(),(int64_t)t.size());
	}
	catch (const std::exception& e) {std::string t=e.what();o->caught(x,altezza,daCatch,0,nullptr,t.data(),(int64_t)t.size());}
	catch (...) {o->caught(x,altezza,daCatch,0,nullptr,"unknown C++ exception",21);}
  }
  // un generatore (change generatori-in-cpp): lo stato lasciato all'ultimo yield, nullptr la prima volta
  template<class S> S* ripresa(){return static_cast<S*>(*reinterpret_cast<const cpl2_call5*>(c)->state);}
  template<class S> S& sospendi(){
	const cpl2_call5* k=reinterpret_cast<const cpl2_call5*>(c);
	if (*k->state==nullptr) {
	  *k->state=new S;
	  *k->destroy=[](void* s){delete static_cast<S*>(s);};
	}
	return *static_cast<S*>(*k->state);
  }
  void fineCatch(int preso){o->caught_end(x,preso);}
  void fineFinally(){se(o->finish(x),0);}
};
template<class F> inline void guardiaM(const cpl2_call* c,F f){
  M m(c);
  try { f(m); }
  catch (const guasto& g) { if (g.riga>0) m.o->fault(m.x,g.riga); }
  catch (...) { guardia(c,[]{throw;}); }
}
} }
#endif
