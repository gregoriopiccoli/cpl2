// jit_test.cpp: verifica standalone di jit.cpp (come cli_test.c per cli.c), fuori dal Makefile.
//
//   Linux:   c++ -std=c++17 -g -O2 jit_test.cpp -o jit_test && ./jit_test ./compiler
//   Windows: g++ -std=c++17 -g -O2 jit_test.cpp -o jit_test.exe && jit_test.exe compiler.exe
//
// L'argomento e' il compilatore vero (default ./compiler, compiler.exe su Windows): i casi di
// compilazione riuscita e fallita lo lanciano davvero, su sorgenti scritti in una directory
// temporanea con uno spazio nel nome. Le date si impostano con std::filesystem, quindi il test
// non dipende dall'orologio ne' da script di shell.

#include "jit.cpp"
#include "pcodes.h"                                   // PCODE_VERSIONE: l'intestazione attesa
#include <chrono>
#include <fstream>
#include <iostream>

namespace fs=std::filesystem;

static int falliti=0,eseguiti=0;

static void verifica(bool ok,const std::string& nome){
  eseguiti++;
  if (!ok) {falliti++; std::cerr << "FALLITO " << nome << std::endl;}
  else std::cerr << "ok " << nome << std::endl;
}

static void scrivi(const fs::path& p,const std::string& testo){
  std::ofstream f(p,std::ios::binary);
  f << testo;
}

// imposta la data di modifica di p a "adesso + secondi"
static void data(const fs::path& p,int secondi){
  fs::last_write_time(p,fs::file_time_type::clock::now()+std::chrono::seconds(secondi));
}

static const char* nomeEsito(jitEsito e){
  switch(e){
	case jitEsito::pronto: return "pronto";
	case jitEsito::compilato: return "compilato";
	case jitEsito::mancano: return "mancano";
	case jitEsito::senzaCompilatore: return "senzaCompilatore";
	case jitEsito::compilazioneFallita: return "compilazioneFallita";
  }
  return "?";
}

static void esito(jitEsito ottenuto,jitEsito atteso,const std::string& nome){
  if (ottenuto!=atteso)
	std::cerr << "  atteso " << nomeEsito(atteso) << ", ottenuto " << nomeEsito(ottenuto) << std::endl;
  verifica(ottenuto==atteso,nome);
}

int main(int argc,char** argv){
#ifdef _WIN32
  fs::path compilatore=argc>1?argv[1]:"compiler.exe";
#else
  fs::path compilatore=argc>1?argv[1]:"./compiler";
#endif
  compilatore=fs::absolute(compilatore);
  if (!fs::is_regular_file(compilatore)) {
	std::cerr << "compilatore non trovato: " << compilatore.string() << std::endl;
	return 2;
  }

  // --- jitPercorsoProgramma: i nomi del programma principale
  verifica(jitPercorsoProgramma("fib")==fs::path("fib.pcd"),"fib -> fib.pcd");
  verifica(jitPercorsoProgramma("fib.pcd")==fs::path("fib.pcd"),"fib.pcd invariato");
  verifica(jitPercorsoProgramma("fib.cpl")==fs::path("fib.pcd"),"fib.cpl -> fib.pcd");
  verifica(jitPercorsoProgramma("fib.txt")==fs::path("fib.txt"),"fib.txt invariato");
  verifica(jitPercorsoProgramma("dir.d/fib")==fs::path("dir.d/fib.pcd"),"dir.d/fib -> dir.d/fib.pcd");
  verifica(jitPercorsoProgramma("./x")==fs::path("./x.pcd"),"./x -> ./x.pcd");
  verifica(jitSorgente("a/b.pcd")==fs::path("a/b.cpl"),"sorgente di a/b.pcd");

  // --- jitCompilatore: accanto all'interprete, o nella directory corrente
#ifdef _WIN32
  const char* nomeComp="compiler.exe";
#else
  const char* nomeComp="compiler";
#endif
  verifica(jitCompilatore("bin/interpreter")==fs::absolute("bin")/nomeComp,"compilatore accanto a bin/interpreter");
  verifica(jitCompilatore("interpreter")==fs::current_path()/nomeComp,"compilatore nella directory corrente");

  // --- jitPrepara su file veri, in una directory con uno spazio nel nome
  fs::path dir=fs::temp_directory_path()/"cpl2 jit_test";
  fs::remove_all(dir);
  fs::create_directories(dir);
  fs::path pcd=dir/"fib.pcd", cpl=dir/"fib.cpl";

  // mancano entrambi
  esito(jitPrepara(pcd,compilatore),jitEsito::mancano,"ne' pcd ne' cpl");

  // solo il .pcd (nessun sorgente): si carica com'e'
  scrivi(pcd,"qualunque");
  esito(jitPrepara(pcd,compilatore),jitEsito::pronto,"solo pcd");
  fs::remove(pcd);

  // solo il .cpl: si compila e il .pcd compare
  scrivi(cpl,"? 1\n");
  esito(jitPrepara(pcd,compilatore),jitEsito::compilato,"solo cpl (percorso con spazio)");
  verifica(fs::exists(pcd),"il pcd e' stato scritto");

  // pcd piu' recente: nessuna compilazione (il contenuto del pcd non cambia)
  scrivi(pcd,"segnaposto");
  data(cpl,-100);
  data(pcd,-50);
  esito(jitPrepara(pcd,compilatore),jitEsito::pronto,"pcd piu' recente");
  {std::ifstream f(pcd); std::string s; std::getline(f,s); verifica(s=="segnaposto","pcd non toccato");}

  // date uguali: nessuna compilazione
  auto t=fs::last_write_time(cpl);
  fs::last_write_time(pcd,t);
  esito(jitPrepara(pcd,compilatore),jitEsito::pronto,"date uguali");

  // cpl piu' recente: si ricompila
  data(pcd,-100);
  data(cpl,-50);
  esito(jitPrepara(pcd,compilatore),jitEsito::compilato,"cpl piu' recente");
  {std::ifstream f(pcd); std::string s; std::getline(f,s); verifica(s=="#cpl2" PCODE_VERSIONE,"pcd ricompilato");}

  // compilatore assente
  data(cpl,10);
  esito(jitPrepara(pcd,dir/"nessun_compilatore"),jitEsito::senzaCompilatore,"compilatore assente");

  // compilazione fallita: errore di sintassi
  scrivi(cpl,"var int\n");
  data(cpl,20);
  esito(jitPrepara(pcd,compilatore),jitEsito::compilazioneFallita,"errore di sintassi");

  // un'altra estensione non ha sorgente
  esito(jitPrepara(dir/"fib.txt",compilatore),jitEsito::pronto,"estensione diversa da .pcd");

  fs::remove_all(dir);
  std::cerr << "jit_test: eseguiti " << eseguiti << ", falliti " << falliti << std::endl;
  return falliti==0?0:1;
}
