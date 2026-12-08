# Proposta: verificatore dei contratti

## Why

cpl2 ha già i contratti (`pre`, `post`, `assert`, `assume`) e i tipi dichiarati, ma li controlla
solo a runtime. Il progetto (`typedhole.cpl` §0 e §7) prevede una **verifica graduale**: ogni
controllo è dimostrato, confutato o "non so", e quello che non si dimostra resta un controllo a
runtime. Le premesse sono pronte:
- il p-code porta righe, tipi, nomi risolti per posizione, confini di funzione, e i `post` già
  spostati in fondo al corpo;
- dopo `nomi-dichiarati-costanti`, `LOAD_LOCAL f` + `CALL` indica proprio la `func f` dichiarata;
- dopo `interi-64-bit` e `interi-senza-trabocco`, `int` ha una semantica esatta a 64 bit (risultato
  matematico oppure errore).

Questo è il primo passo: un programma separato che legge il `.pcd` e dimostra, una funzione alla
volta, i contratti e gli errori a runtime prevedibili su `int` e `bool`, passando le formule a un
solver SMT.

## What Changes

- Nuovo binario `verify` (`verify.cpp`, C++17, standalone come `asm`): `./verify prog.pcd`.
  Legge il p-code, non lo esegue e non scrive file.
- Gli **obblighi** di dimostrazione sono, per ogni punto del programma:
  - `assert`;
  - `post`;
  - il `pre` della funzione chiamata, a ogni chiamata risolta;
  - `overflow` di `+ - *`, del meno unario e di `/`/`div`;
  - `division by zero` di `/ div mod`;
  - `operand`: gli operandi di un'operazione aritmetica o di un confronto d'ordine non sono `nil`;
  - `type`: il typecheck di ogni scrittura in uno slot `int`, `int!`, `bool`, `bool!`
    (variabili, `result`, parametri a una chiamata risolta).
- Le **ipotesi** sono:
  - i `pre` e i tipi dichiarati dei parametri;
  - `assume`;
  - le condizioni dei rami;
  - i `post` delle funzioni chiamate.
- **Esiti**: `proved`, `refuted` (con un controesempio esatto) o `not proved` (con un possibile
  controesempio, quando c'è).
- **Uscita**: su stdout una riga per ogni obbligo non dimostrato, nella forma
  `<modulo>:<riga>: <obbligo> <esito>`, poi un riepilogo. `--all` stampa anche i dimostrati.
- **Codice d'uscita**: 0 se nessun obbligo è confutato, 1 se almeno uno lo è, 2 per errori d'uso,
  di caricamento o del solver.
- Il **solver** è Z3, lanciato come processo esterno in SMT-LIB2: `z3` nel `PATH`, oppure
  `--solver <percorso>`. Non serve per compilare, solo per verificare.
- Fuori dal frammento modellato (stringhe, contenitori, campi, float, date, `with`, chiamate non
  risolte) i valori sono **opachi**. La verifica resta corretta (sound): approssima e risponde
  `not proved`.
- Cicli: senza `invariant` (oggi un `COMMENT`), le variabili assegnate nel corpo perdono il loro
  valore all'ingresso del ciclo. Gli `invariant` sono il passo successivo.

## Capabilities

### New Capabilities

- `contract-verifier`: il programma `verify`, gli obblighi, le ipotesi, gli esiti e i limiti del
  primo frammento.

### Modified Capabilities

Nessuna. Il linguaggio, il compilatore e l'interprete non cambiano.

## Impact

- Nuovi file: `verify.cpp`, `verify_test.sh` (fuori dal Makefile come `repl_test.sh`) e le
  fixture `test/verifica/*.cpl` + `*.ver`. `runtest` non scende nelle sottodirectory, quindi non
  le vede.
- `Makefile`: target `verify` (`c++ -std=c++17 -g -O2 verify.cpp`), che dipende da `pcodes.h`,
  `pcodes.c` e `cli.c`.
- `AGENTS.md`: sezione su `verify`.
- Prerequisito: Z3 installato (`apt install z3`). Su questa macchina oggi non c'è.
- Dipende da `interi-64-bit` e `interi-senza-trabocco`, da applicare prima, in quest'ordine.
