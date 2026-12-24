// L'interfaccia fra l'interprete cpl2 e una libreria nativa (change librerie-native; guida:
// docs/librerie native in cpl2.md). La includono l'interprete e i file generati da
// "compiler --native". Il confine e' solo C: nessun oggetto C++, nessuna eccezione e nessuna memoria
// passa di proprieta' da una parte all'altra.
//
// Una libreria gia' compilata deve funzionare con ogni interprete futuro: le strutture qui sotto non
// si cambiano. Chi ne aggiunge alza CPL2_NATIVE_VERSION e l'interprete continua ad accettare le
// versioni precedenti.
#ifndef CPL2_NATIVE_H
#define CPL2_NATIVE_H
#include <stdint.h>

#define CPL2_NATIVE_VERSION 2

enum { CPL2_NIL=0, CPL2_INT=1, CPL2_FLOAT=2, CPL2_BOOL=3, CPL2_STR=4 };

typedef struct cpl2_value {
  int32_t type;                        // CPL2_NIL ... CPL2_STR
  int64_t i;                           // int; bool: 0 o 1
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

typedef struct cpl2_function {
  const char* name;
  const char* signature;               // "func int! (int!)": confrontata con quella del .pcd; per una
                                       // func tradotta anche " #<impronta del corpo>"
  void (*call)(const cpl2_call* c,const cpl2_value* args);
} cpl2_function;

typedef struct cpl2_library {
  int32_t version;                     // la versione che serve: 2 se c'e' almeno una func tradotta, 1 altrimenti
  const char* module;                  // solo informativo
  int32_t count;
  const cpl2_function* functions;
} cpl2_library;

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
