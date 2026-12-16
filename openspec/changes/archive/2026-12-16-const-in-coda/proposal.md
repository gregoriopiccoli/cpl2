# Proposal: const in coda

## Why

`cpl2` deve poter compilare il più possibile del codice scritto per `cpl`, la versione precedente,
dove una costante si dichiara con `const` **in coda** alla dichiarazione (`var int k := 10 const`).
Oggi quella forma è un errore di sintassi: la change variabili-const l'ha tolta, quando la forma
`const T x := ...` ha preso il posto di `var`, perché allora non era mai girata. Ora serve di nuovo,
come sinonimo esatto della forma con `const` davanti, così come `local` si scrive in coda.

## What Changes

- `const` torna ammesso in coda a una dichiarazione `var`, nella stessa posizione di `local`:
  `var int k := 10 const`, `var int a := 1, b := 2 const`, con `local` in qualunque ordine
  (`var int k := 1 const local`, `var int k := 1 local const`). Vale per tutti i nomi della lista.
- La forma in coda è **equivalente** a `const` davanti: stessi controlli (ogni nome ha un valore,
  `constant 'b' needs a value`), stesso divieto di assegnazione, nei blocchi, nei cicli, nelle
  funzioni e nel corpo di una classe (attributo costante), e **lo stesso p-code**, byte per byte.
- Dentro la lista un inizializzatore che assegna (o passa per `@`) un nome della stessa lista già
  dichiarato è l'errore `'a' is a constant and cannot be assigned` anche con `const` in coda, come
  con `const` davanti.
- `const` ripetuto (`const int k := 1 const`, `var int k := 1 const const`) è l'errore contato
  `'const' is repeated`; `local` ripetuto diventa `'local' is repeated` (oggi è un errore di
  sintassi).
- **BREAKING (solo per le spec)**: cade il requisito "La forma var ... const non esiste più". Nessun
  sorgente che compila oggi cambia significato o p-code.
- Nessun pcode nuovo, nessun cambio di formato: niente bump di `PCODE_VERSIONE`, interprete e
  `verify` invariati.

## Capabilities

### New Capabilities

Nessuna.

### Modified Capabilities

- `constant-variables`: la dichiarazione `const` ammette anche `const` in coda a `var`
  (equivalente, stesso p-code); cade il requisito che ne faceva un errore di sintassi; un
  modificatore ripetuto è un errore.
- `local-names`: `local` si può combinare con `const` in coda, in qualunque ordine.

## Impact

- `cpl2.gram`: il nonterminale `local` di `vardecl` diventa una lista di modificatori (`local`,
  `const`), come `modif_funz` per func/proc; un'azione all'inizio della lista `var`. Rigenerare
  `cpl2.c`/`cpl2.h` (zero conflitti).
- `parser.c`: le azioni di `var_list` registrano dove inserire `CONST`, i nomi senza valore e le
  assegnazioni ai nomi della lista; alla fine di `vardecl`, con `const` in coda, il p-code si
  completa come se `const` fosse stato davanti.
- `emit.c`: una funzione per inserire una riga di p-code in una posizione del buffer.
- Fixture: `test/costanti.cpl`, `test/costanti_err.cpl`, `test/costanti_classe.cpl`,
  `test/nomi_locali.cpl` (casi nuovi); `AGENTS.md`.
- Interprete, `verify`, formato `.pcd`: invariati.
