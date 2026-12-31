#pragma once

/*

  Le classi per i vari tipi di base: nil, Int, Str, Bool, Float,
  
  Ogni tipo di base ha una classe che implementa le operazioni. La base "obj" non implememta nessuna operazioni, i tipi
  di base implmentano tutte le operazioni.
  
  Per ogni tipo di base viene creata una classe, alcune classi hanno una lista per ricilare i valori già creati.
  Questo permette di non allocare nuova memoria (operazione lenta) per tanti nuovi oggetti, ma viene riusato un oggetto dismesso
  in precedenza.

  Vengono create delle costanti per i valori più usati.
  
*/

#include "recycler.h"

// l'errore di un operatore con un operando del tipo sbagliato: msg, oppure, se l'operando e' nil,
// "the right operand of <op> is nil" (op e' la parola prima di " with a non" in msg)
[[noreturn]] void erroreOperando(const char* msg,const obj* o);

// nil a sinistra di un operatore: "the left operand of <op> is nil" (prima "<op> not implemented");
// = e <> restano definiti (nil a destra li risolve pcodeEq/pcodeNe)
class nilObj: public obj {
public:
  virtual string print() const override {return "nil";}
  virtual obj* eq(const obj*) const override;
  virtual obj* plus(const obj*) const override;
  virtual obj* minus(const obj*) const override;
  virtual obj* uminus() const override;
  virtual obj* mult(const obj*) const override;
  virtual obj* div(const obj*) const override;
  virtual obj* mod(const obj*) const override;
  virtual obj* idiv(const obj*) const override;
  virtual obj* lt(const obj*) const override;
  virtual obj* le(const obj*) const override;
  virtual obj* ge(const obj*) const override;
  virtual obj* gt(const obj*) const override;
};

// Un intero non si modifica mai dopo la creazione: lo stesso oggetto e' condiviso (costanti
// INT_CONST, tabella degli interi piccoli). Si crea solo con nuovoInt(v), che e' qui sotto.
class intObj:public obj {
public:
  int64_t value;                                        // a 64 bit (change interi-64-bit)
  explicit intObj(int64_t v){value=v;}
  virtual string print() const override {return to_string(value);}
  virtual obj* plus(const obj* o) const override;
  virtual obj* minus(const obj* o) const override;
  virtual obj* uminus() const override;
  virtual obj* mult(const obj* o) const override;
  virtual obj* div(const obj* o) const override;
  virtual obj* idiv(const obj* o) const override;
  virtual obj* mod(const obj* o) const override;
  virtual obj* eq(const obj* o) const override;
  virtual obj* lt(const obj* o) const override;
  virtual obj* le(const obj* o) const override;
  virtual obj* ge(const obj* o) const override;
  virtual obj* gt(const obj* o) const override;
  virtual obj* ne(const obj* o) const override;
  //
  virtual const obj* tipoDi() const override;
  //
  virtual void reclaim() override;
  //
  //const intObj* check_int(const obj* o,const char* msg) const {const intObj* oo=dynamic_cast<const intObj*>(o);if (oo==nullptr) throw domain_error(msg);return oo;}
  const intObj* check_int(const obj* o,const char* msg) const;
  bool is_int(const obj* o) const;
  double to_float(const obj* o,const char* msg) const;  // l'operando float di int op float, altrimenti msg
};

// definite dopo floatObj: int op float promuove l'int e calcola come float op float
static obj* floatPlus(double a,double b);
static obj* floatMinus(double a,double b);
static obj* floatMult(double a,double b);
static obj* floatDiv(double a,double b);
static obj* floatMod(double a,double b);
static obj* floatEq(double a,double b);
static obj* floatLt(double a,double b);
static obj* floatLe(double a,double b);
static obj* floatGe(double a,double b);
static obj* floatGt(double a,double b);
static obj* floatNe(double a,double b);


class strObj:public obj {
public:
  virtual const char* nomeTipoMetodi() const override {return "str";}   // v.Dict: i suoi metodi built-in
  string value;
  explicit strObj(const string& v):value{v}{}
  virtual string print() const override {return value;}
  virtual obj* plus(const obj* o) const override;
  virtual obj* eq(const obj* o) const override;
  virtual obj* lt(const obj* o) const override;
  virtual obj* le(const obj* o) const override;
  virtual obj* ge(const obj* o) const override;
  virtual obj* gt(const obj* o) const override;
  virtual obj* ne(const obj* o) const override;
  // i metodi del tipo str (NATIVE_METHODS(str) in interpreter.cpp): load da' il metodo legato
  virtual obj* load(int intern) override;
  virtual void store(int intern, obj* value) override;
  virtual const obj* tipoDi() const override;
  //
   const strObj* check_str(const obj* o,const char* msg) const {const strObj* oo=dynamic_cast<const strObj*>(o);if (oo==nullptr) erroreOperando(msg,o);return oo;}
};

class boolObj:public obj {
public:
  bool value;
  explicit boolObj(bool v){value=v;};
  virtual string print() const override {return (value?"true":"false");};
  virtual obj* eq(const obj* o) const override;
  virtual obj* ne(const obj* o) const override;
  virtual const obj* tipoDi() const override;
  //
  //const boolObj* check_bool(const obj* o,const char*  msg) const {const boolObj* oo=dynamic_cast<const boolObj*>(o);if (oo==nullptr) throw domain_error(msg);return oo;}
  const boolObj* check_bool(const obj* o,const char*  msg) const;
};

class floatObj: public obj {
public:
    double value;
    explicit floatObj(double f){value=f;};
    virtual string print() const override;
    virtual obj* uminus() const override {return new floatObj(-value);}  // sempre un oggetto nuovo: la costante e' condivisa
    virtual obj* plus(const obj* o) const override;
    virtual obj* minus(const obj* o) const override;
    virtual obj* mult(const obj* o) const override;
    virtual obj* div(const obj* o) const override;
    virtual obj* eq(const obj* o) const override;
    virtual obj* lt(const obj* o) const override;
    virtual obj* le(const obj* o) const override;
    virtual obj* ge(const obj* o) const override;
    virtual obj* gt(const obj* o) const override;
    virtual obj* ne(const obj* o) const override;
    virtual obj* mod(const obj* o) const override;
    // idiv resta quello di obj: e' un'operazione intera
    //
    virtual const obj* tipoDi() const override;
    //
    double check_num(const obj* o,const char* msg) const;
};

class dateObj: public obj {
public:
  virtual const char* nomeTipoMetodi() const override {return "date";}   // v.Dict: i suoi metodi built-in
    int anno,mese,giorno;
    explicit dateObj(int y,int m,int d):anno{y},mese{m},giorno{d}{}
    virtual string print() const override;
    virtual obj* eq(const obj* o) const override;
    virtual obj* lt(const obj* o) const override;
    virtual obj* le(const obj* o) const override;
    virtual obj* ge(const obj* o) const override;
    virtual obj* gt(const obj* o) const override;
    virtual obj* ne(const obj* o) const override;
    //
    virtual const obj* tipoDi() const override;
    //
    const dateObj* check_date(const obj* o,const char* msg) const;
    // confronto cronologico con una data o un datetime (la data vale la sua mezzanotte): -1, 0, 1
    int confronta(const obj* o,const char* msg) const;
    // i metodi del tipo date (NATIVE_METHODS(date) in interpreter.cpp): load da' il metodo legato
    virtual obj* load(int intern) override;
    virtual void store(int intern, obj* value) override;
};

// un istante: millisecondi dal 1970-01-01 00:00 (anni 0000-9999, senza fuso orario). Immutabile.
class datetimeObj: public obj {
public:
  virtual const char* nomeTipoMetodi() const override {return "datetime";}   // v.Dict: i suoi metodi built-in
    long long ms;
    explicit datetimeObj(long long m):ms{m}{}
    virtual string print() const override;
    virtual obj* eq(const obj* o) const override;
    virtual obj* lt(const obj* o) const override;
    virtual obj* le(const obj* o) const override;
    virtual obj* ge(const obj* o) const override;
    virtual obj* gt(const obj* o) const override;
    virtual obj* ne(const obj* o) const override;
    virtual const obj* tipoDi() const override;
    // confronto cronologico con un datetime o una data (a mezzanotte): -1, 0, 1
    int confronta(const obj* o,const char* msg) const;
    // i metodi (NATIVE_METHODS(datetime) in interpreter.cpp): load da' il metodo legato
    virtual obj* load(int intern) override;
    virtual void store(int intern, obj* value) override;
};

// un'ora del giorno: millisecondi dalla mezzanotte (0-86 399 999). Immutabile.
class clocktimeObj: public obj {
public:
  virtual const char* nomeTipoMetodi() const override {return "clocktime";}   // v.Dict: i suoi metodi built-in
    int ms;
    explicit clocktimeObj(int m):ms{m}{}
    virtual string print() const override;
    virtual obj* eq(const obj* o) const override;
    virtual obj* lt(const obj* o) const override;
    virtual obj* le(const obj* o) const override;
    virtual obj* ge(const obj* o) const override;
    virtual obj* gt(const obj* o) const override;
    virtual obj* ne(const obj* o) const override;
    virtual const obj* tipoDi() const override;
    int confronta(const obj* o,const char* msg) const;
    // i metodi (NATIVE_METHODS(clocktime) in interpreter.cpp)
    virtual obj* load(int intern) override;
    virtual void store(int intern, obj* value) override;
};

// i singleton degli oggetti che non richiedono tante copie ...
extern lockgc_ptr<obj> theTrue;
extern lockgc_ptr<obj> theFalse;
extern lockgc_ptr<obj> theNil;

inline recycler<intObj>& ricInt(){
  if (__builtin_expect(gc::mioHeap==nullptr,0)) stdGC().nuovoHeap();
  if (__builtin_expect(gc::mioHeap->riciclo==nullptr,0)) gc::mioHeap->riciclo=new recycler<intObj>();
  return *static_cast<recycler<intObj>*>(gc::mioHeap->riciclo);
}

// gli interi da INT_PICCOLO_MIN a INT_PICCOLO_MAX esistono una volta sola: creati all'avvio,
// bloccati, rilasciati da releaseSysObjs alla fine di main (dopo non si usano piu')
constexpr int INT_PICCOLO_MIN=-1;
constexpr int INT_PICCOLO_MAX=100;
extern lockgc_ptr<intObj> theInteriPiccoli[INT_PICCOLO_MAX-INT_PICCOLO_MIN+1];

// l'unico modo di creare un intero: la tabella, poi la lista di riciclo, poi new. Il confronto
// senza segno copre i due estremi con un test solo; v-INT_PICCOLO_MIN si calcola solo dentro
// l'intervallo, quindi senza overflow. always_inline: senza, gcc ne fa una funzione a parte e
// ogni intero fuori tabella costa ~10 istruzioni in piu' (misurato su cnt).
__attribute__((always_inline)) inline intObj* nuovoInt(int64_t v){
  if ((uint64_t)v-(uint64_t)INT_PICCOLO_MIN<=(uint64_t)(INT_PICCOLO_MAX-INT_PICCOLO_MIN))
    return theInteriPiccoli[v-INT_PICCOLO_MIN].get();
  recycler<intObj>& ric=ricInt();
  if (!ric.vuoto()) {intObj* r=ric.get();r->value=v;stdGC().addRecycled(r);return r;}
  return new intObj(v);
}
