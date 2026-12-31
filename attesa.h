// Le attese con piu' thread (change thread-a-turno e thread-insieme). Il GC ha bisogno che tutti siano fermi: chi aspetta qualcosa da fuori
// (un canale, un programma, un socket, un tasto, il tempo) si mette fra i fermi (lascia) e torna fra chi lavora prima di uscire (riprendi). Fino
// ad allora non tocca niente di condiviso: solo i descrittori che ha gia' in mano. Finche' il programma non lancia thread
// lascia vale nullptr e le attese sono quelle di sempre. Lo usano sistema.cpp, rete.cpp, terminale.cpp e l'interprete
#ifndef ATTESA_H
#define ATTESA_H
#include <algorithm>
#include <cerrno>
#include <cstdint>
#ifdef _WIN32
// windows.h definisce troppi nomi (byte, min, ERROR...) e questo file sta anche nell'unita' dell'interprete: come in libreria.cpp
extern "C" {
__declspec(dllimport) unsigned long __stdcall GetLastError(void);
__declspec(dllimport) void __stdcall SetLastError(unsigned long);
__declspec(dllimport) void __stdcall Sleep(unsigned long);
__declspec(dllimport) int __stdcall WSAGetLastError(void);
__declspec(dllimport) void __stdcall WSASetLastError(int);
}
#else
#include <poll.h>
#include <signal.h>
#endif

namespace attesa {

inline void (*lascia)()=nullptr;
inline void (*riprendi)()=nullptr;         // puo' lanciare: il programma si sta fermando
inline bool (*fermo)()=nullptr;            // il programma si sta fermando: smettere di aspettare
inline bool attiva(){return lascia!=nullptr;}
const int FETTA=100;                       // ogni quanti millisecondi chi aspetta guarda fermo

// f gira senza il turno
template<class F> void fuori(F f){
  if (!attiva()) {f();return;}
  lascia();
  f();
#ifdef _WIN32
  unsigned long e=GetLastError();
  int w=WSAGetLastError();
  riprendi();
  WSASetLastError(w);
  SetLastError(e);
#else
  int e=errno;
  riprendi();
  errno=e;
#endif
}
// a fette: f(ms) aspetta al massimo ms e da' 0 se non e' successo niente. ms<0: senza limite
template<class F> int aFette(int64_t ms,F f){
  if (!attiva()) return f((int)std::min<int64_t>(ms,1<<30));
  int r=f(0);
  if (r!=0 || ms==0) return r;
  fuori([&]{
	int64_t resta=ms;
	do {
	  int m=ms<0?FETTA:(int)std::min<int64_t>(resta,FETTA);
	  r=f(m);
	  resta-=m;
	} while (r==0 && !fermo() && (ms<0 || resta>0));
  });
  return r;
}
inline void dormi(int64_t ms){
  if (ms<=0) return;
#ifdef _WIN32
  aFette(ms,[](int m){if (m>0) Sleep((unsigned long)m);return 0;});
#else
  aFette(ms,[](int m){if (m>0) ::poll(nullptr,0,m);return 0;});
#endif
}
#ifndef _WIN32
inline int aspetta(struct pollfd* p,nfds_t n,int64_t ms){return aFette(ms<0?-1:ms,[&](int m){return ::poll(p,n,m);});}
inline sigset_t maschera;                  // i segnali del principale: i programmi lanciati da un thread hanno questi
#endif

}
#endif
