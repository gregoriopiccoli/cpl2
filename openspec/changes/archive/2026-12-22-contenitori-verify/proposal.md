# Proposta: verify controlla le scritture nei contenitori

## Why

Due controlli dell'interprete sulle scritture nei contenitori mancano a `verify` (`verify.cpl` 2.7 e
3.7):

- **Il tipo degli elementi** (con `-c`): un array o un dict marcato (`array[int]`) accetta solo
  elementi del suo tipo. `a[0] := "x"`, `a.Append("y")`, `a.Insert(0, "y")`, `d[k] := v` su un
  contenitore marcato si fermano con `array[int]: value x is not compatible with type int`. `verify`
  oggi modella `STORESLICE` (indice, lunghezza) ma non guarda il valore scritto, e `Append`/`Insert`
  controllano solo i propri parametri (`any`).
- **Il `const` profondo** (sempre, anche senza `-c`): un contenitore raggiunto da una costante è
  congelato, e `k.Append(3)` o `k[0] := 3` si fermano con `Append: the value is constant and cannot be
  modified` / `array: the value is constant and cannot be modified`, e `o.x := v` su un'istanza
  costante con `x: the instance is constant and cannot be modified`. `verify` non lo sa.

## What Changes

- **`type of element`**: una scrittura di un elemento (`a[i] := v`, `d[k] := v`, `Append`, `Insert`) su
  un contenitore di genere `#array`/`#dict` dà l'obbligo, vero quando il valore entra nel tipo degli
  elementi del **marchio** del contenitore.
- **Il marchio** si conosce esattamente per un contenitore costruito nell'unità e poi memorizzato in uno
  slot tipizzato (è lo slot che lo marca), o costruito con un costruttore tipizzato (`array[int](...)`);
  per un contenitore letto da uno slot di tipo `array[T]` il marchio è `array[T]` **o un suo sottotipo**:
  un valore che non entra in `T` è certamente un errore (`refuted`), uno che entra è un'**ipotesi
  segnalata** (il marchio è quello dichiarato).
- **`modifiable`**: una scrittura (le stesse, più `Remove`/`Clear` e `o.x := v` su un'istanza) su un
  valore congelato. Un valore è certamente congelato se viene da una costante (`const`, attributo
  costante, un elemento di un contenitore congelato), certamente no se è stato costruito nell'unità (un
  letterale, un costruttore, una comprensione, `Clone()`) e non è passato da una costante; altrimenti
  "non congelato" è un'ipotesi segnalata.
- **Ipotesi segnalate sui contenitori**: un obbligo che vale solo grazie a loro è `proved assuming
  containers`, nascosto senza `--all` come le altre ipotesi, contato nel riepilogo.

**Fuori:** il valore degli elementi (dopo `a[0] := 1`, `a[0]` è ancora un valore qualunque), i
contenitori aperti (nessun marchio: nessun controllo, come l'interprete), le tuple (mai marcate, non
scrivibili), `MULTISTORESLICE`, la marcatura per adattamento di un contenitore aperto in un'unione
(quale alternativa: `verify.cpl` 2.8).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: gli obblighi `type of element` e `modifiable`, le ipotesi sui contenitori.

## Impact

- `verify.cpp`: `Val` con il marchio (esatto o limite superiore) e lo stato di congelamento; `STORESLICE`
  e le chiamate ai metodi mutanti (`Append`, `Insert`, `Remove`, `Clear`, `chiamataBuiltin`), `STOREX`
  su un'istanza, `CONST`/`STORE_INIT`, `segnaClasse` (oggi lascia cadere gli elementi di un letterale
  memorizzato: ora registra anche il marchio), il riepilogo e la seconda interrogazione con le ipotesi.
- Fixture nuova `test/verifica/contenitori_scritture.cpl`, casi in `controesempi.cpl`; cambiano i `.ver`
  con scritture in contenitori (`indici_chiavi`, `contenitori`, `domini_builtin` e altri, da rivedere).
- `docs/verify in cpl2.md` (tabella degli obblighi, 4, 5.5), `verify.cpl` 2.7 e 3.7, `AGENTS.md`.
