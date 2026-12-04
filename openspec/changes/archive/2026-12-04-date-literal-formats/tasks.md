# Tasks

## 1. Scanner: letterale `#...#`

- [x] 1.1 In `parser.c`, ramo `#` di `tokenize()`: consuma il `#` iniziale e copia in `s.token`
      il letterale intero come scritto, compreso il `#` finale; se il `#` finale manca, fermati a
      fine riga. Assegna sempre `TOK_DATE_CONST` e prosegui col carattere dopo la chiusura. Il
      controllo del carattere successivo tratta anche fine riga come terminazione valida.
      Verifica: compila a mano un sorgente con `? #20261011#` e `? #2026-10-11#`; `./asm` non deve
      mostrare errori di tokenizzazione e il token non deve essere spezzato sui separatori.
- [x] 1.2 In `parser.c`, sostituisci il corpo di `emitDateConst()` con la validazione del
      letterale intero (D1 del design): esige `#` iniziale e finale, accetta solo `YYYYMMDD`,
      `YYYY-MM-DD`, `YYYY/MM/DD`, `YYYY.MM.DD` a larghezza fissa e con separatore uniforme,
      riduce a otto cifre canoniche e chiama `dateValida()`. Su errore una sola
      `diag("data non valida: %s\n", value)` con il letterale come scritto, `sState->errors++`,
      ed emissione di `DATE_CONST` per tenere bilanciata la pila.
      Verifica: `? #20261011#`, `? #2026-10-11#`, `? #2026/10/11#`, `? #2026.10.11#` compilano
      ed emettono tutti `DATE_CONST 20261011`; `? #20261011`, `? #2026-10/11#`,
      `? #2026101#`, `? #20261301#`, `? #20230229#` danno exit non 0 con una sola diagnostica;
      `? #20240229#` e `? #00010101#` compilano.

## 2. Test delle forme

- [x] 2.1 Riscrivi `test/date.cpl` aggiungendo il `#` finale a ogni letterale; `test/date.out`
      resta invariato. Verifica: `make && ./runtest` passa anche `date`.
- [x] 2.2 Crea `test/date_forms.cpl` + `test/date_forms.out`: le quattro forme in `?`, in una
      variabile `date` e in un confronto, con output `2026-10-11` per tutte e con almeno una
      forma per riga. Verifica: `make && ./runtest` passa anche `date_forms`.

## 3. Documentazione

- [x] 3.1 In `AGENTS.md`, sezione "Don't assume a construct runs": aggiorna il paragrafo sulle
      date con il letterale `#...#`, le quattro forme, il `#` finale obbligatorio e l'operando
      canonico `DATE_CONST YYYYMMDD`; chiarisci che `datetime`/`clocktime` restano fuori.
      Verifica: il testo non contraddice `openspec/specs/date-type/spec.md` e gli esempi
      documentati compilano.

## 4. Verifica complessiva

- [x] 4.1 Compila le quattro forme in quattro sorgenti distinti e confronta con `cmp` i `.pcd`
      prodotti: devono essere byte-identici (operando canonico). Verifica: nessuna differenza.
- [x] 4.2 Esegui `make && ./runtest` e verifica exit 0 con `date` e `date_forms` fra i test
      completi passati. Verifica: i `.pcd` delle fixture che non usano date restano invariati.

## Workflow follow-up

- Commit in italiano aggiungendo esplicitamente `parser.c`, `AGENTS.md`, le fixture e la cartella
  del change (mai `git add -A`). Nessuna rigenerazione di `cpl2.c`/`cpl2.h`/`cpl2.out`: la
  grammatica non cambia.
- Archiviare il change con `/opsx:archive` dopo la revisione (sincronizza `date-type`).
