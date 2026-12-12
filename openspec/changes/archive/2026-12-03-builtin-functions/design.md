# Design

## Context

Vedi `proposal.md` per la motivazione e le spec delta per il contratto.

Oggi una chiamata passa da `pcodeCall::exec()`: il chiamabile e' in `stack[sp-n]`, gli `n`
argomenti in `stack[sp-n+1 .. sp]`, e il risultato deve sostituire il chiamabile lasciando un
solo valore. `procObj::chiama<bool>` lo fa gia' per proc/func/metodi (con
`initParms`/`initParmsPerNome`), ma `cppFunc::getParms()` e' ancora lo stub che fa un solo
`stack.pop_back()`: funziona per `hello` perche' ha zero argomenti, e corrompe `sp` appena un
built-in ne riceve uno.

Le chiamate con parametri per nome sono `NAMEDPARM nome` prima del valore e `CALL 1000000+n`
(n = elementi sullo stack dopo il chiamabile). `pcodeCallNamed::exec()` fa un
`dynamic_cast<procObj*>` e rifiuta tutto il resto, quindi un built-in non viene nemmeno
raggiunto; l'abbinamento nome -> parametro e' in `procParm::initParmsPerNome`, con i messaggi
`parameter 'x' not found calling ...`, `parameter 'x' passed twice calling ...` e
`too many parameters calling ...`.

`tipocheckOpzione` e' un `static int` in testa a `interpreter.cpp` (dalla change
`typecheck-option`, da applicare prima), letto dalla guardia di `contextObj::checkTipo()`.
Il contenitore dei built-in e' `theBuiltIn`, popolato con `adx()`; l'unico nome e' `hello`.

## Goals / Non-Goals

**Goals:**

- Un protocollo unico per i built-in: arita', parametri posizionali e per nome, tipo stretto,
  ritorno, pulizia dello stack, con le stesse regole e gli stessi messaggi dei parametri per
  nome di proc/func/metodi.
- Nessun costo sul percorso delle chiamate posizionali gia' esistenti: `pcodeCall` e
  `procObj::call` restano com'erano.
- Macro leggibili nello stile del file, con il corpo del built-in che legge per indice di
  parametro e non per posizione sullo stack.
- `typecheck`, `At`, `RAt` come primi built-in reali; `hello` eliminato.

**Non-Goals:**

- Niente espressioni di default nella firma dei built-in: "assente" e' distinto da un valore,
  e il default (per `At`/`RAt`, `occorrenza=1`) lo decide il corpo.
- Niente promozione o conversione degli argomenti: `int`, `bool`, `str` e `nil` restano tipi
  stretti, nessun `int -> float` e nessun `1 -> true`.
- Niente grammatica, p-code o formato `.pcd` nuovi; niente opzioni CLI nuove.
- Niente Unicode: gli indici di `At`/`RAt` sono offset di byte nella `std::string`, come
  `find`/`rfind`.
- Non si toccano `procParm::initParms` ne' il percorso posizionale dei built-in oltre alla
  sostituzione dello stub.

## Decisions

### 1. `builtinArgs` centralizza il protocollo, le macro restano sottili

Un solo oggetto, costruito all'ingresso della chiamata, fa tutto il lavoro delicato:

```cpp
class builtinArgs {
  interp& i;
  int base;                       // i.sp - cnt: indice del chiamabile
  const string& nome;             // per i messaggi d'errore
  vector<obj*> fonte;             // fonte[j] = argomento del parametro j, nullptr = assente
  bool ritornato=false;
public:
  builtinArgs(interp&,int cnt,bool perNome,int min,int max,
              const string& nome,const vector<int>& nomi);

  bool presente(int j) const;
  bool booleano(int j,const char* p) const;
  int intero(int j,const char* p) const;
  int interoOpzionale(int j,const char* p,int def) const;
  const string& stringa(int j,const char* p) const;
  void ritorna(obj* r);           // stack.resize(base+1); stack[base]=r; sp=base;
};
```

- Il costruttore calcola `base = i.sp - cnt`, costruisce `fonte` (vedi decisione 2) e
  controlla che ogni parametro `j < min` abbia un valore, altrimenti
  `missing parameter '<nome>' calling <builtin>`; il massimo e i troppi posizionali li
  controlla l'abbinamento.
- Gli accessori controllano il tipo con `dynamic_cast` stretto e lanciano
  `<builtin>: il parametro '<nome>' non e' una str/un int/un bool`. `presente(j)` e' l'unico
  modo per distinguere "assente" da "presente con `false`" (serve a `typecheck`).
- `ritorna()` usa `resize(base+1)` e sostituisce il chiamabile in `base`: nessun `pop_back`
  ripetuto, e `sp == stack.size()-1` resta l'invariante di sempre. Un errore nel corpo lascia
  lo stack com'era, ma il programma termina come per ogni altro errore runtime, quindi non
  serve una guardia RAII.
- Alternativa scartata: far leggere lo stack direttamente al corpo del built-in. Ripeterebbe
  arita', controllo del nome del marcatore e pulizia in ogni built-in, ed e' esattamente il
  punto in cui `getParms()` ha sbagliato.

### 2. L'abbinamento degli argomenti e' condiviso con `procParm`

Estrarre da `procParm::initParmsPerNome` la sola parte che decide "quale argomento va a quale
parametro":

```cpp
// nomi[j] = nome internato del parametro j. Restituisce fonte[j] = valore o nullptr.
// troppo = messaggio per i posizionali in eccesso (proc/func/metodi conservano il loro
// storico "too many parameters calling ... ", i built-in nominano se stessi).
static vector<obj*> abbinaArgomenti(interp& i,int sp,int n,
                                    const vector<int>& nomi,
                                    const string& chiamato,
                                    const string& troppo);
```

- Scorre gli `n` elementi dopo il chiamabile: un `nomeParmObj` prende il valore successivo e
  va al parametro con quel nome; un valore senza nome va al primo parametro libero da
  sinistra; un nome sconosciuto, un parametro gia' occupato e i troppi posizionali lanciano
  gli stessi messaggi di oggi (cambia solo il testo di `troppo`, passato dal chiamante).
- `initParmsPerNome` costruisce `nomi` da `nomeSlot(j)`, chiama l'helper e poi esegue il suo
  ciclo di dichiarazione con i default: il comportamento di proc/func/metodi non cambia.
- I built-in passano la propria firma (`nomi_()`) e non hanno default da valutare; una
  chiamata posizionale non passa dall'helper, riempie `fonte` direttamente (l'abbinamento
  nominato resta l'unico percorso che fa il `dynamic_cast` sui marcatori).
- La ricerca del nome e' lineare sui parametri: sono pochi e la chiamata per nome non e' il
  percorso caldo (la posizionale non chiama l'helper).
- Alternativa scartata: riusare `procParm`/`initParms` per i built-in. Tirerebbe dentro un
  contesto completo, layout, interning e valutazione dei default per un guadagno nullo.

### 3. `obj::callPerNome` virtuale, non un secondo `dynamic_cast`

In `cplobject.h`, accanto a `call()`:

```cpp
virtual void callPerNome(int n,interp& interpreter){
  throw domain_error("named parameters are allowed only calling proc, func or methods");
}
```

- `procObj::callPerNome` diventa `override` (il corpo e' quello di oggi).
- La macro genera `cppFunc::callPerNome` con lo stesso `esegui` di `call`.
- `pcodeCallNamed::exec()` diventa
  `stack[interpreter.sp-n]->callPerNome(n,interpreter);`: classi, contenitori e valori non
  chiamabili ereditano l'errore di sempre, senza `dynamic_cast` e senza casi speciali.
- Alternativa scartata: `dynamic_cast<procObj*>` + `dynamic_cast<cppFunc*>` nel p-code.
  Funziona, ma special-casa i built-in nel dispatch e lascia il prossimo tipo di chiamabile
  fuori.

### 4. Macro: due ingressi, un corpo, ritorno obbligatorio

```cpp
inline vector<int> nomiBuiltin(initializer_list<const char*> l){
  vector<int> r;
  for (auto s:l) r.push_back(theStringIntern.add(s));
  return r;
}

#define BUILTIN_ARGS(_fn_,_min_,_max_,...) \
  class builtin_##_fn_ : public cppFunc { \
    static const vector<int>& nomi_(){ \
      static const vector<int> n=nomiBuiltin({__VA_ARGS__}); return n; } \
  public: \
    builtin_##_fn_(){name=#_fn_;} \
    void call(int cnt,interp& i) override { esegui(i,cnt,false); } \
    void callPerNome(int cnt,interp& i) override { esegui(i,cnt,true); } \
  private: \
    void esegui(interp& i,int cnt,bool perNome){ \
      builtinArgs args(i,cnt,perNome,_min_,_max_,name,nomi_()); \
      args.ritorna(corpo(args)); \
    } \
    obj* corpo(builtinArgs& args) {

#define BUILTINEND(_fn_) } }; \
  int add_builtin_##_fn_=theBuiltIn->adx(theStringIntern.add(#_fn_),theNil,new builtin_##_fn_());

#define BUILTIN(_fn_) BUILTIN_ARGS(_fn_,0,0)
#define ARG_STR(_j_,_v_)   const string& _v_=args.stringa(_j_,#_v_)
#define RETURN_BOOL(_e_)   return ((_e_)?theTrue:theFalse)
#define RETURN_INT(_e_)    return new intObj(_e_)
#define RETURN_NIL         return theNil
```

`corpo` restituisce `obj*`: il compilatore non permette di dimenticare il ritorno, e non serve
uno stato "non ho ancora ritornato" nel `builtinArgs`. `BUILTIN(fn)` resta come scorciatoia per
i built-in senza parametri; `getParms()` e il commento `hello2` spariscono.

### 5. `typecheck`: leggere prima, scrivere solo se il parametro c'e'

```cpp
BUILTIN_ARGS(typecheck,0,1,"on")
  bool precedente=tipocheckOpzione!=0;
  if (args.presente(0)) tipocheckOpzione=args.booleano(0,"on")?1:0;
  RETURN_BOOL(precedente);
BUILTINEND(typecheck)
```

- `presente(0)` e' il punto: senza argomento non si tocca il flag; `false` lo spegne.
- Il controllo del tipo e' stretto e sempre attivo, anche a check spento: il flag governa le
  assegnazioni, non la validita' degli argomenti del built-in.
- `tipocheckOpzione` e' gia' visibile qui (stesso translation unit, prima dei built-in).
- Il flag e' globale e vale anche per i moduli importati, come quello impostato da `-c`.

### 6. `At`/`RAt`: un helper, due built-in

```cpp
static int cercaOccorrenza(const string& chi,const string& find,const string& source,
                           int occ,bool daFine){
  if (find.empty()) throw domain_error(chi+": find non puo' essere vuota");
  if (occ<1)        throw domain_error(chi+": occorrenza deve essere >= 1");
  size_t p = daFine ? source.rfind(find) : source.find(find);
  for (int k=1; k<occ && p!=string::npos; ++k){
    if (daFine) p = (p==0 ? string::npos : source.rfind(find,p-1));
    else        p = source.find(find,p+1);
  }
  return p==string::npos ? -1 : (int)p;
}

BUILTIN_ARGS(At,2,3,"find","source","occorrenza")
  ARG_STR(0,find);
  ARG_STR(1,source);
  RETURN_INT(cercaOccorrenza("At",find,source,args.interoOpzionale(2,"occorrenza",1),false));
BUILTINEND(At)
```

`RAt` e' identico con `daFine=true` e `"RAt"` nei messaggi.

- Gli avanzamenti di 1 (`p+1`, `p-1`) contano le occorrenze sovrapposte, scelta confermata:
  `At("aa","aaaa",2)` e' `1`, `RAt("aa","aaaa",2)` e' `1`.
- `find` vuota e' un errore, non "match a ogni posizione"; `source` vuota da' `-1`.
- L'indice e' un offset di byte, coerente con `std::string`; nessuna gestione Unicode.

### 7. Rimozione di `hello` e aggiornamento dei fixture

`hello` esce da `interpreter.cpp`. I fixture che lo usavano come "un built-in qualsiasi"
passano a `typecheck`:

- `nomi_bloccati`: in `B.saluto` `? typecheck`; in `D` il metodo `func str typecheck()` con
  `"D.typecheck"`, cosi' resta provata la ridefinizione del builtin da parte di una classe.
- `qualified_cache`, `thismodule`, `tm_uso`: `qc_mod.typecheck` / `thismodule.typecheck`, con
  l'attesa `<typecheck: built-in function>`.
- `named_parm_err`: `hello(x:=1)` diventa un oggetto non chiamabile `x(y:=1)` (stesso errore
  "named parameters are allowed only...") piu' `typecheck(x:=true)` per il nuovo messaggio.
- `primo.cpl` (tracciato, fuori da `test/`) aggiornato o ripulito dalle chiamate a `hello`.

## Risks / Trade-offs

- [Il percorso posizionale dei built-in cambia comunque, perche' `getParms` sparisce] → La
  macro genera lo stesso `call` di prima con in piu' la sola costruzione di `builtinArgs`;
  `pcodeCall`, `pcodejump[]` e `procObj::call` non sono toccati. La verifica e' `fib(22)` con
  callgrind: il conteggio non deve superare quello di prima.
- [La ricerca lineare dei nomi costa sui built-in con molti parametri] → I built-in hanno
  pochi parametri e l'helper gira solo sulle chiamate per nome; la posizionale non lo chiama.
- [`ritorna()` assume `stack.size() == sp+1`] → E' l'invariante gia' mantenuta da tutti i
  pcodes; se un futuro codice pushesse senza aggiornare `sp`, il `resize` taglierebbe troppo.
  Meglio un `assert` in debug che una copia difensiva a ogni chiamata.
- [Un errore di abbinamento lascia argomenti sullo stack] → Come per proc/func: l'eccezione
  esce dal `run()`, `main` stampa e il processo termina; non c'e' un catch che riprenda.
- [Rimuovere `hello` rompe sorgenti e fixture] → Sono aggiornati nella stessa change e
  `runtest` li esegue; `hello` non era documentato come API stabile.
- [`typecheck` puo' spegnere il check acceso con `-c`] → E' il comportamento richiesto e
  supera la Non-Goal di `typecheck-option`; la spec `type-checking` lo rende esplicito e il
  valore precedente restituito permette al programma di ripristinarlo.
- [Dipendenza da `typecheck-option`] → `tipocheckOpzione` deve esistere prima; la change va
  applicata dopo, e la Non-Goal "nessun modo di spegnere" va aggiornata nello stesso giro.
- [Tipi stretti: `At(find:=1)` e' un errore] → Voluto: nessuna conversione implicita. Chi
  vuole una stringa la costruisce; i messaggi nominano built-in e parametro.

## Migration Plan

1. Applicare (o verificare applicata) `typecheck-option`: `tipocheckOpzione` e `--typecheck`/`-c`.
2. Aggiungere `obj::callPerNome` e cambiare `pcodeCallNamed::exec`; `procObj::callPerNome`
   diventa `override`.
3. Estrarre `abbinaArgomenti` da `initParmsPerNome` e far girare `runtest`: i test dei
   parametri per nome devono restare identici.
4. Aggiungere `builtinArgs`, le macro e i tre built-in; togliere `hello` e `getParms`.
5. Aggiornare fixture, `AGENTS.md` e `primo.cpl`; `make && ./runtest`.
6. Collaudo a mano: `./interpreter -c` su un programma che fa `typecheck(false)` e assegna
   incompatibile, poi senza `-c` con `typecheck(true)`; le forme `At`/`RAt` posizionali, per
   nome e miste, comprese le occorrenze sovrapposte.
7. Rollback: revert del commit; nessun formato o dato da migrare.

## Open Questions

(nessuno)
