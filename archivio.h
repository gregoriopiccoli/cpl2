// Gli archivi zip del modulo nativo zip (change modulo-zip). Lavora solo su nomi e byte: non conosce l'interprete, i suoi
// oggetti ne' il GC, come rete.h, quindi si puo' usare da qualunque thread (un archivio alla volta).
// Compilato a parte (archivio.cpp), sopra zlib e minizip (cartella zlib/): qui non entra nessuna loro intestazione
#ifndef ARCHIVIO_H
#define ARCHIVIO_H
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace archivi {

struct tabella;                            // l'indice in memoria e la tabella dei nomi (archivio.cpp)

class archivio {
public:
  std::string nome;                        // il nome dato ad apri; "" se chiuso
  char modo=0;                             // 'r', 'w' (da capo), 'a' (aggiunge), 'x' (in coda a un altro file); 0 = chiuso
  std::string errore;                      // perche' l'ultima operazione non e' riuscita, "" se e' riuscita
  bool troppiAperti=false;                 // apri non riuscita perche' il processo ha troppi file aperti
  int errori=0;                            // Extract, Compress: quante voci non sono riuscite

  archivio();
  ~archivio();
  archivio(const archivio&)=delete;
  archivio& operator=(const archivio&)=delete;

  bool apri(const std::string& file,char m);
  bool chiudi();                           // false se la scrittura finale non riesce
  bool leggibile() const {return modo=='r';}
  bool scrivibile() const {return modo!=0 && modo!='r';}

  // --- in lettura: le voci si numerano da 0, nell'ordine dell'archivio
  bool indice();                           // legge l'indice, la prima volta; false se e' rovinato
  size_t voci();
  std::string nomeVoce(size_t v);
  static bool cartella(const std::string& n) {return !n.empty() && (n.back()=='/' || n.back()=='\\');}
  int64_t trova(const std::string& n);     // -1 se manca. Fra due voci uguali l'ultima
  bool leggi(size_t v,std::string& r);     // il contenuto, controllato con il CRC
  bool crc(size_t v,uint32_t& c);          // il CRC scritto nell'indice
  // estrae in dest, che compare solo a estrazione riuscita; crea le cartelle che mancano
  bool estrai(size_t v,const std::string& dest,bool touch);
  // tutte le voci, o quelle di quali, sotto radice. true solo se riescono tutte; errore e' quello della prima
  bool estraiTutto(const std::string& radice,const std::vector<std::string>* quali,bool percorsi,bool touch,bool pericolosi);

  // --- in scrittura
  bool aggiungi(const std::string& file,const std::string& come,int livello);
  // i file di dir (nullptr: nessuna) che rispettano filtro, e quelli di altri
  bool aggiungiTutto(const std::string* dir,const std::string& filtro,const std::vector<std::string>& altri,bool ricorsivo,
                     bool vuote,bool percorsi,const std::string& prefisso,int livello);
private:
  void* unz=nullptr;                       // unzFile di minizip
  void* zip=nullptr;                       // zipFile
  void* flusso=nullptr;                    // il file aperto dalle funzioni date a minizip
  bool rotto=false;                        // una scrittura non e' riuscita
  std::string percorso;                    // il percorso assoluto, per non aggiungere l'archivio a se stesso
  std::unique_ptr<tabella> t;
  bool fallita(const std::string& e) {errore=e; return false;}
  bool vai(size_t v);                      // minizip sulla voce v
  template<class F> bool copia(size_t v,F scrivi);
  bool indiceDaMinizip();
};

// l'ultima parte di un percorso, senza l'eventuale barra finale
std::string ultimaParte(const std::string& n);
// un nome che, attaccato a una cartella, ne uscirebbe
bool pericoloso(const std::string& n);
// il CRC a 32 bit di un file; false se non si legge
bool crcFile(const std::string& file,uint32_t& c);

}
#endif
