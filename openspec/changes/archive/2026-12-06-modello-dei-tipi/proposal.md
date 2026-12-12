## Why

Il check di tipo (`tipoCompatibile`, `tipoIs`, `adattaTipo` in `interpreter.cpp`) e' una catena
di `dynamic_cast` che deve scoprire ogni volta che genere di tipo ha davanti, scritta due volte
con regole diverse e con oggetti sonda per la promozione int -> float. Manca il concetto di
**sottotipo**: le classi come tipo non sono controllate (`var Px x := 5` passa con `-c`, `(x is Px)`
e' un errore), i tipi funzione accettano qualunque proc/func, e array e dict non sanno il tipo dei
propri elementi, per cui `var array[int] a := ["x"]` passa e un alias `array[any]` puo' scriverci
dentro qualunque cosa. Le prossime funzionalita' previste (generici, conformita' `<a>`/`<distance>`,
checker statico) richiedono tutte una relazione fra tipi che oggi non ha un posto dove stare.

## What Changes

- **Due relazioni al posto di una funzione**: ogni valore conosce il proprio tipo (`tipoDi`), e
  ogni tipo sa dire se un altro tipo e' suo sottotipo (`S <= T`). "Il valore sta nel tipo" diventa
  regola del nil + `tipoDi(v) <= T` + predicati `with`; assegnazione e `is` si appoggiano sulla
  stessa relazione e differiscono solo dove la spec gia' li distingue (nil). La promozione
  int -> float chiede alla stessa regola di appartenenza se il tipo accetterebbe un float.
- **Classi come tipi**: un'istanza appartiene alla sua classe e, transitivamente, alle classi da cui
  deriva (`class b(a)`) e a quelle di cui dichiara la conformita' (`class b <a>`, nominale). Vale
  con `-c` e in `is`.
- **Firma condivisa** fra tipi funzione, proc/func in p-code, metodi legati e built-in. Un tipo
  funzione accetta una funzione se: ha almeno i parametri del tipo e quelli in piu' hanno un default;
  parametri controvarianti e risultato covariante; parametri `@` nella stessa posizione e di tipo
  invariante; i nomi che il tipo da' ai parametri devono coincidere; una func si accetta dove serve
  una proc, non il contrario. `PARMNAME` (oggi `pcode not implemented`) viene implementato.
- **Array e dict reificati**: il valore porta il tipo degli elementi (per i dict, dei valori).
  Letterali e comprehension nascono `array[any]`/`dict[any]` **aperti**; il primo assegnamento a
  uno slot `array[E]`/`dict[E]` li marca `E` se sono vuoti o se tutti gli elementi passano il
  controllo; uno slot `any` non li marca, uno slot `array[any]` li marca `any`. Una volta marcati,
  `a[i] :=`, `d[k] :=`, `Append`, `Insert` e le comprehension controllano (con `-c`) e promuovono
  (sempre) l'elemento contro il tipo dell'oggetto. La marcatura avviene anche senza `-c`.
  **BREAKING**: un array marcato rifiuta, con `-c`, elementi che oggi `Append` accetta.
- **Costruttore tipizzato**: un tipo contenitore si chiama per costruire un valore gia' marcato,
  `array[int](1,2,3)`, `dict[int]("a":1, "b":2)`; gli argomenti sono sempre gli elementi. Funziona
  anche con un alias di array (`type array[int] int_a` poi `int_a(1,2)`), come una classe e' gia'
  chiamabile; un alias di dict no, perche' le coppie `k:v` non sono una sintassi di chiamata.
- **Tipi parametrici** come concetto unico (`array`, `dict` oggi, i generici domani), confrontati
  per struttura: due `array[int]` (o `array[int|str]`) scritti in punti diversi sono lo stesso tipo.
- **Varianza**: array, dict (e in futuro i generici) sono covarianti negli argomenti
  (`array[int] <= array[any]`); la scrittura resta sicura perche' si controlla contro il tipo
  dell'oggetto. Tuple covarianti per posizione. `int` non e' sottotipo di `float`.
- **`is` sui contenitori marcati** risponde per tipo (`array[any]` contenente `[1]` non e'
  `array[int]`); sugli aperti resta il controllo profondo. **BREAKING** rispetto alla spec attuale.

Fuori da questa change: classi e funzioni generiche (`class [T] c`, `id[int](10)`, un generico
senza argomenti sara' un errore), i controlli di conformita' di `<a>` e `<distance>` (che
useranno la firma e la relazione introdotte qui), i parametri `...` e `*`, il costo di `-c`.

## Capabilities

### New Capabilities

- `subtyping`: la relazione fra tipi `S <= T` e il tipo di un valore: tipi di base, unioni, `T!`,
  `with`, classi (ereditarieta' e conformita' dichiarata), tipi funzione e firme, tipi parametrici
  con la loro varianza.
- `typed-containers`: array e dict che portano il tipo degli elementi: stato aperto/marcato, regola
  di marcatura, controllo e promozione degli elementi scritti, costruttore tipizzato, tipo dei
  risultati dei metodi built-in.

### Modified Capabilities

- `type-checking`: la compatibilita' si definisce tramite `subtyping`; le classi e i tipi funzione
  sono controllati; la promozione int -> float vale anche per gli elementi di un contenitore marcato
  (oggi "gli elementi non si promuovono mai").
- `is-operator`: le classi sono tipi riconosciuti; i tipi proc/func confrontano la firma; array e
  dict marcati si verificano per tipo, gli aperti elemento per elemento.
- `array-methods`: `Append`/`Insert` controllano e promuovono contro il tipo dell'array (cade il
  requisito "gli elementi aggiunti non si controllano").
- `dict-methods`: `Keys()`/`Values()` restituiscono array gia' marcati (`array[str]`, `array[any]`);
  l'assegnazione `d[k] :=` controlla contro il tipo del dict.

## Impact

- `interpreter.cpp`: le classi dei tipi (`intType` ... `funcType`, `enumType`, `withType`) e una
  base comune; `tipoCompatibile`, `tipoIs`, `adattaTipo`, `tipoAdattabile` riscritte sulla
  relazione; `arrayObj`/`dictObj` con il tipo degli elementi; `procParm`, `cppFunc` e i tipi
  funzione sulla firma condivisa; `ARRAY_TYPE`/`DICT_TYPE` chiamabili; `PARMNAME`.
- `basetypes.h`/`cplobject.h`: `tipoDi` al posto di `getBaseType` (oggi assente per `strObj`).
- `cpl2.gram` (+ `cpl2.c`/`cpl2.h` rigenerati): `array[T](...)`/`dict[T](...)` in espressione.
- Fixture: quelli che dichiarano `var array[int] a := [...]` restano validi (controllo profondo);
  nuovi fixture per classi, tipi funzione, contenitori marcati e i relativi errori.
- `AGENTS.md`: le sezioni sul check di tipo, su `is` e sui metodi di array/dict.
