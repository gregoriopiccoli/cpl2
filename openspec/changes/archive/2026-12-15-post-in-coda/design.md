# Design: post in coda

## Context

- La testa di un corpo si riconosce sui token, non nella grammatica (le righe vuote sono istruzioni
  `EOL` e una regola di testa andrebbe in conflitto): `testaCorpo()` in `passaToken` apre la testa
  alla fine della riga di firma di una func/proc (non `abstract`) o di un `begin`, e la chiude al
  primo token di un'istruzione che non è `pre`/`post`. Un `pre`/`post` a testa chiusa era un errore.
- Il p-code di un `post` è già indipendente dalla sua posizione: `postApri`/`postChiudi` registrano
  l'intervallo nella cornice dei contratti e `corniceChiudi` (a `ENDFUNC`/`ENDPROC`/`ENDBEGIN`)
  sposta in fondo tutti i `post` della cornice nell'ordine del testo, e i salvataggi di `old`
  all'inizio del corpo.
- Lo scanner tiene la pila dei blocchi aperti (`tracciaBlocchi`, oggi usata solo per le note
  d'errore): il primo token di un'istruzione apre (`func`, `proc`, `begin`, `if`, `for`, ...) o
  chiude (`end`, `until`).
- Un `post`, in testa, legge già le variabili del corpo: compilato prima delle `var`, il nome
  diventa un `LOAD` per nome che all'uscita trova lo slot (`test/contratti.cpl`, la spec "post vede
  le variabili locali").

## Goals / Non-Goals

**Goals:**
- `post` anche in fondo al corpo, con lo stesso significato e lo stesso p-code che avrebbe in testa.
- Errore chiaro per un `post` che non è né in testa né in coda.

**Non-Goals:**
- `pre` in coda.
- Limitare i nomi che un `post` può leggere (discusso e scartato: oggi un `post` in testa vede le
  variabili del corpo, la coda fa lo stesso).
- Cambiare interprete o `verify`.

## Decisions

### D1. La coda si riconosce sui token, come la testa

In `testaCorpo`, al primo token di un'istruzione:
- un `post` a testa chiusa apre la **coda** se la cima della pila dei blocchi dello scanner è
  `func`, `proc` o `begin` (il `post` sta direttamente nel corpo); ne ricorda la profondità e la
  posizione. Altrimenti (dentro un `if`, un ciclo, a livello di modulo) è subito l'errore;
- con la coda aperta, un altro `post` la lascia aperta; un `end` alla stessa profondità la chiude
  senza errori; qualsiasi altra istruzione è l'errore, riportato sul **primo `post` della coda**, e
  la chiude;
- un `pre` a testa chiusa resta l'errore di prima.

Righe vuote e di commento non sono il primo token di un'istruzione (`EOL`), quindi non contano.

*Alternativa scartata:* una regola di grammatica `corpo ::= testa stm_list coda`. Le righe vuote
sono `stm ::= EOL`: la stessa ragione per cui la testa non è nella grammatica.

### D2. Il messaggio diventa unico per il `post`

`'post' must be at the start or at the end of a func, proc, method or begin block` vale per tutti i
`post` fuori posto (a metà corpo, dentro un blocco annidato, al modulo); il `pre` tiene `'pre' must
be at the start of a func, proc, method or begin block`. L'errore di un `post` seguito da
un'istruzione arriva quando arriva l'istruzione, quindi senza la riga sotto (la riga corrente non è
più quella del `post`), come gli errori differiti delle funzioni pure.

### D3. Nessun cambio nel p-code

Un `post` in coda passa per `postApri`/`postChiudi` come uno in testa, e `corniceChiudi` lo lascia
in fondo (è già lì). Testa e coda insieme: `corniceChiudi` sposta gli intervalli nell'ordine in cui
sono registrati, quindi i `post` restano nell'ordine del testo. `old.x` in un `post` di coda:
salvataggio spostato all'inizio del corpo come oggi. Verificato: tutte le fixture (`test/`,
`test/verifica/`) danno lo stesso `.pcd` byte per byte.

### D4. `verify` non cambia

`dividiInUnita` trova la coda dei `post` all'indietro dal primo `POST` del p-code, che non dipende
da dove era scritto. `test/verifica/post_coda.cpl`: un `post` in coda è un obbligo nella funzione e
un'ipotesi dopo una chiamata risolta.

## Risks / Trade-offs

- [La pila dei blocchi dello scanner registra solo le prime `MAX_APERTE` aperture] → Oltre quella
  profondità `cimaCorpo` risponde "no" e un `post` in coda è segnalato come fuori posto: un falso
  errore solo con più di `MAX_APERTE` blocchi annidati.
- [Un `post` in coda in un sorgente con un errore di sintassi nel corpo] → La pila dei blocchi è
  quella dello scanner, indipendente dal parser: al più un errore in più dopo il primo.
