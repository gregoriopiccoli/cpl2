// ricerca.cpp: dove stanno i moduli e i programmi di cpl2 (change cartella-lib).
//
// Incluso da interpreter.cpp, verify.cpp ed elaborate.cpp come cli.c, senza dipendenze da nessuno dei tre: cosi' un
// import trova lo stesso file per tutti. I messaggi li scrive chi chiama.
//
// Un modulo si cerca nella cartella di chi lo importa, poi nelle radici: le cartelle di --path nell'ordine, e lib/
// accanto all'eseguibile. Vince la prima che ha il .pcd o il .cpl: con il solo .cpl il caricamento fallisce, invece di
// usare in silenzio la libreria al posto di un modulo non compilato.

#ifndef CPL2_RICERCA_CPP
#define CPL2_RICERCA_CPP

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>
#ifdef _WIN32
// windows.h definisce troppi nomi: basta una dichiarazione (come in libreria.cpp)
extern "C" {
struct HINSTANCE__;
__declspec(dllimport) unsigned long __stdcall GetModuleFileNameW(HINSTANCE__*,wchar_t*,unsigned long);
}
#endif

namespace ricerca {
namespace fs=std::filesystem;

// l'eseguibile vero di questo processo, assoluto: anche lanciato dal PATH o da un collegamento
inline fs::path eseguibile(const char* argv0){
  std::error_code ec;
#ifdef _WIN32
  std::vector<wchar_t> b(32768);
  unsigned long n=GetModuleFileNameW(nullptr,b.data(),(unsigned long)b.size());
  if (n>0 && n<b.size()) return fs::path(std::wstring(b.data(),n));
#else
  fs::path p=fs::read_symlink("/proc/self/exe",ec);
  if (!ec) return p;
  // senza /proc: argv[0], cercato nel PATH quando non ha una directory
  if (std::strchr(argv0,'/')==nullptr) {
	const char* path=std::getenv("PATH");
	std::string s=path!=nullptr?path:"";
	for (size_t a=0;a<=s.size();) {
	  size_t b=s.find(':',a);
	  if (b==std::string::npos) b=s.size();
	  fs::path q=fs::path(b>a?s.substr(a,b-a):".")/argv0;
	  if (fs::is_regular_file(q,ec)) {
		fs::path vero=fs::canonical(q,ec);
		if (!ec) return vero;
	  }
	  a=b+1;
	}
  }
  fs::path vero=fs::canonical(argv0,ec);
  if (!ec) return vero;
#endif
  return fs::absolute(argv0,ec).lexically_normal();
}

// i programmi di cpl2 (change nomi-dei-programmi): questo e' l'unico posto in C++ con i loro nomi. Stanno nella stessa cartella
constexpr const char* INTERPRETE="cpl2";
constexpr const char* COMPILATORE="cpl2-comp";
constexpr const char* VERIFICATORE="cpl2-verify";

inline fs::path programma(const char* argv0,const char* nome){
  fs::path p=eseguibile(argv0).parent_path()/nome;
#ifdef _WIN32
  p+=".exe";
#endif
  return p;
}

inline std::string testo(const fs::path& p){return p.generic_string();}

// le radici, assolute (valgono anche dopo os.Cd): le n cartelle di --path, poi lib se c'e'. manca: la prima cartella di
// --path che non esiste, "" se ci sono tutte
inline std::vector<std::string> radici(const char* argv0,const char* const* path,int n,std::string& manca){
  std::vector<std::string> r;
  std::error_code ec;
  manca.clear();
  for (int i=0;i<n;i++) {
	if (!fs::is_directory(path[i],ec)) {manca=path[i];return r;}
	std::string s=testo(fs::absolute(path[i],ec).lexically_normal());
	while (s.size()>1 && s.back()=='/') s.pop_back();
	r.push_back(s);
  }
  fs::path lib=eseguibile(argv0).parent_path()/"lib";
  if (fs::is_directory(lib,ec)) r.push_back(testo(lib));
  return r;
}

// il .pcd del modulo a.b.c cercato da una cartella ("" e "." sono quella corrente)
inline std::string percorso(const std::string& nome,const std::string& cartella){
  std::string p=nome;
  for (char& c:p) if (c=='.') c='/';
  p+=".pcd";
  if (cartella.empty() || cartella==".") return p;
  return cartella.back()=='/'?cartella+p:cartella+"/"+p;
}
// la cartella ha il modulo: il .pcd o il suo sorgente
inline bool presente(const std::string& pcd){
  std::error_code ec;
  return fs::exists(pcd,ec) || fs::is_regular_file(pcd.substr(0,pcd.size()-4)+".cpl",ec);
}
// la prima radice che ha il modulo, da 1; 0 se nessuna. pcd: il file
inline int inRadici(const std::string& nome,const std::vector<std::string>& r,std::string& pcd){
  for (size_t i=0;i<r.size();i++) {
	std::string p=percorso(nome,r[i]);
	if (presente(p)) {pcd=p;return (int)i+1;}
  }
  return 0;
}
// lo stesso file, comunque scritto; per un modulo non compilato vale il sorgente
inline bool stessoFile(const std::string& a,const std::string& b){
  std::error_code ec;
  if (a==b || fs::equivalent(a,b,ec)) return true;
  return a.size()>4 && b.size()>4 && fs::equivalent(a.substr(0,a.size()-4)+".cpl",b.substr(0,b.size()-4)+".cpl",ec);
}
inline std::string cartellaDi(const std::string& p){
  size_t s=p.find_last_of('/');
  return s==std::string::npos?".":s==0?"/":p.substr(0,s);
}
inline bool stessaCartella(const std::string& a,const std::string& b){
  std::error_code ec;
  return a==b || fs::equivalent(a.empty()?".":a,b.empty()?".":b,ec);
}
// il prefisso di un nome completo, col punto in fondo: "geo." per geo.base, "" per base
inline std::string prefisso(const std::string& nome){
  size_t d=nome.find_last_of('.');
  return d==std::string::npos?"":nome.substr(0,d+1);
}
}
#endif
