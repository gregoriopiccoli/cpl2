#pragma once

#include "gc.h"

// --- gli oggetti dell'esecuzione dell'interprete

/*
   Tutti gli oggetti derivano da un oggetto base "obj", qui definito.
   E' un oggetto garbage collected, che espone tutti i metodi che i vari sottotipi possono decidere di implementare.
   Ognoi oggetto reale sarà una istanza di questo oggetto.
 
*/
 
class contextObj;   // i contenitori di nomi, definiti nell'interprete
class tipo;         // l'interfaccia dei tipi, definita nell'interprete

class obj : public GCObject {
public:
  // il contenitore leggibile per posizione: se un suo slot e' dichiarato con un nome, leggere o
  // assegnare quello slot equivale a load/store di quel nome (cache di LOADX/STOREX).
  // nullptr per tutti gli oggetti che non sono contenitori e per quelli il cui load/store
  // non coincide con lo slot (classi: metodi non legati; builtin: assegnamento senza check)
  virtual contextObj* contestoPosizionale() {return nullptr;}
  //  
  virtual string print() const override {throw domain_error("print not implemented");}
  virtual obj* load(int intern) {throw domain_error("load not implemented");}
  virtual obj* slice(const obj* idx) {throw domain_error("slice not implemented");}
  virtual void store(int intern, obj* value) {throw domain_error("store not implemented");}
  virtual void storeslice(obj* idx,obj* value) {throw domain_error("storeslice not implemented");}
  // piu' indici (change indici-multipli): di default la catena di slice/storeslice; un'istanza chiama
  // Multislice/Multistoreslice. Gli indici sono una copia: lo stack dell'interprete puo' crescere
  virtual obj* multislice(const vector<obj*>& idx);
  virtual void multistoreslice(const vector<obj*>& idx,obj* value);
  virtual void call(int parmCnt) {throw domain_error("call (without interpreter) not implemented");}
  virtual void call(int parmCnt,interp& interpreter){throw domain_error("call (with interpreter) not implemented");}
  // ingresso delle chiamate con parametri per nome: proc/func/metodi e builtin lo implementano,
  // gli altri oggetti ricevono l'errore di sempre
  virtual void callPerNome(int parmCnt,interp& interpreter){
    throw domain_error("named parameters are allowed only calling proc, func or methods");
  }
  //
  virtual void store_result(obj* value) {throw domain_error("store result not implemented");}
  virtual void controllaFineFunc() {}
  // const profondo (change const-profondo): congela il valore e cio' che contiene, per sempre.
  // Niente per i valori senza contenuto modificabile (numeri, stringhe, funzioni, classi, moduli...)
  virtual void congela() {}  // ENDFUNC con -c: un result mai assegnato (change risultato-assegnato), il frame di una func
  virtual obj* leggiRisultato() {throw domain_error("result: not inside a func");}  // result letto: lo ridefinisce il frame di una func
  //
  virtual obj* plus(const obj*) const {throw domain_error("plus not implemented");}
  virtual obj* minus(const obj*) const {throw domain_error("minus not implemented");}
  virtual obj* uminus() const {throw domain_error("uminus not implemented");}
  virtual obj* mult(const obj*) const {throw domain_error("mult not implemented");}
  virtual obj* div(const obj*) const {throw domain_error("div not implemented");}
  virtual obj* mod(const obj*) const {throw domain_error("mod not implemented");}
  virtual obj* idiv(const obj*) const {throw domain_error("idiv not implemented");}
  //
  virtual obj* lt(const obj*) const {throw domain_error("lt not implemented");}
  virtual obj* le(const obj*) const {throw domain_error("le not implemented");}
  virtual obj* eq(const obj*) const {throw domain_error("eq not implemented");}
  virtual obj* ge(const obj*) const {throw domain_error("ge not implemented");}
  virtual obj* gt(const obj*) const {throw domain_error("gt not implemented");}
  // x <> y e' not (x = y) per i valori che non definiscono un proprio <> (change uguaglianza-nil)
  virtual obj* ne(const obj* o) const;
  //
  //virtual shared_ptr<obj> _or() {throw domain_error("or not implemented");}
  //virtual shared_ptr<obj> _and() {throw domain_error("and not implemented");}
  virtual obj* _not() {throw domain_error("not not implemented");}
  virtual obj* is(const obj*) {throw domain_error("is not implemented");}
  //
  virtual int procType() {return 0;}
  // un template di metodo generico (change metodi-generici): l'istanza lo lega al primo accesso
  virtual bool templateDiMetodo() const {return false;}
  // uno stato con nome di una classe (change stati-classi): sull'istanza e' un predicato
  virtual bool statoDiClasse() const {return false;}
  // change funzioni-pure: il valore, chiamato, e' puro (una CALL con il flag P lo controlla) e il
  // nome con cui l'errore lo cita
  virtual bool chiamataPura() const {return false;}
  virtual string nomeChiamata() const {return print();}
  //
  // il tipo del valore (int, la classe di un'istanza, ...): nullptr se il valore non ne ha uno
  // materializzato. L'aritmetica lo confronta con i singleton dei tipi di base
  virtual const obj* tipoDi() const;
  // un tipo risponde con la sua interfaccia tipo; ogni altro oggetto con nullptr
  virtual const tipo* comeTipo() const {return nullptr;}
  // v.Dict (change nomi-dict): i nomi definiti dal valore, come interi internati. Di base i
  // metodi built-in del tipo, quello di nomeTipoMetodi() (nullptr: il tipo non ne ha)
  virtual void nomiDefiniti(std::vector<int>& nomi) const;
  virtual const char* nomeTipoMetodi() const {return nullptr;}
  // change thread-a-turno: passato a un thread il valore resta comune, si sposta (il contenuto passa in un oggetto nuovo e
  // questo diventa un guscio) o non si puo' passare. ceduta: 0, o la cessione che ne ha fatto un guscio (theCessioni)
  enum genereCessione {COMUNE,SPOSTATO,RIFIUTATO};
  virtual genereCessione cessione() const {return COMUNE;}
  virtual int ceduta() const {return 0;}
};
