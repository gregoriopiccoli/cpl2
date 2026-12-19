# Proposal

## Why

Da quando il `const` e' profondo (change const-profondo) un valore costante non si puo' piu' modificare,
e non c'e' modo di averne una copia modificabile: `todo.md` e `docs/moduli in cpl2.md` rimandano a un
`Copy()` che non esiste. Piu' in generale un array, un dict o un oggetto si passano sempre per
riferimento, e per lavorare su una copia indipendente bisogna ricostruirla a mano, elemento per
elemento e attributo per attributo. Serve un'operazione di copia comune ai contenitori e alle istanze,
che una classe possa ridefinire quando la copia degli attributi non basta (un identificativo univoco,
una risorsa da non condividere, una cache da svuotare).

## What Changes

- Nuovo metodo built-in **`Clone()`** di `array`, `dict` e `tuple`: restituisce una **copia profonda**
  del valore. I contenitori contenuti si copiano a loro volta, le istanze contenute si clonano (con il
  loro `Clone` se la classe lo definisce), i valori immutabili (numeri, stringhe, date, bool, enum) e
  quelli che non si copiano (funzioni, classi, tipi, moduli, `File`) restano condivisi.
- Le **condivisioni e i cicli si conservano** dentro una stessa clonazione: un elemento che compare
  due volte nell'originale compare due volte, come un solo oggetto, nella copia; un contenitore che
  contiene se stesso dà una copia che contiene se stessa.
- La copia **non e' congelata** anche se l'originale lo e' (`const`): e' il modo di avere una versione
  modificabile di una costante. Un contenitore marcato resta marcato con lo stesso tipo; uno aperto
  resta aperto.
- Nuovo **metodo speciale `Clone`** delle classi: una `func` senza parametri, controllata alla chiusura
  della classe come gli altri (`class m.C: Clone must be a func with no parameters`, non generico).
  Se la classe (o una base) lo definisce, `o.Clone()` e' una chiamata normale, e la copia profonda di
  un contenitore che contiene `o` lo chiama; il risultato deve essere un'istanza della classe di `o`
  o di una derivata (`Clone: the result is not an instance of m.C`).
- **Senza `Clone`** ogni istanza ha comunque `o.Clone()`: una nuova istanza della stessa classe con gli
  attributi copiati in profondita', **senza** eseguire `Init` ne' gli inizializzatori degli attributi;
  gli invarianti di classe si controllano sulla copia, come dopo una costruzione.
- `Clone` built-in e la copia di default sono **puri**; un `Clone` scritto in una classe segue le
  regole dei metodi (puro solo se dichiarato `pure`).
- Nessun pcode nuovo, nessun cambio di formato: `Clone` e' un metodo, raggiunto con `LOADX`. Un `.pcd`
  vecchio con un membro `Clone` di un'altra forma si ferma alla chiusura della classe: incompatibilita'
  accettata dal proprietario (non ci sono ancora programmi in giro).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `class-special-methods`: il metodo speciale `Clone`, la sua forma e la copia di default.
- `array-methods`, `dict-methods`, `tuple-methods`: il metodo `Clone()`.
- `constant-variables`: la copia di una costante non e' congelata.

## Impact

- `interpreter.cpp`: `NATIVE_METHODS(array|dict|tuple)` (`Clone`), una funzione di copia profonda
  con la mappa dei gia' copiati (`cloneProfondo`), `classObj::checkMetodiSpeciali` (`posClone`),
  `instanceObj::load` (il `Clone` di default quando la classe non lo ha), `classObj::invariantiValgono`
  sulla copia.
- `verify.cpp`: niente (`LOADX` + `CALL` sono gia' opachi); eventualmente il genere del risultato.
- Fixture nuove: `test/clonazione.cpl` (+ `.out`), `test/clonazione_err.cpl`.
- Manuali: `docs/classi in cpl2.md` (metodi speciali), `docs/tipi in cpl2.md` (metodi dei
  contenitori), `docs/moduli in cpl2.md` (la copia di una costante, togliere `Copy()` da "Cosa non c'e'
  ancora"); `AGENTS.md`, `todo.md`.
