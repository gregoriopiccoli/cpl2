# Proposal

## Why

Una transizione di stato si scrive già come `post` (`post not Opened`, `post iif(result, Opened,
Closed)`, provato), ma è una riga fra le altre nel corpo: chi legge la testata di un metodo non vede
da dove parte né dove arriva. Lo stesso vale per ogni contratto breve (`pre n >= 0`). `stati.cpl`
sezione 10 (discussione del 2026-12-13) propone una forma breve dei contratti, generale e non
legata agli stati, da scrivere sulla riga della testata: `A >> B`.

## What Changes

- Un nuovo operatore di testata **`>>`** (token nuovo, `'>>'` nelle diagnostiche): `A >> B` è
  `pre A` più `post B`, con `A` e `B` espressioni qualsiasi.
  - Si scrive alla fine della riga di firma di una func, proc o metodo, dopo parametri, `<I>`,
    `local`/`pure` e `observer`: `proc Close() Opened >> Closed`, `func int Isqrt(int n) n >= 0 >>
    result * result <= n`.
  - Si scrive alla fine della riga di un `begin`, dopo l'eventuale etichetta: `begin x >= 0 >> x =
    old.x + 1`. La stringa subito dopo `begin` è sempre l'etichetta: un'espressione `A` che
    comincia con una stringa va tra parentesi.
  - I lati vuoti sono ammessi e simmetrici: `A >>` è solo il pre, `>> B` solo il post.
  - `A` si valuta come un `pre` (prima dei `pre` scritti nel corpo), `B` come un `post` (prima dei
    `post` scritti nel corpo), con le stesse regole: `old` e `result` solo in `B`, chiamate con il
    flag `P`, messaggi a runtime `pre: ...`/`post: ...`.
  - Il messaggio a runtime riporta il testo della condizione (`pre: n >= 0`, `post: iif(result,
    Opened, Closed)`) invece del muto `pre failed`/`post failed`; non c'è la forma `: msg`.
  - In un metodo dentro un `with` di classe la parte `A` è un pre in più dopo il pre implicito
    dello stato: inutile se ripete la condizione del `with`, ma ammessa.
- `>>` non è un operatore delle espressioni: `a >> b` fuori da una testata resta un errore di
  sintassi.
- Una funzione `abstract` non ammette `>>` (errore di sintassi): i contratti delle funzioni astratte
  non sono fatti.
- Solo nel compilatore: niente pcode nuovi, niente cambio di versione del p-code, interprete e
  `verify` invariati (vedono i soliti `PRE`/`POST`). I sorgenti senza `>>` danno lo stesso p-code.
- Fuori da questa change: `->` come sinonimo di `implies` (change separata); la sospensione del
  controllo dei campi guardati dentro un blocco di transizione; la regola "una ridefinizione può
  solo restringere lo stato di arrivo"; la regola "un metodo senza `>>` lascia lo stato invariato".

## Capabilities

### New Capabilities
- `contract-arrow`: la forma breve `A >> B` dei contratti nella testata di func/proc/metodi e di
  `begin`: posizione, lati vuoti, traduzione in `pre`/`post`, messaggi, errori.

### Modified Capabilities
- Nessuna: `pre`, `post`, `begin`, stati e funzioni pure non cambiano comportamento; la freccia si
  aggiunge sopra di loro.

## Impact

- `parser.c`: il token `>>` nello scanner (`TOK_FRECCIA`) e in `testiToken`; la posizione della
  freccia in `passaToken`; il testo delle due condizioni per il messaggio; azioni che riusano
  `contrattoApri`/`postApri`/`postChiudi`/`corpoApri`/`beginApri`.
- `cpl2.gram`: la riga di firma di func/proc e la testa di `begin` prendono una freccia facoltativa;
  `corpoApri` e `beginApri` si spostano su un nonterminale vuoto prima della freccia. Rigenerare
  `cpl2.c`/`cpl2.h`, zero conflitti di lemon.
- Test: nuova fixture `test/freccia_contratti.cpl` + `.out` (errori a runtime in try/catch),
  `test/freccia_contratti_err.cpl` (solo compilazione), `test/verifica/freccia_contratti.cpl` +
  `.ver`; p-code di tutte le fixture esistenti identico.
- Documentazione: `AGENTS.md`, `stati.cpl` (sezione 10: implementata).
