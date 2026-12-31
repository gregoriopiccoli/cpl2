// Le chiamate al sistema operativo dei moduli nativi os e file (change modulo-os): file, cartelle, nomi, date, programmi
// lanciati e canali verso di loro. Lavora solo su nomi e byte: non conosce l'interprete, i suoi oggetti ne' il GC.
// Compilato a parte (sistema.cpp): qui non entra nessuna intestazione di sistema
#ifndef SISTEMA_H
#define SISTEMA_H
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace sistema {

// perche' l'ultima operazione non e' riuscita, "" se e' riuscita (os.Error)
extern thread_local std::string errore;
// non riuscita perche' il processo ha troppi file aperti: chi chiama puo' far girare il GC e riprovare
extern thread_local bool troppiAperti;

// fopen, ma il file non passa ai programmi lanciati. modo: "rb", "wb", ...
FILE* apri(const std::string& nome,const char* modo);
// n somiglia al filtro f, con * e ? (? e' un carattere UTF-8, non un byte)
bool somiglia(const char* n,const char* f);

// --- file
bool esiste(const std::string& n);                       // file o cartella
bool cartella(const std::string& n);
bool collegamento(const std::string& n);     // un collegamento simbolico, anche se quello che indica non c'e'
int solaLettura(const std::string& n);                   // 1 si', 0 no, -1 non c'e'
bool mettiSolaLettura(const std::string& n,bool si);
bool cancella(const std::string& n);                     // non una cartella
bool rinomina(const std::string& da,const std::string& a);
bool copia(const std::string& da,const std::string& a);  // un file che c'era resta com'era se non riesce
bool sposta(const std::string& da,const std::string& a);
bool tocca(const std::string& n);                        // la data di adesso
bool data(const std::string& n,int64_t& ms);             // la data di modifica, millisecondi dal 1970 UTC
bool mettiData(const std::string& n,int64_t ms);

// --- cartelle. name: la cartella e il filtro, "doc/*.txt"
bool elenca(const std::string& name,std::vector<std::string>& files,std::vector<std::string>& dirs);
bool conta(const std::string& name,bool ricorsivo,int64_t& files,int64_t& dirs);
bool creaCartella(const std::string& n);
bool togliCartella(const std::string& n);                // solo vuota
bool corrente(std::string& d);                           // con la barra finale
bool cambiaCorrente(const std::string& d);
// un percorso relativo alla cartella in cui l'interprete e' partito, anche dopo cambiaCorrente
std::string daIniziale(const std::string& p);
void tornaIniziale();

// --- nomi: solo testo. percorso+nome+estensione ridanno il nome
void dividi(const std::string& n,std::string& percorso,std::string& nome,std::string& estensione);

// --- sistema
extern const char* const SLASH;
extern const char* const NEW_LINE;
extern const bool windows;
void informazioni(std::string& nome,std::string& versione);
bool utente(std::string& n);
std::string datiProgrammi();

// --- canali e programmi
class canale;
// i canali di uno stesso programma, e di quelli in catena con lui: mentre se ne aspetta uno si svuotano gli altri,
// altrimenti il programma si fermerebbe su un canale pieno e nessuno andrebbe avanti
struct gruppo { std::vector<canale*> c; };

enum esito {FATTO,FINITO,NO};                            // NO: il motivo e' in errore
class canale {
public:
  enum {CHIUSO,LEGGE,SCRIVE} stato=CHIUSO;
  canale(){}
  ~canale(){chiudi();}
  canale(const canale&)=delete;
  canale& operator=(const canale&)=delete;
  esito riga(std::string& r);                            // senza \n, e senza un \r che lo precede
  esito tutto(std::string& r);                           // fino alla fine
  esito fine(bool& si);                                  // aspetta finche' non si sa
  esito scrivi(const std::string& t);                    // tutto; FINITO: il programma non legge piu'
  void chiudi();
  void chiudiDentro();                                    // con il lucchetto gia' preso
private:
  friend struct motore;
  intptr_t h=-1;                                         // -1 anche in lettura, dopo la fine
  std::string arrivati;                                  // i byte ricevuti; quelli prima di letti sono gia' stati dati
  size_t letti=0;
  bool finito=false;                                     // nessuno puo' piu' scriverci
  bool atteso=false;                                     // il suo thread lo sta aspettando: gli altri non lo svuotano
  std::shared_ptr<gruppo> g;
  void prendi(size_t n,std::string& r);
};

// dove va un ingresso o un'uscita del programma: niente (quella dell'interprete), un canale o un file
struct capo {
  canale* c=nullptr;
  FILE* f=nullptr;
  bool vuoto() const {return c==nullptr && f==nullptr;}
};
struct lancio {
  std::vector<std::string> comando;                      // il programma e gli argomenti, o il solo testo per la shell
  bool shell=false;
  std::string dir;
  bool conDir=false;
  int mostra=1;                                          // solo Windows
  capo input,output,error;
};
// il numero del processo, -1 se non parte. I canali devono essere chiusi, tranne input: uno in lettura fa una catena
int64_t lancia(const lancio& l);
// aspetta la fine di un programma lanciato (ms<0: senza limite). FATTO: codice; FINITO: tempo scaduto; NO: non e' uno dei
// nostri, il codice e' gia' stato dato, o l'ha interrotto un segnale
esito aspetta(int64_t pid,int64_t ms,int& codice);
// dopo la fine del programma: un file usato direttamente riprende da dove e' arrivato lui
void riallinea(FILE* f);

}
#endif
