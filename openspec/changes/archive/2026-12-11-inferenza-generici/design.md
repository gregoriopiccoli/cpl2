# Design

## Context

Motivazione: vedi proposal.md. Lo stato attuale rilevante (dopo le change funzioni-generiche e
metodi-generici):

- **Chiamata di un template.** `primo([7])` compila già (`LOAD primo`, l'argomento, `CALL 1`) e arriva
  a `templateObj::call`/`callPerNome`, che danno `is generic: give its type arguments`; per un metodo a
  `templateLegato::call`/`callPerNome` (lo stesso errore); `inheritedObj::metodoDaChiamare` dà l'errore
  quando non è in un metodo generico istanziato. Sulla pila: il template in `stack[sp-n]`, sopra gli
  `n` elementi (valori, `nomeParmObj`, `refObj`, come per ogni chiamata).
- **Istanziazione.** `templateObj::istanzia(argomenti)` controlla numero, tipi e vincoli, cerca nella
  cache (confronto con `sottotipo` nei due sensi), altrimenti `istanziaFunzione`: un `contestoTipi`
  con i parametri legati e l'intestazione (dal tipo del risultato al `FUNC`/`PROC`) eseguita con
  `eseguiProgramma(..., dichiarando)`, che dichiara la func e si ferma. La firma (`firmaType`, i
  `parametroFirma` con tipo, nome, variadico, per riferimento) ha i tipi già costruiti.
- **Tipi.** Ogni tipo è un `obj` con l'interfaccia `tipo` (`genereTipo`: base, unione, not, with,
  array, dict, tupla, firma, classe, enum). Ogni valore risponde `tipoDi()`: un array aperto
  `theArrayAperto` (`array[any]`), una tupla il sentinella `theTuplaValore` (tupla vuota: non è il suo
  tipo). Una classe istanziata ha `origine` (il template) e i parametri come membri.
- Il compilatore non conosce i tipi: l'inferenza può stare solo a runtime.

## Goals / Non-Goals

**Goals:**
- `f(args)`, `o.m(args)`, `m(args)` nel corpo, `inherited.m(args)`, `A.m(args)` inferiscono;
- la chiamata inferita è esattamente quella esplicita con gli argomenti dedotti;
- nessuna modifica a compilatore, grammatica, p-code, `verify`; nessun costo su chiamate esplicite e
  normali.

**Non-Goals:**
- argomenti di tipo in parte scritti;
- inferenza dal tipo atteso del risultato (`var int x := crea()`);
- unioni o antenati comuni come risultato di un conflitto;
- il costruttore delle classi generiche;
- una cache per punto di chiamata.

## Decisions

### D1. Lo schema della firma: l'intestazione eseguita con i segnaposti
Alla prima chiamata inferita il template costruisce il suo **schema**: un `contestoTipi` con ogni
parametro di tipo legato a una `variabileTipo` (nuovo `obj` + `tipo`, con l'indice del parametro;
`contieneValore` e `accettaSottotipo` falsi, così le sonde di `makeProcOrFunc` come `tipoAdattabile`
non deducono niente), poi l'intestazione con `eseguiProgramma(..., dichiarando)` come
`istanziaFunzione`. Dalla func dichiarata si prende la `firmaType` e la si conserva in
`templateObj::schema` (tracciato); la func non va in cache. Se l'intestazione fallisce (un tipo
inesistente) l'errore è quello della dichiarazione, come per l'istanziazione esplicita, e lo schema
non resta.

Alternativa scartata: un valutatore del p-code dei tipi (come `valutaTipi` in `verify.cpp`):
duplicherebbe la costruzione dei tipi e la risoluzione di alias e nomi di modulo.

### D2. `GENERIC_INST` con un segnaposto: un modello
Nell'intestazione eseguita per lo schema, `pila[T]` arriva a `istanzia` con un segnaposto (anche
dentro un tipo, `pila[array[T]]`). In quel caso `istanzia`, **prima** dei controlli, restituisce un
`modelloIstanza` (template + argomenti, `obj` + `tipo` di genere classe, tracciato) e non tocca vincoli
né cache. Il controllo "contiene un segnaposto" scende nei tipi composti; costa solo quando
`istanzia` è chiamata, mai sul percorso delle chiamate.

### D3. Il confronto
`deduci(tipoParametro, valore, legami)`:
- `variabileTipo k`: lega `k` al tipo del valore (`tipoDi()`; per una tupla la `tupleType` dei tipi
  degli elementi, costruita al momento); `nil` niente;
- `notType`: scende nella base;
- `arrayType`/`dictType`: se il valore è un contenitore del suo genere marcato, `deduciTipo(elemento,
  elemento del marchio)`; se è aperto, `deduci` per ogni elemento (valore del dict);
- `tupleType`: con una tupla della stessa lunghezza, per posizione;
- `modelloIstanza`: con un'istanza, cerca nella gerarchia della sua classe quella con `origine` = il
  template del modello (`classeDelTemplate`, che già esiste, senza errore se manca) e deduce ogni
  argomento del modello dal parametro di tipo corrispondente della classe trovata (`deduciTipo`);
- ogni altro tipo (unione, firma, with, base, classe): niente.

`deduciTipo(tipoParametro, tipo)` è lo stesso confronto fra due tipi (per i marchi, i `@v` e le
classi istanziate): `variabileTipo` lega, `array`/`dict`/tupla/`not`/modello scendono, il resto niente.

**Unione dei legami** (`lega`): il primo legame si registra; un secondo uguale (`sottotipo` nei due
sensi) non cambia niente; `int` con `float`, in qualunque ordine, dà `float`; altrimenti
`cannot infer T of func m.f: <primo> and <secondo>` (i tipi con `nomeArgomento`, come negli altri
messaggi dei generici). Gli argomenti si visitano nell'ordine dei parametri, i variadici per ultimi
nel loro ordine.

### D4. La chiamata inferita
`templateObj::call(n, i)` / `callPerNome(n, i)`, oggi solo l'errore, diventano (classe: resta
l'errore):
1. lo schema (D1);
2. l'abbinamento degli elementi della pila ai parametri dello schema: per posizione (`call`), oppure
   `abbinaArgomenti` con nomi, `posVA`, `posVD` e `perRif` dello schema (`callPerNome`), che legge la
   pila senza modificarla; i suoi errori (`parameter 'y' not found calling primo`) nominano il
   template;
3. `deduci` per ogni parametro passato (un `refObj` con `deduciTipo` sul tipo dichiarato dello slot);
4. un parametro di tipo senza legame: `cannot infer T of func m.f: give its type arguments`;
5. `f=istanzia(legami)` (numero, vincoli, cache come la chiamata esplicita), `stack[sp-n]=f`, poi
   `f->call(n,i)` o `f->callPerNome(n,i)`.

Tutto sta in funzioni `noinline` nuove: `procObj::call`, `pcodeCall`, `initParms` non cambiano.
Durante l'inferenza template, argomenti e funzione istanziata sono sulla pila o in cache; i tipi
costruiti al momento (tuple) e i legami si tengono in un `lockgc_ptr`/vettore tracciato finché
`istanzia` non ritorna.

### D5. Metodi
- `templateLegato::call`/`callPerNome`: come D4 sul suo template, poi `lega(f)` (il metodo legato
  all'istanza) al posto del template legato sulla pila.
- `m(x)` nel corpo e `inherited.m(x)`/`A.m(x)` producono già un `templateLegato`: inferiscono senza
  altro.
- `inheritedObj::metodoDaChiamare`: in un metodo generico istanziato riusa gli argomenti correnti
  (invariato); altrimenti restituisce il `templateLegato` (oggi l'errore), che inferisce alla chiamata.

### D6. `verify`
Nessuna modifica: una `CALL` su un valore che non è una func del modulo letta con
`LOAD_LOCAL`/`LOAD_MODULE` resta opaca (un template letto per nome lo è già).

## Risks / Trade-offs

- **L'istanziazione dipende dai valori.** `id(x)` con `var any x` istanzia `id[int]` o `id[str]` a
  seconda del valore: è coerente con un linguaggio dinamico, ma in un ciclo con valori eterogenei
  crea più istanziazioni (tutte in cache). Documentarlo.
- **Costo per chiamata inferita**: abbinamento, confronto e ricerca in cache (oggi ~530 `Ir` per la
  sola cache). Chi chiama in un ciclo stretto scrive gli argomenti o assegna l'istanziazione a una
  variabile; una cache per punto di chiamata resta un miglioramento possibile.
- **Lo schema esegue l'intestazione**: un tipo `with` nella firma non esegue il predicato (come oggi
  alla dichiarazione), ma un nome di modulo nella firma si legge alla prima chiamata inferita, quindi
  un tipo definito dopo la func ma prima della chiamata funziona, come nell'istanziazione esplicita.
- **`T` legato a un array aperto è `array[any]`**: `id([1])` istanzia `id[array[any]]`, non
  `id[array[int]]`. È la regola del tipo del valore; chi vuole l'altro scrive l'argomento.
