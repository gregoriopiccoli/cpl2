// libreria.cpp: apre la libreria nativa di un modulo, geo.so (geo.dll su Windows) accanto a geo.pcd
// (change librerie-native).
//
// Incluso da interpreter.cpp come jit.cpp, e come quello senza dipendenze dall'interprete: qui si apre
// il file e si controlla la versione dell'interfaccia; firme e messaggi sono di collegaNative().
//
// Portabile fra Linux e Windows (MinGW-w64). windows.h non si include: definisce troppi nomi (min, max,
// ERROR...) e questo file sta nella stessa unita' dell'interprete. Bastano tre dichiarazioni.

#ifndef CPL2_LIBRERIA_CPP
#define CPL2_LIBRERIA_CPP

#include <filesystem>
#include <map>
#include <string>
#include <system_error>
#include "cpl2_native.h"
#ifdef _WIN32
extern "C" {
struct HINSTANCE__;
__declspec(dllimport) HINSTANCE__* __stdcall LoadLibraryW(const wchar_t*);
__declspec(dllimport) long long (__stdcall* __stdcall GetProcAddress(HINSTANCE__*,const char*))();
__declspec(dllimport) unsigned long __stdcall GetLastError(void);
}
#else
#include <dlfcn.h>
#endif

// i thread insieme (change thread-insieme): wanted e le funzioni in turni.cpp
static cpl2_stop theSosta={0,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr};   // il resto in turni.cpp
// un corpo scritto a mano non sa niente dei thread: di una libreria ne gira uno alla volta. nullptr: non serve
static std::mutex& lucchettoDi(const cpl2_library* l){
  static std::mutex m;
  static std::map<const cpl2_library*,std::mutex> tutti;
  std::lock_guard<std::mutex> g(m);
  return tutti[l];
}

struct libreriaNativa {
  const cpl2_library* tabella=nullptr;   // nullptr: manca o non e' utilizzabile
  bool manca=false;                      // il file non c'e'
  std::string errore;                    // perche' non e' utilizzabile
};

__attribute__((noinline,cold)) static std::filesystem::path libreriaPercorso(const std::string& pcd){
  std::filesystem::path p(pcd);
#ifdef _WIN32
  p.replace_extension(".dll");
#else
  p.replace_extension(".so");
#endif
  return p;
}

// cold: gira al caricamento di un modulo, e non deve togliere a gcc il margine per inlinare i percorsi
// caldi dell'interprete, che sta nella stessa unita' (misurato: +1% Ir su fib(24))
__attribute__((noinline,cold)) static libreriaNativa libreriaCarica(const std::filesystem::path& p){
  libreriaNativa l;
  std::error_code ec;
  if (!std::filesystem::exists(p,ec)) {l.manca=true;return l;}
  void* simbolo=nullptr;
  // il percorso e' assoluto: il sistema non cerca la libreria altrove. Non si chiude mai, le funzioni
  // restano valide per tutto il processo
#ifdef _WIN32
  HINSTANCE__* h=LoadLibraryW(p.c_str());
  if (h==nullptr) {l.errore="cannot load it (Windows error "+std::to_string(GetLastError())+")";return l;}
  simbolo=reinterpret_cast<void*>(GetProcAddress(h,CPL2_ENTRY));
#else
  void* h=dlopen(p.c_str(),RTLD_NOW|RTLD_LOCAL);
  if (h==nullptr) {const char* e=dlerror();l.errore=e!=nullptr?e:"cannot load it";return l;}
  simbolo=dlsym(h,CPL2_ENTRY);
#endif
  if (simbolo==nullptr) {l.errore="it is not a cpl2 native library";return l;}
  const cpl2_library* t=reinterpret_cast<const cpl2_library*(*)(void)>(simbolo)();
  if (t==nullptr) l.errore="it is not a cpl2 native library";
  else if (t->version<1 || t->version>CPL2_NATIVE_VERSION)
	l.errore="library version "+std::to_string(t->version)+", this interpreter knows up to "+std::to_string(CPL2_NATIVE_VERSION);
  else if (t->version>1 && t->version<7)
	l.errore="it was compiled by an earlier version of cpl2: compile it again with cpl2-comp --build";
  else {
	l.tabella=t;
	if (t->version>=7) *reinterpret_cast<const cpl2_library7*>(t)->stop=&theSosta;
  }
  return l;
}

// la libreria del modulo: ogni file si apre una volta per processo (anche con -b, che ricarica i moduli)
__attribute__((noinline,cold)) static const libreriaNativa& libreriaDi(const std::filesystem::path& percorso){
  static std::map<std::string,libreriaNativa> aperte;
  std::error_code ec;
  std::filesystem::path p=std::filesystem::absolute(percorso,ec).lexically_normal();
  auto it=aperte.find(p.string());
  if (it==aperte.end()) it=aperte.emplace(p.string(),libreriaCarica(p)).first;
  return it->second;
}

#endif
