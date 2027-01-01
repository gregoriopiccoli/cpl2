// Le chiamate al sistema dei moduli os e file (change modulo-os): vedi sistema.h.
#ifndef _FILE_OFFSET_BITS
#define _FILE_OFFSET_BITS 64
#endif
#include "sistema.h"
#include "attesa.h"
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <map>
#include <mutex>
#include <sys/stat.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#include <fcntl.h>
#include <io.h>
#include <process.h>
#else
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <pwd.h>
#include <signal.h>
#include <spawn.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/syscall.h>
#endif
extern char** environ;
#endif

namespace sistema {
namespace fs=std::filesystem;
using std::string;
using std::vector;

thread_local string errore;
thread_local bool troppiAperti=false;

static void comincia(){errore.clear();troppiAperti=false;}
static bool fallita(const string& chi,int codice){
  troppiAperti=codice==EMFILE || codice==ENFILE;
  errore=chi+": "+strerror(codice);
  return false;
}
static bool fallita(const string& chi,const std::error_code& ec){
  errore=chi+": "+ec.message();
  return false;
}
static bool rifiuta(const string& perche){errore=perche;return false;}

// i nomi sono UTF-8 su ogni sistema
static fs::path percorsoDi(const string& n){
#ifdef _WIN32
  return fs::u8path(n);
#else
  return fs::path(n);
#endif
}
static string testoDi(const fs::path& p){
#ifdef _WIN32
  auto u=p.generic_u8string();                            // char8_t dal C++20
  return string(u.begin(),u.end());
#else
  return p.string();
#endif
}
// \ separa le cartelle anche fuori da Windows nei filtri e nei nomi da dividere, come nel vecchio cpl
static string conBarre(string n){
  std::replace(n.begin(),n.end(),'\\','/');
  return n;
}

FILE* apri(const string& nome,const char* modo){
  string m=modo;
#ifdef _WIN32
  m+='N';                                                 // non passa ai programmi lanciati
  std::wstring w(m.begin(),m.end());
  return _wfopen(percorsoDi(nome).c_str(),w.c_str());
#elif defined(__APPLE__)
  FILE* f=fopen(nome.c_str(),modo);
  if (f!=nullptr) fcntl(fileno(f),F_SETFD,FD_CLOEXEC);
  return f;
#else
  m+='e';
  return fopen(nome.c_str(),m.c_str());
#endif
}

bool somiglia(const char* n,const char* f){
  const char *stella=nullptr,*da=nullptr;
  auto avanti=[](const char* p){p++;while (((unsigned char)*p&0xc0)==0x80) p++;return p;};
  while (*n) {
	if (*f=='*') {stella=++f;da=n;}
	else if (*f=='?') {n=avanti(n);f++;}
	else if (*f==*n) {n++;f++;}
	else if (stella!=nullptr) {da=avanti(da);n=da;f=stella;}
	else return false;
  }
  while (*f=='*') f++;
  return *f==0;
}

// ------------------------------------------------------------------------------------------------- file

bool esiste(const string& n){
  comincia();
  std::error_code ec;
  return !n.empty() && fs::exists(percorsoDi(n),ec);
}
// un collegamento simbolico, anche rotto (change tui-menu)
bool collegamento(const string& n){
  std::error_code ec;
  return fs::is_symlink(fs::symlink_status(percorsoDi(n),ec));
}
bool cartella(const string& n){
  comincia();
  std::error_code ec;
  return !n.empty() && fs::is_directory(percorsoDi(n),ec);
}
int solaLettura(const string& n){
  comincia();
  std::error_code ec;
  fs::file_status s=fs::status(percorsoDi(n),ec);
  if (ec) {fallita(n,ec);return -1;}
  return (s.permissions()&fs::perms::owner_write)==fs::perms::none?1:0;
}
bool mettiSolaLettura(const string& n,bool si){
  comincia();
  std::error_code ec;
  fs::permissions(percorsoDi(n),fs::perms::owner_write,si?fs::perm_options::remove:fs::perm_options::add,ec);
  return ec?fallita(n,ec):true;
}
bool cancella(const string& n){
  comincia();
  std::error_code ec;
  fs::path p=percorsoDi(n);
  if (fs::is_directory(fs::symlink_status(p,ec))) return rifiuta(n+": is a directory");
  ec.clear();
  if (fs::remove(p,ec)) return true;
  return ec?fallita(n,ec):fallita(n,ENOENT);
}
bool rinomina(const string& da,const string& a){
  comincia();
  std::error_code ec;
  fs::rename(percorsoDi(da),percorsoDi(a),ec);
  return ec?fallita(da,ec):true;
}
bool tocca(const string& n){
  comincia();
  std::error_code ec;
  fs::last_write_time(percorsoDi(n),fs::file_time_type::clock::now(),ec);
  return ec?fallita(n,ec):true;
}

// le due facce dell'orologio dei file: file_clock ha un'altra origine, e to_sys non c'e' in C++17
static int64_t scartoOrologi(){
#if defined(__GLIBCXX__) && !defined(_WIN32)
  return 6437664000LL*1000;                               // file_clock di libstdc++: dal 1/1/2174
#else
  using namespace std::chrono;
  static const int64_t s=[]{
	int64_t a=duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
	int64_t b=duration_cast<milliseconds>(fs::file_time_type::clock::now().time_since_epoch()).count();
	int64_t d=a-b,ora=3600*1000;                          // le origini distano un numero intero di ore: via il tempo fra le due letture
	return (d>=0?(d+ora/2)/ora:-((-d+ora/2)/ora))*ora;
  }();
  return s;
#endif
}
bool data(const string& n,int64_t& ms){
  comincia();
  std::error_code ec;
  auto t=fs::last_write_time(percorsoDi(n),ec);
  if (ec) return fallita(n,ec);
  using namespace std::chrono;
  ms=(int64_t)floor<milliseconds>(t.time_since_epoch()).count()+scartoOrologi();
  return true;
}
bool mettiData(const string& n,int64_t ms){
  comincia();
  std::error_code ec;
  using namespace std::chrono;
  fs::file_time_type t{duration_cast<fs::file_time_type::duration>(milliseconds(ms-scartoOrologi()))};
  fs::last_write_time(percorsoDi(n),t,ec);
  return ec?fallita(n,ec):true;
}

// dove si scrive davvero: in fondo a un collegamento. false: non si puo' (il motivo e' in errore)
static bool destinazione(const string& a,fs::path& q,bool& speciale){
  std::error_code ec;
  q=percorsoDi(a);
  speciale=false;
  if (q.empty()) return rifiuta("the name is empty");
  if (fs::is_symlink(fs::symlink_status(q,ec))) {
	fs::path v=fs::weakly_canonical(q,ec);
	if (!ec) q=v;
  }
  ec.clear();
  fs::file_status s=fs::status(q,ec);
  if (fs::is_directory(s)) return rifiuta(a+": is a directory");
  if (!fs::exists(s)) return true;
  speciale=!fs::is_regular_file(s);                       // /dev/null, una pipe con nome: non si sostituisce
  if ((s.permissions()&fs::perms::owner_write)==fs::perms::none) return fallita(a,EACCES);
#ifndef _WIN32
  if (access(q.c_str(),W_OK)!=0) return fallita(a,errno);
#endif
  return true;
}
// il contenuto a pezzi, per i file che copy_file non accetta (/proc, /dev/...)
static bool travasa(FILE* f,FILE* g,const string& da,const string& a){
  vector<char> b(65536);
  size_t n;
  while ((n=fread(b.data(),1,b.size(),f))>0)
	if (fwrite(b.data(),1,n,g)!=n) return fallita(a,errno);
  return ferror(f)?fallita(da,errno):true;
}
static bool copiaIn(const string& da,const string& a,bool conData){
  std::error_code ec;
  fs::path p=percorsoDi(da),q;
  fs::file_status s=fs::status(p,ec);
  if (!fs::exists(s)) return fallita(da,ENOENT);
  if (fs::is_directory(s)) return rifiuta(da+": is a directory");
  bool speciale;
  if (!destinazione(a,q,speciale)) return false;
  static std::atomic<unsigned> contatore{0};
#ifdef _WIN32
  long io=(long)_getpid();
#else
  long io=(long)getpid();
#endif
  fs::path t=speciale?q:q.parent_path()/percorsoDi(".cpl2os-"+std::to_string(io)+"-"+std::to_string(contatore++));
  bool ok;
  ec.clear();
  if (!speciale && fs::is_regular_file(s) && fs::file_size(p,ec)>0 && !ec) {
	ec.clear();
	ok=fs::copy_file(p,t,fs::copy_options::overwrite_existing,ec);
	if (!ok) {
	  // il file provvisorio non e' un nome che chi legge conosce: si nomina quello che non va
	  std::error_code e2;
	  FILE* f=apri(da,"rb");
	  if (f==nullptr) fallita(da,errno);
	  else {fclose(f);fallita(a,ec?ec:std::make_error_code(std::errc::io_error));}
	  fs::remove(t,e2);
	  return false;
	}
  } else {                                                // vuoto, o senza una dimensione vera
	FILE* f=apri(da,"rb");
	if (f==nullptr) return fallita(da,errno);
	FILE* g=apri(testoDi(t),"wb");
	if (g==nullptr) {fallita(a,errno);fclose(f);return false;}
	ok=travasa(f,g,da,a);
	fclose(f);
	if (fclose(g)!=0 && ok) ok=fallita(a,errno);
	if (ok && !speciale && fs::is_regular_file(s)) fs::permissions(t,s.permissions(),ec);
  }
  if (!ok) {if (!speciale) fs::remove(t,ec);return false;}
  if (speciale) return true;
  if (conData) {
	auto d=fs::last_write_time(p,ec);
	if (!ec) fs::last_write_time(t,d,ec);
  }
  ec.clear();
  fs::rename(t,q,ec);
  if (!ec) return true;
  fallita(a,ec);
  fs::remove(t,ec);
  return false;
}
static bool stessoFile(const string& da,const string& a){
  std::error_code ec;
  return fs::equivalent(percorsoDi(da),percorsoDi(a),ec) && !ec;
}
bool copia(const string& da,const string& a){
  comincia();
  if (stessoFile(da,a)) return cartella(da)?rifiuta(da+": is a directory"):tocca(da);
  return copiaIn(da,a,false);
}
bool sposta(const string& da,const string& a){
  comincia();
  std::error_code ec;
  fs::path p=percorsoDi(da),q;
  if (stessoFile(da,a)) return cartella(da)?rifiuta(da+": is a directory"):tocca(da);
  fs::file_status s=fs::symlink_status(p,ec);
  if (!fs::exists(s)) return fallita(da,ENOENT);
  if (fs::is_directory(s)) return rifiuta(da+": is a directory");
  bool speciale;
  if (!destinazione(a,q,speciale)) return false;
  if (!speciale) {
	ec.clear();
	fs::rename(p,q,ec);
	if (!ec) return true;
	if (ec!=std::errc::cross_device_link) return fallita(da,ec);
  }
  if (!copiaIn(da,a,true)) return false;
  ec.clear();
  if (fs::remove(p,ec)) return true;
  fallita(da,ec);
  std::error_code e2;
  if (!speciale) fs::remove(q,e2);                        // non due copie
  return false;
}

// --------------------------------------------------------------------------------------------- cartelle

static void filtroDi(const string& name,string& dir,string& filtro){
  string n=conBarre(name);
  size_t b=n.rfind('/');
  dir=b==string::npos?"":n.substr(0,b+1);
  filtro=b==string::npos?n:n.substr(b+1);
#ifdef _WIN32
  if (b==string::npos && n.size()>1 && n[1]==':') {dir=n.substr(0,2);filtro=n.substr(2);}
#endif
  if (filtro.empty() || filtro=="*.*") filtro="*";
}
bool elenca(const string& name,vector<string>& files,vector<string>& dirs){
  comincia();
  string dir,filtro;
  filtroDi(name,dir,filtro);
  std::error_code ec;
  fs::directory_iterator i(percorsoDi(dir.empty()?".":dir),ec),fine;
  if (ec) return fallita(dir.empty()?".":dir,ec);
  while (i!=fine) {
	string n=testoDi(i->path().filename());
	if (somiglia(n.c_str(),filtro.c_str())) {
	  std::error_code e2;
	  (i->is_directory(e2)?dirs:files).push_back(n);
	}
	i.increment(ec);
	if (ec) return fallita(dir,ec);
  }
  std::sort(files.begin(),files.end());
  std::sort(dirs.begin(),dirs.end());
  return true;
}
static bool contaIn(const fs::path& d,const string& filtro,bool ricorsivo,int64_t& files,int64_t& dirs,std::error_code& ec){
  fs::directory_iterator i(d,ec),fine;
  if (ec) return false;
  while (i!=fine) {
	std::error_code e2;
	bool c=i->is_directory(e2);
	if (somiglia(testoDi(i->path().filename()).c_str(),filtro.c_str())) (c?dirs:files)++;
	if (c && ricorsivo && !i->is_symlink(e2)) contaIn(i->path(),filtro,true,files,dirs,e2);  // una che non si legge si salta
	i.increment(ec);
	if (ec) return false;
  }
  return true;
}
bool conta(const string& name,bool ricorsivo,int64_t& files,int64_t& dirs){
  comincia();
  string dir,filtro;
  filtroDi(name,dir,filtro);
  files=dirs=0;
  std::error_code ec;
  if (contaIn(percorsoDi(dir.empty()?".":dir),filtro,ricorsivo,files,dirs,ec)) return true;
  return fallita(dir.empty()?".":dir,ec);
}
bool creaCartella(const string& n){
  comincia();
  std::error_code ec;
  if (fs::create_directory(percorsoDi(n),ec)) return true;
  return ec?fallita(n,ec):fallita(n,EEXIST);
}
bool togliCartella(const string& n){
  comincia();
  std::error_code ec;
  fs::path p=percorsoDi(n);
  fs::file_status s=fs::symlink_status(p,ec);
  if (!fs::exists(s)) return fallita(n,ENOENT);
  if (!fs::is_directory(s)) return fallita(n,ENOTDIR);
  ec.clear();
  return fs::remove(p,ec)?true:fallita(n,ec);
}
static string iniziale;                                    // "" finche' non si e' cambiata cartella
static std::mutex theLuCartella;
static string laIniziale(){std::lock_guard<std::mutex> l(theLuCartella);return iniziale;}
bool corrente(string& d){
  comincia();
  std::error_code ec;
  fs::path p=fs::current_path(ec);
  if (ec) return fallita(".",ec);
  d=testoDi(p/"");
  return true;
}
bool cambiaCorrente(const string& d){
  string prima;
  if (laIniziale().empty() && !corrente(prima)) return false;
  comincia();
  std::error_code ec;
  fs::current_path(percorsoDi(d),ec);
  if (ec) return fallita(d,ec);
  std::lock_guard<std::mutex> l(theLuCartella);
  if (iniziale.empty()) iniziale=prima;
  return true;
}
string daIniziale(const string& p){
  string da=laIniziale();
  if (da.empty() || percorsoDi(p).is_absolute()) return p;
  return testoDi((percorsoDi(da)/percorsoDi(p)).lexically_normal());
}
void tornaIniziale(){
  std::error_code ec;
  if (!iniziale.empty()) fs::current_path(percorsoDi(iniziale),ec);
}

void dividi(const string& n0,string& percorso,string& nome,string& estensione){
  string n=conBarre(n0);
  size_t b=n.rfind('/');
  percorso=b==string::npos?"":n.substr(0,b+1);
  nome=b==string::npos?n:n.substr(b+1);
#ifdef _WIN32
  std::replace(percorso.begin(),percorso.end(),'/','\\');
#endif
  size_t p=nome.rfind('.');
  estensione.clear();
  if (p==string::npos || p==0 || nome=="..") return;      // .profile non ha estensione
  estensione=nome.substr(p);
  nome.erase(p);
}

// ---------------------------------------------------------------------------------------------- sistema

#ifdef _WIN32
const char* const SLASH="\\";
const char* const NEW_LINE="\r\n";
const bool windows=true;
static std::wstring largo(const string& s){
  int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0);
  std::wstring w(n,0);
  MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),&w[0],n);
  return w;
}
static string stretto(const wchar_t* w){
  int n=WideCharToMultiByte(CP_UTF8,0,w,-1,nullptr,0,nullptr,nullptr);
  string s(n>0?n-1:0,0);
  if (n>1) WideCharToMultiByte(CP_UTF8,0,w,-1,&s[0],n,nullptr,nullptr);
  return s;
}
static bool fallitaWin(const string& chi){
  DWORD c=GetLastError();
  troppiAperti=c==ERROR_TOO_MANY_OPEN_FILES;
  errore=chi+": "+std::system_category().message((int)c);
  return false;
}
void informazioni(string& nome,string& versione){
  nome="Windows";
  typedef LONG (WINAPI *leggi_t)(OSVERSIONINFOW*);        // GetVersionEx mente ai programmi senza manifesto
  leggi_t leggi=(leggi_t)(void*)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGetVersion");
  OSVERSIONINFOW v;
  memset(&v,0,sizeof v);
  v.dwOSVersionInfoSize=sizeof v;
  if (leggi!=nullptr && leggi(&v)==0)
	versione=std::to_string(v.dwMajorVersion)+"."+std::to_string(v.dwMinorVersion)+"."+std::to_string(v.dwBuildNumber);
}
bool utente(string& n){
  comincia();
  wchar_t b[257];
  DWORD k=257;
  if (!GetUserNameW(b,&k)) return fallitaWin("user name");
  n=stretto(b);
  return true;
}
string datiProgrammi(){
  wchar_t b[MAX_PATH];
  if (FAILED(SHGetFolderPathW(nullptr,CSIDL_COMMON_APPDATA,nullptr,SHGFP_TYPE_CURRENT,b))) return "";
  return stretto(b)+"\\";
}
#else
const char* const SLASH="/";
const char* const NEW_LINE="\n";
const bool windows=false;
void informazioni(string& nome,string& versione){
  struct utsname u;
  if (uname(&u)!=0) return;
  nome=u.sysname;
  versione=u.release;
}
bool utente(string& n){
  comincia();
  errno=0;
  const passwd* p=getpwuid(getuid());
  if (p==nullptr) return errno!=0?fallita("user name",errno):rifiuta("user name: not found");
  n=p->pw_name;
  return true;
}
string datiProgrammi(){return "";}
#endif

// ------------------------------------------------------------------------------------------------ canali

static int64_t adesso(){
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
static const size_t PEZZO=65536;                          // quanto tiene un canale su Linux

// un programma lanciato: resta qui finche' qualcuno non chiede il suo codice
struct figlio {
  bool finito=false;
  bool interrotto=false;                                  // da un segnale: niente codice
  bool atteso=false;                                      // un thread lo sta aspettando (change thread-a-turno)
  int codice=0;
  std::shared_ptr<gruppo> g;                              // i suoi canali, da svuotare mentre lo si aspetta
#ifdef _WIN32
  HANDLE h=nullptr;
#endif
};
static std::map<int64_t,figlio> figli;

// I canali di uno stesso Exec si leggono l'uno per l'altro, anche da thread diversi, e figli e' di tutti (change
// thread-insieme): un lucchetto solo, preso dalle funzioni pubbliche e lasciato mentre si aspetta. Con il lucchetto preso
// non si aspetta altro e non si toccano oggetti dell'interprete
static std::mutex theLuCanali;
typedef std::lock_guard<std::mutex> dentro;
struct senzaLucchetto {                                   // riprende anche se l'attesa finisce con un errore
  senzaLucchetto(){theLuCanali.unlock();}
  ~senzaLucchetto(){theLuCanali.lock();}
};

struct motore {
  static bool daLeggere(const canale* c){return c->stato==canale::LEGGE && c->h>=0 && !c->atteso;}
  static bool altri(const canale* mio){
	if (mio->g) for (canale* c:mio->g->c) if (c!=mio && daLeggere(c)) return true;
	return false;
  }
  static void entra(canale* c,const std::shared_ptr<gruppo>& g){c->g=g;g->c.push_back(c);}
  static void chiudiCapo(intptr_t& h){
	if (h<0) return;
#ifdef _WIN32
	CloseHandle((HANDLE)h);
#else
	close((int)h);
#endif
	h=-1;
  }
  // un pezzo di quello che c'e'; alla fine chiude. false: un errore
  static bool leggi(canale* c){
	size_t prima=c->arrivati.size();
	if (c->letti>=PEZZO && c->letti*2>=prima) {           // quello gia' dato si toglie ogni tanto, non ogni volta
	  c->arrivati.erase(0,c->letti);
	  c->letti=0;
	  prima=c->arrivati.size();
	}
	static char b[PEZZO];
#ifdef _WIN32
	DWORD n=0;
	if (!ReadFile((HANDLE)c->h,b,PEZZO,&n,nullptr)) {
	  if (GetLastError()!=ERROR_BROKEN_PIPE) return fallitaWin("cannot read the pipe");
	  n=0;
	}
#else
	ssize_t n;
	do n=read((int)c->h,b,PEZZO); while (n<0 && errno==EINTR);
	if (n<0) return fallita("cannot read the pipe",errno);
#endif
	if (n==0) {c->finito=true;chiudiCapo(c->h);return true;}
	c->arrivati.append(b,(size_t)n);
	return true;
  }
  static void passo(int64_t scadenza,int64_t& attesa){    // chi non ha un modo di aspettare insieme guarda ogni tanto
	int64_t m=attesa;
	if (scadenza>=0) m=std::min(m,std::max<int64_t>(0,scadenza-adesso()));
	{senzaLucchetto s;::attesa::dormi(m);}
	attesa=std::min<int64_t>(attesa*2,20);
  }
  // aspetta che mio (se c'e') sia pronto, o che finisca il processo di pfd (se >=0), leggendo intanto gli altri canali
  // del gruppo. FATTO: qualcosa e' successo; FINITO: tempo scaduto
  // Con piu' thread mentre si aspetta il gruppo puo' cambiare: dopo si guardano solo i canali che ci sono ancora
  static esito attendi(std::shared_ptr<gruppo> g,canale* mio,int pfd,int64_t scadenza){
	struct segno {                                          // gli altri thread non svuotano il canale che questo aspetta
	  canale* c;
	  segno(canale* x):c{x!=nullptr && x->stato==canale::LEGGE?x:nullptr}{if (c) c->atteso=true;}
	  ~segno(){if (c) c->atteso=false;}
	} mioAtteso(mio);
#ifdef _WIN32
	(void)pfd;
	int64_t attesa=1;
	for (;;) {
	  bool letto=false;
	  if (mio!=nullptr && mio->stato==canale::SCRIVE) return passo(scadenza,attesa),svuota(g.get(),mio),FATTO;
	  if (mio!=nullptr) {
		DWORD n=0;
		if (!PeekNamedPipe((HANDLE)mio->h,nullptr,0,nullptr,&n,nullptr) || n>0) return FATTO;
	  }
	  letto=svuota(g.get(),mio);
	  if (mio==nullptr) return passo(scadenza,attesa),FATTO;
	  if (scadenza>=0 && adesso()>=scadenza) return FINITO;
	  if (!letto) passo(scadenza,attesa);
	}
#else
	vector<pollfd> p;
	vector<canale*> chi;
	if (mio!=nullptr) {p.push_back({(int)mio->h,(short)(mio->stato==canale::SCRIVE?POLLOUT:POLLIN),0});chi.push_back(mio);}
	if (pfd>=0) {p.push_back({pfd,POLLIN,0});chi.push_back(nullptr);}
	if (g!=nullptr) for (canale* c:g->c) if (c!=mio && daLeggere(c)) {p.push_back({(int)c->h,POLLIN,0});chi.push_back(c);}
	int n;
	do {
	  int64_t m=scadenza<0?-1:std::max<int64_t>(0,scadenza-adesso());
	  senzaLucchetto s;
	  n=attesa::aspetta(p.data(),(nfds_t)p.size(),m);
	} while (n<0 && errno==EINTR);
	if (n<0) {fallita("cannot wait for the program",errno);return NO;}
	if (n==0) return FINITO;
	if (mio!=nullptr && p[0].revents!=0) return FATTO;    // gli altri solo quando il nostro non va avanti: meno memoria
	for (size_t i=0;i<p.size();i++) if (chi[i]!=nullptr && chi[i]!=mio && p[i].revents!=0) {
	  if (attesa::attiva() && (std::find(g->c.begin(),g->c.end(),chi[i])==g->c.end() || !daLeggere(chi[i]) || (int)chi[i]->h!=p[i].fd)) continue;
	  if (!leggi(chi[i])) return NO;
	}
	return FATTO;
#endif
  }
#ifdef _WIN32
  static bool svuota(gruppo* g,canale* mio){
	bool letto=false;
	if (g!=nullptr) for (canale* c:g->c) if (c!=mio && daLeggere(c)) {
	  DWORD n=0;
	  if (!PeekNamedPipe((HANDLE)c->h,nullptr,0,nullptr,&n,nullptr) || n>0) {leggi(c);letto=true;}
	}
	return letto;
  }
#endif
  // altri byte per c, aspettando
  static esito riempi(canale* c){
	if (c->finito) return FINITO;
	size_t prima=c->arrivati.size()-c->letti;
	while (!c->finito && c->arrivati.size()-c->letti==prima) {
	  if (altri(c) || attesa::attiva()) {                 // da solo la lettura aspetta da se'
		bool pronto=false;
		while (!pronto) {
#ifdef _WIN32
		  if (attendi(c->g,c,-1,-1)==NO) return NO;
		  pronto=true;
#else
		  if (attendi(c->g,c,-1,-1)==NO) return NO;
		  pollfd p={(int)c->h,POLLIN,0};
		  pronto=poll(&p,1,0)>0;
#endif
		}
	  }
	  if (!leggi(c)) return NO;
	}
	return c->finito && c->arrivati.size()-c->letti==prima?FINITO:FATTO;
  }

  // il capo del canale per il programma lanciato e il nostro. false: non riuscito
  static bool crea(canale* c,bool scrive,intptr_t& suo);
  static bool catena(canale* c,intptr_t& suo);
  static int64_t lancia(const lancio& l);
};

void canale::prendi(size_t n,string& r){
  r.assign(arrivati,letti,n);
  letti+=n;
  if (letti>=arrivati.size()) {
	letti=0;
	if (arrivati.capacity()>16*PEZZO) string().swap(arrivati);
	else arrivati.clear();
  }
}
esito canale::fine(bool& si){
  dentro l(theLuCanali);
  comincia();
  if (letti>=arrivati.size() && motore::riempi(this)==NO) return NO;
  si=letti>=arrivati.size();
  return FATTO;
}
esito canale::riga(string& r){
  dentro l(theLuCanali);
  comincia();
  size_t cercato=0;                                       // da letti: la parte in cui il \n non c'e'
  for (;;) {
	size_t e=arrivati.find('\n',letti+cercato);
	if (e!=string::npos) {
	  prendi(e-letti+1,r);
	  r.pop_back();
	  if (!r.empty() && r.back()=='\r') r.pop_back();
	  return FATTO;
	}
	cercato=arrivati.size()-letti;
	esito x=motore::riempi(this);
	if (x==NO) return NO;
	if (x==FINITO) {
	  if (cercato==0) return FINITO;
	  prendi(cercato,r);                                  // l'ultima, senza \n
	  return FATTO;
	}
  }
}
esito canale::tutto(string& r){
  dentro l(theLuCanali);
  comincia();
  esito x;
  while ((x=motore::riempi(this))==FATTO);
  if (x==NO) return NO;
  if (letti==0) {r.swap(arrivati);arrivati.clear();}      // senza copiarlo
  else prendi(arrivati.size()-letti,r);
  return FATTO;
}
esito canale::scrivi(const string& t){
  dentro l(theLuCanali);
  comincia();
  size_t fatti=0;
#ifdef _WIN32
  while (fatti<t.size()) {
	DWORD n=0;
	if (!WriteFile((HANDLE)h,t.data()+fatti,(DWORD)std::min<size_t>(t.size()-fatti,4096),&n,nullptr)) {
	  DWORD c=GetLastError();
	  if (c==ERROR_BROKEN_PIPE || c==ERROR_NO_DATA) return FINITO;
	  fallitaWin("cannot write to the pipe");
	  return NO;
	}
	fatti+=n;
	if (n==0 && motore::attendi(g,this,-1,-1)==NO) return NO;
  }
  return FATTO;
#else
  // scrivere a chi non legge piu' manda SIGPIPE, che terminerebbe l'interprete: qui si trattiene e si toglie. Altrove resta
  // com'e': interpreter prog | head deve finire
  sigset_t s,prima,attesi;
  sigemptyset(&s);
  sigaddset(&s,SIGPIPE);
  sigpending(&attesi);
  bool cera=sigismember(&attesi,SIGPIPE)==1;
  pthread_sigmask(SIG_BLOCK,&s,&prima);
  esito r=FATTO;
  while (fatti<t.size()) {
	ssize_t n=write((int)h,t.data()+fatti,t.size()-fatti);
	if (n>=0) {fatti+=(size_t)n;continue;}
	if (errno==EINTR) continue;
	if (errno==EAGAIN || errno==EWOULDBLOCK) {
	  if (motore::attendi(g,this,-1,-1)!=NO) continue;
	  r=NO;
	} else if (errno==EPIPE) {
	  r=FINITO;
	  sigpending(&attesi);
	  if (!cera && sigismember(&attesi,SIGPIPE)==1) {int quale;sigwait(&s,&quale);}
	} else {fallita("cannot write to the pipe",errno);r=NO;}
	break;
  }
  pthread_sigmask(SIG_SETMASK,&prima,nullptr);
  return r;
#endif
}
void canale::chiudi(){
  dentro l(theLuCanali);
  chiudiDentro();
}
void canale::chiudiDentro(){
  motore::chiudiCapo(h);
  stato=CHIUSO;
  string().swap(arrivati);
  letti=0;
  finito=false;
  if (g) {
	auto& v=g->c;
	v.erase(std::remove(v.begin(),v.end(),this),v.end());
	g.reset();
  }
}

// --------------------------------------------------------------------------------------------- programmi

#ifndef _WIN32
// mai 0, 1 o 2, che nel programma lanciato prendono gli ingressi e le uscite; e non passa ai programmi lanciati
static int alto(int fd){
  if (fd<0 || fd>2) return fd;
  int n=fcntl(fd,F_DUPFD_CLOEXEC,3);
  int e=errno;
  close(fd);
  errno=e;
  return n;
}
static bool creaPipe(int p[2]){
#ifdef __linux__
  if (pipe2(p,O_CLOEXEC)!=0) return false;
#else
  if (pipe(p)!=0) return false;
  fcntl(p[0],F_SETFD,FD_CLOEXEC);
  fcntl(p[1],F_SETFD,FD_CLOEXEC);
#endif
  p[0]=alto(p[0]);
  p[1]=alto(p[1]);
  if (p[0]>=0 && p[1]>=0) return true;
  int e=errno;
  if (p[0]>=0) close(p[0]);
  if (p[1]>=0) close(p[1]);
  errno=e;
  return false;
}
bool motore::crea(canale* c,bool scrive,intptr_t& suo){
  int p[2];
  if (!creaPipe(p)) return fallita("cannot create a pipe",errno);
  int nostro=scrive?p[1]:p[0];
  suo=scrive?p[0]:p[1];
  if (scrive) fcntl(nostro,F_SETFL,fcntl(nostro,F_GETFL)|O_NONBLOCK);     // solo il nostro capo: i due sono separati
  c->h=nostro;
  c->stato=scrive?canale::SCRIVE:canale::LEGGE;
  return true;
}
// input e' un canale in lettura: il programma ne legge direttamente il resto. Se una parte e' gia' in memoria si prende
// tutto e passa da un file senza nome
bool motore::catena(canale* c,intptr_t& suo){
  if (c->h>=0 && c->letti>=c->arrivati.size()) {
	suo=fcntl((int)c->h,F_DUPFD_CLOEXEC,3);
	return suo>=0?true:fallita("cannot use the pipe",errno);
  }
  esito x;
  while ((x=riempi(c))==FATTO);
  if (x==NO) return false;
  FILE* f=tmpfile();
  if (f==nullptr) return fallita("cannot create a temporary file",errno);
  size_t n=c->arrivati.size()-c->letti;
  bool ok=fwrite(c->arrivati.data()+c->letti,1,n,f)==n && fflush(f)==0;
  if (ok) {rewind(f);suo=fcntl(fileno(f),F_DUPFD_CLOEXEC,3);ok=suo>=0;}
  if (!ok) fallita("cannot write a temporary file",errno);
  fclose(f);
  return ok;
}
static bool fileSuo(FILE* f,bool legge,intptr_t& suo){
  if (legge) {
	off_t p=ftello(f);                                    // lo stream puo' aver letto piu' avanti
	if (p>=0) lseek(fileno(f),p,SEEK_SET);
  } else if (fflush(f)!=0) return fallita("cannot write the file",errno);
  suo=fcntl(fileno(f),F_DUPFD_CLOEXEC,3);
  return suo>=0?true:fallita("cannot use the file",errno);
}
void riallinea(FILE* f){
  off_t p=lseek(fileno(f),0,SEEK_CUR);
  if (p>=0) fseeko(f,p,SEEK_SET);
}

// i processi finiti: il sistema tiene la loro voce finche' non si chiede com'e' andata
static void registra(figlio& f,int stato){
  f.finito=true;
  f.interrotto=!WIFEXITED(stato);
  f.codice=f.interrotto?WTERMSIG(stato):WEXITSTATUS(stato);
}
static void raccogli(){
  for (auto& [pid,f]:figli) {
	int stato;
	if (!f.finito && waitpid((pid_t)pid,&stato,WNOHANG)==(pid_t)pid) registra(f,stato);
  }
}
int64_t motore::lancia(const lancio& l){
  raccogli();
  string nome=l.shell?"/bin/sh":l.comando[0];
  if (l.conDir) {
	std::error_code ec;
	if (!fs::is_directory(percorsoDi(l.dir),ec)) {fallita(l.dir,ec?ec:std::make_error_code(std::errc::not_a_directory));return -1;}
  }
  intptr_t suoi[3]={-1,-1,-1};
  const capo* capi[3]={&l.input,&l.output,&l.error};
  std::shared_ptr<gruppo> g;
  bool inCatena=l.input.c!=nullptr && l.input.c->stato==canale::LEGGE;
  bool ok=true;
  vector<canale*> nuovi;
  for (int k=0;k<3 && ok;k++) {
	const capo& c=*capi[k];
	if (k==2 && !c.vuoto() && c.c==l.output.c && c.f==l.output.f) {      // tutte e due le uscite nello stesso posto
	  suoi[2]=suoi[1];
	  continue;
	}
	if (c.f!=nullptr) ok=fileSuo(c.f,k==0,suoi[k]);
	else if (c.c!=nullptr) {
	  if (k==0 && inCatena) ok=catena(c.c,suoi[0]);
	  else if ((ok=crea(c.c,k==0,suoi[k]))) nuovi.push_back(c.c);
	}
  }
  pid_t pid=-1;
  if (ok) {
	posix_spawn_file_actions_t a;
	posix_spawnattr_t t;
	posix_spawn_file_actions_init(&a);
	posix_spawnattr_init(&t);
	if (attesa::attiva()) {                                 // un thread tiene fermi i segnali, il programma lanciato no
	  posix_spawnattr_setflags(&t,POSIX_SPAWN_SETSIGMASK);
	  posix_spawnattr_setsigmask(&t,&attesa::maschera);
	}
	for (int k=0;k<3;k++) if (suoi[k]>=0) posix_spawn_file_actions_adddup2(&a,(int)suoi[k],k);
	if (l.conDir) posix_spawn_file_actions_addchdir_np(&a,l.dir.c_str());
	vector<char*> v;
	if (l.shell) {v.push_back((char*)"sh");v.push_back((char*)"-c");}
	for (const string& s:l.comando) v.push_back(const_cast<char*>(s.c_str()));
	v.push_back(nullptr);
	int e=l.shell?posix_spawn(&pid,"/bin/sh",&a,&t,v.data(),environ):posix_spawnp(&pid,v[0],&a,&t,v.data(),environ);
	posix_spawn_file_actions_destroy(&a);
	posix_spawnattr_destroy(&t);
	if (e!=0) {ok=fallita(nome,e);pid=-1;}
  }
  if (suoi[2]==suoi[1]) suoi[2]=-1;
  for (intptr_t& h:suoi) chiudiCapo(h);
  if (!ok) {
	string e=errore;
	for (canale* c:nuovi) c->chiudiDentro();
	errore=e;
	return -1;
  }
  if (inCatena) {g=l.input.c->g;l.input.c->chiudiDentro();}     // i canali degli altri programmi della catena restano insieme
  if (!g && !nuovi.empty()) g=std::make_shared<gruppo>();
  for (canale* c:nuovi) entra(c,g);
  figlio f;
  f.g=g;
  figli[(int64_t)pid]=f;
  return (int64_t)pid;
}
esito aspetta(int64_t pid,int64_t ms,int& codice){
  dentro l(theLuCanali);
  comincia();
  raccogli();
  auto it=figli.find(pid);
  if (it==figli.end()) {errore="process "+std::to_string(pid)+": not started by Exec, or already waited for";return NO;}
  figlio& f=it->second;
  if (f.atteso) {errore="process "+std::to_string(pid)+": another thread is waiting for it";return NO;}
  struct segno {figlio* f;segno(figlio* x):f{x}{f->atteso=true;}~segno(){if (f) f->atteso=false;}} mioAtteso(&f);
  auto togli=[&]{mioAtteso.f=nullptr;figli.erase(it);};
  int64_t scadenza=ms<0?-1:adesso()+ms;
  int pfd=-1;
  auto daSvuotare=[&]{
	if (f.g) for (canale* c:f.g->c) if (motore::daLeggere(c)) return true;
	return false;
  };
  int64_t attesa=1;
  bool provato=false;
  while (!f.finito) {
	int stato;
	pid_t r;
	bool blocca=scadenza<0 && !daSvuotare() && !::attesa::attiva();
	do r=waitpid((pid_t)pid,&stato,blocca?0:WNOHANG); while (r<0 && errno==EINTR);
	if (r==(pid_t)pid) {registra(f,stato);break;}
	if (r<0) {fallita("process "+std::to_string(pid),errno);togli();if (pfd>=0) close(pfd);return NO;}
	if (scadenza>=0 && adesso()>=scadenza) {if (pfd>=0) close(pfd);errore="timed out";return FINITO;}
	if (!provato) {
	  provato=true;
#ifdef SYS_pidfd_open
	  pfd=(int)syscall(SYS_pidfd_open,(pid_t)pid,0);
#endif
	}
	int64_t limite=scadenza;
	if (pfd<0) {                                          // senza pidfd si riguarda ogni tanto
	  limite=adesso()+attesa;
	  if (scadenza>=0) limite=std::min(limite,scadenza);
	  attesa=std::min<int64_t>(attesa*2,20);
	}
	if (motore::attendi(f.g,nullptr,pfd,limite)==NO) {if (pfd>=0) close(pfd);return NO;}
  }
  if (pfd>=0) close(pfd);
  bool interrotto=f.interrotto;
  codice=f.codice;
  togli();
  if (!interrotto) return FATTO;
  errore="the program was interrupted by signal "+std::to_string(codice);
  return NO;
}
#else
// le stesse operazioni con Windows, senza un modo di aspettare insieme canali e processi: si riguarda ogni tanto
static HANDLE ereditabile(HANDLE h){
  HANDLE n=INVALID_HANDLE_VALUE;
  DuplicateHandle(GetCurrentProcess(),h,GetCurrentProcess(),&n,0,TRUE,DUPLICATE_SAME_ACCESS);
  return n;
}
bool motore::crea(canale* c,bool scrive,intptr_t& suo){
  HANDLE r,w;
  if (!CreatePipe(&r,&w,nullptr,(DWORD)PEZZO)) return fallitaWin("cannot create a pipe");
  HANDLE nostro=scrive?w:r,altro=scrive?r:w;
  suo=(intptr_t)ereditabile(altro);
  CloseHandle(altro);
  if (scrive) {DWORD m=PIPE_READMODE_BYTE|PIPE_NOWAIT;SetNamedPipeHandleState(nostro,&m,nullptr,nullptr);}
  c->h=(intptr_t)nostro;
  c->stato=scrive?canale::SCRIVE:canale::LEGGE;
  return true;
}
static bool fileSuo(FILE* f,bool legge,intptr_t& suo){
  if (legge) {
	int64_t p=_ftelli64(f);
	if (p>=0) _lseeki64(_fileno(f),p,SEEK_SET);
  } else if (fflush(f)!=0) return fallita("cannot write the file",errno);
  suo=(intptr_t)ereditabile((HANDLE)_get_osfhandle(_fileno(f)));
  return (HANDLE)suo!=INVALID_HANDLE_VALUE?true:fallitaWin("cannot use the file");
}
void riallinea(FILE* f){
  int64_t p=_lseeki64(_fileno(f),0,SEEK_CUR);
  if (p>=0) _fseeki64(f,p,SEEK_SET);
}
bool motore::catena(canale* c,intptr_t& suo){
  if (c->h>=0 && c->letti>=c->arrivati.size()) {
	suo=(intptr_t)ereditabile((HANDLE)c->h);
	return (HANDLE)suo!=INVALID_HANDLE_VALUE?true:fallitaWin("cannot use the pipe");
  }
  esito x;
  while ((x=riempi(c))==FATTO);
  if (x==NO) return false;
  FILE* f=tmpfile();
  if (f==nullptr) return fallita("cannot create a temporary file",errno);
  size_t n=c->arrivati.size()-c->letti;
  bool ok=fwrite(c->arrivati.data()+c->letti,1,n,f)==n && fflush(f)==0;
  if (ok) {rewind(f);ok=fileSuo(f,true,suo);}
  else fallita("cannot write a temporary file",errno);
  fclose(f);
  return ok;
}
static void registra(figlio& f){
  DWORD c=0;
  GetExitCodeProcess(f.h,&c);
  CloseHandle(f.h);
  f.h=nullptr;
  f.finito=true;
  f.codice=(int)c;
}
// un argomento come lo ricompone CommandLineToArgvW
static void argomento(const string& a,string& riga){
  if (!riga.empty()) riga+=' ';
  if (!a.empty() && a.find_first_of(" \t\n\v\"")==string::npos) {riga+=a;return;}
  riga+='"';
  size_t barre=0;
  for (char c:a) {
	if (c=='\\') {barre++;continue;}
	riga.append(c=='"'?barre*2+1:barre,'\\');
	barre=0;
	riga+=c;
  }
  riga.append(barre*2,'\\');
  riga+='"';
}
int64_t motore::lancia(const lancio& l){
  for (auto& [pid,f]:figli) if (!f.finito && !f.atteso && WaitForSingleObject(f.h,0)==WAIT_OBJECT_0) registra(f);
  intptr_t suoi[3]={-1,-1,-1};
  const capo* capi[3]={&l.input,&l.output,&l.error};
  std::shared_ptr<gruppo> g;
  bool inCatena=l.input.c!=nullptr && l.input.c->stato==canale::LEGGE;
  bool ok=true;
  vector<canale*> nuovi;
  for (int k=0;k<3 && ok;k++) {
	const capo& c=*capi[k];
	if (k==2 && !c.vuoto() && c.c==l.output.c && c.f==l.output.f) {suoi[2]=suoi[1];continue;}
	if (c.f!=nullptr) ok=fileSuo(c.f,k==0,suoi[k]);
	else if (c.c!=nullptr) {
	  if (k==0 && inCatena) ok=catena(c.c,suoi[0]);
	  else if ((ok=crea(c.c,k==0,suoi[k]))) nuovi.push_back(c.c);
	}
  }
  int64_t pid=-1;
  if (ok) {
	string riga;
	if (l.shell) riga="cmd.exe /s /c \""+l.comando[0]+"\"";
	else for (const string& a:l.comando) argomento(a,riga);
	std::wstring w=largo(riga),d=largo(l.dir);
	w.push_back(0);
	STARTUPINFOEXW si;
	memset(&si,0,sizeof si);
	si.StartupInfo.cb=sizeof si;
	si.StartupInfo.dwFlags=STARTF_USESHOWWINDOW;
	si.StartupInfo.wShowWindow=(WORD)(l.mostra>=0 && l.mostra<=4?l.mostra:1);
	bool usa=suoi[0]>=0 || suoi[1]>=0 || suoi[2]>=0;
	// solo questi passano al programma, anche se altri sono ereditabili
	vector<HANDLE> lista;
	vector<char> memoria;
	vector<HANDLE> nostri;
	if (usa) {
	  const DWORD std_[3]={STD_INPUT_HANDLE,STD_OUTPUT_HANDLE,STD_ERROR_HANDLE};
	  HANDLE h[3];
	  for (int k=0;k<3;k++) {
		h[k]=(HANDLE)suoi[k];
		if (suoi[k]<0) {h[k]=ereditabile(GetStdHandle(std_[k]));if (h[k]!=INVALID_HANDLE_VALUE) nostri.push_back(h[k]);}
		if (h[k]!=INVALID_HANDLE_VALUE && std::find(lista.begin(),lista.end(),h[k])==lista.end()) lista.push_back(h[k]);
	  }
	  si.StartupInfo.hStdInput=h[0];
	  si.StartupInfo.hStdOutput=h[1];
	  si.StartupInfo.hStdError=h[2];
	  si.StartupInfo.dwFlags|=STARTF_USESTDHANDLES;
	  SIZE_T n=0;
	  InitializeProcThreadAttributeList(nullptr,1,0,&n);
	  memoria.resize(n);
	  si.lpAttributeList=(LPPROC_THREAD_ATTRIBUTE_LIST)memoria.data();
	  ok=InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&n) &&
		 UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,lista.data(),lista.size()*sizeof(HANDLE),nullptr,nullptr);
	}
	PROCESS_INFORMATION pi;
	if (ok) ok=CreateProcessW(nullptr,&w[0],nullptr,nullptr,usa?TRUE:FALSE,usa?EXTENDED_STARTUPINFO_PRESENT:0,nullptr,
	                          l.conDir?d.c_str():nullptr,&si.StartupInfo,&pi)!=0;
	if (!ok) fallitaWin(l.comando[0]);
	if (usa) DeleteProcThreadAttributeList(si.lpAttributeList);
	for (HANDLE h:nostri) CloseHandle(h);
	if (ok) {
	  CloseHandle(pi.hThread);
	  pid=(int64_t)pi.dwProcessId;
	  figlio& f=figli[pid];
	  if (f.h!=nullptr) CloseHandle(f.h);
	  f=figlio();
	  f.h=pi.hProcess;
	}
  }
  if (suoi[2]==suoi[1]) suoi[2]=-1;
  for (intptr_t& h:suoi) chiudiCapo(h);
  if (!ok) {
	string e=errore;
	for (canale* c:nuovi) c->chiudiDentro();
	errore=e;
	return -1;
  }
  if (inCatena) {g=l.input.c->g;l.input.c->chiudiDentro();}
  if (!g && !nuovi.empty()) g=std::make_shared<gruppo>();
  for (canale* c:nuovi) entra(c,g);
  figli[pid].g=g;
  return pid;
}
esito aspetta(int64_t pid,int64_t ms,int& codice){
  dentro l(theLuCanali);
  comincia();
  auto it=figli.find(pid);
  if (it==figli.end()) {errore="process "+std::to_string(pid)+": not started by Exec, or already waited for";return NO;}
  figlio& f=it->second;
  if (f.atteso) {errore="process "+std::to_string(pid)+": another thread is waiting for it";return NO;}
  struct segno {figlio* f;segno(figlio* x):f{x}{f->atteso=true;}~segno(){if (f) f->atteso=false;}} mioAtteso(&f);
  int64_t scadenza=ms<0?-1:adesso()+ms,attesa=1;
  while (!f.finito) {
	bool letto=motore::svuota(f.g.get(),nullptr);
	int64_t m=letto?0:attesa;
	if (scadenza>=0) m=std::min(m,std::max<int64_t>(0,scadenza-adesso()));
	// senza il lucchetto: chi lo tenesse aspettando fermerebbe per sempre gli altri thread che lanciano programmi. f e f.h
	// restano buoni, perche' f e' atteso: lancia non lo registra e nessun altro lo toglie
	bool uscito;
	{senzaLucchetto s;uscito=::attesa::aFette(m,[&](int x){return WaitForSingleObject(f.h,(DWORD)x)==WAIT_OBJECT_0?1:0;})!=0;}
	if (uscito) {registra(f);break;}
	if (scadenza>=0 && adesso()>=scadenza) {errore="timed out";return FINITO;}
	attesa=letto?1:std::min<int64_t>(attesa*2,20);
  }
  codice=f.codice;
  mioAtteso.f=nullptr;
  figli.erase(it);
  return FATTO;
}
#endif

int64_t lancia(const lancio& l){
  dentro tieni(theLuCanali);
  comincia();
  return motore::lancia(l);
}

}
