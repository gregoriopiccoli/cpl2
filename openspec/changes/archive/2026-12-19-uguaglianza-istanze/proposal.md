# Proposal

## Why

Oggi `=` e `<>` fra due istanze sono l'errore `eq not implemented`, anche quando le due istanze sono la
stessa (`p = p`). Cosi' una legge come `distanza(p, q) = 0 implies p = q` non si scrive (change
leggi-e-test, che ha rimandato qui l'uguaglianza), un `assert` non puo' confrontare due oggetti e
`a.Eq(b)` scritto a mano non si usa con gli operatori. Serve un'uguaglianza che la classe definisce,
come `Init` definisce la costruzione e `Slice` l'indicizzazione.

## What Changes

- Nuovo metodo speciale **`Eq`**: una `func` con un parametro, controllata alla chiusura della classe
  come `Init`/`Slice`/`Storeslice` (`class m.C: Eq must be a func with one parameter`, non generico).
- `a = b` con `a` istanza di una classe che ha `Eq` (propria o ereditata) chiama `a.Eq(b)`; `a <> b` e'
  `not a.Eq(b)`. Il risultato deve essere un bool (`Eq: the result is not a bool: <v>`). Decide
  l'operando sinistro: `1 = p` resta l'errore degli int.
- Senza `Eq`, `=` fra un'istanza e un altro valore e' l'**identita'**: vero solo per la stessa
  istanza, mai un errore (come le enum).
- `Eq` **non e' obbligatoriamente `pure`** (deciso dal proprietario): in un contesto puro (`pre`,
  `post`, `assert`, leggi a una riga, func `pure`) la chiamata implicita non e' controllata, come gli
  accessori e `Slice` oggi.
- `verify`: `=`/`<>` con un operando sinistro che puo' essere un'istanza contano come una chiamata
  (effetti, risultato sconosciuto), perche' `Eq` puo' eseguire codice qualunque.
- Nessun pcode nuovo, nessun cambio di formato del p-code: un `.pcd` vecchio che confronta istanze
  smette di fermarsi con `eq not implemented` e usa la nuova regola.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `class-special-methods`: il metodo speciale `Eq`, la sua forma e l'identita' quando manca.
- `comparison-operators`: un'istanza a sinistra di `=`/`<>`.
- `contract-verifier`: `=`/`<>` su un'istanza contano come una chiamata.

## Impact

- `interpreter.cpp`: `classObj::checkMetodiSpeciali` (`posEq`), `instanceObj::eq` (nuovo override,
  chiamata come `instanceObj::slice` sullo stack di `interpCorrente`).
- `verify.cpp`: `uguale()` e il caso `P_EQ`/`P_NE` di `passo()`.
- Fixture nuove o estese: `test/metodi_speciali.cpl`, `test/metodi_speciali_err.cpl`,
  `test/uguaglianza.cpl`, `test/leggi.cpl` (la legge con `p = q`), `test/verifica/`.
- Manuali: `docs/classi in cpl2.md` (metodi speciali), `docs/tipi in cpl2.md` (confronti),
  `docs/leggi in cpl2.md` (togliere il limite), `docs/verify in cpl2.md`; `AGENTS.md`, `todo.md` (38).
