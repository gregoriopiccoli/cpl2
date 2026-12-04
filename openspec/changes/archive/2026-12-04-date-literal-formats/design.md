# Design

## Context

Vedi `proposal.md`. Stato attuale rilevante:

- `tokenize()` in `parser.c` ha gia' un ramo `#`: consuma il `#` iniziale, legge cifre e `_`,
  mette in `s.token` solo le cifre e assegna `TOK_DATE_CONST`. Poi, se il carattere successivo
  non e' in `separators`, diagnostica `costante data terminata male`. Non esiste alcuna nozione
  di `#` di chiusura, quindi `#20261011#` produce un errore e `#2026-10-11#` viene spezzato.
- L'azione `fact ::= DATE_CONST(value)` chiama `emitDateConst()` (in `parser.c`) che valida il
  calendario con `dateValida()` e, se la data non e' valida, fa `diag("data non valida: #%s\n", value)`,
  incrementa `sState->errors` ed emette comunque `DATE_CONST` per tenere bilanciata la pila.
- `pcodeDateConst` (`interpreter.cpp`) analizza l'operando con `parseDateConst()`: esattamente
  otto cifre. Non va toccato finche' l'operando resta canonico.
- `parse()` copia in `malloc` i token `INT_CONST`, `STR_CONST`, `FLOAT_CONST`, `DATE_CONST`, `ID`:
  il token data e' gia' in elenco, quindi il nuovo testo piu' lungo non richiede modifiche.
- Lo scanner e' orientato alla singola riga e non ha accesso a `parserState`: non puo' contare un
  errore nel codice di uscita.

## Goals / Non-Goals

**Goals:**

- Accettare `#20261011#`, `#2026-10-11#`, `#2026/10/11#`, `#2026.10.11#` come quattro forme
  equivalenti, con `#` finale obbligatorio.
- Lasciare `DATE_CONST <YYYYMMDD>` e l'interprete esattamente come sono: le quattro forme
  producono lo stesso operando canonico.
- Una sola diagnostica per letterale non valido, contata nel codice di uscita.

**Non-Goals:**

- `datetime`, `clocktime`, forme a larghezza variabile, separatori misti, `_` nelle date.
- Modifiche a `cpl2.gram`, `cpl2.c`, `cpl2.h`, `cpl2.out`, `pcodes.h`, `pcodes.c` o
  `interpreter.cpp`.
- Accettare la vecchia forma `#20261011` senza `#` finale.

## Decisions

### D1 — Lo scanner raccoglie il letterale intero, la grammatica lo valida

Il ramo `#` di `tokenize()` diventa un semplice estrattore lessicale: consuma il `#` iniziale e
copia nel token il testo del letterale **come scritto**, compreso il `#` finale, fermandosi al
primo `#` di chiusura o a fine riga. Se il `#` finale c'e', il token e' `#<contenuto>#`; se manca,
il token e' `#<contenuto>` fino a fine riga. In entrambi i casi assegna `TOK_DATE_CONST` e
prosegue col carattere dopo la chiusura. Il controllo "il carattere dopo il letterale e' un
separatore" resta, ma tratta anche fine riga (`'\0'`) come terminazione valida.

La validazione e la canonicalizzazione stanno nell'azione della grammatica, in
`emitDateConst()`:
1. esige `value[0]=='#'` e l'ultimo carattere `'#'` (altrimenti `#` finale mancante);
2. estrae il corpo fra i due `#`;
3. accetta solo `^[0-9]{4}[0-9]{2}[0-9]{2}$` oppure le stesse cifre con un solo separatore
   uniforme `-`, `/` o `.` fra anno, mese e giorno;
4. riduce il corpo alle otto cifre canoniche `YYYYMMDD`;
5. applica `dateValida()` (calendario, invariato) e chiama `emit_s(P_DATE_CONST, canoniche)`.

Su qualunque fallimento: `diag("data non valida: %s\n", value)` (il letterale come scritto, con i
`#`), `sState->errors++`, ed emissione di `DATE_CONST` con il corpo ripulito o, se non
canonicalizzabile, con il testo grezzo: serve solo a tenere bilanciata la pila, il `.pcd` non
viene usato perche' il compilatore esce con errore. Una sola diagnostica, quindi nessun doppio
messaggio fra scanner e azione.

Alternativa scartata: validare nello scanner. `tokenize()` non ha `parserState`, quindi non
potrebbe contare l'errore nel codice di uscita (stesso motivo di D2 del change precedente sulle
date) e servirebbe un flag di stato per non far diagnosticare anche l'azione.

### D2 — Quattro forme a larghezza fissa, separatore uniforme

Le forme sono esattamente quelle dell'esempio: anno 4 cifre, mese 2, giorno 2, con separatore
assente oppure `-`, `/`, `.` ripetuto uguale. Non si accettano `#2026-1-1#`, ne' `#2026-10/11#`,
ne' `_` (che oggi lo scanner date elimina silenziosamente): sono tutte forme fuori dalla richiesta
e rifiutarle rende la regola una sola, verificabile. L'anno `0000` resta ammesso, come oggi.

### D3 — L'operando del p-code resta canonico

`DATE_CONST` continua a portare otto cifre senza separatori: `asm` mostra sempre
`DATE_CONST 20261011`, l'interprete non cambia e i `.pcd` di sorgenti equivalenti restano
byte-identici qualunque forma si sia scritta. La validazione di calendario resta condivisa in
spirito con `parseDateConst()`, che continua a proteggere i `.pcd` scritti a mano.

### D4 — Test e documentazione

`test/date.cpl` viene riscritto con il `#` finale su ogni letterale (stesso `.out`, che non
cambia). Nuova fixture `test/date_forms.cpl` + `.out` che compila ed esegue le quattro forme,
verificando con `?` che stampino tutte `2026-10-11`; i casi d'errore (`#` mancante, separatore
misto, cifre sbagliate, calendario invalido) restano verificati a mano, come per gli altri errori
di compilazione. `datetime.cpl` nella radice resta un file di appunti: non e' in `test/`, ha una
dichiarazione duplicata di `d1` e non viene trasformato in test. `AGENTS.md` aggiorna il paragrafo
sulle date con `#...#`, le quattro forme e il `#` finale obbligatorio.

## Risks / Trade-offs

- [Rompiamo la sintassi `#20261011` gia' documentata e usata da `test/date.cpl`] → e' la richiesta
  esplicita; aggiorniamo test e documentazione nello stesso change e i `.pcd` gia' compilati
  continuano a girare perche' contengono `DATE_CONST 20261011`.
- [Un letterale non valido viene comunque emesso] → comportamento gia' esistente per il
  calendario, serve a non sbilanciare la pila del parser; il codice di uscita non nullo impedisce
  di considerare il `.pcd` buono.
- [Il token data ora contiene `#` e separatori] → `parse()` lo copia gia' con `malloc` e
  l'interprete non lo vede mai: solo l'azione della grammatica lo legge.
- [Messaggi di errore duplicati scanner/azione] → evitati spostando tutta la validazione
  nell'azione (D1); lo scanner diagnostica solo un carattere non separatore dopo il letterale,
  caso che la grammatica conta comunque come errore di sintassi.

## Migration Plan

Nessuna migration dei `.pcd`: il formato e l'operando di `DATE_CONST` non cambiano. I sorgenti che
usano `#YYYYMMDD` senza `#` finale vanno aggiornati a mano; nel repository l'unico caso e'
`test/date.cpl`, aggiornato da questo change.
