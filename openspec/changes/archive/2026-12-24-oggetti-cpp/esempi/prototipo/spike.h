// tabella di funzioni dell'interprete viste da una .so: puntatori opachi, chiamate indirette
#pragma once
#include <cstdint>
typedef void* O; typedef void* IN;
struct Tab {
  O nil;
  void (*passo)(IN,int pc);             // esegue l'istruzione pc con l'interprete
  bool (*cond)(IN);                     // toglie un bool
  int64_t (*popInt)(IN);                // toglie un valore, controllato int
  void (*pushInt)(IN,int64_t);
  O (*slot)(IN,int); void (*setSlot)(IN,int,O);
  int64_t (*slotInt)(IN,int);
  void (*risInt)(IN,int64_t);
  O (*self)(IN);
  O (*attr)(O,int nome,int* cache); int64_t (*attrInt)(O,int nome,int* cache);
  void (*attrSet)(O,int nome,int* cache,O); void (*attrSetInt)(O,int nome,int* cache,int64_t);
  bool (*metodo)(O,int nome,int pc,void** cache);   // o e' un'istanza il cui metodo nome e' il corpo pc?
  int (*nome)(const char*);
};
typedef void (*Fn)(IN);
extern const Tab* T;
Fn spikeFn(char modo,int k);            // k: 0 Init, 1 somma, 2 aggiungi, 3 totale
void spikeIni(const Tab*,const int* pc);
[[noreturn]] void trabocco();
