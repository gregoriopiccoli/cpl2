## Context

Motivazione e scope: vedi `proposal.md`. Requisiti: `specs/subtyping`, `specs/typed-containers` e le
delta di `type-checking`, `is-operator`, `array-methods`, `dict-methods`.

Stato attuale del codice:

- I tipi sono `obj` qualsiasi, senza una base comune: `intType` ... `clocktimeType` (singleton),
  `arrayType`, `dictType`, `tupleType`, `orType`, `notType`, `withType`, `procType`, `funcType`,
  `enumType`; una classe e' un `classObj` (un `contextObj`); `any` **e'** `theNil`.
- `tipoCompatibile` (assegnazione) e `tipoIs` (`is`) riconoscono il genere del tipo con catene di
  `dynamic_cast`; `adattaTipo` usa gli oggetti sonda `theFloatSonda`/`theIntSonda`;
  `tipoAdattabile` precalcola, per parametro e risultato, se il tipo puo' cambiare un valore.
- L'aritmetica riconosce i valori con `getBaseType()` + `static_cast` (assente per `strObj`).
- Le firme esistono in tre forme: `procParm` (slot dei parametri + `defExp`) e tipo del risultato
  per le func pcode, `cppFunc` (`nomi`/`tipi`/`defs`/`ritorno`) per i built-in, `procType`/
  `funcType` (solo tipi, senza nomi ne' default) per i tipi. `PARMNAME` non e' implementato.
- `arrayObj`/`dictObj` sono vettori/mappe di `obj*` senza tipo; `ARRAY_TYPE`/`DICT_TYPE` creano un
  `arrayType`/`dictType` nuovo a ogni esecuzione.
- Le classi hanno `baseClasses` (ereditarieta') e `implementClasses` (`<a>`, oggi controllate solo
  per nome); un'istanza conosce la sua classe (`instanceObj::theClass`).

Vincoli: nessun costo in piu' senza `-c` sui percorsi caldi (`STORE_LOCAL`, chiamate: misurare
con callgrind come chiede `AGENTS.md`); `interpreter.cpp` resta una sola unita' di traduzione;
i messaggi d'errore esistenti restano quelli (`<nome>: il valore <v> non e' compatibile con il
tipo <T>`).

## Goals / Non-Goals

**Goals:**
- Una sola relazione fra tipi e una sola regola di appartenenza, senza `dynamic_cast` nel check.
- Ogni genere di tipo implementa le proprie regole in un posto solo; aggiungere un tipo (i
  generici, dopo) non deve toccare due catene.
- La firma come oggetto unico, confrontabile, riusabile dai controlli di `<a>`/`<distance>`.

**Non-Goals:**
- Rendere `-c` piu' veloce (puo' migliorare come effetto collaterale, non si misura come obiettivo).
- Cambiare la rappresentazione di `any` (`theNil`): la si gestisce ai bordi.
- Controllare i membri di `<a>` (firma dei metodi, campi): solo la relazione `<=` nominale.

## Decisions

### D1. Un'interfaccia `tipo`, non una classe base `tipoObj : obj`

I tipi implementano un'interfaccia C++ `tipo` che **non** deriva da `obj`/`GCObject`:
`intType : obj, tipo`, `classObj : contextObj, tipo`, `enumType : obj, tipo`. Cosi' `classObj`
non eredita due volte `obj` (niente diamante) e il GC non cambia. `obj` guadagna
`virtual const tipo* comeTipo() const {return nullptr;}`, che i tipi ridefiniscono: e' lo stesso
idioma di `contestoPosizionale()` e sostituisce ogni `dynamic_cast` del tipo "e' un tipo?".

L'interfaccia:

```
class tipo {
  virtual genereTipo genere() const = 0;      // BASE, UNIONE, NOT, WITH, ARRAY, DICT, TUPLE,
                                               // FIRMA, CLASSE, ENUM
  virtual bool ammetteNil() const;             // int si', int! no, unione: una alternativa
  virtual bool contieneValore(const obj* v, verifica& c) const = 0;   // v != nil
  virtual bool accettaSottotipo(const tipo* s) const = 0;            // s <= this, s gia' "semplice"
};
```

Le funzioni lavorano su `const obj*` (i tipi si confrontano per indirizzo dell'oggetto), quindi
non serve un ritorno da `tipo` a `obj`. Quando una regola deve leggere la struttura dell'altro
tipo (gli elementi di un `array`, le alternative di un'unione) controlla prima `genere()` e poi
fa uno `static_cast`, sicuro perche' ogni genere ha una sola classe.

Alternative scartate: tag numerico in `obj` + `static_cast` (piu' veloce ma sposta le regole in
uno `switch` centrale, cioe' la catena di oggi con un altro nome); `dynamic_cast` una volta sola
al caricamento con cache (non risolve la duplicazione).

### D2. Il tipo di un valore: `tipoDi()`

`obj` guadagna `virtual const tipo* tipoDi() const`, che sostituisce `getBaseType()`:
`intObj` -> `theIntType` (e cosi' gli altri valori di base, `strObj` compreso), `enumVal` -> la sua
enum, `instanceObj` -> la sua classe, `procObj`/`methObj`/`cppFunc`/`metodoLegato` -> il tipo
firma (D5), `arrayObj`/`dictObj` -> l'`arrayType`/`dictType` del marchio (D6). Tupla e contenitore
aperto non hanno un tipo proprio: rispondono con una sentinella che ne dice solo il genere
(`theArrayAperto` = `array[any]`, `theDictAperto`, `theTuplaValore`; fino a D5 anche
`theFirmaGenerica` per le proc/func), e chi controlla scende negli elementi (D3). L'aritmetica continua a confrontare il puntatore restituito (`== theIntType`).

Il tipo di un valore non nil esclude nil: `5` ha tipo `int` ma la relazione lo tratta come `int!`.
Per questo l'appartenenza di un valore non passa da `accettaSottotipo` ma da `contieneValore`
(D3), e `accettaSottotipo` si usa solo fra tipi dichiarati (elementi di contenitori marcati,
firme), dove `ammetteNil()` conta.

### D3. Due funzioni libere sopra l'interfaccia

```
bool staIn(const obj* T, const obj* v, verifica& c);      // appartenenza di un valore
bool sottotipo(const obj* S, const obj* T);                // S <= T fra tipi
```

`staIn`: `T` any (`theNil` o `nullptr`) -> vero; `v == nil` -> `c.nilAmmesso(T)` (regola
dell'assegnazione: `ammetteNil()`; regola di `is`: solo any o unione con any); `T` senza
`comeTipo()` -> assegnazione: vero (come oggi, nessun controllo), `is`: errore `non e' un tipo`;
altrimenti `T->contieneValore(v, c)`. Le regole strutturali stanno nei tipi: l'unione prova le
alternative, `T!` rifiuta nil e delega, `with` controlla il base e poi (se `c` lo consente) il
predicato, il tipo di base confronta `v->tipoDi() == this`, la classe guarda `v->tipoDi()` (D4),
la firma confronta firme (D5), array/dict: marcato -> `sottotipo(marchio, this)`, aperto ->
elementi uno per uno (con la `visita` per i cicli, come oggi), tupla -> arita' e posizioni.

`sottotipo`: normalizza prima i casi generici, poi delega al tipo di destra:

```
T any                     -> vero
S unione                  -> ogni alternativa di S <= T
T unione                  -> S <= almeno una alternativa
S, T lo stesso oggetto    -> vero          (with, classi, enum, singleton di base)
S with                    -> base(S) <= T
T with                    -> falso
S!                        -> inter(S) <= T           (escludere nil e' piu' stretto)
T!                        -> !S.ammetteNil() && S <= inter(T)
altrimenti                -> T->accettaSottotipo(S)  (array: genere ARRAY e elementi <=;
                                                       firma: D5; classe: D4; base: falso)
```

`verifica` porta la modalita': regola del nil (assegnazione o `is`), l'`interp*` per i predicati
(`nullptr` = sonda, come oggi) e la `visita` dei cicli. La promozione resta "il tipo non accetta
l'int ma accetterebbe un float qualsiasi": la domanda passa da `staIn` con `theFloatSonda`, che e'
proprio il modo di non duplicare le regole (le sonde restano, senza `dynamic_cast` attorno).
`tipoCompatibile`, `tipoIs`, `adattaTipo`
e `tipoAdattabile` diventano involucri sottili di `staIn`/`sottotipo`; i chiamanti non cambiano.

Uguaglianza fra tipi = `sottotipo` nei due sensi: e' strutturale, quindi `array[int|str]` scritto
due volte e' lo stesso tipo anche se ogni `|` crea un `orType` nuovo. Niente interning in questa
change: la memorizzazione delle istanziazioni servira' ai generici, per l'identita' delle classi
istanziate.

### D4. Classi: `derivaDa`

`classObj::derivaDa(const classObj* a)`: `this == a`, oppure una base `derivaDa(a)`, oppure una
classe di `implementClasses` `derivaDa(a)`. Copre ereditarieta' transitiva, conformita' nominale,
conformita' ereditata dalle derivate (la base e' in `baseClasses`) e transitiva sugli antenati di
`a`. `contieneValore(v)`: `v->tipoDi()` e' una classe e `derivaDa(this)`; `accettaSottotipo(s)`:
`s` classe e `s->derivaDa(this)`. Le gerarchie sono piccole: niente cache.

### D5. La firma condivisa

```
struct firma {
  bool func;                                    // func o proc
  vector<parametroFirma> parametri;             // nome (interno, -1 = senza nome), tipo, haDefault
  obj* risultato;                               // solo func
};
```

`funcType`/`procType` diventano un solo `firmaType : obj, tipo` che contiene una `firma` (il
`print()` resta quello di oggi, `(R: P...)` / `(P...)`). `makeProcOrFunc` costruisce una volta il
`firmaType` di ogni proc/func dal `procParm` (nomi, `tipoSlot`, `getDefaultExp` per `haDefault`) e
dal tipo del risultato, e lo tiene nel `procObj` (traced); `methObj`/`methFuncObj` riusano quello
del metodo; `cppFunc` lo costruisce alla registrazione da `nomi`/`tipi`/`defs`/`ritorno` (GC fermo,
come oggi la firma). `tipoDi()` di tutti questi restituisce quel `firmaType`.

`firmaType::accettaSottotipo(s)` applica le regole di `specs/subtyping` con `sottotipo` sui tipi
dei parametri (invertito) e del risultato. I parametri `@`, `...`, `*` non esistono a runtime e
restano fuori; la regola `@` invariante e' gia' scritta nel design di `purelexical.cpl` §19.3.

`PARMNAME <nome>` (pcode 82, oggi non implementato) avvolge il tipo in cima allo stack in un
marcatore `parametroNominato` (nome + tipo) che `PROC_TYPE`/`FUNC_TYPE` consumano: nessun nuovo
pcode, nessun cambio nel compilatore.

### D6. Contenitori: il marchio nell'oggetto

`arrayObj`/`dictObj` guadagnano `obj* marchio` (traced): `nullptr` = aperto, altrimenti l'
`arrayType`/`dictType` completo (cosi' `tipoDi()` non alloca). `any` come elemento resta `theNil`
dentro l'`arrayType`: "marcato any" = `marchio` non nullo con elemento `theNil`.

**Marcatura = adattamento.** `adattaTipo` e' gia' il punto in cui un valore viene cambiato prima
del check, sempre, con o senza `-c`, in `contextObj::add/store/storeSlot`, nei parametri, in
`result` e nei built-in. La marcatura vi si aggiunge: se il tipo dello slot e' (o, in un'unione,
contiene) un `array`/`dict` del genere del valore e il valore e' un contenitore aperto, lo si
marca. `tipoAdattabile` risponde vero anche per i tipi contenitore, quindi parametri `int`/`any` e
`STORE_LOCAL` senza tipo restano sul percorso veloce di oggi.

`marca(contenitore, E, verifica)`: per ogni elemento `adatta(E, e)` (promozione int -> float,
marcatura ricorsiva dei contenitori aperti annidati) e, con `-c`, `staIn(E, e)`; in caso di
rifiuto l'errore e' quello dello slot, il contenitore resta aperto. Senza `-c` si marca comunque.
In un'unione con piu' alternative contenitore (`array[array[int]|array[str]]` con `[]`) vince la
prima che accetta gli elementi.

**Scritture.** `storeslice` di array e dict, `Append`, `Insert` e `COMPR_APPEND`, se `marchio` non e'
nullo e l'elemento non e' any: `v = adattaTipo(E, v)`, poi con `-c` `staIn(E, v)`. Il messaggio
usa il tipo del contenitore come nome: `array[int]: il valore x non e' compatibile con il tipo int`.
Se l'elemento e' any si salta tutto (un confronto di puntatore).

**Built-in.** `Keys()` crea l'array con `marchio` `array[str]`, `Values()`/`ToArray()` con
`array[any]`: i tipi del risultato dei built-in (`BI_RIT_array_str`, `BI_RIT_array_any`) sono gia'
nella firma, il marchio li riusa.

### D7. Costruttore tipizzato

`arrayType::call(n, interp)` crea un `arrayObj` marcato `this` con gli `n` argomenti come
elementi (passando dalle scritture di D6); `dictType::call(n)` prende `n` valori come coppie
chiave/valore. La grammatica aggiunge

```
fact ::= ARRAY LSQ type RSQ LPAR [expr_list] RPAR.          -> ARRAY_TYPE, args, CALL n
fact ::= DICT LSQ type RSQ LPAR [dict_list] RPAR.           -> DICT_TYPE, coppie, CALL 2n
```

nessun pcode nuovo. Un alias di array e' un `arrayType` come valore di un nome, quindi `ia(1,2)` e'
un `CALL` normale. `callPerNome` sui tipi resta l'errore di default. Il conflitto LR va verificato
con lemon: `ARRAY`/`DICT` oggi non compaiono in posizione di espressione.

### D8. Errori e stampa

I messaggi di tipo restano quelli di `checkTipoLento`. Una classe usata come tipo si stampa con il
`print()` della classe, nella forma lunga `<class modulo.Nome>`: dice anche in quale modulo
cercarla (decisione dell'utente); un `firmaType` come oggi `funcType`/`procType`, con i nomi se il tipo li
ha (`(int: int x)`).

## Risks / Trade-offs

- [`is` sui contenitori marcati cambia risposta, e `test/is.cpl` ha un caso (`var array[?] a := [1]`,
  poi il ciclo) che oggi da' `true`] -> il fixture passa a `var any a`, che lascia l'array aperto e
  continua a provare i cicli; la spec lo dice esplicitamente.
- [Con `runtest` sempre in `-c`, i fixture che fanno `Append` di un valore estraneo in un array
  tipizzato (`array_methods`, la stampa `[1,2]` di `var array[float] a := [1,2]`) cambiano] -> si
  aggiornano gli `.out` insieme alla spec; nessun altro programma dell'utente e' coinvolto.
- [La marcatura dipende dall'ordine delle assegnazioni: l'errore puo' arrivare lontano dal punto
  in cui l'array e' nato] -> e' la scelta fatta; il messaggio nomina il tipo del contenitore, da
  cui si risale allo slot che lo ha marcato.
- [Costo senza `-c`: marcatura in `adattaTipo` e controllo del marchio nelle scritture] ->
  `tipoAdattabile` tiene fuori i tipi non contenitore; nelle scritture un solo test di puntatore
  per gli array aperti/any. Misurare `fib(30)`, `cnt10000000` e un ciclo di `Append` prima e dopo
  (tempo e callgrind `Ir`).
- [Contenitori ciclici nella marcatura (`a[0] := a` poi assegnato a `array[array[any]]`)] -> la
  marcatura usa la stessa `visita` di `is`: un contenitore gia' in marcatura non si ripercorre.

## Migration Plan

Nessun formato cambia: i `.pcd` esistenti girano (nessun pcode nuovo, `PARMNAME` era solo "non
implementato"). Ordine consigliato: interfaccia e relazione con i tipi di oggi (comportamento
invariato, `runtest` verde), poi classi e firme, poi contenitori marcati e costruttore. Rollback:
la change non tocca il formato, si torna al commit precedente.
