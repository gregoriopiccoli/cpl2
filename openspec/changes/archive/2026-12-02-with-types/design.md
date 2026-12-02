# Design

## Context

`with` esiste gia' nella grammatica ma non produce un tipo: `type ::= btype with_type` emette il
p-code del tipo base e poi quello del predicato come p-code normale, senza niente che li unisca
(`cpl2.gram` righe ~188-189). Per `type int with this>0 positivo` il programma esegue
`INT_TYPE; LOAD this; INT_CONST 0; GT; TYPEDECL positivo`: alla dichiarazione dello slot del tipo
resta il **booleano** del predicato al posto del tipo, e alla verifica `this` non esiste in nessun
contesto. E' la voce 4 di `todo.md`.

I pezzi che servono ci sono gia':

- il controllo di tipo passa da un varco unico, `contextObj::checkTipo()` ->
  `checkTipoLento()` -> `tipoCompatibile()` (`interpreter.cpp`), ed e' acceso solo con
  `--typecheck`/`-c` (change `typecheck-option`);
- `adattaTipo()`/`tipoAdattabile()` decidono la promozione `int -> float` passando da
  `tipoCompatibile()` con le sonde `theFloatSonda`/`theIntSonda`;
- `is` ha regole proprie in `tipoIs()` e il suo `pcodeIs::exec` ha gia' un `interp&`;
- un'espressione puo' essere registrata e valutata dopo: `PARM_DEFAULT`/`ENDPARM_DEFAULT`
  (pcodes 93/95, `pcodeParmDefault::exec` e `initParms`) registrano un intervallo di p-code,
  saltano l'espressione durante la definizione e la eseguono con una `run()` annidata quando
  serve;
- `this` dentro un `with` e' gia' emesso come `LOAD this` da `emitThis()` tramite
  `parserState::inWithTipo`, che e' il contratto della spec `this-keyword`.

Questo design riusa esattamente quei meccanismi. Vedi `proposal.md` per la motivazione e le spec
delta per il contratto.

## Goals / Non-Goals

**Goals:**

- Un tipo con `with` diventa un oggetto runtime `withType` (tipo base + intervallo del predicato).
- La verifica controlla prima il tipo base, poi esegue il predicato con `this` legato al valore
  controllato; il predicato non viene mai eseguito alla dichiarazione.
- Il predicato e' valutato solo dove il controllo di tipo avviene: assegnazioni, inizializzazione
  dei parametri e `result :=` con `--typecheck`/`-c`; `is` lo valuta sempre.
- `this` in sola lettura, nomi liberi risolti nel modulo dichiarante, `nil` secondo il tipo base.
- La promozione `int -> float` continua a funzionare e non esegue mai il predicato.
- Nessun costo quando il check e' spento o il tipo non ha `with`.

**Non-Goals:**

- Nessuna valutazione simbolica o a compile time del predicato.
- Nessuna cattura di variabili locali o membri dell'istanza: il runtime non ha closure e i frame
  sono riciclati (vedi `AGENTS.md`). I nomi liberi si fermano al modulo.
- Nessun limite alla ricorsione di un predicato che rientra su se stesso: resta ricorsione
  normale, senza guardia (scelta esplicita).
- Nessuna parola chiave nuova (`require`/`ensure`/`assert`/`invariant`), nessun cambio al `with`
  dei corpi di classe ne' alla sintassi.
- Nessun cambiamento alla testata del `.pcd` (`#cpl20.0.1`).

## Decisions

### 1. Due p-code nuovi: `WITH_TYPE` (127) e `ENDWITH` (128)

`MAX_PCODE` passa a 128; `pcodetxt[]` riceve i due nomi, cosi' `asm` li stampa e li riconosce
(`FindPCode` usa `MAX_PCODE` come limite). I due p-code non entrano in `pcodejump[]`: non sono
caldi, il predicato gira solo col check acceso.

### 2. Emissione nella grammatica

```c
with_apri ::= WITH.            {sState->inWithTipo++; emit(P_WITH_TYPE);}
with_type ::= with_apri lexpr. {emit(P_ENDWITH); sState->inWithTipo--;}
not_tipo  ::= NOT.             {emit(P_NOT_TYPE);}
```

Il tipo base e' gia' sullo stack quando `WITH` riduce. `type int with this>0 positivo` diventa:

```
INT_TYPE
WITH_TYPE          # registra start=pc+1, trova ENDWITH, costruisce withType, salta al termine
  LOAD this        # predicato: eseguito solo alla verifica
  INT_CONST 0
  GT
ENDWITH
TYPEDECL positivo
```

Il `NOT` del tipo diventa un nonterminal a se' (`not_tipo`), usato da `type ::= btype not_tipo`
e da `type ::= btype not_tipo with_type`: prima `type ::= btype NOT.` riduceva `int not` a un tipo
e lasciava `with` fuori posto, quindi `type int not with this>0 stretto` era un errore di sintassi.
Ora `NOT_TYPE` viene emesso prima di `WITH_TYPE`, il tipo base dentro `withType` e' il `notType`, il
`not` resta "rifiuta nil prima del predicato" e `print()` da' `not int with(...)`.

### 3. `pcodeWithType::exec`: cattura e salto

Come `pcodeParmDefault::exec`:

1. prende il tipo base dalla cima dello stack;
2. `start = pc+1`, poi cerca in avanti l'`ENDWITH` corrispondente con una scansione
   **consapevole della profondita'** (`WITH_TYPE` +1, `ENDWITH` -1, si ferma a 0). Non basta il
   primo `ENDWITH`, perche' un predicato puo' contenere un altro tipo con `with`
   (`is(this, int with this<10)`), cosa impossibile nelle espressioni dei parametri di default;
3. costruisce `withType(base, start, end, prg, prg->modulo)` e lo lascia al posto del base;
4. mette `pc = end`; il `pc++` del ciclo di `run()` atterra subito dopo `ENDWITH`, quindi il
   predicato non viene eseguito alla definizione.

Se l'`ENDWITH` non c'e' (p-code scritto a mano o troncato) e' `domain_error`
(`WITH_TYPE without ENDWITH`).

### 4. L'oggetto `withType`

```cpp
class withType : public obj {
  obj* base;             // gia' eventualmente notType
  int start, end;        // [start, end) nel programma sotto
  pcodeProgram* prg;     // il programma che contiene il predicato
  contextObj* modulo;    // il modulo dichiarante (radice lessicale dei nomi liberi)
public:
  virtual void trace(Tracer& t) override { t(base); }   // prg/modulo non sono figli GC
  virtual string print() const override;                // "<base> with(...)"
  bool valuta(interp& i, const obj* valore) const;      // definita dopo interp
};
```

`prg` e `modulo` non si tracciano: i programmi dei moduli sono tenuti vivi da `sys` per tutta la
vita del processo (`sys::loadModule`) e il programma principale vive nella `runPcd()` che sta
eseguendo tutte le verifiche. `print()` non tocca `prg`: il p-code non porta il testo del
predicato, quindi la forma e' `<base> with(...)`.

### 5. `ENDWITH` ferma la valutazione

`pcodeEndWith::exec` fa solo `interpreter.stop = true`. Durante l'esecuzione normale non viene
mai raggiunto (il `WITH_TYPE` salta oltre); lo esegue solo la `run()` annidata del predicato, che
deve fermarsi lasciando il risultato in cima allo stack. Stessa forma di `ENDPARM_DEFAULT`.

### 6. Valutazione: `run()` annidata con un contesto dedicato

`withType::valuta(interp& i, const obj* valore)`:

1. salva `pc`, `prg`, `context`, `stop` con una guardia RAII (stessa forma di
   `guardiaChiamata`), che li ripristina anche se il predicato lancia;
2. crea un `withContext` (sotto) con `superlevel = modulo` e vi dichiara `this = valore`;
3. imposta `i.context = ctx`, `i.prg = prg`, `i.pc = start`, `i.stop = false`, `i.run()`;
4. prende il risultato dallo stack (`i.stack[i.sp]`) e lo toglie;
5. se non e' `theTrue`/`theFalse` -> `domain_error("with: il predicato non e' un bool")`;
6. restituisce `risultato == theTrue`.

La `run()` annidata e' gia' usata da `initParms` per i parametri di default: e' rientrante
perche' ogni guardia salva e ripristina lo stato. Un predicato che a sua volta scatena una
verifica (un tipo con `with` annidato, o un'assegnazione dentro una func chiamata) apre un'altra
`run()` annidata sopra la prima: gli stack si sommano e ogni livello e' bilanciato. Il contesto
temporaneo e' tenuto da un `lockgc_ptr`, quindi il GC lo vede come radice mentre il predicato
gira.

Se un predicato lancia, `run()` registra la posizione (la riga del predicato, che e' l'istruzione
che ha fallito) e l'eccezione risale fino a `main`, che la stampa una volta sola come per ogni
errore a runtime.

### 7. `withContext`: `this` in sola lettura

```cpp
class withContext : public contextObj {
public:
  explicit withContext(contextObj* modulo) : contextObj(modulo) {}
  virtual void add(int, obj*) override { throw domain_error("with: this non e' assegnabile"); }
  virtual void add(int, obj*, obj*) override { throw domain_error("with: this non e' assegnabile"); }
  virtual void store(int intern, obj* value) override {
    if (posizioneDi(intern) >= 0) throw domain_error("with: this non e' assegnabile");
    contextObj::store(intern, value);                 // non e' this: risale al modulo
  }
};
```

`this := ...` e' gia' un errore di sintassi (parola riservata), quindi questi override chiudono
solo il p-code scritto a mano; in sorgente l'unica operazione possibile su `this` e' la lettura.
Lo `store` e' condizionato: solo `this` e' locale al contesto, un nome del modulo resta assegnabile
come in qualunque altro punto. `this` viene legato con `aggiungi` (niente adattamento, niente
check) e con un `const_cast` sul valore: il predicato lo legge soltanto, e gli oggetti vengono
comunque dallo stack, non da memoria const. La ricerca dei nomi parte dal contesto dedicato
(`this`) e prosegue nel modulo.

### 8. Visibilita' lessicale: solo il modulo dichiarante

`modulo` e' `prg->modulo` al momento in cui il tipo viene costruito: e' il modulo del sorgente che
contiene l'espressione, anche quando il tipo e' scritto dentro una func/proc (il corpo di una
func sta nello stesso `pcodeProgram` del modulo) o dentro un metodo ereditato da un altro modulo
(`guardiaChiamata` tiene `prg` del sorgente che esegue). I frame delle funzioni non si catturano:
al momento della verifica il frame che ha dichiarato il nome puo' essere gia' stato riciclato.
Conseguenza da documentare: una variabile locale usata nel predicato non si trova e la verifica
fallisce con `name not found`; una variabile del modulo si'.

### 9. `tipoCompatibile` distingue verifica e sonda

```cpp
bool tipoCompatibile(const obj* tipo, const obj* valore, interp* i = nullptr);
```

- `i == nullptr`: **sonda**. Un `withType` vale solo per il suo tipo base; nessun predicato.
- `i != nullptr`: **verifica**. Prima il tipo base (passando `i` in modo che eventuali `with`
  annidati si valutino), poi il predicato con `i`.

Il ramo `withType` sta prima dell'accettazione di `nil`:

```cpp
if (const withType* t = dynamic_cast<const withType*>(tipo)) {
  if (!tipoCompatibile(t->tipoBase(), valore, i)) return false;   // se il base rifiuta, niente predicato
  if (i == nullptr) return true;                                  // sonda: solo il tipo base
  return t->valuta(*i, valore);
}
```

`notType` e `orType` continuano a ricorrere con lo stesso `i`, quindi un `with` dentro un `not` o
un'unione si comporta allo stesso modo.

### 10. Come arriva l'interprete a `checkTipoLento`

`checkTipoLento` e' `static` dentro `contextObj` ed e' chiamato da `add`, `storeSlot`,
`dichiaraSlot`, `initParms`/`store_result`: infilare un `interp&` in tutta quella catena
toccherebbe ogni container e ogni override per un'informazione che serve solo al check. Si usa
invece un puntatore a file-scope, nello stile degli altri globali del file
(`thePosizioneErrore`, `theSys`):

```cpp
static interp* interpCorrente = nullptr;
```

`interp::run()` lo imposta a `this` e lo ripristina all'uscita (RAII, anche sulle eccezioni). Le
`run()` annidate (default dei parametri, predicati, chiamate) lo lasciano sempre sull'interprete
che sta girando. `checkTipoLento` chiama `tipoCompatibile(tipo, valore, interpCorrente)`; se il
puntatore fosse nullo (difensivo: un check fuori da una `run()`) vale la semantica di sonda, mai
un crash. Il costo e' nullo a default spento: `checkTipo()` non chiama `checkTipoLento` senza
`--typecheck`.

### 11. `adattaTipo` e `tipoAdattabile` non eseguono mai il predicato

Chiamano `tipoCompatibile(..., nullptr)` (default). Il `withType` viene quindi giudicato dal solo
tipo base: un `int` assegnato a `float with ...` viene promosso guardando `float`, e le sonde
`theIntSonda`/`theFloatSonda` non hanno effetti collaterali. La promozione avviene prima del
check vero, quindi il predicato vede il valore gia' adattato (`var float with this>0 f := 1` vede
`1.0`). `tipoAdattabile` resta "il tipo puo' cambiare un int?", deciso sul base.

### 12. `is` valuta sempre tipo base e predicato

`tipoIs` riceve `interp&` (lo ha gia' `pcodeIs::exec`, unico chiamante) e ha il ramo:
```cpp
if (const withType* t = dynamic_cast<const withType*>(tipo)) {
  if (!tipoIs(t->tipoBase(), valore, visita, intp)) return false;
  return t->valuta(intp, valore);
}
```

Le regole di `is` restano quelle di `is`: `nil is int` e' `false`, quindi
`nil is (int with true)` e' `false` senza eseguire il predicato, anche se l'assegnazione
`var int with true x := nil` e' accettata (il check di assegnazione accetta `nil` nei tipi senza
`not`). La differenza e' voluta ed e' gia' quella fra le due regole.

### 13. `nil`, `not` e predicato

- `int with pred` con `nil`: il tipo base `int` accetta `nil` (`tipoCompatibile`), poi il
  predicato gira con `this = nil`; se lancia, l'errore risale; se e' falso, il valore e' rifiutato.
- `int not with pred` con `nil`: il `notType` rifiuta `nil` e il predicato non parte.
- Un predicato che vale `false` produce il messaggio gia' esistente
  (`<nome>: il valore <v> non e' compatibile con il tipo <base> with(...)`), non un errore nuovo.
- Un predicato non booleano e' un errore a runtime, non un rifiuto silenzioso.

### 14. Stampa, p-code e compatibilita'

`print()` e' `<base> with(...)`; con `not` e' `not <base> with(...)`. Non c'e' testo del
predicato nel `.pcd`, quindi niente ricostruzione del sorgente.

Nessun cambio di testata. Un `.pcd` nuovo su un interprete vecchio si ferma su
`pcode not implemented: WITH_TYPE ...`, come per ogni p-code aggiunto; un `.pcd` vecchio gira
sull'interprete nuovo senza cambiamenti (un tipo con `with` non c'e', perche' prima non veniva
mai prodotto un `withType`).

## Risks / Trade-offs

- [Costo della `run()` annidata per ogni verifica di un tipo con `with`] -> Solo con
  `--typecheck`/`-c` e solo per i tipi che hanno `with`; il default e i tipi normali non pagano
  niente. E' lo stesso prezzo che il check paga gia' per se stesso.
- [Ricorsione illimitata di un predicato che rientra su se stesso] -> Scelta esplicita: resta
  ricorsione normale, senza guardia, come ogni altra ricorsione del linguaggio; un programma che
  la scrive esaurisce lo stack come farebbe una func ricorsiva.
- [Nomi locali non visibili nel predicato] -> Limite del modello di frame attuale (nessuna
  closure). Documentato; un nome locale produce `name not found` alla verifica.
- [Puntatore grezzo `prg` dentro `withType`] -> I programmi dei moduli sono immortali, il
  programma principale vive per tutta la `run` in cui avvengono le verifiche. `print()` non
  dereferenzia `prg`. E' un'assunzione documentata, non un nuovo modello di proprieta'.
- [`const_cast` del valore per legarlo a `this`] -> Il predicato legge soltanto (l'assegnazione a
  `this` e' un errore di sintassi); il valore e' comunque un oggetto dello stack, non memoria
  veramente const.
- [`print()` senza testo del predicato] -> `int with(...)` e' meno informativo del sorgente, ma il
  `.pcd` non porta il testo e ricostruirlo sarebbe un secondo formato da mantenere.
- [Un predicato puo' lanciare su `nil`] -> E' la semantica scelta (base prima, poi predicato); chi
  vuole il rifiuto di `nil` scrive `not`.

## Migration Plan

1. `pcodes.h`/`pcodes.c`: `P_WITH_TYPE` 127, `P_ENDWITH` 128, `MAX_PCODE` 128, due nomi in
   `pcodetxt[]`; `touch asm.c && make` per ricostruire `asm` col nuovo elenco.
2. `cpl2.gram`: le due azioni; `lemon cpl2.gram`; committare `cpl2.c`, `cpl2.h` e `cpl2.out`
   come generati.
3. `interpreter.cpp`: `withType`, `withContext`, `pcodeWithType`/`pcodeEndWith` e i `case` in
   `makePCode()`, `interpCorrente` con la guardia in `run()`, il ramo `withType` in
   `tipoCompatibile`/`tipoIs`, la firma con `interp*`.
4. Test: fixture con `.out` per assegnazione accettata/rifiutata, parametri, `result`, `is`, `nil`,
   `this` in sola lettura, predicato non booleano, stampa del tipo; i fixture esistenti con `with`
   restano compile-only.
5. `AGENTS.md` (sezione tipi dipendenti/`this`) e `todo.md` (voce 4 fra le cose fatte).
6. `make` completo e `./runtest`; i test interi girano gia' con `--typecheck`, quindi coprono la
   valutazione del predicato.

Nessuna migrazione dei dati: il formato `.pcd` non cambia e i sorgenti esistenti compilano come
prima (il p-code in piu' compare solo dove c'e' un `with`).

## Open Questions

(nessuno)
