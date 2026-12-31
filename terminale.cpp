// Il terminale del modulo nativo term (change modulo-term), si veda terminale.h. Sequenze ANSI scritte direttamente,
// senza ncurses. Le parti _WIN32 non sono mai state compilate.
#include "terminale.h"
#include "cpl2_testo.h"
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <map>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif
#include "attesa.h"

namespace terminale {

using std::string;
using std::vector;

string errore;
int mouseRiga=-1, mouseColonna=-1;

// schermo a parte, niente a capo automatico, cursore nascosto; poi il contrario. Il mouse si spegne anche se era spento
static const char APRE[]="\x1b[?1049h\x1b[?7l\x1b[?25l\x1b[0m\x1b[2J";
static const char MOUSE[]="\x1b[?1002h\x1b[?1006h";
static const char CHIUDE[]="\x1b[?1006l\x1b[?1002l\x1b[0m\x1b[?7h\x1b[?25h\x1b[?1049l";

// quello che legge un gestore di segnale
static volatile sig_atomic_t theAperto=0, theMouse=0;
static volatile sig_atomic_t theRidimensionato=0;          // Key deve dare resize
static volatile sig_atomic_t theRifare=0;                  // il prossimo disegna riscrive tutto

// --- quello che il programma stampa. Un gestore di segnale puo' interrompere trattieni in ogni punto: il blocco cambia
// solo quando quello nuovo e' pronto, e la lunghezza dopo la copia
static char* volatile theTrattenuto=nullptr;
static volatile size_t theLungo=0;
static size_t theCapienza=0;
static volatile int theUscita=1;

void trattieni(const char* s,size_t n,int uscita){
  if (n>theCapienza-theLungo) {
	size_t c=std::max(theCapienza*2,theLungo+n+4096);
	char* p=(char*)malloc(c);
	if (p==nullptr) return;
	char* v=theTrattenuto;
	if (theLungo) memcpy(p,v,theLungo);
	theTrattenuto=p;
	theCapienza=c;
	free(v);
  }
  memcpy(theTrattenuto+theLungo,s,n);
  theUscita=uscita;
  theLungo=theLungo+n;
}

// ---------------------------------------------------------------------------------------------- il sistema
#ifdef _WIN32

static HANDLE theIngresso=INVALID_HANDLE_VALUE, theSchermo=INVALID_HANDLE_VALUE;
static DWORD theModoIn=0, theModoOut=0;

static bool scriviTutto(const char* s,size_t n){
  while (n>0) {
	DWORD k=0;
	if (!WriteFile(theSchermo,s,(DWORD)std::min<size_t>(n,1<<15),&k,nullptr)) return false;
	s+=k; n-=k;
  }
  return true;
}
static void ripristina(){
  if (!theAperto) return;
  theAperto=0;
  scriviTutto(CHIUDE,sizeof(CHIUDE)-1);
  SetConsoleMode(theSchermo,theModoOut);
  SetConsoleMode(theIngresso,theModoIn);
  if (theLungo) {_write(theUscita,theTrattenuto,(unsigned)theLungo);theLungo=0;}
}
static BOOL WINAPI gestore(DWORD){ripristina();return FALSE;}
bool eTerminale(int uscita){return _isatty(uscita)!=0;}
bool dimensioni(int& c,int& r){
  HANDLE h=CreateFileA("CONOUT$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
  if (h==INVALID_HANDLE_VALUE) return false;
  CONSOLE_SCREEN_BUFFER_INFO i;
  bool ok=GetConsoleScreenBufferInfo(h,&i)!=0;
  CloseHandle(h);
  if (!ok) return false;
  c=i.srWindow.Right-i.srWindow.Left+1;
  r=i.srWindow.Bottom-i.srWindow.Top+1;
  return c>0 && r>0;
}
static bool apriSistema(bool ctrlC,bool mouse){
  DWORD m=FILE_SHARE_READ|FILE_SHARE_WRITE;
  theIngresso=CreateFileA("CONIN$",GENERIC_READ|GENERIC_WRITE,m,nullptr,OPEN_EXISTING,0,nullptr);
  theSchermo=CreateFileA("CONOUT$",GENERIC_READ|GENERIC_WRITE,m,nullptr,OPEN_EXISTING,0,nullptr);
  if (theIngresso==INVALID_HANDLE_VALUE || theSchermo==INVALID_HANDLE_VALUE || !GetConsoleMode(theIngresso,&theModoIn) ||
	  !GetConsoleMode(theSchermo,&theModoOut)) {errore="the process has no terminal";return false;}
  DWORD in=ENABLE_VIRTUAL_TERMINAL_INPUT|ENABLE_WINDOW_INPUT|ENABLE_EXTENDED_FLAGS|(ctrlC?0:ENABLE_PROCESSED_INPUT)|(mouse?ENABLE_MOUSE_INPUT:0);
  if (!SetConsoleMode(theSchermo,ENABLE_PROCESSED_OUTPUT|ENABLE_VIRTUAL_TERMINAL_PROCESSING) || !SetConsoleMode(theIngresso,in)) {
	SetConsoleMode(theSchermo,theModoOut);
	errore="the console does not support escape sequences";
	return false;
  }
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCtrlHandler(gestore,TRUE);
  return true;
}
static void chiudiSistema(){
  SetConsoleCtrlHandler(gestore,FALSE);
  for (HANDLE* h:{&theIngresso,&theSchermo}) if (*h!=INVALID_HANDLE_VALUE) {CloseHandle(*h);*h=INVALID_HANDLE_VALUE;}
}
static bool cancellaEHt(){return false;}
// aggiunge a coda quello che arriva entro ms (-1: per sempre). FATTO anche per un segnale: chi chiama riguarda tutto
static esito leggi(int64_t ms,string& coda){
  DWORD a=0;
  attesa::fuori([&]{a=WaitForSingleObject(theIngresso,ms<0?INFINITE:(DWORD)std::min<int64_t>(ms,1<<30));});
  if (a==WAIT_TIMEOUT) return SCADUTO;
  static wchar_t alto=0;
  INPUT_RECORD r[64];
  DWORD n=0;
  if (a!=WAIT_OBJECT_0 || !ReadConsoleInputW(theIngresso,r,64,&n)) return PERSO;
  for (DWORD j=0;j<n;j++) {
	if (r[j].EventType==WINDOW_BUFFER_SIZE_EVENT) {theRidimensionato=1;continue;}
	if (r[j].EventType!=KEY_EVENT || !r[j].Event.KeyEvent.bKeyDown) continue;
	wchar_t w=r[j].Event.KeyEvent.uChar.UnicodeChar;
	if (w==0) continue;
	char32_t cp=w;
	if (w>=0xD800 && w<0xDC00) {alto=w;continue;}
	if (w>=0xDC00 && w<0xE000) cp=0x10000+(((char32_t)alto-0xD800)<<10)+(w-0xDC00);
	coda+=cpl2::testo::utf8Codifica(cp);
  }
  return FATTO;
}

#else

static int theFd=-1;                                       // /dev/tty
static int theSveglia[2]={-1,-1};                          // i gestori ci scrivono, per interrompere l'attesa di un tasto
static struct termios theVecchio, theNuovo;
struct segnale {int n; void (*f)(int); struct sigaction vecchio;};
static void gestoreFine(int);
static void gestoreFinestra(int);
static void gestoreFermo(int);
static segnale theSegnali[]={{SIGINT,gestoreFine,{}},{SIGTERM,gestoreFine,{}},{SIGHUP,gestoreFine,{}},{SIGQUIT,gestoreFine,{}},
  {SIGSEGV,gestoreFine,{}},{SIGBUS,gestoreFine,{}},{SIGFPE,gestoreFine,{}},{SIGILL,gestoreFine,{}},{SIGABRT,gestoreFine,{}},
  {SIGWINCH,gestoreFinestra,{}},{SIGTSTP,gestoreFermo,{}}};
static char thePila[1<<16];                                // una ricorsione senza fine non lascia posto sulla pila del programma
static stack_t theVecchiaPila;

static bool scriviSu(int fd,const char* s,size_t n){
  while (n>0) {
	ssize_t k=write(fd,s,n);
	if (k<0 && errno==EINTR) continue;
	if (k<0 && errno==EAGAIN) {struct pollfd p{fd,POLLOUT,0};poll(&p,1,1000);continue;}
	if (k<=0) return false;
	s+=k; n-=k;
  }
  return true;
}
static bool scriviTutto(const char* s,size_t n){return scriviSu(theFd,s,n);}
// solo chiamate permesse in un gestore di segnale. TCSADRAIN: prima quello che e' gia' scritto
static void ripristina(){
  if (!theAperto) return;
  theAperto=0;
  scriviSu(theFd,CHIUDE,sizeof(CHIUDE)-1);
  tcsetattr(theFd,TCSADRAIN,&theVecchio);
  if (theLungo) {scriviSu(theUscita,theTrattenuto,theLungo);theLungo=0;}
}
static void sveglia(){
  char c=0;
  ssize_t k=write(theSveglia[1],&c,1);
  (void)k;
}
// il terminale com'era, poi quello che il segnale faceva prima di term
static void gestoreFine(int n){
  int e=errno;
  ripristina();
  for (segnale& s:theSegnali) if (s.n==n) sigaction(n,&s.vecchio,nullptr);
  raise(n);                                                // arriva all'uscita da qui
  errno=e;
}
static void gestoreFinestra(int){
  int e=errno;
  theRidimensionato=1;
  theRifare=1;
  sveglia();
  errno=e;
}
// Ctrl-Z: si ferma con il terminale com'era; da raise si esce quando il programma riprende
static void gestoreFermo(int n){
  if (!theAperto) return;
  int e=errno;
  scriviSu(theFd,CHIUDE,sizeof(CHIUDE)-1);
  tcsetattr(theFd,TCSADRAIN,&theVecchio);
  struct sigaction d,mio;
  memset(&d,0,sizeof(d));
  d.sa_handler=SIG_DFL;
  sigemptyset(&d.sa_mask);
  sigaction(n,&d,&mio);
  sigset_t m,prima;
  sigemptyset(&m);
  sigaddset(&m,n);
  raise(n);
  sigprocmask(SIG_UNBLOCK,&m,&prima);                      // qui si ferma
  sigprocmask(SIG_SETMASK,&prima,nullptr);
  sigaction(n,&mio,nullptr);
  tcsetattr(theFd,TCSADRAIN,&theNuovo);
  scriviSu(theFd,APRE,sizeof(APRE)-1);
  if (theMouse) scriviSu(theFd,MOUSE,sizeof(MOUSE)-1);
  theRidimensionato=1;
  theRifare=1;
  sveglia();
  errno=e;
}

bool eTerminale(int uscita){return isatty(uscita)!=0;}
bool dimensioni(int& c,int& r){
  struct winsize w;
  memset(&w,0,sizeof(w));
  int fd=theFd>=0?theFd:open("/dev/tty",O_RDWR|O_NOCTTY|O_CLOEXEC);
  if (fd<0) return false;
  bool ok=ioctl(fd,TIOCGWINSZ,&w)==0;
  if (fd!=theFd) close(fd);
  if (!ok) return false;
  c=w.ws_col>0?w.ws_col:80;                                // un terminale che non le sa
  r=w.ws_row>0?w.ws_row:24;
  return true;
}
static bool apriSistema(bool ctrlC,bool){
  const char* t=getenv("TERM");
  if (t==nullptr || *t=='\0' || strcmp(t,"dumb")==0) {errore="the terminal cannot move the cursor (TERM is "+string(t && *t?t:"not set")+")";return false;}
  theFd=open("/dev/tty",O_RDWR|O_NOCTTY|O_CLOEXEC);
  if (theFd<0 || tcgetattr(theFd,&theVecchio)!=0) {
	errore=string("the process has no terminal: ")+strerror(errno);
	return false;
  }
  if (pipe(theSveglia)!=0) {theSveglia[0]=theSveglia[1]=-1;errore=strerror(errno);return false;}
  for (int f:theSveglia) {fcntl(f,F_SETFD,FD_CLOEXEC);fcntl(f,F_SETFL,O_NONBLOCK);}
  theNuovo=theVecchio;
  theNuovo.c_iflag&=~(IXON|ICRNL|INLCR|IGNCR|ISTRIP|BRKINT|PARMRK);
  theNuovo.c_lflag&=~(ICANON|ECHO|ECHONL|IEXTEN);
  theNuovo.c_cflag=(theNuovo.c_cflag&~CSIZE)|CS8;
  theNuovo.c_cc[VMIN]=1;
  theNuovo.c_cc[VTIME]=0;
  if (ctrlC) theNuovo.c_cc[VINTR]=_POSIX_VDISABLE;
  stack_t p;
  memset(&p,0,sizeof(p));
  p.ss_sp=thePila;
  p.ss_size=sizeof(thePila);
  sigaltstack(&p,&theVecchiaPila);
  for (segnale& s:theSegnali) {
	struct sigaction a;
	memset(&a,0,sizeof(a));
	a.sa_handler=s.f;
	sigemptyset(&a.sa_mask);
	a.sa_flags=SA_ONSTACK|SA_RESTART;
	sigaction(s.n,&a,&s.vecchio);
	if (s.vecchio.sa_handler==SIG_IGN) sigaction(s.n,&s.vecchio,nullptr);   // nohup: resta ignorato
  }
  if (tcsetattr(theFd,TCSADRAIN,&theNuovo)!=0) {errore=strerror(errno);return false;}
  return true;
}
static void chiudiSistema(){
  if (theSveglia[0]>=0) {
	for (segnale& s:theSegnali) if (s.vecchio.sa_handler!=SIG_IGN) sigaction(s.n,&s.vecchio,nullptr);
	sigaltstack(&theVecchiaPila,nullptr);
  }
  for (int* f:{&theFd,&theSveglia[0],&theSveglia[1]}) if (*f>=0) {close(*f);*f=-1;}
}
static bool cancellaEHt(){return theVecchio.c_cc[VERASE]==8;}     // il tasto backspace di questo terminale e' il byte 8
// aggiunge a coda quello che arriva entro ms (-1: per sempre). FATTO anche per un segnale: chi chiama riguarda tutto
static esito leggi(int64_t ms,string& coda){
#ifdef __APPLE__
  // poll non funziona su /dev/tty
  fd_set f;
  FD_ZERO(&f);
  FD_SET(theFd,&f);
  FD_SET(theSveglia[0],&f);
  struct timeval t{(time_t)(ms/1000),(int)(ms%1000*1000)};
  int k=0;                                                 // con altri thread si lascia il turno
  attesa::fuori([&]{k=select(std::max(theFd,theSveglia[0])+1,&f,nullptr,nullptr,ms<0?nullptr:&t);});
  bool tasti=k>0 && FD_ISSET(theFd,&f), svegliato=k>0 && FD_ISSET(theSveglia[0],&f);
#else
  struct pollfd p[2]={{theFd,POLLIN,0},{theSveglia[0],POLLIN,0}};
  int k=attesa::aspetta(p,2,ms);
  bool tasti=k>0 && p[0].revents, svegliato=k>0 && p[1].revents;
#endif
  if (k==0) return SCADUTO;
  if (k<0) return errno==EINTR?FATTO:PERSO;
  char b[4096];
  if (svegliato) while (read(theSveglia[0],b,sizeof(b))>0);
  if (!tasti) return FATTO;
  ssize_t n=read(theFd,b,sizeof(b));
  if (n<0) return errno==EINTR || errno==EAGAIN?FATTO:PERSO;
  if (n==0) return PERSO;
  coda.append(b,n);
  return FATTO;
}
#endif

// ---------------------------------------------------------------------------------------------- larghezze
// larghezze dei caratteri, da Unicode 16.0.0: 0 i segni che si combinano, 2 ideogrammi ed emoji
static const char32_t strette[][2]={{0x300,0x36F},{0x483,0x489},{0x591,0x5BD},{0x5BF,0x5BF},{0x5C1,0x5C2},{0x5C4,0x5C5},{0x5C7,0x5C7},{0x600,0x605},
  {0x610,0x61A},{0x61C,0x61C},{0x64B,0x65F},{0x670,0x670},{0x6D6,0x6DD},{0x6DF,0x6E4},{0x6E7,0x6E8},{0x6EA,0x6ED},{0x70F,0x70F},{0x711,0x711},{0x730,0x74A},
  {0x7A6,0x7B0},{0x7EB,0x7F3},{0x7FD,0x7FD},{0x816,0x819},{0x81B,0x823},{0x825,0x827},{0x829,0x82D},{0x859,0x85B},{0x890,0x891},{0x897,0x89F},{0x8CA,0x902},
  {0x93A,0x93A},{0x93C,0x93C},{0x941,0x948},{0x94D,0x94D},{0x951,0x957},{0x962,0x963},{0x981,0x981},{0x9BC,0x9BC},{0x9C1,0x9C4},{0x9CD,0x9CD},{0x9E2,0x9E3},
  {0x9FE,0x9FE},{0xA01,0xA02},{0xA3C,0xA3C},{0xA41,0xA42},{0xA47,0xA48},{0xA4B,0xA4D},{0xA51,0xA51},{0xA70,0xA71},{0xA75,0xA75},{0xA81,0xA82},{0xABC,0xABC},
  {0xAC1,0xAC5},{0xAC7,0xAC8},{0xACD,0xACD},{0xAE2,0xAE3},{0xAFA,0xAFF},{0xB01,0xB01},{0xB3C,0xB3C},{0xB3F,0xB3F},{0xB41,0xB44},{0xB4D,0xB4D},{0xB55,0xB56},
  {0xB62,0xB63},{0xB82,0xB82},{0xBC0,0xBC0},{0xBCD,0xBCD},{0xC00,0xC00},{0xC04,0xC04},{0xC3C,0xC3C},{0xC3E,0xC40},{0xC46,0xC48},{0xC4A,0xC4D},{0xC55,0xC56},
  {0xC62,0xC63},{0xC81,0xC81},{0xCBC,0xCBC},{0xCBF,0xCBF},{0xCC6,0xCC6},{0xCCC,0xCCD},{0xCE2,0xCE3},{0xD00,0xD01},{0xD3B,0xD3C},{0xD41,0xD44},{0xD4D,0xD4D},
  {0xD62,0xD63},{0xD81,0xD81},{0xDCA,0xDCA},{0xDD2,0xDD4},{0xDD6,0xDD6},{0xE31,0xE31},{0xE34,0xE3A},{0xE47,0xE4E},{0xEB1,0xEB1},{0xEB4,0xEBC},{0xEC8,0xECE},
  {0xF18,0xF19},{0xF35,0xF35},{0xF37,0xF37},{0xF39,0xF39},{0xF71,0xF7E},{0xF80,0xF84},{0xF86,0xF87},{0xF8D,0xF97},{0xF99,0xFBC},{0xFC6,0xFC6},{0x102D,0x1030},
  {0x1032,0x1037},{0x1039,0x103A},{0x103D,0x103E},{0x1058,0x1059},{0x105E,0x1060},{0x1071,0x1074},{0x1082,0x1082},{0x1085,0x1086},{0x108D,0x108D},
  {0x109D,0x109D},{0x1160,0x11FF},{0x135D,0x135F},{0x1712,0x1714},{0x1732,0x1733},{0x1752,0x1753},{0x1772,0x1773},{0x17B4,0x17B5},{0x17B7,0x17BD},
  {0x17C6,0x17C6},{0x17C9,0x17D3},{0x17DD,0x17DD},{0x180B,0x180F},{0x1885,0x1886},{0x18A9,0x18A9},{0x1920,0x1922},{0x1927,0x1928},{0x1932,0x1932},
  {0x1939,0x193B},{0x1A17,0x1A18},{0x1A1B,0x1A1B},{0x1A56,0x1A56},{0x1A58,0x1A5E},{0x1A60,0x1A60},{0x1A62,0x1A62},{0x1A65,0x1A6C},{0x1A73,0x1A7C},
  {0x1A7F,0x1A7F},{0x1AB0,0x1ACE},{0x1B00,0x1B03},{0x1B34,0x1B34},{0x1B36,0x1B3A},{0x1B3C,0x1B3C},{0x1B42,0x1B42},{0x1B6B,0x1B73},{0x1B80,0x1B81},
  {0x1BA2,0x1BA5},{0x1BA8,0x1BA9},{0x1BAB,0x1BAD},{0x1BE6,0x1BE6},{0x1BE8,0x1BE9},{0x1BED,0x1BED},{0x1BEF,0x1BF1},{0x1C2C,0x1C33},{0x1C36,0x1C37},
  {0x1CD0,0x1CD2},{0x1CD4,0x1CE0},{0x1CE2,0x1CE8},{0x1CED,0x1CED},{0x1CF4,0x1CF4},{0x1CF8,0x1CF9},{0x1DC0,0x1DFF},{0x200B,0x200F},{0x202A,0x202E},
  {0x2060,0x2064},{0x2066,0x206F},{0x20D0,0x20F0},{0x2CEF,0x2CF1},{0x2D7F,0x2D7F},{0x2DE0,0x2DFF},{0x302A,0x302D},{0x3099,0x309A},{0xA66F,0xA672},
  {0xA674,0xA67D},{0xA69E,0xA69F},{0xA6F0,0xA6F1},{0xA802,0xA802},{0xA806,0xA806},{0xA80B,0xA80B},{0xA825,0xA826},{0xA82C,0xA82C},{0xA8C4,0xA8C5},
  {0xA8E0,0xA8F1},{0xA8FF,0xA8FF},{0xA926,0xA92D},{0xA947,0xA951},{0xA980,0xA982},{0xA9B3,0xA9B3},{0xA9B6,0xA9B9},{0xA9BC,0xA9BD},{0xA9E5,0xA9E5},
  {0xAA29,0xAA2E},{0xAA31,0xAA32},{0xAA35,0xAA36},{0xAA43,0xAA43},{0xAA4C,0xAA4C},{0xAA7C,0xAA7C},{0xAAB0,0xAAB0},{0xAAB2,0xAAB4},{0xAAB7,0xAAB8},
  {0xAABE,0xAABF},{0xAAC1,0xAAC1},{0xAAEC,0xAAED},{0xAAF6,0xAAF6},{0xABE5,0xABE5},{0xABE8,0xABE8},{0xABED,0xABED},{0xD7B0,0xD7FF},{0xFB1E,0xFB1E},
  {0xFE00,0xFE0F},{0xFE20,0xFE2F},{0xFEFF,0xFEFF},{0xFFF9,0xFFFB},{0x101FD,0x101FD},{0x102E0,0x102E0},{0x10376,0x1037A},{0x10A01,0x10A03},{0x10A05,0x10A06},
  {0x10A0C,0x10A0F},{0x10A38,0x10A3A},{0x10A3F,0x10A3F},{0x10AE5,0x10AE6},{0x10D24,0x10D27},{0x10D69,0x10D6D},{0x10EAB,0x10EAC},{0x10EFC,0x10EFF},
  {0x10F46,0x10F50},{0x10F82,0x10F85},{0x11001,0x11001},{0x11038,0x11046},{0x11070,0x11070},{0x11073,0x11074},{0x1107F,0x11081},{0x110B3,0x110B6},
  {0x110B9,0x110BA},{0x110BD,0x110BD},{0x110C2,0x110C2},{0x110CD,0x110CD},{0x11100,0x11102},{0x11127,0x1112B},{0x1112D,0x11134},{0x11173,0x11173},
  {0x11180,0x11181},{0x111B6,0x111BE},{0x111C9,0x111CC},{0x111CF,0x111CF},{0x1122F,0x11231},{0x11234,0x11234},{0x11236,0x11237},{0x1123E,0x1123E},
  {0x11241,0x11241},{0x112DF,0x112DF},{0x112E3,0x112EA},{0x11300,0x11301},{0x1133B,0x1133C},{0x11340,0x11340},{0x11366,0x1136C},{0x11370,0x11374},
  {0x113BB,0x113C0},{0x113CE,0x113CE},{0x113D0,0x113D0},{0x113D2,0x113D2},{0x113E1,0x113E2},{0x11438,0x1143F},{0x11442,0x11444},{0x11446,0x11446},
  {0x1145E,0x1145E},{0x114B3,0x114B8},{0x114BA,0x114BA},{0x114BF,0x114C0},{0x114C2,0x114C3},{0x115B2,0x115B5},{0x115BC,0x115BD},{0x115BF,0x115C0},
  {0x115DC,0x115DD},{0x11633,0x1163A},{0x1163D,0x1163D},{0x1163F,0x11640},{0x116AB,0x116AB},{0x116AD,0x116AD},{0x116B0,0x116B5},{0x116B7,0x116B7},
  {0x1171D,0x1171D},{0x1171F,0x1171F},{0x11722,0x11725},{0x11727,0x1172B},{0x1182F,0x11837},{0x11839,0x1183A},{0x1193B,0x1193C},{0x1193E,0x1193E},
  {0x11943,0x11943},{0x119D4,0x119D7},{0x119DA,0x119DB},{0x119E0,0x119E0},{0x11A01,0x11A0A},{0x11A33,0x11A38},{0x11A3B,0x11A3E},{0x11A47,0x11A47},
  {0x11A51,0x11A56},{0x11A59,0x11A5B},{0x11A8A,0x11A96},{0x11A98,0x11A99},{0x11C30,0x11C36},{0x11C38,0x11C3D},{0x11C3F,0x11C3F},{0x11C92,0x11CA7},
  {0x11CAA,0x11CB0},{0x11CB2,0x11CB3},{0x11CB5,0x11CB6},{0x11D31,0x11D36},{0x11D3A,0x11D3A},{0x11D3C,0x11D3D},{0x11D3F,0x11D45},{0x11D47,0x11D47},
  {0x11D90,0x11D91},{0x11D95,0x11D95},{0x11D97,0x11D97},{0x11EF3,0x11EF4},{0x11F00,0x11F01},{0x11F36,0x11F3A},{0x11F40,0x11F40},{0x11F42,0x11F42},
  {0x11F5A,0x11F5A},{0x13430,0x13440},{0x13447,0x13455},{0x1611E,0x16129},{0x1612D,0x1612F},{0x16AF0,0x16AF4},{0x16B30,0x16B36},{0x16F4F,0x16F4F},
  {0x16F8F,0x16F92},{0x16FE4,0x16FE4},{0x1BC9D,0x1BC9E},{0x1BCA0,0x1BCA3},{0x1CF00,0x1CF2D},{0x1CF30,0x1CF46},{0x1D167,0x1D169},{0x1D173,0x1D182},
  {0x1D185,0x1D18B},{0x1D1AA,0x1D1AD},{0x1D242,0x1D244},{0x1DA00,0x1DA36},{0x1DA3B,0x1DA6C},{0x1DA75,0x1DA75},{0x1DA84,0x1DA84},{0x1DA9B,0x1DA9F},
  {0x1DAA1,0x1DAAF},{0x1E000,0x1E006},{0x1E008,0x1E018},{0x1E01B,0x1E021},{0x1E023,0x1E024},{0x1E026,0x1E02A},{0x1E08F,0x1E08F},{0x1E130,0x1E136},
  {0x1E2AE,0x1E2AE},{0x1E2EC,0x1E2EF},{0x1E4EC,0x1E4EF},{0x1E5EE,0x1E5EF},{0x1E8D0,0x1E8D6},{0x1E944,0x1E94A},{0xE0001,0xE0001},{0xE0020,0xE007F},
  {0xE0100,0xE01EF}};
static const char32_t larghe[][2]={{0x1100,0x115F},{0x231A,0x231B},{0x2329,0x232A},{0x23E9,0x23EC},{0x23F0,0x23F0},{0x23F3,0x23F3},{0x25FD,0x25FE},
  {0x2614,0x2615},{0x2630,0x2637},{0x2648,0x2653},{0x267F,0x267F},{0x268A,0x268F},{0x2693,0x2693},{0x26A1,0x26A1},{0x26AA,0x26AB},{0x26BD,0x26BE},
  {0x26C4,0x26C5},{0x26CE,0x26CE},{0x26D4,0x26D4},{0x26EA,0x26EA},{0x26F2,0x26F3},{0x26F5,0x26F5},{0x26FA,0x26FA},{0x26FD,0x26FD},{0x2705,0x2705},
  {0x270A,0x270B},{0x2728,0x2728},{0x274C,0x274C},{0x274E,0x274E},{0x2753,0x2755},{0x2757,0x2757},{0x2795,0x2797},{0x27B0,0x27B0},{0x27BF,0x27BF},
  {0x2B1B,0x2B1C},{0x2B50,0x2B50},{0x2B55,0x2B55},{0x2E80,0x2E99},{0x2E9B,0x2EF3},{0x2F00,0x2FD5},{0x2FF0,0x3029},{0x302E,0x303E},{0x3041,0x3096},
  {0x309B,0x30FF},{0x3105,0x312F},{0x3131,0x318E},{0x3190,0x31E5},{0x31EF,0x321E},{0x3220,0x3247},{0x3250,0xA48C},{0xA490,0xA4C6},{0xA960,0xA97C},
  {0xAC00,0xD7A3},{0xF900,0xFAFF},{0xFE10,0xFE19},{0xFE30,0xFE52},{0xFE54,0xFE66},{0xFE68,0xFE6B},{0xFF01,0xFF60},{0xFFE0,0xFFE6},{0x16FE0,0x16FE3},
  {0x16FF0,0x16FF1},{0x17000,0x187F7},{0x18800,0x18CD5},{0x18CFF,0x18D08},{0x1AFF0,0x1AFF3},{0x1AFF5,0x1AFFB},{0x1AFFD,0x1AFFE},{0x1B000,0x1B122},
  {0x1B132,0x1B132},{0x1B150,0x1B152},{0x1B155,0x1B155},{0x1B164,0x1B167},{0x1B170,0x1B2FB},{0x1D300,0x1D356},{0x1D360,0x1D376},{0x1F004,0x1F004},
  {0x1F0CF,0x1F0CF},{0x1F18E,0x1F18E},{0x1F191,0x1F19A},{0x1F200,0x1F202},{0x1F210,0x1F23B},{0x1F240,0x1F248},{0x1F250,0x1F251},{0x1F260,0x1F265},
  {0x1F300,0x1F320},{0x1F32D,0x1F335},{0x1F337,0x1F37C},{0x1F37E,0x1F393},{0x1F3A0,0x1F3CA},{0x1F3CF,0x1F3D3},{0x1F3E0,0x1F3F0},{0x1F3F4,0x1F3F4},
  {0x1F3F8,0x1F43E},{0x1F440,0x1F440},{0x1F442,0x1F4FC},{0x1F4FF,0x1F53D},{0x1F54B,0x1F54E},{0x1F550,0x1F567},{0x1F57A,0x1F57A},{0x1F595,0x1F596},
  {0x1F5A4,0x1F5A4},{0x1F5FB,0x1F64F},{0x1F680,0x1F6C5},{0x1F6CC,0x1F6CC},{0x1F6D0,0x1F6D2},{0x1F6D5,0x1F6D7},{0x1F6DC,0x1F6DF},{0x1F6EB,0x1F6EC},
  {0x1F6F4,0x1F6FC},{0x1F7E0,0x1F7EB},{0x1F7F0,0x1F7F0},{0x1F90C,0x1F93A},{0x1F93C,0x1F945},{0x1F947,0x1F9FF},{0x1FA70,0x1FA7C},{0x1FA80,0x1FA89},
  {0x1FA8F,0x1FAC6},{0x1FACE,0x1FADC},{0x1FADF,0x1FAE9},{0x1FAF0,0x1FAF8},{0x20000,0x2FFFD},{0x30000,0x3FFFD}};

template<size_t N> static bool sta(const char32_t (&t)[N][2],char32_t c){
  if (c<t[0][0]) return false;
  size_t a=0,b=N;
  while (b-a>1) {size_t m=(a+b)/2;if (t[m][0]<=c) a=m;else b=m;}
  return c<=t[a][1];
}
// un carattere di controllo, o che cambia il verso della riga: si mostra come ?
static bool controllo(char32_t c){
  return c<0x20 || (c>=0x7F && c<0xA0) || c==0x2028 || c==0x2029 || (c>=0x202A && c<=0x202E) || (c>=0x2066 && c<=0x2069);
}
static int colonne(char32_t c){
  if (c<0x300 || controllo(c)) return 1;
  return sta(strette,c)?0:sta(larghe,c)?2:1;
}
// il carattere in t[i] e quanti byte occupa; un byte non UTF-8 vale un carattere di controllo
static int carattere(const string& t,size_t i,char32_t& c){
  unsigned char b=t[i];
  if (b<0x80) {c=b;return 1;}
  int l=cpl2::testo::utf8Carattere(t,i,c);
  if (l>0) return l;
  c=0;
  return 1;
}
int64_t larghezza(const string& t){
  int64_t n=0;
  for (size_t i=0;i<t.size();) {
	char32_t c;
	int l=cpl2::testo::utf8Carattere(t,i,c);
	if (l<=0) return -1;
	n+=colonne(c);
	i+=l;
  }
  return n;
}
string porta(const string& t,int64_t n,const string& riempi){
  int64_t w=0;
  size_t i=0;
  while (i<t.size()) {
	char32_t c;
	int l=carattere(t,i,c);
	int k=colonne(c);
	if (w+k>n || (n==0 && k==0)) break;                    // un segno che si combina resta con il carattere di prima
	w+=k;
	i+=l;
  }
  string r(t,0,i);
  r.reserve(i+(n-w)*riempi.size());
  for (;w<n;w++) r+=riempi;
  return r;
}

// ---------------------------------------------------------------------------------------------- lo schermo
static std::map<char32_t,uint32_t> theStili;               // gli attributi di una cella: 5 bit per colore (0 normale), poi 3 bit
static const char* const COLORI[8]={"black","red","green","yellow","blue","magenta","cyan","white"};
int colore(const string& nome){
  int base=nome.compare(0,7,"bright-")==0?8:0;
  for (int j=0;j<8;j++) if (nome.compare(base?7:0,string::npos,COLORI[j])==0) return base+j;
  return -1;
}
void definisci(char32_t nome,const stile& s){
  const char* n=getenv("NO_COLOR");
  bool senza=n!=nullptr && *n!='\0';
  theStili[nome]=(senza?0:(s.fore+1)|(s.back+1)<<5)|(s.grassetto?1<<10:0)|(s.sottolineato?1<<11:0)|(s.inverso?1<<12:0);
}
// una colonna dello schermo. testo vuoto: la seconda meta' di un carattere largo
struct cella {
  string testo=" ";
  uint32_t attr=0;
  bool operator==(const cella& c) const {return attr==c.attr && testo==c.testo;}
};
static vector<cella> theSchermate[2];                      // quella che si vede e quella nuova
static int theColonne=0, theRighe=0, theCursore=-1;        // theCursore: riga*colonne+colonna, -1 nascosto

static void attributi(string& o,uint32_t a){
  o+="\x1b[0";
  if (a&1<<10) o+=";1";
  if (a&1<<11) o+=";4";
  if (a&1<<12) o+=";7";
  int f=(a&31)-1,b=(a>>5&31)-1;
  if (f>=0) o+=";"+std::to_string(f<8?30+f:82+f);
  if (b>=0) o+=";"+std::to_string(b<8?40+b:92+b);
  o+="m";
}
static void vai(string& o,int r,int c){o+="\x1b["+std::to_string(r+1)+";"+std::to_string(c+1)+"H";}

bool disegna(const vector<string>& righe,const vector<string>& stili,int64_t riga,int64_t colonna,string& ignoto){
  int nc,nr;
  if (!dimensioni(nc,nr)) {nc=80;nr=24;}
  vector<cella>& nuova=theSchermate[1];
  nuova.assign((size_t)nc*nr,cella());
  for (int r=0;r<nr && r<(int)std::min<size_t>(righe.size(),1<<20);r++) {
	const string& t=righe[r];
	static const string vuoto;
	const string& s=r<(int)stili.size()?stili[r]:vuoto;
	cella* v=&nuova[(size_t)r*nc];
	int c=0;
	size_t j=0;
	uint32_t attr=0;
	char32_t ultimo=U' ';                                  // lo stile di prima: di solito e' lo stesso
	for (size_t i=0;i<t.size();) {
	  char32_t cp,st=U' ';
	  int l=carattere(t,i,cp);
	  size_t j0=j;
	  if (j<s.size()) j+=carattere(s,j,st);
	  int w=colonne(cp);
	  if (w>0 && c+w>nc) break;
	  if (st!=ultimo) {
		if (st==U' ') attr=0;
		else {
		  auto f=theStili.find(st);
		  if (f==theStili.end()) {ignoto=s.substr(j0,j-j0);return false;}
		  attr=f->second;
		}
		ultimo=st;
	  }
	  if (w==0) {                                          // si aggiunge al carattere di prima; al piu' qualcuno
		int p=c>0 && v[c-1].testo.empty()?c-2:c-1;
		if (p>=0 && v[p].testo.size()<32) v[p].testo.append(t,i,l);
	  } else {
		if (controllo(cp)) v[c].testo="?"; else v[c].testo.assign(t,i,l);
		v[c].attr=attr;
		if (w==2) {v[c+1].testo.clear();v[c+1].attr=attr;}
		c+=w;
	  }
	  i+=l;
	}
  }
  vector<cella>& vecchia=theSchermate[0];
  string o;
  bool tutto=theRifare || nc!=theColonne || nr!=theRighe;
  if (tutto) {
	theRifare=0;                                           // prima di scrivere: un Ctrl-Z da qui in poi conta
	vecchia.assign(nuova.size(),cella());
	o="\x1b[0m\x1b[2J";
  }
  uint32_t attr=0;
  for (int r=0;r<nr;r++) {
	const cella* n=&nuova[(size_t)r*nc];
	const cella* v=&vecchia[(size_t)r*nc];
	int fine=nc;                                           // da qui in poi la riga nuova e' vuota
	static const cella spazio;
	while (fine>0 && n[fine-1]==spazio) fine--;
	int qui=-1;                                            // dov'e' il cursore in questa riga, -1 se non si sa
	for (int c=0;c<nc;c++) {
	  if (n[c]==v[c]) continue;                            // la seconda meta' di un carattere largo cambia sempre con la prima
	  if (qui!=c) vai(o,r,c);
	  if (n[c].attr!=attr) attributi(o,attr=n[c].attr);
	  if (c>=fine && nc-c>4) {o+="\x1b[K";break;}
	  o+=n[c].testo;
	  bool largo=c+1<nc && n[c+1].testo.empty();
	  // su questi i terminali non vanno d'accordo: la posizione si riscrive
	  qui=largo || n[c].testo.size()>3 || (n[c].testo.size()>1 && (unsigned char)n[c].testo[0]>=0xCC)?-1:c+1;
	  if (largo) c++;
	}
  }
  int cursore=riga>=0 && colonna>=0 && riga<nr && colonna<nc?(int)(riga*nc+colonna):-1;
  theColonne=nc;
  theRighe=nr;
  std::swap(theSchermate[0],theSchermate[1]);
  if (o.empty() && !tutto && cursore==theCursore) return true;
  // ?2026: chi lo conosce mostra tutto insieme. Il cursore si nasconde mentre si scrive
  string p="\x1b[?2026h";
  if (!o.empty() && theCursore>=0) p+="\x1b[?25l";
  p+=o;
  if (attr) p+="\x1b[0m";
  if (cursore>=0) {vai(p,(int)riga,(int)colonna);p+="\x1b[?25h";}
  else if (o.empty()) p+="\x1b[?25l";
  p+="\x1b[?2026l";
  theCursore=cursore;
  scriviTutto(p.data(),p.size());                          // un terminale sparito lo dice tasto
  return true;
}

// ---------------------------------------------------------------------------------------------- i tasti
static string theCoda;                                     // byte arrivati e non ancora letti
static std::chrono::steady_clock::time_point theArrivo;    // dell'ultimo byte

enum {SHIFT=1, ALT=2, CTRL=4};
static string conModi(int m,const string& nome){
  return string(m&CTRL?"ctrl-":"")+(m&ALT?"alt-":"")+(m&SHIFT?"shift-":"")+nome;
}
// il tasto di un solo carattere: un byte di controllo o il carattere UTF-8 in theCoda[i]. l=0: mancano byte
static string tastoSemplice(size_t i,int modi,int& l){
  unsigned char b=theCoda[i];
  l=1;
  switch (b) {
	case 0: return conModi(modi|CTRL,"space");
	case 9: return conModi(modi,"tab");
	case 13: return conModi(modi,"enter");
	case 27: return conModi(modi,"esc");
	case 127: return conModi(modi,"backspace");
	case 8: if (cancellaEHt()) return conModi(modi,"backspace"); break;
  }
  if (b<27) return conModi(modi|CTRL,string(1,(char)('a'+b-1)));
  if (b<32) return conModi(modi|CTRL,string(1,(char)(b+64)));
  if (b<128) return conModi(modi,b==32 && modi?"space":string(1,(char)b));
  int n=b>=0xF0?4:b>=0xE0?3:b>=0xC2?2:1;
  if (i+n>theCoda.size()) {l=0;return "";}
  char32_t cp;
  int k=cpl2::testo::utf8Carattere(theCoda,i,cp);
  if (k<=0) return "";                                     // un byte che non e' UTF-8: si scarta
  l=k;
  return controllo(cp)?"":conModi(modi,theCoda.substr(i,k));
}
static const char* conNumero(int n){
  static const char* const F[]={"f1","f2","f3","f4","f5","","f6","f7","f8","f9","f10","","f11","f12"};
  if (n>=11 && n<=24) return F[n-11];
  switch (n) {
	case 1: case 7: return "home";
	case 2: return "insert";
	case 3: return "delete";
	case 4: case 8: return "end";
	case 5: return "pageup";
	case 6: return "pagedown";
  }
  return "";
}
static const char* conLettera(char c){
  switch (c) {
	case 'A': return "up";
	case 'B': return "down";
	case 'C': return "right";
	case 'D': return "left";
	case 'H': return "home";
	case 'F': return "end";
	case 'P': return "f1";
	case 'Q': return "f2";
	case 'R': return "f3";
	case 'S': return "f4";
	case 'M': return "enter";
  }
  return "";
}
static string conMouse(int b,int x,int y,bool lascia){
  if (!theMouse || x<1 || y<1 || b>=128) return "";
  const char* n;
  int k=b&3;
  if (b&64) n=lascia || k>1?"":k?"wheel-down":"wheel-up";
  else if (lascia) n="release";
  else if (b&32) n=k==3?"":"drag";
  else n=k==0?"click":k==1?"middle-click":k==2?"right-click":"";
  if (*n=='\0') return "";
  mouseRiga=y-1;
  mouseColonna=x-1;
  return conModi((b&4?SHIFT:0)|(b&8?ALT:0)|(b&16?CTRL:0),n);
}
// una sequenza ESC [ ... in theCoda da i (l'ESC). l come in tastoSemplice; "" se non si conosce
static string sequenza(size_t i,int modi,int& l){
  size_t j=i+2;
  if (j<theCoda.size() && theCoda[j]=='[') {               // la console di Linux: ESC [ [ A
	if (j+1>=theCoda.size()) {l=0;return "";}
	l=4;
	char c=theCoda[j+1];
	return c>='A' && c<='E'?conModi(modi,string("f")+(char)('1'+c-'A')):"";
  }
  while (j<theCoda.size() && theCoda[j]>=0x20 && theCoda[j]<0x40) j++;
  if (j>=theCoda.size()) {l=0;return "";}
  unsigned char c=theCoda[j];
  if (c<0x40 || c>=0x7F) {l=(int)(j-i);return "";}         // interrotta da un altro byte, che resta
  l=(int)(j-i)+1;
  size_t a=i+2;
  bool topo=theCoda[a]=='<';
  if (topo) a++;
  int v[3]={0,0,0},n=0;
  for (;a<j;a++) {
	if (theCoda[a]>='0' && theCoda[a]<='9') {if (n<3) v[n]=std::min(v[n]*10+theCoda[a]-'0',1000000);}
	else if (theCoda[a]==';') n++;
	else return "";
  }
  if (topo) return n==2 && (c=='M' || c=='m')?conMouse(v[0],v[1],v[2],c=='m'):"";
  auto conBit=[&](int m){m=std::max(m-1,0);return modi|(m&1?SHIFT:0)|(m&(2|8)?ALT:0)|(m&4?CTRL:0);};
  if (c=='Z') return conModi(conBit(v[1])|SHIFT,"tab");
  int codice=c=='u'?v[0]:c=='~' && v[0]==27 && n==2?v[2]:0;
  if (codice) {                                            // un tasto con i modificatori scritti a parte
	int m=conBit(v[1]);
	switch (codice) {
	  case 9: return conModi(m,"tab");
	  case 13: return conModi(m,"enter");
	  case 27: return conModi(m,"esc");
	  case 8: case 127: return conModi(m,"backspace");
	  case 32: return m&(CTRL|ALT)?conModi(m,"space"):" ";
	}
	if (codice<32 || codice>0x10FFFF || (codice>=0xD800 && codice<0xE000) || controllo(codice)) return "";
	string t=cpl2::testo::utf8Codifica(codice);
	return conModi(m&(CTRL|ALT)?m:0,t);
  }
  const char* nome=c=='~'?conNumero(v[0]):conLettera(c);
  if (c=='M' || *nome=='\0') return "";
  return conModi(conBit(v[1]),nome);
}
// il primo tasto di theCoda. true: letto, e tolto; nome vuoto se era da scartare. false: servono altri byte
static bool decodifica(string& nome,bool scaduta){
  int l=1;
  if (theCoda[0]!=27) {
	nome=tastoSemplice(0,0,l);
	if (l==0) {if (!scaduta) return false;l=(int)theCoda.size();nome.clear();}
	theCoda.erase(0,l);
	return true;
  }
  size_t i=0;
  int modi=0;
  if (theCoda.size()>2 && theCoda[1]==27 && (theCoda[2]=='[' || theCoda[2]=='O')) {i=1;modi=ALT;}
  if (theCoda.size()<i+2) {
	if (!scaduta) return false;
	nome="esc";
  } else {
	char c=theCoda[i+1];
	if (c==27) {
	  if (theCoda.size()==2 && !scaduta) return false;
	  nome="esc";                                          // premuto due volte
	} else if ((c=='[' || c=='O') && theCoda.size()==i+2) {
	  if (!scaduta) return false;
	  nome=conModi(modi|ALT,string(1,c));
	  l=(int)i+2;
	} else if (c=='[') {
	  nome=sequenza(i,modi,l);
	  if (l==0) {if (!scaduta) return false;l=(int)theCoda.size();nome.clear();}
	  else l+=(int)i;
	} else if (c=='O') {
	  size_t j=i+2;
	  int m=modi;
	  if (theCoda[j]>='1' && theCoda[j]<='8') {            // ESC O 5 P
		int k=theCoda[j]-'1';
		m|=(k&1?SHIFT:0)|(k&2?ALT:0)|(k&4?CTRL:0);
		j++;
	  }
	  if (j>=theCoda.size()) {if (!scaduta) return false;l=(int)j;}
	  else {
		const char* n=conLettera(theCoda[j]);
		if (*n) nome=conModi(m,n);
		l=(int)j+1;
	  }
	} else {
	  nome=tastoSemplice(i+1,ALT,l);
	  if (l==0) {if (!scaduta) return false;l=(int)theCoda.size();nome.clear();}
	  else l+=(int)i+1;
	}
  }
  theCoda.erase(0,l);
  return true;
}

// quanto si aspetta il seguito di theCoda: un esc da solo si riconosce perche' non segue altro, una sequenza a meta' di piu'
static int64_t attesaCoda(){return theCoda.size()<=2 && theCoda[0]==27?50:500;}
esito tasto(int64_t timeout,string& nome){
  using namespace std::chrono;
  auto adesso=steady_clock::now();
  const int64_t massimo=(int64_t)1<<40;
  auto fine=adesso+milliseconds(std::min(timeout,massimo));
  while (true) {
	if (theRidimensionato) {theRidimensionato=0;nome="resize";return FATTO;}
	int64_t manca=-1;
	if (!theCoda.empty()) {
	  int64_t attesa=attesaCoda();
	  int64_t passati=duration_cast<milliseconds>(adesso-theArrivo).count();
	  nome.clear();
	  if (decodifica(nome,passati>=attesa)) {
		if (!nome.empty()) return FATTO;
		continue;
	  }
	  manca=attesa-passati;
	}
	if (timeout>=0) {
	  int64_t t=duration_cast<milliseconds>(fine-adesso+microseconds(999)).count();
	  if (t<0) t=0;
	  manca=manca<0?t:std::min(manca,t);
	}
	size_t prima=theCoda.size();
	esito e=leggi(manca,theCoda);
	adesso=steady_clock::now();
	if (theCoda.size()>prima) theArrivo=adesso;
	if (e==PERSO) return PERSO;
	if (e==SCADUTO && timeout>=0 && adesso>=fine) {
	  // l'esc arrivato prima della scadenza non si perde: resta per la prossima volta
	  if (theCoda.empty() || duration_cast<milliseconds>(adesso-theArrivo).count()<attesaCoda()) return SCADUTO;
	}
  }
}

// ---------------------------------------------------------------------------------------------- aprire e chiudere
bool aperto(){return theAperto!=0;}
bool apri(bool ctrlC,bool mouse){
  errore.clear();
  if (!apriSistema(ctrlC,mouse)) {
	chiudiSistema();
	return false;
  }
  theCoda.clear();
  theRidimensionato=0;
  theRifare=1;
  theCursore=-1;
  theMouse=mouse;
  theAperto=1;
  static bool registrata=false;
  if (!registrata) {registrata=true;atexit(chiudi);}       // un'uscita che non passa da main
  scriviTutto(APRE,sizeof(APRE)-1);
  if (mouse) scriviTutto(MOUSE,sizeof(MOUSE)-1);
  return true;
}
void chiudi(){
  if (!theAperto) return;
  ripristina();
  chiudiSistema();
}
void finisci(){
  chiudi();
  theStili.clear();
  mouseRiga=mouseColonna=-1;
  errore.clear();
}

}
