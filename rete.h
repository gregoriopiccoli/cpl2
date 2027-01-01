// Il codice di rete dei moduli nativi socket (change modulo-socket) e ipc (change modulo-ipc). Lavora solo su byte: non conosce
// l'interprete, i suoi oggetti ne' il GC, quindi si puo' usare da qualunque thread (una presa alla volta).
// Compilato a parte (rete.cpp): qui non entra nessuna intestazione di sistema
#ifndef RETE_H
#define RETE_H
#include <cstdint>
#include <atomic>
#include <deque>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace rete {

enum statoPresa {CHIUSA,LEGATA,ASCOLTA,CONNESSA};
// l'esito di una lettura: FINITA l'altro lato ha chiuso e non c'e' piu' niente; TROPPO oltre MASSIMO byte senza
// terminatore; NIENTE non riuscita (il motivo e' in errore, o scaduta)
enum esitoLettura {LETTO,FINITA,TROPPO,NIENTE};
const size_t MASSIMO=16*1024*1024;

class presa {
public:
  statoPresa stato=CHIUSA;
  std::string indirizzo;                   // di chi sta dall'altra parte; "" se non connessa
  std::string locale;                      // l'indirizzo di questo lato
  int porta=0;                             // la porta di questo lato, 0 se chiusa
  int64_t limite=0;                        // il tempo massimo di un'operazione in millisecondi, 0 nessuno
  bool scaduto=false;                      // l'ultima operazione e' scaduta
  std::string errore;                      // perche' l'ultima operazione non e' riuscita, "" se e' riuscita
  bool troppiAperti=false;                 // non riuscita perche' il processo ha troppi file aperti

  presa(){}
  ~presa(){chiudi();}
  presa(const presa&)=delete;
  presa& operator=(const presa&)=delete;

  bool lega(int port,const std::string& address);
  bool ascolta(int attesa);
  bool accetta(presa& nuova);              // nuova: una presa chiusa, che diventa connessa
  bool connetti(const std::string& server,int port);
  bool scrivi(const std::string& dati);    // tutto; se scade la connessione non si usa piu': l'altro lato ne ha un pezzo
  esitoLettura leggiFino(char fine,std::string& r);       // fino a fine, che si toglie
  esitoLettura leggiBytes(size_t n,std::string& r);       // n byte, o meno se la connessione finisce
  esitoLettura leggiTutto(std::string& r);                // fino alla chiusura
  void chiudi();
  intptr_t stacca();                       // la presa di sistema passa a chi chiama (un nodo); questa resta chiusa
private:
  intptr_t s=-1;
  std::string arrivati;                    // i byte ricevuti; quelli prima di letti sono gia' stati dati
  size_t letti=0;
  bool finita=false;                       // l'altro lato ha chiuso
  bool rotta=false;                        // interrotta da questo lato (interrompi)
  void comincia(){scaduto=false;troppiAperti=false;errore.clear();}
  bool fallita(int codice);
  bool apri();
  bool aspetta(bool scrittura,int64_t scadenza);          // false: scaduta, o un errore
  int ricevi(int64_t scadenza);            // 1 arrivato qualcosa, 0 finita, -1 niente
  void prendi(size_t n,std::string& r);
  void nomeLocale();
  void interrompi();
};

// "" se non si trova
std::string nomeMacchina();
std::string indirizzoDi(const std::string& nome);
std::string nomeDi(const std::string& indirizzo);

// ---- change modulo-ipc: molte connessioni locali servite insieme, senza bloccarsi su nessuna. Un messaggio e' la sua
// lunghezza in byte, un a capo e il testo. Chi si collega deve farsi riconoscere: fino ad autentica() puo' spedire un
// messaggio solo, corto, entro ATTESA_CHIAVE
class nodo {
public:
  struct messaggio {int da;bool nota;std::string testo;};   // nota: di chi si era gia' fatto riconoscere
  std::deque<messaggio> arrivati;          // completi, nell'ordine d'arrivo
  int porta=0;                             // quella su cui si ascolta, 0 nessuna
  std::string errore;

  bool ascolta();
  int collega(int port,int64_t limite);    // la connessione, -1 se non riesce
  void autentica(int c);
  void manda(int c,const std::string& testo);
  bool viva(int c) const {return connessioni.count(c)>0;}
  void chiudi(int c,bool dopoLeUscite=false);
  void chiudiTutto();
  // aspetta che succeda qualcosa, al massimo ms millisecondi (-1 senza limite), e fa tutto quello che si puo' fare
  // senza aspettare; false se non e' successo niente
  bool gira(int64_t ms);
  bool daSpedire() const;                  // c'e' ancora qualcosa in uscita
  // da un altro thread (change ipc-multithread): gira smette di aspettare. Solo dopo un ascolta, e prima di chiudiTutto
  void sveglia();
private:
  intptr_t campanello=-1;                  // una presa UDP collegata a se stessa: va bene per poll su ogni sistema
  std::atomic<bool> suonato{false};
  bool creaCampanello();
  struct connessione {
	intptr_t s=-1;
	std::string entra,esce;
	size_t usciti=0;
	bool nota=true,inChiusura=false;
	int64_t scadenza=0;                      // se non e' nota
  };
  std::map<int,connessione> connessioni;
  intptr_t ascolto=-1;
  int ultima=0;
  int nuova(intptr_t s,bool nota);
  bool leggi(int id,connessione& c,bool& fatto);         // false: la connessione e' finita
  bool estrai(int id,connessione& c);                    // i messaggi completi; false: non e' il nostro formato
  bool scrivi(connessione& c,bool& fatto);
  void togli(int id);
};

// l'elenco dei server dell'utente: un file per server in una cartella privata. Il file resta bloccato finche' il
// server vive, comunque muoia il processo: uno non bloccato e' di un programma finito, e si cancella
class iscrizione {
public:
  iscrizione(){}
  ~iscrizione(){togli();}
  iscrizione(const iscrizione&)=delete;
  iscrizione& operator=(const iscrizione&)=delete;
  int crea(const std::string& nome,const std::string& testo,std::string& errore);       // 1 fatta, 0 nome gia' usato, -1 errore
  void togli();
private:
  intptr_t h=-1;
  std::string percorso;
};
// i server vivi: nome e testo; false per un errore
bool iscritti(std::vector<std::pair<std::string,std::string>>& r,std::string& errore);
std::string chiaveCasuale();               // 32 byte, in esadecimale
extern thread_local bool troppi;                        // un'operazione non e' riuscita per i troppi file aperti: lo azzera chi rimedia
void argomenti(int argc,char** argv,std::vector<std::string>& r);   // la riga di comando in UTF-8
int64_t orologio();                        // millisecondi, per le scadenze

}
#endif
