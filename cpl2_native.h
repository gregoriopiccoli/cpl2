// L'interfaccia fra l'interprete cpl2 e una libreria nativa (change librerie-native; guida:
// docs/librerie native in cpl2.md). La includono l'interprete e i file generati da
// "compiler --native". Il confine e' solo C: nessun oggetto C++, nessuna eccezione e nessuna memoria
// passa di proprieta' da una parte all'altra.
//
// Una libreria gia' compilata deve funzionare con ogni interprete futuro: le strutture qui sotto non
// si cambiano. Chi ne aggiunge alza CPL2_NATIVE_VERSION e l'interprete continua ad accettare le
// versioni precedenti. Fanno eccezione le versioni da 2 a 5, con corpi tradotti che non sanno fermarsi
// quando un altro thread lo chiede: si ricompilano (change thread-insieme).
#ifndef CPL2_NATIVE_H
#define CPL2_NATIVE_H
#include <stdint.h>

#define CPL2_NATIVE_VERSION 7

// CPL2_ARRAY e CPL2_DICT (versione 3): i e' il numero del contenitore, valido solo durante la chiamata;
// CPL2_OTHER: un valore di un altro tipo, letto da un contenitore
enum { CPL2_NIL=0, CPL2_INT=1, CPL2_FLOAT=2, CPL2_BOOL=3, CPL2_STR=4, CPL2_ARRAY=5, CPL2_DICT=6, CPL2_OTHER=7 };

typedef struct cpl2_value {
  int32_t type;                        // CPL2_NIL ... CPL2_OTHER
  int64_t i;                           // int; bool: 0 o 1; array e dict: il suo numero
  double f;                            // float
  const char* s;                       // str: UTF-8, senza terminatore; valida solo durante la chiamata
  int64_t n;                           // str: lunghezza in byte
} cpl2_value;

// come la libreria consegna l'esito: chi riceve copia subito il testo
typedef struct cpl2_call {
  void* ctx;
  void (*result)(void* ctx,const cpl2_value* v);
  void (*error)(void* ctx,const char* message,int64_t n);
} cpl2_call;

// versione 2 (change traduzione-cpp): una libreria che dichiara la versione 2 riceve questa struttura,
// che comincia con quella della versione 1. raise consegna un errore con la riga del corpo cpl2; value
// e' il valore di raise(v), NULL per un errore a runtime
typedef struct cpl2_call2 {
  cpl2_call base;
  void (*raise)(void* ctx,int32_t line,const cpl2_value* value,const char* message,int64_t n);
} cpl2_call2;

// versione 3 (change contenitori-cpp): gli array e i dict dell'interprete. h e' il numero del contenitore: lo
// stesso oggetto ha lo stesso numero per tutta la chiamata, e resta vivo fino alla fine. Un testo ricevuto
// (value->s, *type, *message) vale fino alla chiamata seguente di una di queste funzioni; quelli dati si
// copiano subito. Nessuna controlla gli indici
enum { CPL2_CONSTANT=1,                // non si puo' modificare
       CPL2_CHECKED=2 };               // gli elementi hanno un tipo con with: prima di scrivere si chiama check
typedef struct cpl2_containers {
  int32_t (*info)(void* ctx,int64_t h,cpl2_value* type);          // CPL2_CONSTANT ...; type: "array[int!]", vuoto se aperto
  int64_t (*create)(void* ctx,const char* type,int64_t n);        // vuoto; "array" e "dict": aperto
  int64_t (*length)(void* ctx,int64_t h);
  // array: n elementi da from; resize aggiunge nil
  void (*read)(void* ctx,int64_t h,int64_t from,int64_t n,cpl2_value* out);
  void (*write)(void* ctx,int64_t h,int64_t from,int64_t n,const cpl2_value* v);
  void (*resize)(void* ctx,int64_t h,int64_t n);
  // dict: find ed erase danno 0 se la chiave manca; key da' la chiave numero i nell'ordine di visita
  int32_t (*find)(void* ctx,int64_t h,const char* key,int64_t n,cpl2_value* out);
  void (*store)(void* ctx,int64_t h,const char* key,int64_t n,const cpl2_value* v);
  int32_t (*erase)(void* ctx,int64_t h,const char* key,int64_t n);
  void (*clear)(void* ctx,int64_t h);
  void (*key)(void* ctx,int64_t h,int64_t i,cpl2_value* out);
  void (*text)(void* ctx,const cpl2_value* v,cpl2_value* out);    // il valore come lo stampa cpl2
  int64_t (*clone)(void* ctx,int64_t h);                  // Clone() dell'interprete: la copia ha lo stesso tipo, with compreso
  int32_t (*check)(void* ctx,int64_t h,const cpl2_value* v,cpl2_value* message);   // 0: v non puo' stare in h
} cpl2_containers;
typedef struct cpl2_call3 {
  cpl2_call2 base;
  const cpl2_containers* containers;
} cpl2_call3;

// versione 4 (change oggetti-cpp): gli oggetti dell'interprete, per un corpo misto (generato dal compilatore, non
// da scrivere a mano). Un cpl2_object e' un puntatore opaco, buono finche' l'oggetto sta anche sulla pila
// dell'interprete o in una variabile del corpo. Un errore non attraversa la libreria: la funzione da' un numero
// negativo (o NULL), l'interprete lo conserva, e la libreria esce chiamando fault
typedef void* cpl2_object;
typedef struct cpl2_site {             // un punto del C++ che usa un membro: l'interprete ci ricorda dove l'ha trovato
  const char* name;
  const char* body;                    // method: il nome della func nella libreria, "nodo.somma"
  int32_t bare;                        // 1: un nome nudo in un metodo, non o.nome
  int32_t id,pos,epoch;                // dell'interprete: all'inizio 0
  const void* type;
  int32_t direct;
} cpl2_site;
enum { CPL2_KEEP=0, CPL2_DROP=1, CPL2_MESSAGE=2 };   // il valore resta sulla pila o no; what e' tutto il messaggio
typedef struct cpl2_objects {
  cpl2_object nil;
  // esegue l'istruzione k del corpo (contate senza le LINE): 0, 1 se ha saltato, -1 con un errore. k < 0: un errore ha
  // interrotto il corpo di own, che si chiude; l'errore resta quello
  int32_t (*step)(void* ctx,int32_t k);
  void (*fault)(void* ctx,int32_t line);                          // line > 0: la riga di un errore che non ne ha una
  // la pila; below: quanti valori restano sopra
  void (*push)(void* ctx,const cpl2_value* v,int32_t below);
  void (*push_object)(void* ctx,cpl2_object o,int32_t below);
  void (*drop)(void* ctx,int32_t n);
  void (*sink)(void* ctx,int32_t below);                          // il valore in cima va sotto altri below
  cpl2_object (*at)(void* ctx,int32_t depth);
  int32_t (*size)(void* ctx);                                     // valori sulla pila dall'inizio del corpo: per le prove
  // il valore a depth, di tipo type (CPL2_INT ... CPL2_STR) o nil: lo toglie, o con CPL2_KEEP lo lascia. what: il nome nel
  // messaggio "x: value ... is not compatible with type int"
  int32_t (*take)(void* ctx,int32_t depth,int32_t type,int32_t mode,const char* what,const char* text,cpl2_value* out);
  cpl2_object (*self)(void* ctx);
  cpl2_object (*argument)(void* ctx,int32_t j);
  // una variabile del corpo, nominata dall'istruzione k: il valore semplice, l'oggetto, o l'oggetto dopo aver eseguito k,
  // che la scrive (drop: quanti valori togliere poi)
  int32_t (*local)(void* ctx,int32_t k,int32_t type,cpl2_value* out);
  cpl2_object (*variable)(void* ctx,int32_t k);
  cpl2_object (*store)(void* ctx,int32_t k,int32_t drop);
  // un membro di o: get un valore semplice, get_object lo mette sulla pila; set scrive un valore semplice,
  // set_object quello in cima. self: this del corpo che chiama, NULL se non e' un metodo
  int32_t (*get)(void* ctx,cpl2_object o,cpl2_site* s,int32_t type,cpl2_value* out);
  int32_t (*get_object)(void* ctx,cpl2_object o,cpl2_site* s);
  int32_t (*set)(void* ctx,cpl2_object o,cpl2_site* s,const cpl2_value* v,cpl2_object self);
  int32_t (*set_object)(void* ctx,cpl2_object o,cpl2_site* s,int32_t mode,cpl2_object self);
  // un metodo di o (NULL: l'oggetto in cima): 1 se il suo corpo e' proprio s->body, e in cima resta l'oggetto; 0
  // altrimenti, e in cima c'e' il metodo legato. bind fa la seconda cosa quando si era avuto 1
  int32_t (*method)(void* ctx,cpl2_object o,cpl2_site* s);
  int32_t (*bind)(void* ctx,int32_t depth,cpl2_site* s);
  int32_t (*call)(void* ctx,int32_t n,cpl2_object self);                      // chiama quello che sta sotto gli n argomenti
  // un elemento di un array o di un dict: type 0 lo mette sulla pila
  int32_t (*element)(void* ctx,cpl2_object o,const cpl2_value* key,int32_t type,cpl2_value* out);
  // try: caught prende l'errore conservato (message NULL) o quello dato, riporta la pila a depth valori e ci mette
  // l'error; again: l'errore viene da un catch. caught_end: fine di un catch (taken 1) o nessun catch adatto
  void (*caught)(void* ctx,int32_t depth,int32_t again,int32_t line,const cpl2_value* value,const char* message,int64_t n);
  void (*caught_end)(void* ctx,int32_t taken);
  int32_t (*finish)(void* ctx);                                   // fine del finally: rilancia l'errore in sospeso
} cpl2_objects;
typedef struct cpl2_call4 {
  cpl2_call3 base;
  const cpl2_objects* objects;
} cpl2_call4;

// versione 5 (change generatori-in-cpp): il corpo di un generatore. *state e' suo, NULL alla prima ripresa: quando la
// funzione esce a uno yield ci lascia le sue variabili, e *destroy le libera (la chiama l'interprete, una volta sola)
typedef struct cpl2_call5 {
  cpl2_call4 base;
  void** state;
  void (**destroy)(void* state);
} cpl2_call5;

typedef struct cpl2_function {
  const char* name;
  const char* signature;               // "func int! (int!)": confrontata con quella del .pcd; per una
                                       // func tradotta anche " #<impronta del corpo>"
  void (*call)(const cpl2_call* c,const cpl2_value* args);
} cpl2_function;

typedef struct cpl2_library {
  int32_t version;                     // la versione che serve: 7 se c'e' un corpo tradotto, 1 altrimenti
  const char* module;                  // solo informativo
  int32_t count;
  const cpl2_function* functions;
} cpl2_library;

// versione 6 (change thread-insieme): i thread girano insieme, e ogni tanto uno chiede agli altri di fermarsi.
// Il codice tradotto guarda wanted a ogni giro e chiama wait. enter e leave stanno intorno alla chiamata
// di un corpo scritto a mano, che di una libreria gira in un thread alla volta
typedef void (*cpl2_body)(const cpl2_call* c,const cpl2_value* args);
typedef struct cpl2_stop {
  int32_t wanted;
  void (*wait)(void);
  void (*enter)(const cpl2_library* l);
  void (*leave)(const cpl2_library* l);
  // versione 7 (change start-max-veloce): i thread occupati, da confrontare con il numero di start max. start fa partire body in
  // un altro thread, NULL se intanto il posto non c'e' piu'; failed da' un thread finito con quell'errore. result aspetta: 1 il
  // valore, 0 un errore (message), 2 uno di raise(out); quello che da' vale fino a drop, che lascia il thread
  const int64_t* busy;
  void* (*start)(int64_t places,cpl2_body body,int32_t n,const cpl2_value* args);
  void* (*failed)(int32_t line,const cpl2_value* value,const char* message,int64_t n);
  int32_t (*result)(void* thread,cpl2_value* out,int32_t* line,cpl2_value* message);
  void (*drop)(void* thread);
} cpl2_stop;
typedef struct cpl2_library7 {
  cpl2_library base;
  const cpl2_stop** stop;              // l'interprete ci scrive il suo quando apre la libreria
} cpl2_library7;

#ifdef _WIN32
#define CPL2_EXPORT __declspec(dllexport)
#else
#define CPL2_EXPORT __attribute__((visibility("default")))
#endif
#define CPL2_ENTRY "cpl2_native_library"      // l'unico simbolo cercato nella libreria

#ifdef __cplusplus
#include <exception>
#include <optional>
#include <stdexcept>
#include <string>
namespace cpl2 {
// throw cpl2::error("...") in un corpo diventa un errore cpl2, che si prende con catch
struct error: std::runtime_error { using std::runtime_error::runtime_error; };

template<class T> struct conv;
template<> struct conv<int64_t> {
  static int64_t from(const cpl2_value& v){return v.i;}
  static cpl2_value to(int64_t x){cpl2_value v{};v.type=CPL2_INT;v.i=x;return v;}
};
template<> struct conv<double> {
  static double from(const cpl2_value& v){return v.f;}
  static cpl2_value to(double x){cpl2_value v{};v.type=CPL2_FLOAT;v.f=x;return v;}
};
template<> struct conv<bool> {
  static bool from(const cpl2_value& v){return v.i!=0;}
  static cpl2_value to(bool x){cpl2_value v{};v.type=CPL2_BOOL;v.i=x;return v;}
};
template<> struct conv<std::string> {
  static std::string from(const cpl2_value& v){return std::string(v.s,(size_t)v.n);}
  static cpl2_value to(const std::string& x){cpl2_value v{};v.type=CPL2_STR;v.s=x.data();v.n=(int64_t)x.size();return v;}
};
template<class T> struct conv<std::optional<T>> {     // un tipo senza !: puo' essere nil
  static std::optional<T> from(const cpl2_value& v){if (v.type==CPL2_NIL) return std::nullopt;return conv<T>::from(v);}
  static cpl2_value to(const std::optional<T>& x){if (!x) return cpl2_value{};return conv<T>::to(*x);}
};
template<class T> void give(const cpl2_call* c,const T& x){cpl2_value v=conv<T>::to(x);c->result(c->ctx,&v);}

// esegue un corpo: nessuna eccezione esce dalla libreria
template<class F> void guard(const cpl2_call* c,F f){
  try { f(); }
  catch (const std::exception& e) { std::string m=e.what();c->error(c->ctx,m.data(),(int64_t)m.size()); }
  catch (...) { c->error(c->ctx,"unknown C++ exception",21); }
}
}
#endif
#endif
