// Il codice di rete dei moduli nativi socket e ipc (change modulo-socket, modulo-ipc): vedi rete.h. Solo TCP e IPv4.
// Le prese sono sempre non bloccanti: ogni operazione prova, e se deve aspettare lo fa in aspetta(), che conosce
// il tempo massimo. Le parti di sistema sono i rami _WIN32
#ifdef _WIN32
  #define _CRT_RAND_S                                     // rand_s, prima di ogni intestazione
#endif
#include "rete.h"
#include <algorithm>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <system_error>
#ifdef _WIN32
  #include <winsock2.h>
  #include <shellapi.h>
  #include <ws2tcpip.h>
  typedef int lunghezza;
  static int ultimoErrore(){return WSAGetLastError();}
  static void chiudiPresa(intptr_t s){closesocket((SOCKET)s);}
  static bool daRiprovare(int e){return e==WSAEINTR;}
  static bool daAspettare(int e){return e==WSAEWOULDBLOCK || e==WSAEINPROGRESS;}
  static const int RIFIUTATA=WSAECONNREFUSED, INTERROTTA=WSAECONNABORTED, TROPPI=WSAEMFILE, SCRIVI=SD_SEND, TUTTO=SD_BOTH;
  #define PRESA(_s_) ((SOCKET)(_s_))
#else
  #include <cerrno>
  #include <random>
  #include <dirent.h>
  #include <fcntl.h>
  #include <sys/file.h>
  #include <sys/stat.h>
  #include <netdb.h>
  #include <netinet/in.h>
  #include <netinet/tcp.h>
  #include <arpa/inet.h>
  #include <poll.h>
  #include <sys/socket.h>
  #include <unistd.h>
  typedef socklen_t lunghezza;
  static int ultimoErrore(){return errno;}
  static void chiudiPresa(intptr_t s){close((int)s);}
  static bool daRiprovare(int e){return e==EINTR;}
  static bool daAspettare(int e){return e==EAGAIN || e==EWOULDBLOCK || e==EINPROGRESS;}
  static const int RIFIUTATA=ECONNREFUSED, INTERROTTA=ECONNABORTED, TROPPI=EMFILE, SCRIVI=SHUT_WR, TUTTO=SHUT_RDWR;
  #define PRESA(_s_) ((int)(_s_))
#endif
#include "attesa.h"
#ifndef MSG_NOSIGNAL
  #define MSG_NOSIGNAL 0                                  // Windows non ha SIGPIPE; macOS usa SO_NOSIGPIPE
#endif

namespace rete {

static void avvia(){
#ifdef _WIN32
  static struct avvio {avvio(){WSADATA d;WSAStartup(MAKEWORD(2,2),&d);} ~avvio(){WSACleanup();}} a;
#endif
}

static int64_t adesso(){
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
// il momento in cui un'operazione scade; -1 mai
static int64_t scadenzaDa(int64_t limite){
  if (limite<=0) return -1;
  int64_t t=adesso();
  return limite>INT64_MAX-t?-1:t+limite;
}

thread_local bool troppi=false;
static std::string testoErrore(int codice){
  if (codice==TROPPI) troppi=true;
  std::string t=std::system_category().message(codice);
  while (!t.empty() && (t.back()=='\n' || t.back()=='\r' || t.back()=='.' || t.back()==' ')) t.pop_back();
  return t.empty()?"error "+std::to_string(codice):t;
}

static std::string testoIndirizzo(const sockaddr_in& a){
  char b[64]="";
  inet_ntop(AF_INET,(void*)&a.sin_addr,b,sizeof b);
  return b;
}

// gli indirizzi IPv4 di un nome; se manca, errore dice perche'
static addrinfo* cerca(const std::string& nome,std::string& errore){
  avvia();
  addrinfo voglio,*r=nullptr;
  memset(&voglio,0,sizeof voglio);
  voglio.ai_family=AF_INET;
  voglio.ai_socktype=SOCK_STREAM;
  int e=EAI_NONAME;
  if (!nome.empty()) attesa::fuori([&]{e=getaddrinfo(nome.c_str(),nullptr,&voglio,&r);});   // change thread-a-turno
  if (e==0 && r!=nullptr) return r;
  const char* t=gai_strerror(e);
  errore=nome+": "+(t!=nullptr?t:"not found");
  return nullptr;
}

// non bloccante, non passa ai processi figli (--jit lancia il compilatore)
static void prepara(intptr_t s){
#ifdef _WIN32
  u_long uno=1;
  ioctlsocket(PRESA(s),FIONBIO,&uno);
  SetHandleInformation((HANDLE)PRESA(s),HANDLE_FLAG_INHERIT,0);
#else
  fcntl(PRESA(s),F_SETFL,fcntl(PRESA(s),F_GETFL)|O_NONBLOCK);
  fcntl(PRESA(s),F_SETFD,FD_CLOEXEC);
#endif
#ifdef SO_NOSIGPIPE
  int si=1;
  setsockopt(PRESA(s),SOL_SOCKET,SO_NOSIGPIPE,(const char*)&si,sizeof si);
#endif
}
static void senzaRitardo(intptr_t s){
  int uno=1;
  setsockopt(PRESA(s),IPPROTO_TCP,TCP_NODELAY,(const char*)&uno,sizeof uno);
}

bool presa::fallita(int codice){
  errore=testoErrore(codice);
  troppiAperti=codice==TROPPI;
  return false;
}

bool presa::apri(){
  avvia();
  intptr_t n=(intptr_t)socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
  if (n==(intptr_t)-1) return fallita(ultimoErrore());
  s=n;
  prepara(s);
  return true;
}

void presa::nomeLocale(){
  sockaddr_in a;
  lunghezza n=sizeof a;
  memset(&a,0,sizeof a);
  if (getsockname(PRESA(s),(sockaddr*)&a,&n)==0) {porta=ntohs(a.sin_port);locale=testoIndirizzo(a);}
}

bool presa::aspetta(bool scrittura,int64_t scadenza){
  while (true) {
	int64_t resta=-1;
	if (scadenza>=0) {
	  resta=scadenza-adesso();
	  if (resta<0) resta=0;
	}
	int pezzo=resta<0 || resta>1000000000?1000000000:(int)resta;
#ifdef _WIN32
	int n=attesa::aFette(pezzo,[&](int m){
	  fd_set f,male;
	  FD_ZERO(&f);FD_ZERO(&male);
	  FD_SET(PRESA(s),&f);FD_SET(PRESA(s),&male);          // una connect fallita si vede solo qui
	  timeval t;
	  t.tv_sec=m/1000;t.tv_usec=(m%1000)*1000;
	  return select(0,scrittura?nullptr:&f,scrittura?&f:nullptr,&male,&t);
	});
#else
	pollfd p;
	p.fd=PRESA(s);p.events=scrittura?POLLOUT:POLLIN;p.revents=0;
	int n=attesa::aspetta(&p,1,pezzo);
#endif
	if (n>0) return true;
	if (n<0 && !daRiprovare(ultimoErrore())) return fallita(ultimoErrore());
	if (scadenza>=0 && adesso()>=scadenza) {
	  scaduto=true;
	  errore="timed out";
	  return false;
	}
  }
}

bool presa::lega(int port,const std::string& address){
  comincia();
  addrinfo* r=cerca(address,errore);
  if (r==nullptr) return false;
  sockaddr_in a;
  memcpy(&a,r->ai_addr,sizeof a);
  freeaddrinfo(r);
  a.sin_port=htons((unsigned short)port);
  if (!apri()) return false;
  int uno=1;
#ifdef _WIN32
  setsockopt(PRESA(s),SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(const char*)&uno,sizeof uno);
#else
  setsockopt(PRESA(s),SOL_SOCKET,SO_REUSEADDR,(const char*)&uno,sizeof uno);
#endif
  if (bind(PRESA(s),(sockaddr*)&a,sizeof a)!=0) {
	int e=ultimoErrore();
	chiudi();
	return fallita(e);
  }
  stato=LEGATA;
  nomeLocale();
  return true;
}

bool presa::ascolta(int attesa){
  comincia();
  if (listen(PRESA(s),attesa)!=0) return fallita(ultimoErrore());
  stato=ASCOLTA;
  return true;
}

bool presa::accetta(presa& nuova){
  comincia();
  int64_t scadenza=scadenzaDa(limite);
  while (true) {
	sockaddr_in a;
	lunghezza n=sizeof a;
	memset(&a,0,sizeof a);
	intptr_t c=(intptr_t)accept(PRESA(s),(sockaddr*)&a,&n);
	if (c!=(intptr_t)-1) {
	  nuova.s=c;
	  prepara(c);
	  senzaRitardo(c);
	  nuova.stato=CONNESSA;
	  nuova.indirizzo=testoIndirizzo(a);
	  nuova.limite=limite;
	  nuova.nomeLocale();
	  return true;
	}
	int e=ultimoErrore();
	if (daRiprovare(e) || e==INTERROTTA) continue;         // chi chiamava ha rinunciato: si aspetta il prossimo
	if (!daAspettare(e)) return fallita(e);
	if (!aspetta(false,scadenza)) return false;
  }
}

bool presa::connetti(const std::string& server,int port){
  comincia();
  int64_t scadenza=scadenzaDa(limite);
  addrinfo* lista=cerca(server,errore);
  if (lista==nullptr) return false;
  bool fatto=false;
  for (addrinfo* r=lista;r!=nullptr && !fatto && !scaduto;r=r->ai_next) {
	errore.clear();
	sockaddr_in a;
	memcpy(&a,r->ai_addr,sizeof a);
	a.sin_port=htons((unsigned short)port);
	if (!apri()) break;
	int e=connect(PRESA(s),(sockaddr*)&a,sizeof a)==0?0:ultimoErrore();
	if (e!=0 && (daAspettare(e) || daRiprovare(e))) {      // anche interrotta, la connessione va avanti da sola
	  e=0;
	  if (aspetta(true,scadenza)) {
		lunghezza n=sizeof e;
		if (getsockopt(PRESA(s),SOL_SOCKET,SO_ERROR,(char*)&e,&n)!=0) e=ultimoErrore();
	  } else e=-1;
	}
	if (e==0) {
	  nomeLocale();
	  // su una porta scelta dal sistema, dove nessuno ascolta, TCP puo' collegare la presa a se' stessa
	  if (porta==port && locale==testoIndirizzo(a)) e=RIFIUTATA;
	}
	if (e==0) {
	  senzaRitardo(s);
	  stato=CONNESSA;
	  indirizzo=testoIndirizzo(a);
	  fatto=true;
	} else {
	  chiudi();
	  if (e!=-1) fallita(e);
	}
  }
  freeaddrinfo(lista);
  return fatto;
}

bool presa::scrivi(const std::string& dati){
  comincia();
  if (rotta) {errore="the connection was interrupted";return false;}
  int64_t scadenza=scadenzaDa(limite);
  size_t fatti=0;
  while (fatti<dati.size()) {
	size_t pezzo=dati.size()-fatti;
	if (pezzo>1024*1024) pezzo=1024*1024;
	long n=(long)send(PRESA(s),dati.data()+fatti,(int)pezzo,MSG_NOSIGNAL);
	if (n>=0) {fatti+=(size_t)n;continue;}
	int e=ultimoErrore();
	if (daRiprovare(e)) continue;
	if (!daAspettare(e)) return fallita(e);
	if (!aspetta(true,scadenza)) {
	  if (scaduto) interrompi();
	  return false;
	}
  }
  return true;
}

int presa::ricevi(int64_t scadenza){
  if (finita) return 0;
  if (letti>0 && letti*2>=arrivati.size()) {arrivati.erase(0,letti);letti=0;}
  char b[65536];
  while (true) {
	long n=(long)recv(PRESA(s),b,sizeof b,0);
	if (n>0) {arrivati.append(b,(size_t)n);return 1;}
	if (n==0) {finita=true;return 0;}
	int e=ultimoErrore();
	if (daRiprovare(e)) continue;
	if (!daAspettare(e)) {                                 // interrotta: quello che era arrivato e' incompleto
	  finita=true;
	  arrivati.clear();letti=0;
	  fallita(e);
	  return -1;
	}
	if (!aspetta(false,scadenza)) return -1;
  }
}

void presa::prendi(size_t n,std::string& r){
  r.assign(arrivati,letti,n);
  letti+=n;
  if (letti==arrivati.size()) {arrivati.clear();letti=0;}
}

esitoLettura presa::leggiFino(char fine,std::string& r){
  comincia();
  int64_t scadenza=scadenzaDa(limite);
  size_t visti=0;                                          // quelli dopo letti gia' guardati
  while (true) {
	size_t p=arrivati.find(fine,letti+visti);
	size_t n=p==std::string::npos?arrivati.size()-letti:p-letti;
	if (n>MASSIMO) {interrompi();return TROPPO;}
	if (p!=std::string::npos) {
	  prendi(n+1,r);
	  r.pop_back();
	  return LETTO;
	}
	visti=n;
	int e=ricevi(scadenza);
	if (e<0) return NIENTE;
	if (e==0) {
	  if (n==0) return FINITA;
	  prendi(n,r);
	  if (fine=='\n') return LETTO;                         // l'ultima riga, come in un file
	  errore="the connection was closed in the middle of a message";
	  return NIENTE;
	}
  }
}

esitoLettura presa::leggiBytes(size_t n,std::string& r){
  comincia();
  int64_t scadenza=scadenzaDa(limite);
  while (arrivati.size()-letti<n) {
	int e=ricevi(scadenza);
	if (e<0) return NIENTE;
	if (e==0) {
	  if (arrivati.size()==letti) return FINITA;
	  n=arrivati.size()-letti;
	}
  }
  prendi(n,r);
  return LETTO;
}

esitoLettura presa::leggiTutto(std::string& r){
  comincia();
  int64_t scadenza=scadenzaDa(limite);
  int e;
  while ((e=ricevi(scadenza))>0);
  if (e<0) return NIENTE;
  if (arrivati.size()==letti) return FINITA;
  prendi(arrivati.size()-letti,r);
  return LETTO;
}

// la connessione non si puo' piu' usare (mezzo messaggio spedito, o uno troppo lungo): l'altro lato vede la fine, qui
// si legge solo la fine. La presa resta connessa: la chiude chi la usa
void presa::interrompi(){
  shutdown(PRESA(s),TUTTO);
  rotta=finita=true;
  arrivati.clear();letti=0;
}

void presa::chiudi(){
  if (s!=-1) {
	if (stato==CONNESSA) {
	  // chiudere con dei byte ricevuti e non letti annullerebbe anche quelli appena spediti: si buttano prima
	  shutdown(PRESA(s),SCRIVI);
	  char b[4096];
	  for(int i=0;i<256 && recv(PRESA(s),b,sizeof b,0)>0;i++);
	}
	chiudiPresa(s);
  }
  s=-1;
  stato=CHIUSA;
  porta=0;
  indirizzo.clear();locale.clear();
  arrivati.clear();letti=0;
  finita=rotta=false;
}

intptr_t presa::stacca(){
  intptr_t r=s;
  s=-1;
  chiudi();
  return r;
}

std::string nomeMacchina(){
  avvia();
  char b[256]="";
  if (gethostname(b,sizeof b-1)!=0) return "";
  return b;
}
std::string indirizzoDi(const std::string& nome){
  std::string errore;
  addrinfo* r=cerca(nome,errore);
  if (r==nullptr) return "";
  sockaddr_in a;
  memcpy(&a,r->ai_addr,sizeof a);
  freeaddrinfo(r);
  return testoIndirizzo(a);
}
std::string nomeDi(const std::string& indirizzo){
  avvia();
  sockaddr_in a;
  memset(&a,0,sizeof a);
  a.sin_family=AF_INET;
  char b[1025]="";
  if (inet_pton(AF_INET,indirizzo.c_str(),&a.sin_addr)!=1) return "";
  int e=0;
  attesa::fuori([&]{e=getnameinfo((sockaddr*)&a,sizeof a,b,sizeof b,nullptr,0,NI_NAMEREQD);});
  if (e!=0) return "";
  return b;
}

// ---------------------------------------------------------------- nodo (change modulo-ipc)
static const int64_t ATTESA_CHIAVE=5000;
static const size_t MASSIMO_IGNOTO=1000;                   // byte accettati da chi non si e' fatto riconoscere

int64_t orologio(){return adesso();}

int nodo::nuova(intptr_t s,bool nota){
  connessione& c=connessioni[++ultima];
  c.s=s;
  c.nota=nota;
  c.scadenza=adesso()+ATTESA_CHIAVE;
  return ultima;
}
void nodo::togli(int id){
  auto it=connessioni.find(id);
  if (it==connessioni.end()) return;
  chiudiPresa(it->second.s);
  connessioni.erase(it);
}

bool nodo::creaCampanello(){
  avvia();
  intptr_t s=(intptr_t)socket(AF_INET,SOCK_DGRAM,0);
  if (s==(intptr_t)-1) {errore=testoErrore(ultimoErrore());return false;}
  prepara(s);
  sockaddr_in a;
  memset(&a,0,sizeof a);
  a.sin_family=AF_INET;
  a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
  lunghezza n=sizeof a;
  // collegata a se stessa riceve solo quello che manda lei
  if (bind(PRESA(s),(sockaddr*)&a,sizeof a)!=0 || getsockname(PRESA(s),(sockaddr*)&a,&n)!=0 || connect(PRESA(s),(sockaddr*)&a,n)!=0) {
	errore=testoErrore(ultimoErrore());
	chiudiPresa(s);
	return false;
  }
  campanello=s;
  suonato=false;
  return true;
}
void nodo::sveglia(){
  if (!suonato.exchange(true)) send(PRESA(campanello),"x",1,MSG_NOSIGNAL);      // uno basta finche' gira non lo vede
}
bool nodo::ascolta(){
  if (ascolto!=-1) return true;
  if (campanello==-1 && !creaCampanello()) return false;
  presa p;
  if (!p.lega(0,"127.0.0.1") || !p.ascolta(128)) {errore=p.errore;return false;}
  porta=p.porta;
  ascolto=p.stacca();
  return true;
}
int nodo::collega(int port,int64_t limite){
  presa p;
  p.limite=limite;
  if (!p.connetti("127.0.0.1",port)) {errore=p.errore;return -1;}
  return nuova(p.stacca(),true);
}
void nodo::autentica(int c){
  auto it=connessioni.find(c);
  if (it==connessioni.end()) return;
  it->second.nota=true;
  if (!estrai(c,it->second)) togli(c);                     // quello arrivato insieme alla chiave
}
void nodo::manda(int c,const std::string& testo){
  auto it=connessioni.find(c);
  if (it==connessioni.end()) return;
  connessione& k=it->second;
  if (k.usciti>0) {k.esce.erase(0,k.usciti);k.usciti=0;}
  k.esce+=std::to_string(testo.size())+"\n";
  k.esce+=testo;
  bool fatto;
  if (!scrivi(k,fatto)) togli(c);
}
void nodo::chiudi(int c,bool dopoLeUscite){
  auto it=connessioni.find(c);
  if (it==connessioni.end()) return;
  if (dopoLeUscite && it->second.usciti<it->second.esce.size()) it->second.inChiusura=true;
  else togli(c);
}
void nodo::chiudiTutto(){
  while (!connessioni.empty()) togli(connessioni.begin()->first);
  if (ascolto!=-1) chiudiPresa(ascolto);
  ascolto=-1;
  if (campanello!=-1) chiudiPresa(campanello);
  campanello=-1;
  porta=0;
  arrivati.clear();
}
bool nodo::daSpedire() const {
  for (auto& [id,c]:connessioni) if (c.usciti<c.esce.size()) return true;
  return false;
}

bool nodo::scrivi(connessione& c,bool& fatto){
  while (c.usciti<c.esce.size()) {
	size_t pezzo=std::min(c.esce.size()-c.usciti,(size_t)1024*1024);
	long n=(long)send(PRESA(c.s),c.esce.data()+c.usciti,(int)pezzo,MSG_NOSIGNAL);
	if (n>=0) {c.usciti+=(size_t)n;fatto=true;continue;}
	int e=ultimoErrore();
	if (daRiprovare(e)) continue;
	return daAspettare(e);
  }
  c.esce.clear();
  c.usciti=0;
  return !c.inChiusura;
}

bool nodo::leggi(int id,connessione& c,bool& fatto){
  char b[65536];
  bool aperta=true;
  size_t letti=0;
  while (letti<4*1024*1024) {                              // poi tocca agli altri
	long n=(long)recv(PRESA(c.s),b,c.nota?sizeof b:MASSIMO_IGNOTO,0);
	if (n>0) {
	  fatto=true;
	  letti+=(size_t)n;
	  if (!c.inChiusura) c.entra.append(b,(size_t)n);
	  if (!c.nota) break;
	  continue;
	}
	int e=n==0?0:ultimoErrore();
	if (n<0 && daRiprovare(e)) continue;
	if (n==0 || !daAspettare(e)) aperta=false;
	break;
  }
  return estrai(id,c) && aperta;
}
bool nodo::estrai(int id,connessione& c){
  size_t da=0;
  while (true) {                                           // i messaggi completi
	size_t p=c.entra.find('\n',da);
	if (p==std::string::npos) {
	  if (c.entra.size()-da>20) return false;                // non e' una lunghezza
	  break;
	}
	size_t lun=0;
	if (p==da || p-da>18) return false;
	for (size_t i=da;i<p;i++) {
	  if (c.entra[i]<'0' || c.entra[i]>'9') return false;
	  lun=lun*10+(size_t)(c.entra[i]-'0');
	}
	if (!c.nota && lun>MASSIMO_IGNOTO) return false;
	if (c.entra.size()-p-1<lun) break;
	arrivati.push_back({id,c.nota,c.entra.substr(p+1,lun)});
	da=p+1+lun;
	if (!c.nota) break;                                      // uno solo, finche' non e' riconosciuta
  }
  if (da>0) c.entra.erase(0,da);
  return true;
}

bool nodo::gira(int64_t ms){
  int64_t ora=adesso();
  int64_t attesa=ms;
  std::vector<int> scadute;
  for (auto& [id,c]:connessioni) if (!c.nota) {
	if (c.scadenza<=ora) scadute.push_back(id);
	else if (attesa<0 || c.scadenza-ora<attesa) attesa=c.scadenza-ora;
  }
  for (int id:scadute) togli(id);
  if (attesa>1000000000) attesa=1000000000;
  std::vector<int> chi;
  std::vector<pollfd> p;
  auto guarda=[&](intptr_t s,short e,int id){
	pollfd f;
	f.fd=PRESA(s);f.events=e;f.revents=0;
	p.push_back(f);
	chi.push_back(id);
  };
  if (ascolto!=-1) guarda(ascolto,POLLIN,0);
  if (campanello!=-1) guarda(campanello,POLLIN,-1);
  for (auto& [id,c]:connessioni) guarda(c.s,(short)(POLLIN|(c.usciti<c.esce.size()?POLLOUT:0)),id);
#ifdef _WIN32
  int n=0;
  if (p.empty()) ::attesa::dormi(attesa<0?1000:attesa);        // WSAPoll non accetta un elenco vuoto
  else n=::attesa::aFette(attesa,[&](int m){return WSAPoll(p.data(),(ULONG)p.size(),m);});
#else
  int n=::attesa::aspetta(p.data(),p.size(),attesa);
#endif
  if (n<=0) return false;
  bool fatto=false;
  for (size_t i=0;i<p.size();i++) {
	if (p[i].revents==0) continue;
	if (chi[i]==-1) {
	  char b[16];
	  while (recv(PRESA(campanello),b,sizeof b,0)>0);
	  suonato=false;                                          // prima che si guardi che cosa e' pronto
	  fatto=true;
	  continue;
	}
	if (chi[i]==0) {
	  for (int k=0;k<64;k++) {
		intptr_t s=(intptr_t)accept(PRESA(ascolto),nullptr,nullptr);
		if (s==(intptr_t)-1) {
		  int e=ultimoErrore();
		  if (daRiprovare(e) || e==INTERROTTA) continue;
		  if (e==TROPPI) troppi=true;
		  if (!daAspettare(e)) {                                // troppi file aperti: senza una pausa si girerebbe a vuoto
#ifdef _WIN32
			Sleep(10);
#else
			poll(nullptr,0,10);
#endif
		  }
		  break;
		}
		prepara(s);
		senzaRitardo(s);
		nuova(s,false);
		fatto=true;
	  }
	  continue;
	}
	auto it=connessioni.find(chi[i]);
	if (it==connessioni.end()) continue;
	bool viva=true;
	if (p[i].revents&POLLOUT) viva=scrivi(it->second,fatto);
	if (viva && (p[i].revents&~POLLOUT)) viva=leggi(chi[i],it->second,fatto);
	if (!viva) {togli(chi[i]);fatto=true;}
  }
  return fatto;
}

// ---------------------------------------------------------------- iscrizioni (change modulo-ipc)
// Nel nome del file solo cifre e minuscole: gli altri byte come %XX, perche' un disco puo' non distinguere le maiuscole
static std::string codifica(const std::string& t){
  static const char* const H="0123456789abcdef";
  std::string r;
  for (unsigned char c:t)
	if ((c>='a' && c<='z') || (c>='0' && c<='9') || c=='_' || c=='-') r+=(char)c;
	else {r+='%';r+=H[c>>4];r+=H[c&15];}
  return r;
}
static bool decodifica(const std::string& t,std::string& r){
  auto v=[](char c){return c>='0' && c<='9'?c-'0':c>='a' && c<='f'?c-'a'+10:-1;};
  r.clear();
  for (size_t i=0;i<t.size();i++) {
	if (t[i]!='%') {r+=t[i];continue;}
	if (i+2>=t.size() || v(t[i+1])<0 || v(t[i+2])<0) return false;
	r+=(char)(v(t[i+1])*16+v(t[i+2]));
	i+=2;
  }
  return true;
}
static const std::string CODA=".srv";

#ifdef _WIN32
static std::string testoErroreW(){return testoErrore((int)GetLastError());}
static bool cartella(std::string& d,std::string& errore){
  const char* v=getenv("CPL2_IPC_DIR");
  if (v!=nullptr && *v!=0) d=v;
  else {
	const char* l=getenv("LOCALAPPDATA");                   // una cartella che gli altri utenti non leggono
	if (l==nullptr || *l==0) {errore="LOCALAPPDATA is not set";return false;}
	CreateDirectoryA((std::string(l)+"\\cpl2").c_str(),nullptr);
	d=std::string(l)+"\\cpl2\\ipc";
  }
  if (!CreateDirectoryA(d.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) {errore=d+": "+testoErroreW();return false;}
  d+="\\";
  return true;
}
// un lavoro alla volta sulla cartella, fra tutti i programmi
struct turno {
  HANDLE h;
  explicit turno(const std::string& d){
	while ((h=CreateFileA((d+"turno").c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,0,nullptr))==INVALID_HANDLE_VALUE &&
		   GetLastError()==ERROR_SHARING_VIOLATION) Sleep(1);
  }
  ~turno(){if (h!=INVALID_HANDLE_VALUE) CloseHandle(h);}
};
int iscrizione::crea(const std::string& nome,const std::string& testo,std::string& errore){
  std::string d;
  if (!cartella(d,errore)) return -1;
  turno t(d);
  std::string f=d+codifica(nome)+CODA;
  // il sistema cancella il file quando il processo finisce; chi ce l'ha gia' non lo lascia riaprire
  HANDLE k=CreateFileA(f.c_str(),GENERIC_READ|GENERIC_WRITE|DELETE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_FLAG_DELETE_ON_CLOSE,nullptr);
  if (k==INVALID_HANDLE_VALUE) {
	if (GetLastError()==ERROR_SHARING_VIOLATION || GetLastError()==ERROR_ACCESS_DENIED) return 0;
	errore=f+": "+testoErroreW();
	return -1;
  }
  DWORD n;
  if (!WriteFile(k,testo.data(),(DWORD)testo.size(),&n,nullptr)) {errore=f+": "+testoErroreW();CloseHandle(k);return -1;}
  h=(intptr_t)k;
  percorso=f;
  return 1;
}
void iscrizione::togli(){
  if (h==-1) return;
  CloseHandle((HANDLE)h);
  h=-1;
}
bool iscritti(std::vector<std::pair<std::string,std::string>>& r,std::string& errore){
  std::string d;
  if (!cartella(d,errore)) return false;
  turno t(d);
  WIN32_FIND_DATAA w;
  HANDLE g=FindFirstFileA((d+"*"+CODA).c_str(),&w);
  if (g==INVALID_HANDLE_VALUE) return true;
  do {
	std::string f=w.cFileName,nome;
	if (f.size()<=CODA.size() || !decodifica(f.substr(0,f.size()-CODA.size()),nome)) continue;
	// si apre da solo: nessuno lo tiene (il computer si era spento)
	HANDLE k=CreateFileA((d+f).c_str(),GENERIC_READ|DELETE,0,nullptr,OPEN_EXISTING,FILE_FLAG_DELETE_ON_CLOSE,nullptr);
	if (k!=INVALID_HANDLE_VALUE) {CloseHandle(k);continue;}
	k=CreateFileA((d+f).c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
	if (k==INVALID_HANDLE_VALUE) continue;
	std::string testo;
	char b[4096];
	DWORD n;
	while (ReadFile(k,b,sizeof b,&n,nullptr) && n>0) testo.append(b,n);
	CloseHandle(k);
	r.push_back({nome,testo});
  } while (FindNextFileA(g,&w));
  FindClose(g);
  return true;
}
std::string chiaveCasuale(){
  std::string r;
  char b[16];
  for (int i=0;i<8;i++) {unsigned int x=0;rand_s(&x);snprintf(b,sizeof b,"%08x",x);r+=b;}
  return r;
}
#else
static bool cartella(std::string& d,std::string& errore){
  const char* v=getenv("CPL2_IPC_DIR");
  if (v!=nullptr && *v!=0) d=v;
  else {
	v=getenv("XDG_RUNTIME_DIR");
	d=v!=nullptr && *v!=0?std::string(v)+"/cpl2-ipc":"/tmp/cpl2-ipc-"+std::to_string(geteuid());
  }
  if (mkdir(d.c_str(),0700)!=0 && errno!=EEXIST) {errore=d+": "+testoErrore(errno);return false;}
  // chi puo' leggere i file ha le chiavi. lstat: in /tmp un altro utente potrebbe aver messo un collegamento
  struct stat st;
  if (lstat(d.c_str(),&st)!=0) {errore=d+": "+testoErrore(errno);return false;}
  if (!S_ISDIR(st.st_mode)) {errore=d+": not a directory";return false;}
  if (st.st_uid!=geteuid() || (st.st_mode&077)!=0) {errore=d+": the directory must be private to the user";return false;}
  d+="/";
  return true;
}
static bool blocca(int fd,int come){
  int r;
  while ((r=flock(fd,come))!=0 && errno==EINTR);
  return r==0;
}
// un lavoro alla volta sulla cartella, fra tutti i programmi: chi guarda se un file e' bloccato non disturba chi lo crea
struct turno {
  int fd;
  std::string errore;
  explicit turno(const std::string& d):fd{open((d+"turno").c_str(),O_RDWR|O_CREAT|O_CLOEXEC,0600)}{
	if (fd<0 || !blocca(fd,LOCK_EX)) errore=d+"turno: "+testoErrore(errno);
  }
  ~turno(){if (fd>=0) close(fd);}
};
int iscrizione::crea(const std::string& nome,const std::string& testo,std::string& errore){
  std::string d;
  if (!cartella(d,errore)) return -1;
  turno t(d);
  if (!t.errore.empty()) {errore=t.errore;return -1;}
  std::string f=d+codifica(nome)+CODA;
  int fd=open(f.c_str(),O_RDWR|O_CREAT|O_CLOEXEC,0600);
  if (fd<0) {errore=f+": "+testoErrore(errno);return -1;}
  if (!blocca(fd,LOCK_EX|LOCK_NB)) {
	int e=errno;
	close(fd);
	if (e==EWOULDBLOCK) return 0;
	errore=f+": "+testoErrore(e);
	return -1;
  }
  if (ftruncate(fd,0)!=0 || write(fd,testo.data(),testo.size())!=(ssize_t)testo.size()) {
	errore=f+": "+testoErrore(errno);
	unlink(f.c_str());
	close(fd);
	return -1;
  }
  h=fd;
  percorso=f;
  return 1;
}
void iscrizione::togli(){
  if (h==-1) return;
  {
	size_t p=percorso.rfind('/');
	turno t(percorso.substr(0,p+1));
	unlink(percorso.c_str());
	close((int)h);
  }
  h=-1;
}
bool iscritti(std::vector<std::pair<std::string,std::string>>& r,std::string& errore){
  std::string d;
  if (!cartella(d,errore)) return false;
  turno t(d);
  if (!t.errore.empty()) {errore=t.errore;return false;}
  DIR* g=opendir(d.c_str());
  if (g==nullptr) {errore=d+": "+testoErrore(errno);return false;}
  while (dirent* e=readdir(g)) {
	std::string f=e->d_name,nome;
	if (f.size()<=CODA.size() || f.compare(f.size()-CODA.size(),CODA.size(),CODA)!=0) continue;
	if (!decodifica(f.substr(0,f.size()-CODA.size()),nome)) continue;
	int fd=open((d+f).c_str(),O_RDONLY|O_CLOEXEC);
	if (fd<0 && errno==ENOENT) continue;
	if (fd<0) {errore=d+f+": "+testoErrore(errno);closedir(g);return false;}
	if (blocca(fd,LOCK_SH|LOCK_NB)) {unlink((d+f).c_str());close(fd);continue;}       // nessuno lo tiene
	std::string testo;
	char b[4096];
	ssize_t n;
	while ((n=read(fd,b,sizeof b))>0) testo.append(b,(size_t)n);
	close(fd);
	r.push_back({nome,testo});
  }
  closedir(g);
  return true;
}
std::string chiaveCasuale(){
  std::random_device rd;
  std::string r;
  char b[16];
  for (int i=0;i<8;i++) {snprintf(b,sizeof b,"%08x",(unsigned)rd());r+=b;}
  return r;
}
#endif


// --- il programma in esecuzione e la sua riga di comando (change modulo-param)

static std::string utf8Di(const std::filesystem::path& p){
  auto u=p.u8string();
  return std::string(u.begin(),u.end());
}

void argomenti(int argc,char** argv,std::vector<std::string>& r){
  r.assign(argv,argv+argc);
#ifdef _WIN32
  // argv e' nella codifica locale; se il runtime C ha espanso i caratteri jolly i conti non tornano, e resta argv
  int n=0;
  wchar_t** w=CommandLineToArgvW(GetCommandLineW(),&n);
  if (w!=nullptr && n==argc)
    for (int k=0;k<n;k++) {
      int m=WideCharToMultiByte(CP_UTF8,0,w[k],-1,nullptr,0,nullptr,nullptr);
      if (m<=0) continue;
      std::string t(m,0);
      WideCharToMultiByte(CP_UTF8,0,w[k],-1,&t[0],m,nullptr,nullptr);
      t.resize(m-1);
      r[k]=t;
    }
  if (w!=nullptr) LocalFree(w);
#endif
}

}
