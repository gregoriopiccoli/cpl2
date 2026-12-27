// Il terminale del modulo nativo term (change modulo-term): aprirlo e rimetterlo com'era, i tasti, il mouse, lo schermo.
// Lavora solo su tasti, celle e byte: non conosce l'interprete, i suoi oggetti ne' il GC.
// Compilato a parte (terminale.cpp): qui non entra nessuna intestazione di sistema
#ifndef TERMINALE_H
#define TERMINALE_H
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace terminale {

// perche' l'ultima apri non e' riuscita, "" se e' riuscita (term.Error)
extern std::string errore;

bool apri(bool ctrlC,bool mouse);
void chiudi();                                             // su un terminale chiuso non fa niente
bool aperto();
// il programma e' finito: chiude, e dimentica stili e mouse (-b ne esegue un altro nello stesso processo)
void finisci();

// quello che il programma stampa mentre lo schermo e' occupato: si scrive in chiudi, anche dopo un segnale.
// uscita: 1 o 2, il descrittore su cui sarebbe andato
bool eTerminale(int uscita);
void trattieni(const char* s,size_t n,int uscita);

enum esito {FATTO, SCADUTO, PERSO};                        // PERSO: il terminale non c'e' piu'
esito tasto(int64_t timeout,std::string& nome);            // millisecondi, -1 aspetta per sempre
extern int mouseRiga, mouseColonna;                        // dell'ultimo evento del mouse, -1 prima del primo

bool dimensioni(int& colonne,int& righe);                  // anche con il terminale chiuso

struct stile {
  int fore=-1, back=-1;                                    // 0..15, -1 il colore normale
  bool grassetto=false, sottolineato=false, inverso=false;
};
int colore(const std::string& nome);                       // 0..15, -1 se non c'e'
void definisci(char32_t nome,const stile& s);
// tutto lo schermo; il cursore in riga, colonna, o nascosto con -1. false: ignoto e' uno stile mai definito, e non disegna
bool disegna(const std::vector<std::string>& righe,const std::vector<std::string>& stili,int64_t riga,int64_t colonna,std::string& ignoto);

// colonne occupate; -1 se il testo non e' UTF-8
int64_t larghezza(const std::string& t);
// esattamente n colonne: taglia, o aggiunge riempi
std::string porta(const std::string& t,int64_t n,const std::string& riempi);

}
#endif
