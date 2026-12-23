## Context

I built-in si dichiarano con le macro `BUILTIN_FUNC`/`BUILTIN_PROC`; `sys::loadModule` cerca il registro dei
moduli nativi prima di derivare il percorso di un `.pcd`, quindi `import math` non legge mai un file. `verify`
ha gia' la tabella di tutte le firme (`testiFirme`, stampata da `VERIFY_FIRME=1 ./verify`), confrontata con
l'interprete da `verify_test.sh`.

La sintassi e' stata provata su una copia: zero conflitti lemon, i quattro file di `nativi/` accettati (tranne
le tre costanti di `math.cpl`, che chiedono un'azione propria), p-code e diagnostica dei 194 sorgenti di
`test/` identici a prima.

## Goals / Non-Goals

**Goals:**
- leggere le firme di tutto cio' che e' scritto in C++ in sorgenti cpl2, con descrizione ed esempi;
- capire dalla prima riga che il file descrive un modulo interno;
- impedire che le descrizioni invecchino: firme ed esempi si controllano da soli.

**Non-Goals:**
- moduli dell'utente scritti in C++ (librerie accanto al `.pcd`): una change a parte, che potra' riusare
  `native`;
- generare le macro C++ o la tabella di `verify` dai file `.cpl`;
- far usare a `verify` i contratti scritti nelle descrizioni.

## Decisions

### D1. L'intestazione e' `builtin module <nome>`
`native` da solo non dice se il codice sta dentro l'interprete o in una libreria. L'intestazione deve essere
la prima istruzione (prima sono ammessi righe vuote e commenti). Il nome deve essere `builtin`, `file`, `math`
o `time`: la lista sta in `parser.c`, perche' il compilatore non conosce il registro dell'interprete, e
`nativi_test.sh` controlla che coincida. Un modulo nativo nuovo va aggiunto anche li'.

### D2. `builtin module builtin` contiene anche i metodi dei tipi
I metodi di `str`, `array`, `dict`, `tuple`, `date`, `datetime`, `clocktime`, `error` stanno in
`class <tipo>`; `File` e `MemFile` stanno in `file`. Scartato un modulo `builtin types` separato: un solo
posto per cio' che non richiede `import`. `class instance` descrive il `Clone` di ogni istanza; `instance` non
e' un tipo del linguaggio, e il file lo dice.

### D3. `native` sta dopo la freccia
`func float Sqrt(float! x) pure not (x < 0) >> native`: prende il posto del corpo, come `...`. Scartato
`builtin` nella stessa posizione: `>> builtin.At(...)` e' gia' una post valida. Fuori da un modulo
`builtin module`, `native` e' un errore, finche' non ci saranno le librerie C++.

### D4. Solo dichiarazioni, nessun p-code
Sono ammessi firme con `native`, costanti con `native`, `type` e classi con sole firme. Tutto il resto
(istruzioni, corpi, `import`, `var`) e' `a builtin module can only contain declarations`. Il compilatore non
scrive il `.pcd`, nemmeno quello con gli errori, e in modalita' stdin non scrive niente su stdout: un
`math.pcd` che nessuno legge farebbe solo confusione. Un `.pcd` gia' presente non viene toccato.

### D5. Gli accessori si scrivono `get_Len`
E' la firma vera (`? "a".get_Len` la stampa). Il commento ricorda che si legge `s.Len`.

### D6. Il commento sta dopo la firma, in forma fissa
Descrizione, una riga `<parametro>: ...` per ogni parametro, `ritorna: ...` per una func, poi
`esempio: <codice> -> <uscita>` ed `errore: <codice> -> <messaggio>`. La forma fissa e' cio' che permette a
`nativi_test.sh` di controllare che ogni parametro sia descritto e di eseguire gli esempi. Per il compilatore
restano commenti.

### D7. I contratti descrivono, non provano
Le condizioni nella freccia sono necessarie ma non sempre sufficienti: `MakeDate(2026, 2, 30)` le rispetta e
fallisce. Nessuno le dimostra contro il C++, quindi `verify` non le legge: continua a usare `condizioniBI`, che
ripete le condizioni dei corpi. Le condizioni si scrivono in modo da non escludere `nan` dove il C++ lo
accetta (`not (x < 0)` e non `x >= 0`).

### D8. Una nota, non un errore, per i nomi in conflitto
Un sorgente normale di nome `math.cpl` puo' essere un programma principale, che funziona. La nota e'
`note: 'math' is a built-in module: import math never reads this file` e non conta fra gli errori.

### D9. `nativi_test.sh` separato
`runtest` non scende nelle sottodirectory e questi file non producono output. Lo script segue
`verify_test.sh`: firme (default compresi) contro `VERIFY_FIRME=1 ./verify`, nomi mancanti o in piu', parametri
e ritorno descritti, esempi eseguiti con l'interprete.

## Risks / Trade-offs

- [Le firme esistono in tre posti: macro, `testiFirme`, `nativi/`] -> ogni coppia e' confrontata da un test;
  una firma cambiata in un posto solo fa fallire il giro.
- [La parte in prosa puo' invecchiare] -> gli esempi eseguiti coprono i comportamenti principali e i messaggi
  d'errore; il resto si rilegge quando si cambia un built-in (regola in `AGENTS.md`).
- [`module` e `native` riservate rompono sorgenti di utenti che le usano come nomi] -> errore di compilazione
  con il suggerimento gia' esistente per le parole riservate; i `.pcd` gia' compilati non cambiano.
- [L'ultima cifra dei `float` dipende dal sistema] -> gli esempi usano valori esatti o arrotondati.
