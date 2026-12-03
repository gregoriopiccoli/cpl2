# Design

## Context

Vedi `proposal.md` per il perché e le spec del change per i requisiti. Stato attuale del codice:

- `pcodes.h` definisce gia' `P_DATE_CONST` 27 e `P_DATE_TYPE` 49 e `pcodes.c` ne ha gia' il testo:
  `asm` sa stamparli e `MAX_PCODE` resta 128. Non servono numeri di p-code nuovi.
- `cpl2.gram` ha gia' `btype ::= DATE.` che emette `DATE_TYPE`; `parser.c` riconosce la parola
  chiave `date`. Manca un token per il letterale: `#` non e' in `separators`, quindi
  `#20261011` viene letto come un unico `TOK_ID` e il compilatore emette `LOAD #20261011`.
- `tokenize()` (sempre in `parser.c`) e' uno scanner a carattere singolo; i token il cui testo
  deve arrivare all'azione di grammatica (`INT_CONST`, `STR_CONST`, `FLOAT_CONST`, `ID`) vengono
  copiati in `parse()` perche' lemon puo' ridurre dopo aver letto il token successivo.
- `makePCode()` in `interpreter.cpp` non ha i due `case`: cadono su `pcodeNotImpl`, che lancia
  `domain_error`. `main()` cattura le eccezioni e stampa una riga su stderr con
  `thePosizioneErrore.prefisso()`.
- I tipi di base sono oggetti singleton (`theIntType`, ..., `theFloatType`) in `interpreter.cpp`,
  rilasciati in `releaseSysObjs()`. I valori corrispondenti sono in `basetypes.h`/`basetypes.cpp`
  e dichiarano `getBaseType()`, definito accanto al singleton. Le costanti (`pcodeIntConst`,
  `pcodeFloatConst`) costruiscono il valore una volta e lo tengono in `lockgc_ptr`.
- `EQ`/`NE`/`LT`/... chiamano il virtuale del primo operando; `strObj` ed `floatObj` buttano un
  `domain_error` quando il secondo operando non e' del tipo giusto.
- `tipoCompatibile()` e `tipoIs()` hanno una catena esplicita di tipi riconosciuti: l'aggiunta di
  un tipo di base richiede un ramo in entrambi (e in `tipoIs` anche l'elenco `riconosciuto`).

## Goals / Non-Goals

**Goals:**

- Far girare l'esempio `var date d1 := #20261011` / `? d1` con `--typecheck` e senza.
- Dare alla data le stesse proprieta' degli altri tipi di base: tipo singleton, valore con
  `print()`, riconoscimento in `tipoCompatibile`/`tipoIs`, confronto, costante condivisa.
- Mantenere byte-identici i `.pcd` dei sorgenti che non usano il letterale data.

**Non-Goals:**

- `datetime`, `time` e le forme di letterale con `-`, `/`, `.` o `:` (righe commentate di
  `datetime.cpl`).
- Aritmetica, conversioni, `case` con costanti data, iterazione, formati localizzati e fusi orari.
- Cache/riciclo di `dateObj` e inserimento dei due p-code in `pcodejump[]`: non sono percorsi
  caldi.
- Cambi al formato `.pcd`, a `asm.c` o ai numeri di p-code.

## Decisions

### D1 — Il letterale e' un token separato, con il solo formato `#YYYYMMDD`

`separators` non cambia. In `tokenize()`, prima del ramo degli ID, un ramo dedicato a `#`
consuma il `#` e le cifre successive; il testo del token e' solo `YYYYMMDD`, senza `#`, come per
`FLOAT_CONST` il cui operando e' il testo della costante. La grammatica aggiunge
`fact ::= DATE_CONST(value). { emit_s(P_DATE_CONST,value); dispose(&value); }`: il token
`TOK_DATE_CONST` nasce dalla prima occorrenza del simbolo in `cpl2.gram`, quindi `cpl2.c`,
`cpl2.h` e `cpl2.out` vanno rigenerati con il `lemon` installato e committati cosi' come sono.
`cpl2.h` pu' rinumerare i token successivi: sono usati solo dal compilatore. In `parse()` il
nuovo token va aggiunto all'elenco di quelli copiati con `malloc`, altrimenti l'azione puo'
leggere un buffer gia' sovrascritto.

Alternativa scartata: lasciare `#` separatore e fare `DATE_CONST` come sequenza di token
(`#`, `INT_CONST`, ...): piu' regole, piu' conflitti e un operando non leggibile in `asm`.

### D2 — Validazione in due livelli, ma una sola diagnostica per sorgente

Il controllo del formato (otto cifre) e del calendario (mese 1-12, giorno valido con la regola
gregoriana dei bisestili) sta in un helper C in `parser.c`, chiamato dall'azione della grammatica:
se la data non e' valida stampa `diag("data non valida: #%s\n", value)` e incrementa
`sState->errors`, poi emette comunque `DATE_CONST` per tenere bilanciata la pila del p-code. Era
considerata l'opzione di diagnosticare dallo scanner: `tokenize()` non ha `parserState`, quindi
non puo' contare l'errore nel codice di uscita (come succede gia' per "numero terminato male") e
produrrebbe un `.pcd` ritenuto buono. L'helper C++ de `pcodeDateConst` (D3) rifa' la validazione
per i `.pcd` scritti a mano: e' una decina di righe duplicate, accettata per non condividere
codice fra i due linguaggi. Anno `0000` e' ammesso come anno 0 prolettico: le cifre sono quattro
e la regola di bisestilita' vale anche per lui.

### D3 — `dateObj` e le due classi p-code

`dateObj` va in `basetypes.h`/`basetypes.cpp` con tre `int` (anno, mese, giorno), `print()` che
usa `snprintf("%04d-%02d-%02d")`, sei operatori di confronto che ordinano per anno/mese/giorno e
`getBaseType()` (definito in `interpreter.cpp` accanto a `theDateType`). Un operando non date
lancia `domain_error("date <op> with a non date")`, sulla scorta di `strObj`; gli operatori non
ridefiniti restano quelli di `obj` e danno errore. Non ha riferimenti GC, quindi nessun `trace`.

`pcodeDateType` e' uno `pcode` senza operando che spinge `theDateType`. `pcodeDateConst` e' uno
`spcode` con un `lockgc_ptr<obj>` costruito nel costruttore dall'operando di otto cifre e azzerato
nel distruttore, come `pcodeFloatConst`: lo stesso oggetto immutable finisce sullo stack a ogni
`exec()`. `makePCode()` riceve i due `case`. Nessuno dei due entra in `pcodejump[]`.

Alternativa scartata: costruire un `dateObj` nuovo a ogni `exec()`: nessun guadagno (la data non
si modifica) e piu' pressione sul GC.

### D4 — Integrazione nel sistema dei tipi

`dateType` e' un `obj` con solo `print() -> "date"`; `theDateType` e' un `lockgc_ptr<obj>` come gli
altri singleton e va azzerato in `releaseSysObjs()`. `tipoCompatibile()` riceve un ramo
`tipo==theDateType -> dynamic_cast<const dateObj*>(valore)!=nullptr` dopo il controllo di `nil`,
cosi' unioni, `not` e `with` funzionano senza codice nuovo. `tipoIs()` riceve lo stesso ramo e
`theDateType` entra nella sua lista `riconosciuto`, altrimenti `(d is date)` finisce nel ramo
"tipo non riconosciuto". `adattaTipo()` non tocca le date: la sonda e' un `int` e una data non lo
accetta.

### D5 — Test e documentazione

`test/date.cpl` + `test/date.out` partono dalle prime righe di `datetime.cpl` ed estendono la
verifica a stampa ISO, zeri di riempimento, bisestile, sei confronti, `is date`, variabile date,
parametro, unione e costante ri-eseguita in un ciclo. I casi d'errore (cifre sbagliate, mese
inesistente, 29 febbraio non bisestile, confronto con un non-date, aritmetica) restano verificati
a mano nello scratchpad, perche' `runtest` non ha un formato per l'errore atteso. In `AGENTS.md`
le date escono dall'elenco dei costrutti che compilano e poi esplodono e il conteggio passa da
93/128 a 95/128 p-code implementati (33 a `pcodeNotImpl`): la frase sulle date viene sostituita
da un paragrafo con letterale, p-code, stampa e confronti.

## Risks / Trade-offs

- [`lemon` rigenera ~300 righe di `cpl2.c` non legate alla modifica] → atteso dal progetto: non
  si maneggia il generato, si committa l'output e si verifica solo che `lemon` esca 0 e che
  `make` compili.
- [Il nuovo `TOK_DATE_CONST` sposta i numeri di token in `cpl2.h`] → i numeri sono interni al
  compilatore e i `.pcd` non li contengono; vecchi `.pcd` continuano a girare.
- [Validazione duplicata compilatore/interprete] → l'helper C++ protegge i `.pcd` scritti a mano;
  i due controlli usano la stessa regola e sono provati dagli stessi scenari di test manuali.
- [`#` non separatore: `#2026-10-11` diventa un token di quattro cifre piu' un meno] → e' una
  forma fuori perimetro; la compilazione fallisce con un errore sulla data invece di
  interpretare la riga in modo silenzioso.
- [Confronti con un operando non data lanciano un errore] → coerente con `strObj` e `floatObj`;
  `enum` fa eccezione, ma qui si mantiene il comportamento dei tipi di base numerici/testuali.

## Migration Plan

Nessuna migration dei `.pcd`: `DATE_CONST` e `DATE_TYPE` esistevano gia' nel formato, quindi i
file vecchi che li contenevano fallivano gia' con `pcode not implemented` e ora girano; quelli
senza date sono byte-identici. Non servono flag o passi di deploy.
