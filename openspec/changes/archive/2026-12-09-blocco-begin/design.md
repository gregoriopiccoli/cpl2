# Design: blocco `begin` con pre e post

## Context

- I contratti delle funzioni (change contratti) non hanno macchinario a runtime per il `post`: il
  compilatore emette ogni `post` dove è scritto (`postApri`/`postChiudi` ne registrano l'intervallo
  nel buffer) e `contrattiChiudi()`, prima di `ENDFUNC`/`ENDPROC`, sposta i `post` in fondo e i
  salvataggi di `old` all'inizio del corpo con `emit_rotate` (`spostaInFondo` aggiorna gli altri
  intervalli). È corretto perché un corpo si lascia solo da `end` o con un'eccezione.
- Lo stato dei contratti in `parserState` è **uno solo** (`corpoAperto`, `inizioCorpo`,
  `intervalli`/`nInt`, `oldNomi`/`nOld`): basta perché le funzioni non si annidano.
- La testa dei contratti si riconosce sui token (`testaCorpo()`): si apre all'EOL di un'istruzione che
  comincia con `func`/`proc` (non `abstract`) e si chiude al primo token di un'istruzione che non è
  `pre`/`post`.
- `old.x` di una funzione è un locale nascosto `old.x` salvato con `ANY_TYPE, <x>, VAR_STORE old.x,
  POP`; `verify` riconosce la testa di una funzione da questi `VAR_STORE old.*` e dai `PRE`, e la coda
  dal primo `POST` (`dividiInUnita`). In un'unità, un `PRE` è un'ipotesi (`assumi`), un `POST` un
  obbligo.
- `tracciaBlocchi()` tiene la pila dei blocchi per le note a fine file e per `--repl` (codice 2 =
  blocco aperto).

## Goals / Non-Goals

**Goals:** il blocco come da specs; p-code dei programmi senza `begin` identico; funzioni senza
`begin` con lo stesso p-code di prima; `verify` che tratta i contratti dei blocchi come obblighi senza
confonderli con la testa e la coda della funzione.

**Non-Goals:**
- `modifies` del blocco (non esiste ancora neanche per le funzioni);
- il blocco come **unità separata** di `verify`, trattato dal codice che lo contiene come una chiamata
  risolta (pre come obbligo, frame, post come ipotesi: `typedhole.cpl` §4.9). Qui `verify` attraversa
  il blocco in linea. È il passo naturale successivo, insieme ai buchi `-?`;
- l'etichetta nei messaggi a runtime o nel rapporto di `verify`;
- `invariant` di blocco.

## Decisions

### D1. Grammatica e pcode

```
stm        ::= begin_stm EOL.
begin_stm  ::= begin_apri stm_list END.          contratti del blocco chiusi, bloccoChiudi, ENDBEGIN
begin_apri ::= BEGIN EOL.                         BEGIN "", bloccoApri, apertura dei contratti
begin_apri ::= BEGIN STR_CONST EOL.               BEGIN <etichetta>
```

Come per `while_expr`, la riduzione di `begin_apri` arriva con il primo token della riga dopo, prima
della sua `LINE`, quindi `BEGIN` precede la prima riga del corpo.

Due pcode nuovi: `BEGIN` (143, operando = l'etichetta, vuota se assente) e `ENDBEGIN` (144, senza
operando), non in `pcodejump[]`. A runtime non fanno niente. Servono a `verify` (D5) e in futuro ai
buchi. Costano due dispatch per esecuzione del blocco, e niente ai programmi senza `begin`.

Alternativa scartata: riusare `PRE`/`POST` con un operando diverso (per esempio 11/12) senza segnare
il blocco. `verify` vedrebbe i contratti ma non i confini del blocco, che invece servono per la
verifica per pezzi (§4.9) e per i buchi. In più l'operando di `PRE`/`POST` oggi dice solo se c'è il
messaggio.

### D2. La testa dei contratti si apre anche dopo `begin`

`testaCorpo()` apre la testa all'EOL di un'istruzione il cui primo token è `func`, `proc` (non
`abstract`) **o `begin`**. Il resto è invariato: righe vuote e commenti non chiudono la testa, il primo
token di un'altra istruzione la chiude, e un `pre`/`post` a testa chiusa è l'errore con il nuovo testo
`'pre' must be at the start of a func, proc, method or begin block`.

### D3. Una pila di stati dei contratti

Lo stato dei contratti diventa una **pila di cornici** (funzione o blocco). Ogni cornice ha:
- l'inizio del corpo, dove vanno i salvataggi di `old`;
- l'indice di partenza nella lista `intervalli`;
- l'indice di partenza in `oldNomi`;
- il tipo (funzione o blocco).

`corpoApri` (funzione) e `begin_apri` (blocco) spingono una cornice. `postChiudi` e `emitOld`
registrano gli intervalli nella cornice in cima. `contrattiChiudi` (`funcdecl`/`procdecl`) e la sua
variante per il blocco (`begin_stm`, prima di `ENDBEGIN`) lavorano solo sugli intervalli dalla base
della cornice: i `post` in fondo, i salvataggi di `old` all'inizio del corpo della cornice. Poi
troncano la lista alla base e tolgono la cornice.

Gli intervalli di una cornice esterna stanno tutti **prima** della base di quella interna (i `post` e
gli `old` di una cornice stanno nella sua testa, che viene prima dei blocchi annidati). Lo spostamento
in fondo dentro la cornice interna non li tocca, e `spostaInFondo` aggiorna comunque tutti gli
intervalli registrati.

Una funzione senza `begin` usa una sola cornice, con le stesse operazioni di oggi, quindi il p-code è
identico.

### D4. `old` del blocco: un nome nascosto per blocco, ridichiarabile

Nel `post` di un blocco `old.x` diventa il locale nascosto **`old.x.<n>`**, con `<n>` il contatore dei
nomi nascosti già usato dalle variabili di blocco. È dichiarato nello scope come una variabile di blocco
(ha una posizione nel frame o nel modulo) e salvato con `ANY_TYPE, <x>, BLOCK_VAR_STORE old.x.<n>,
POP` all'inizio del blocco, prima dei `pre`.

- `BLOCK_VAR_STORE` ridichiara senza errore: un blocco in un ciclo salva di nuovo `old` a ogni giro
  (con `VAR_STORE` il secondo giro darebbe `name already in context`).
- Il nome è diverso da `old.x` della funzione, quindi un `post` della funzione e uno del blocco possono
  usare `old` sullo stesso nome nello stesso corpo.
- Il suffisso `.<n>` viene tolto da `nomeVisibile` nei messaggi a runtime.
- `verify` riconosce i salvataggi della testa di una funzione solo da `VAR_STORE old.*`, quindi quelli
  dei blocchi non vengono scambiati per la testa (D5).

`old` di una funzione resta com'è (`VAR_STORE old.x`): il p-code delle funzioni senza `begin` non
cambia.

### D5. verify

- `effetto()`: `BEGIN` e `ENDBEGIN` senza effetto sulla pila.
- `passo()`: una profondità dei blocchi nello stato del percorso. `BEGIN` la incrementa, `ENDBEGIN` la
  decrementa. Un `PRE` a profondità maggiore di 0 in `M_UNITA` è l'obbligo `pre` (oggi `assumi`); un
  `POST` a profondità maggiore di 0 è l'obbligo `post`, come già oggi in `M_UNITA`. Dopo l'obbligo il
  percorso lo assume, come per gli altri. I salvataggi `old.x.<n>` sono scritture normali di variabile.
- `dividiInUnita`: nel calcolo della testa (`PRE` e salvataggi di `old`) e del primo `POST` della coda
  si saltano gli intervalli `BEGIN`...`ENDBEGIN` (con la profondità: i blocchi si annidano). Così i
  `pre` di un blocco non diventano `pre of f` alle chiamate, e i suoi `post` non diventano ipotesi
  dopo le chiamate.
- `M_TESTA`/`M_CODA` non attraversano mai un blocco, perché testa e coda non lo contengono più.

Alternativa scartata: modellare il blocco come una chiamata risolta, con il corpo verificato a parte.
Rende la verifica modulare, ma è il cambiamento di `verify` della change dei buchi: qui basta la
verifica in linea, che è sound.

### D6. Diagnostica e sessione interattiva

`begin` entra in `tracciaBlocchi` (aperto da `begin` all'inizio di un'istruzione, chiuso da `end`),
quindi compare la nota `'begin' opened here has no matching 'end'` e `compiler --repl` esce con 2 su un
`begin` ancora aperto. `TOK_BEGIN` ha la sua riga in `testiToken[]` (`reserved word 'begin'`).

## Risks / Trade-offs

- [**BREAKING**: `begin` parola riservata] → nessun fixture e nessun sorgente della radice lo usa come
  nome (`typedhole.cpl` solo nei commenti); il messaggio è l'hint esistente `'begin' is a reserved word
  and cannot be used as a name`.
- [Il passaggio da uno stato dei contratti a una pila rompe le funzioni con contratti] → `cmp` del
  p-code di `test/contratti.cpl` e di tutti i fixture prima e dopo; i casi `post`/`old` esistenti
  restano nel fixture delle funzioni.
- [`testaCorpo` lascia aperta la testa dopo un `begin` in una posizione inattesa (per esempio un
  `begin` alla fine di una riga)] → `begin` apre la testa solo se è il primo token dell'istruzione,
  come `func`/`proc`; un caso nel fixture d'errore.
- [Il messaggio di posizione cambia testo] → è solo nei diagnostici del compilatore; si aggiornano il
  commento di `test/contratti_err.cpl` e `AGENTS.md`.
- [Due dispatch in più per blocco eseguito] → trascurabile, e i programmi senza `begin` non li hanno.

## Migration Plan

Nessuna migrazione del p-code: i `.pcd` esistenti girano invariati, e i pcode nuovi esistono solo nei
sorgenti con `begin`. Intestazione `#cpl20.0.1` invariata, perché un `.pcd` nuovo su un interprete
vecchio si ferma comunque su `pcode not implemented`, come per gli altri pcode aggiunti.
