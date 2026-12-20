# Proposta: serializzazione degli oggetti in file di testo

## Why

cpl2 non ha modo di salvare un valore (un oggetto con i suoi attributi, array, dizionari, riferimenti
condivisi e cicli) e di rileggerlo: oggi si scrive a mano, riga per riga, con `file.File`. Il vecchio
interprete `cpl` ha un formato di testo per questo, e i file devono restare compatibili. Le note di
progetto (formato, decisioni D1-D8) sono in `serialization.cpl`, alla radice del repository.

## What Changes

- Due nuovi metodi di `file.File`: `f.Save(value)` scrive un valore serializzato nella posizione
  corrente di un file aperto in scrittura, `f.Retrieve()` legge il valore che comincia alla riga
  corrente di un file aperto in lettura. Un file puo' contenere piu' valori, uno dopo l'altro, e
  righe scritte con `WriteLine`.
- Il formato di testo, compatibile con `cpl` (niente rientri, niente intestazione):
  - una riga per valore semplice, riconosciuto dal primo carattere: `nil`, `true`, `false`, numeri
    che cominciano con `+`, `-` o una cifra (`+inf`, `-inf`, `+nan` per i float speciali), stringhe
    `"testo` senza virgoletta di chiusura (con `\n`, `\r`, `\\`), date `#2026-12-20`, istanti
    `#2026-12-20 10:30:00.250` e ore `#10:30:00` senza `#` finale, valori di enum `e m.colore.rosso`;
  - array `[` ... `]`, dizionari `{` chiave valore ... `}` (chiavi in ordine), tuple `|>` ... `>|`
    (nuove: `cpl` non ha tuple); vuoti su una riga: `[]`, `{}`, `||`;
  - istanze `i <modulo>.<classe>`, poi una riga `nome=valore` per attributo in ordine alfabetico,
    chiuse da una riga `I`;
  - riferimenti `O<n>`: istanze, array, dizionari e tuple sono numerati in ordine di incontro, e la
    seconda volta si scrive `O<n>`, cosi' oggetti condivisi e cicli si salvano e si rileggono
    identici.
- In lettura un'istanza si costruisce senza `Init`, con gli inizializzatori degli attributi, poi gli
  attributi salvati con le regole di un'assegnazione (promozione, marcatura dei contenitori, `-c`);
  un attributo che la classe non ha e' un errore; gli invarianti di classe si controllano alla fine.
  Il modulo di una classe non ancora caricato si carica come un `import` (anche quello di un
  programma principale: il rischio e' documentato).
- Un valore che non si puo' salvare (funzioni, classi, tipi, moduli, errori, file, istanze di classi
  generiche) e' un errore che dice dove si trova nel valore.
- Nuovo tipo `file.MemFile`: un file in memoria, **sottotipo di `file.File`** (si passa dove e'
  richiesto un `File`), con tutti i metodi di `File` e in piu' `SetText(text)` e `Text()`.

## Capabilities

### New Capabilities

- `value-serialization`: il formato di testo dei valori, `Save` e `Retrieve`, i riferimenti, la
  ricostruzione delle istanze e gli errori.

### Modified Capabilities

- `file-module`: il tipo `file.MemFile`, sottotipo di `file.File`, con `SetText` e `Text`; i metodi
  `Save` e `Retrieve` di `File` (rimandano a `value-serialization`).

## Impact

- `interpreter.cpp`: il modulo nativo `file` (un'interfaccia comune a file su disco e in memoria, il
  tipo `MemFile`, i metodi `Save`/`Retrieve`); il serializzatore e il lettore; un `enumType` che
  ricorda dove e' dichiarato (modulo o classe), per scrivere `e m.colore.rosso`.
- Nessun cambiamento del p-code, della grammatica o del compilatore; `verify` vede le chiamate come
  opache (come gli altri metodi di `File`).
- Manuali: `docs/moduli in cpl2.md` (il modulo `file`) e una sezione sulla serializzazione;
  `serialization.cpl` resta come nota di progetto.
- Fixture nuove in `test/`.
