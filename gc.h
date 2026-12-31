// Variante 1: mark-and-sweep semplice, senza generazioni. È il riferimento per tutti i confronti.
// Ogni collect: (1) azzera i segni e mette in pila gli oggetti bloccati, (2) marca con una pila esplicita,
// (3) sweep compattando i sopravvissuti nello stesso vettore.
#pragma once
#ifndef GC_MIN_THREAD
#define GC_MIN_THREAD 100000   // con piu' thread, per ognuno: ogni raccolta li ferma tutti
#endif
#include "gccommon.h"

#include <iostream>

//#define GC_DEBUG

namespace gc {

class GC;
class Tracer;

#ifdef GC_DEBUG
enum: uint32_t { MAGIC_LIVE=0x600DC0DEu, MAGIC_DEAD=0xDEAD600Du };
#endif

// ogni oggetto gestito deriva da questa classe e va creato con new (mai delete a mano)
class GCObject {
  bool marked=false;
  int locked=0;
  friend class GC;
  friend class Tracer;
#ifdef GC_DEBUG
  uint32_t magic=0;     // MAGIC_LIVE da add() in poi, MAGIC_DEAD quando liberato
#endif
protected:
  // deve chiamare t(p) per ogni puntatore a oggetti gestiti contenuto nell'oggetto (nullptr ammessi).
  // Default: nessun figlio. Dentro trace non si devono creare oggetti gestiti né modificare la struttura.
  virtual void trace(Tracer&){}
  // chiamata dallo sweep per liberare l'oggetto; ridefinibile per pool/riciclo
  virtual void reclaim(){
#ifdef GC_DEBUG
    checkLive();
    magic=MAGIC_DEAD;
#endif
    delete this;
  }
public:
  GCObject();
  // la copia di un oggetto è un oggetto nuovo: viene registrata e non eredita i lock dell'originale
  GCObject(const GCObject&):GCObject(){}
  GCObject& operator=(const GCObject&){return *this;}
  virtual ~GCObject()=default;
  //
  int lock(){
#ifdef GC_DEBUG
    checkLive();
#endif
    return __atomic_add_fetch(&locked,1,__ATOMIC_RELAXED);
  }
  int unlock(){
#ifdef GC_DEBUG
    checkLive();
#endif
    int n=__atomic_sub_fetch(&locked,1,__ATOMIC_RELAXED);
    assert(n>=0);
    return n;
  }
  int lockCnt() const {return locked;}
#ifdef GC_DEBUG
  void checkLive(){assert(magic==MAGIC_LIVE);}
  void kill(){magic=MAGIC_DEAD;}
  void resuscitate(){magic=MAGIC_LIVE;}
#endif
  virtual string print() const {return "???";}
};

// passato a trace(): marca il figlio e lo mette sulla pila del GC (niente ricorsione)
class Tracer {
  std::vector<GCObject*>& work; // referenza al vettore che contiene gli oggetti da esplorare
  explicit Tracer(std::vector<GCObject*>& w):work(w){}
  friend class GC;
public:
  Tracer(const Tracer&)=delete;
  Tracer& operator=(const Tracer&)=delete;
  void operator()(GCObject* c){
#ifdef GC_DEBUG
    if (c) c->checkLive();
#endif
    if (c && !c->marked){
      c->marked=true;    // segna l'oggetto come marcato
      work.push_back(c); // mette i suoi figli tra gli oggetti da marcare (versione non ricorsiva)
    }
  }
};

struct Heap {
  std::vector<GCObject*> objs;
  Pacer pacer;
  uint64_t allocated=0;
  bool sporco=false;                   // marcato e non ancora spazzato
  void* riciclo=nullptr;               // il recycler degli int di questo thread
};
inline thread_local Heap* mioHeap=nullptr;
class GC {
  std::vector<Heap*> heaps;
  std::vector<GCObject*> work; // pila della marcatura
  GCStats st;
  int paused=0;
  bool collecting=false;
  void (*dopoMarca2)()=nullptr;             // i canali che nessuno usa piu' (turni.cpp)
  void (*dopoMarcatura)(Tracer&)=nullptr;   // change done-e-call: puo' salvare oggetti non marcati (marcandoli e bloccandoli)

  void mark(){
    // un solo passaggio: i bloccati sono le radici, tutti gli altri partono non marcati
    for(Heap* h:heaps) for(GCObject* o:h->objs){
      o->marked=o->locked>0;
      if(o->marked) work.push_back(o); // aggiunge agli oggetta da esplorare tutte le radici bloccate
    }
    // ora cicla nella lista degli oggetta da esplorare
    Tracer t(work);
    svuotaPila(t);
    if(dopoMarcatura) {dopoMarcatura(t);svuotaPila(t);}
    if(dopoMarca2) dopoMarca2();
  }
  void svuotaPila(Tracer& t){
    while(!work.empty()){
      GCObject* p=work.back();
      work.pop_back();
      st.traces++;
      p->trace(t);
    }
  }
  public:
  void sweep(Heap* h){
    h->sporco=false;
    std::vector<GCObject*>& objs=h->objs;
    std::swap(h->riciclo,mioHeap->riciclo);   // gli int liberati tornano al thread che li ha creati
    size_t j=0,n=objs.size();
    for(size_t i=0;i<n;i++){
      GCObject* o=objs[i];
      if(o->marked) objs[j++]=o;
      else o->reclaim();
    }
    objs.resize(j);
    std::swap(h->riciclo,mioHeap->riciclo);
  }
public:
  static GC& get(){static GC g;return g;}
  static const char* name(){return "simple";}
  GC()=default;
  GC(const GC&)=delete;
  GC& operator=(const GC&)=delete;
  ~GC(){ // alla chiusura reclama tutti gli oggetti ancora registrati, così vengono chiamati i distruttori
    collecting=true;
    for(Heap* h:heaps) {for(GCObject* o:h->objs) o->reclaim();h->objs.clear();}
  }
  __attribute__((noinline)) Heap* nuovoHeap(){mioHeap=new Heap();heaps.push_back(mioHeap);return mioHeap;}
  void add(GCObject* o){
    Heap* h=mioHeap;
    if(__builtin_expect(h==nullptr,0)) h=nuovoHeap();
    if(h->pacer.due() && paused==0) collect(0);
    h->objs.push_back(o);
    h->pacer.added++;
  }
  // gli oggetti di un thread finito passano a un altro heap
  void unisci(Heap* da,Heap* a){
    if(da->sporco) sweep(da);
    if(a->sporco) sweep(a);
    for(Heap* h:heaps) if(h==a){
      a->objs.insert(a->objs.end(),da->objs.begin(),da->objs.end());
      a->pacer.added+=da->pacer.added;
    }
    heaps.erase(std::find(heaps.begin(),heaps.end(),da));
    delete da;
  }
  Heap* primo(){return heaps[0];}
  __attribute__((noinline)) void collect(int i=1){
    insieme::esclusivo e;
    if(e.si && i==0 && !mioHeap->pacer.due()) return;     // l'ha appena fatta un altro
    PauseTimer pt(st);
    st.fullCollections++;
    for(Heap* h:heaps) if(h->sporco) sweep(h);   // di un thread fermo da allora
    collecting=true;
    mark();
    collecting=false;
    for(Heap* h:heaps) h->sporco=true;
    if(i!=0 || !e.si) for(Heap* h:heaps) sweep(h); else sweep(mioHeap);   // gli altri lo fanno quando ripartono
    if(heaps.size()>1) for(Heap* h:heaps) if(h->pacer.minObjs==GC_MIN_OBJS) h->pacer.minObjs=GC_MIN_THREAD;
    for(Heap* h:heaps) h->pacer.afterCollect(h->sporco?0:h->objs.size());
  }
  void collectFull(){collect(1);}
  static bool marcato(const GCObject* o){return o->marked;}   // solo dentro dopoMarcatura
  void setDopoMarcatura(void (*f)(Tracer&)){dopoMarcatura=f;}
  void setDopoMarcatura2(void (*f)()){dopoMarca2=f;}
  void pause(){paused++;}
  void resume(){assert(paused>0);paused--;}
  int setGCPercent(int p){int old=p;return old;}
  size_t setMinObjs(size_t m){return m;}
  size_t size() const {size_t n=0;for(Heap* h:heaps) n+=h->objs.size();return n;}
  const GCStats& stats() const {
#ifdef GC_DEBUG
    std::cout << "-- stats-- live:" << size() << " peak:" << st.peakObjects << " allocated:" << st.allocated << " freed:" << st.freed  << " limit:" << pacer.limit << std::endl;
#endif
    return st;
  }
  void resetStats(){st=GCStats{};}
  void addRecycled(GCObject* o){add(o); /* alternativa ... objs.push_back(o); */}    
  void printLocked(){
	for(Heap* h:heaps) for(const GCObject* const& o:h->objs) 
	  if (o->locked>0)
	    cout << o->print() << endl;
  }


};

inline GCObject::GCObject(){
#ifdef GC_DEBUG
      magic=MAGIC_LIVE;
#endif
  GC::get().add(this);
}

inline GC& stdGC(){return GC::get();}

//// radici: puntatore da usare nel programma (non dentro gli oggetti gestiti) che tiene bloccato l'oggetto

template <class T> // requires std::derived_from<T, GCObject>
class lockgc_ptr {
  T* ptr=nullptr;
  void set(T* p){ // blocca il nuovo prima di sbloccare il vecchio: funziona anche con p==ptr
    if(p) p->lock();
    T* old=ptr;
    ptr=p;
    if(old) old->unlock();
  }
public:
  lockgc_ptr(){}
  lockgc_ptr(T* p){set(p);}
  lockgc_ptr(const lockgc_ptr& o){set(o.ptr);}                   // la copia aggiunge un lock
  lockgc_ptr(lockgc_ptr&& o) noexcept {ptr=o.ptr;o.ptr=nullptr;} // lo spostamento trasferisce il lock
  ~lockgc_ptr(){set(nullptr);}
  lockgc_ptr& operator=(T* p){set(p);return *this;}
  lockgc_ptr& operator=(const lockgc_ptr& o){set(o.ptr);return *this;}
  lockgc_ptr& operator=(lockgc_ptr&& o) noexcept {
    if(this!=&o){T* old=ptr;ptr=o.ptr;o.ptr=nullptr;if(old) old->unlock();}
    return *this;
  }
  T* get() const {return ptr;}
  T* operator->() const {
#ifdef GC_DEBUG
    ptr->checkLive();
#endif
    return ptr;
  }
  operator T*() const {return ptr;}
};

//// campi che si registrano da soli: GCAuto + gc_ptr (

class GCAuto;

class gc_ptr_base {
protected:
  GCObject* ptr=nullptr;
  GCObject* owner; // oggetto che contiene il campo: serve alla write barrier
  explicit gc_ptr_base(GCObject* o):owner(o){}
  friend class GCAuto;
};

// oggetto i cui figli sono i suoi membri gc_ptr: non serve scrivere trace()
class GCAuto: public GCObject {
  std::vector<gc_ptr_base*> fields;
protected:
  void trace(Tracer& t) override {for(gc_ptr_base* f:fields) t(f->ptr);};
public:
  GCAuto()=default;
  GCAuto(const GCAuto&)=delete; // la copia avrebbe i campi registrati nell'originale
  GCAuto& operator=(const GCAuto&)=delete;
  void registerField(gc_ptr_base* f){fields.push_back(f);}
};

// da usare solo come membro di una classe derivata da GCAuto: gc_ptr<T> campo{this};
template <class T> class gc_ptr : public gc_ptr_base {
public:
  explicit gc_ptr(GCAuto* o):gc_ptr_base(o){o->registerField(this);}
  gc_ptr(const gc_ptr&)=delete; // un gc_ptr esiste solo registrato nel suo oggetto
  gc_ptr& operator=(const gc_ptr& o){return *this=o.get();}
  gc_ptr& operator=(T* p){ptr=p;return *this;}
  T* get() const {return static_cast<T*>(ptr);}
  T* operator->() const {return get();}
  operator T*() const {return get();}
};

#define GC_ptr(cl,name) gc_ptr<cl> name{gc_ptr<cl>(this)}

// un sistema per bloccare un array di obj*
template <class T> class gc_array_ : public GCObject {
  vector<T*>& data;
public:	
  explicit gc_array_(vector<T*>& d):data{d}{lock();}
  void trace(Tracer& t) override {for(auto& a:data)t(a);}
};

} // namespace gc

