// jit.cpp: l'opzione --jit dell'interprete, cioe' la ricompilazione automatica dei sorgenti .cpl
// piu' recenti del loro .pcd prima di caricarli.
//
// Incluso da interpreter.cpp come cli.c, ma senza nessuna dipendenza dall'interprete: le funzioni
// decidono e lanciano il compilatore, i messaggi li scrive chi le chiama. Cosi' jit_test.cpp le
// verifica da sole, con file veri.
//
// Portabile fra Linux e Windows (MinGW-w64): si usa la libreria standard C++ per tutto quello che
// offre (std::filesystem per file, date e percorsi, argv[0] per trovare il compilatore,
// std::system per lanciarlo). I rami _WIN32 sono solo tre: il nome compiler.exe, la quotatura del
// comando per la shell e la lettura del codice d'uscita di std::system.

#ifndef CPL2_JIT_CPP
#define CPL2_JIT_CPP

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#ifndef _WIN32
#include <sys/wait.h>      // WIFEXITED/WEXITSTATUS: lo stato che std::system restituisce su POSIX
#endif

// l'esito della preparazione di un .pcd
enum class jitEsito {
  pronto,              // si carica il .pcd com'e' (aggiornato, oppure senza sorgente)
  compilato,           // il sorgente era piu' recente (o il .pcd mancava): ricompilato
  mancano,             // non c'e' ne' il .pcd ne' il .cpl
  senzaCompilatore,    // serviva una compilazione ma il compilatore non c'e'
  compilazioneFallita  // il compilatore e' uscito con un codice diverso da 0
};

// il percorso del p-code del programma principale con --jit: fib.cpl -> fib.pcd, fib -> fib.pcd,
// ogni altra estensione resta com'e'. L'estensione e' quella del nome di base (std::filesystem),
// quindi il punto di una directory (dir.d/fib) non conta, con / e anche con \ su Windows.
inline std::filesystem::path jitPercorsoProgramma(const std::string& arg){
  std::filesystem::path p(arg);
  if (!p.has_extension()) p+=".pcd";
  else if (p.extension()==".cpl") p.replace_extension(".pcd");
  return p;
}

// il sorgente di un p-code: lo stesso percorso con estensione .cpl
inline std::filesystem::path jitSorgente(const std::filesystem::path& pcd){
  std::filesystem::path cpl(pcd);
  cpl.replace_extension(".cpl");
  return cpl;
}

// il compilatore: l'eseguibile accanto all'interprete. La libreria standard non sa dove sta
// l'eseguibile corrente, quindi si usa il percorso con cui l'interprete e' stato lanciato
// (argv[0]); senza directory (interprete trovato nel PATH) si cerca nella directory corrente.
inline std::filesystem::path jitCompilatore(const char* argv0){
  std::error_code ec;
  std::filesystem::path dir;
  if (argv0!=nullptr && *argv0!='\0') {
    std::filesystem::path a(argv0);
    if (a.has_parent_path()) dir=std::filesystem::absolute(a,ec).lexically_normal().parent_path();
  }
  if (dir.empty()) dir=std::filesystem::current_path(ec);
#ifdef _WIN32
  return dir/"compiler.exe";
#else
  return dir/"compiler";
#endif
}

// un argomento della riga di comando protetto per la shell di std::system
inline std::string jitQuota(const std::string& s){
#ifdef _WIN32
  return "\""+s+"\"";                    // cmd.exe: un " non puo' stare in un nome di file Windows
#else
  std::string r="'";                     // sh: tutto letterale fra apici singoli, ' diventa '\''
  for (char c:s) {
	if (c=='\'') r+="'\\''";
	else r+=c;
  }
  return r+"'";
#endif
}

// lancia il compilatore su un sorgente e ne restituisce il codice d'uscita (-1 se non si e'
// potuto lanciare). stdout e stderr sono quelli dell'interprete: la diagnostica arriva all'utente.
inline int jitLancia(const std::filesystem::path& compilatore,const std::filesystem::path& sorgente){
  std::string cmd=jitQuota(compilatore.string())+" "+jitQuota(sorgente.string());
#ifdef _WIN32
  cmd="\""+cmd+"\"";                     // cmd.exe /c toglie la prima e l'ultima virgoletta della riga
#endif
  std::fflush(nullptr);                  // l'output gia' scritto esce prima di quello del compilatore
  int r=std::system(cmd.c_str());
  if (r==-1) return -1;
#ifdef _WIN32
  return r;                              // su Windows e' gia' il codice d'uscita
#else
  return WIFEXITED(r)?WEXITSTATUS(r):-1;
#endif
}

// la sessione interattiva (change repl): compila un pezzo con `compiler --repl < cpl > pcd`.
// Restituisce il codice d'uscita del compilatore (0 compilato, 1 errori gia' stampati, 2 pezzo
// incompleto), -2 se e' stato terminato da un segnale (POSIX) o -1 se non si e' potuto lanciare.
// Senza repl (fine dell'input) il compilatore stampa anche l'errore di un pezzo incompleto. La diagnostica va sullo stderr dell'interprete.
inline int jitCompilaPezzo(const std::filesystem::path& compilatore,const std::filesystem::path& cpl,
                           const std::filesystem::path& pcd,bool repl=true){
  std::string cmd=jitQuota(compilatore.string())+(repl?" --repl":"")+
                  " < "+jitQuota(cpl.string())+" > "+jitQuota(pcd.string());
#ifdef _WIN32
  cmd="\""+cmd+"\"";                     // cmd.exe /c toglie la prima e l'ultima virgoletta della riga
#endif
  std::fflush(nullptr);
  int r=std::system(cmd.c_str());
  if (r==-1) return -1;
#ifdef _WIN32
  return r;
#else
  if (WIFSIGNALED(r)) return -2;         // compilatore interrotto (Ctrl-C): il pezzo si scarta
  return WIFEXITED(r)?WEXITSTATUS(r):-1;
#endif
}

// la prima riga del p-code e' l'intestazione attesa? (change formato-call) Un file che non si legge
// non lo e'; lo '\r' finale si ignora
inline bool jitIntestazioneUguale(const std::filesystem::path& pcd,const std::string& intestazione){
  std::ifstream in(pcd,std::ios::binary);
  std::string riga;
  if (!in.good() || !std::getline(in,riga)) return false;
  if (!riga.empty() && riga.back()=='\r') riga.pop_back();
  return riga==intestazione;
}

// prepara un p-code: se il suo sorgente esiste ed e' strettamente piu' recente, o il p-code manca,
// o ha un'intestazione diversa da quella attesa (un'altra versione del p-code; vuota = nessun
// controllo), lo compila. Un p-code con un'estensione diversa da .pcd non ha sorgente. Non stampa
// niente: l'esito dice al chiamante che cosa scrivere.
inline jitEsito jitPrepara(const std::filesystem::path& pcd,const std::filesystem::path& compilatore,const std::string& intestazione=""){
  if (pcd.extension()!=".pcd") return jitEsito::pronto;
  std::filesystem::path cpl=jitSorgente(pcd);
  std::error_code ec;
  bool haCpl=std::filesystem::is_regular_file(cpl,ec);
  bool haPcd=std::filesystem::exists(pcd,ec);
  if (!haCpl) return haPcd?jitEsito::pronto:jitEsito::mancano;
  if (haPcd) {
	std::error_code e1,e2;
	auto tCpl=std::filesystem::last_write_time(cpl,e1);
	auto tPcd=std::filesystem::last_write_time(pcd,e2);
	if (!e1 && !e2 && !(tCpl>tPcd)                             // date uguali: non si ricompila
	    && (intestazione.empty() || jitIntestazioneUguale(pcd,intestazione))) return jitEsito::pronto;
  }
  if (!std::filesystem::is_regular_file(compilatore,ec)) return jitEsito::senzaCompilatore;
  return jitLancia(compilatore,cpl)==0?jitEsito::compilato:jitEsito::compilazioneFallita;
}

#endif
