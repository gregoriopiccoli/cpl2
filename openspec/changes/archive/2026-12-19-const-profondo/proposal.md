# Proposal

## Why

`const` oggi e' superficiale: impedisce di riassegnare il nome, ma `const array[int] a := [1,2]`
seguito da `a[0] := 9` o `a.Append(3)` funziona (spec `constant-variables`, "Il const è
superficiale"). Cosi' una costante non e' costante: due letture dello stesso nome possono vedere
contenuti diversi, e una funzione `pure` che legge una costante di modulo puo' dare risultati diversi
fra due chiamate con gli stessi argomenti (todo 45). Il proprietario ha deciso (2026-12-19) che
`const` diventa **profondo** e che lo si realizza **congelando il valore**.

## What Changes

- **BREAKING (sorgenti)**: `const` (anche `var ... const` e gli attributi costanti) congela il valore
  alla dichiarazione, ricorsivamente: array, dict e istanze, e cio' che contengono (elementi, valori,
  attributi, elementi delle tuple). Ogni modifica successiva del valore congelato e' un errore a
  runtime, da qualunque nome o alias passi: `a[0] := 9`, `a.Append(3)`, `d["k"] := 1`, `d.Remove("k")`,
  `o.x := 1`, e anche un metodo dell'istanza che scrive un suo attributo.
- Messaggi: `array: the value is constant and cannot be modified` (e `dict:`, e per i metodi
  built-in il nome del metodo: `Append: the value is constant and cannot be modified`), per un
  attributo `x: the instance is constant and cannot be modified`.
- Non si congelano i valori che non hanno contenuto modificabile o che non sono dati: numeri,
  stringhe, date, bool, tuple (gia' immutabili: si congela il loro contenuto), funzioni, classi,
  tipi, moduli, enum, `File`.
- Il congelamento e' del **valore**, irreversibile e visibile da ogni alias: `var any b := [1]`,
  `const any c := b`, poi `b[0] := 2` e' un errore.
- Funzioni pure: leggere una costante di modulo e' ora stabile (todo 45 fatta); la regola del
  compilatore non cambia.
- **P-code**: `CONST` e `STORE_INIT` di un attributo costante cambiano significato, quindi
  `PCODE_VERSIONE` passa a **`0.0.3`**. L'interprete carica anche i `.pcd` `0.0.2` traducendo a
  load time `CONST` e `STORE_INIT` nelle loro forme superficiali (codici interni), cosi' che un
  programma `0.0.2` giri con il comportamento con cui e' stato compilato. `verify` accetta entrambe.
  `--jit` ricompila un `0.0.2` che ha il `.cpl` accanto (intestazione diversa, regola esistente). Il
  `0.0.1` resta rifiutato.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `constant-variables`: il const profondo sostituisce il const superficiale.
- `pcode-format`: la versione `0.0.3` e il caricamento della `0.0.2`.
- `pure-functions`: la lettura di una costante di modulo e' stabile.

## Impact

- `interpreter.cpp`: `congela(obj*)` ricorsiva; un bit "congelato" in `arrayObj`/`dictObj`; le
  istanze congelate passano a una copia privata del layout con `FLAG_COSTANTE` sugli attributi;
  `pcodeConst`/`pcodeStoreInit` con le forme profonda e superficiale; `loadPcd` con la tabella delle
  versioni; i built-in che modificano (`Append`, `Insert`, `Remove`, `Clear`).
- `pcodes.h` (`PCODE_VERSIONE`), `verify.cpp` (versioni accettate), `jit.cpp` (nessun cambio:
  l'intestazione attesa e' quella corrente).
- Fixture: `test/pcd_vecchi/const_0_0_2.pcd` + `.out` (scritto dal compilatore **prima** della
  change), `test/costanti.cpl` (il caso superficiale diventa errore), nuovi casi in
  `test/costanti.cpl`/`test/costanti_classe.cpl`, `test/funzioni_pure.cpl`.
- Manuali: `docs/tipi in cpl2.md` o dove e' documentato `const`, `docs/classi in cpl2.md` (attributi
  costanti), `docs/contratti in cpl2.md` (funzioni pure); `AGENTS.md`, `todo.md` (45).
