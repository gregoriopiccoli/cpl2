# Design

## Context

- Grammatica: `pre_stm`/`post_stm` (emettono `PRE n`/`POST n`, pcode 99/100, non implementati) e
  `require_stm`/`ensure_stm` (nessun p-code) sono in `stm`, quindi ammessi ovunque; `invariant`
  emette `COMMENT`; `ref ::= OLD` emette `OLD` (75, non implementato); `ref ::= RESULT` emette
  `LOAD_RESULT` (62, non implementato).
- Non esistono uscite anticipate dal corpo (`return`, `break`): un corpo finisce solo su
  `ENDPROC`/`ENDFUNC` o con un'eccezione.
- `ASSERT 1`/`ASSERT 2` (`pcodeAssert`) è il modello per un controllo con messaggio opzionale.
- `emit_rotate(from, mid)` sposta p-code già emesso (lo usa la comprehension).
- Il frame di una func (`funcVars`/`methFuncVars`) tiene `result_value`, inizializzato a `nil`.

## Goals / Non-Goals

**Goals:** `pre`/`post` con `old` e `result`, `assume`, lettura di `result`, tutto senza nuova
macchina nel percorso di chiamata.

**Non-Goals (change successive):** `invariant` di classe (resta `COMMENT`) e di ciclo, leggi di
funzioni astratte (`invariant` dopo `func ... abstract`), contratti di funzioni astratte e loro
eredità nelle implementazioni (`<distance>`), indebolimento/rafforzamento nei metodi ridefiniti
(`require else`/`ensure then`), livelli di attivazione dei contratti (`--contracts`), `old` di
espressioni (`old.(a+b)`) e copie profonde, il dimostratore.

## Decisions

### D1. La testa del corpo

**Fatto: il ripiego.** Il lexer emette un `EOL` per ogni riga vuota o di commento, e `stm ::= EOL`
rende la regola di testa qui sotto in conflitto; la testa si controlla quindi sui token
(`testaCorpo()` in `passaToken`): si apre alla fine di una riga che comincia con `func`/`proc`
senza `abstract`, si chiude al primo token di un'istruzione che non è `pre`/`post`; `pre`/`post`
restano in `stm`. La regola sintattica valutata in origine:
`pre`/`post` escono da `stm` e il corpo diventa `testa stm_list`:

```
funcdecl ::= funcname procparlist impl local observer EOL testa stm_list END.
testa ::= .
testa ::= testa contratto EOL.
contratto ::= pre_stm.  contratto ::= post_stm.
```

(stessa modifica per `procdecl`; i metodi passano dalle stesse regole). Un `pre`/`post` altrove non
ha regola, quindi sarebbe un "syntax error" generico: per dare il messaggio richiesto il lexer
continua a dare `PRE`/`POST` e due regole d'errore li accettano in `stm` e a livello di modulo
emettendo la diagnostica `'pre' must be at the start of a func, proc or method body` (posizione del
token, contata). Il rischio è la riga vuota tra la firma e il primo `pre`: va verificato come il
lexer emette le righe vuote/di commento e, se servono, `contratto ::= EOL`-equivalenti senza
conflitti (lemon deve uscire con 0).
*Alternativa:* lasciare `pre`/`post` in `stm` e controllare con un flag in `parserState` — un
controllo non sintattico, scartata se la grammatica regge senza conflitti; resta il ripiego.

### D2. Il post si sposta in fondo al corpo, a compile time
Non c'è uscita anticipata, quindi "a ogni uscita normale" = "prima di `ENDPROC`/`ENDFUNC`". Il
compilatore emette il p-code di ogni `post` dove lo legge (in testa), ne registra l'intervallo
`[inizio, fine)` (inizio segnato da un nonterminale `post_apri ::= POST`, come `lsq` per la
comprehension; l'intervallo comprende la riga `LINE` del `post`, così l'errore cita la sua riga) e,
nell'azione di `funcdecl`/`procdecl` prima di emettere `ENDFUNC`/`ENDPROC`, sposta tutti gli
intervalli registrati in fondo con `emit_rotate`, nell'ordine di scrittura. Il `pre` resta dov'è:
è già "prima della prima istruzione del corpo". Nessun nuovo meccanismo a runtime, nessun costo
per chi non ha contratti (stesso p-code di prima).
*Alternativa:* un blocco saltato all'ingresso ed eseguito da `ENDPROC` — serve un pc salvato nel
`procObj` e un test a ogni ritorno: costo per tutti, scartata. Va ripensata solo quando arriverà
un `return`: allora ogni uscita dovrà saltare al blocco dei `post` (una label prima di
`ENDPROC`).

### D3. old come variabili nascoste del frame
`post_stm` contiene `old.x` (`ref ::= OLD DOT ID`, solo con `parserState::inPost>0`, altrimenti
l'errore `'old' can only be used in a post condition`). Alla prima occorrenza di `x` nel corpo il
compilatore dichiara nello scope della funzione il nome nascosto `old.x` (con il punto: un nome che
il sorgente non può scrivere) e lo registra; ogni `old.x` emette `LOAD_LOCAL old.x <pos>`. Alla
fine del corpo (D2), oltre a spostare i `post`, emette per ogni nome registrato
`ANY_TYPE`, la lettura di `x` (`emitLoadNome`: parametro, modulo, campo, parametro per
referenza attraverso `LOAD_REF_LOCAL`), `VAR_STORE old.x`, `POP` e sposta questo blocco **all'inizio
del corpo** (subito dopo `ENDPARM`, prima dei `pre`). Il layout del frame (`makeProcOrFunc`
raccoglie i `VAR_STORE`) e le posizioni del compilatore coincidono perché i nomi nascosti sono
dichiarati nello scope prima delle variabili del corpo e i salvataggi stanno prima di esse nel
testo. Nessun nuovo pcode: `OLD` (75) non viene più emesso e resta non implementato.

### D4. Controlli: PRE, POST, ASSUME come ASSERT
`PRE n`, `POST n` e il nuovo `ASSUME n` (132) sono `pcodeAssert` con un'etichetta diversa
(`pre`/`post`/`assume`) per i messaggi; condizione e messaggio sono già sullo stack nell'ordine di
`ASSERT`. Messaggi: `pre fallita`, `post fallita`, `assume fallito`, `<etichetta>: <msg>`,
`<etichetta>: la condizione non e' un bool`. `assume` è `assume_stm` in `stm`, ammessa dove
`assert`.

### D5. LOAD_RESULT
`pcodeLoadResult` spinge il risultato corrente del frame: un metodo virtuale `obj::
leggiRisultato()` (accanto a `store_result`) che lancia `result: non e' dentro una func` e che `funcVars`/`methFuncVars`
ridefiniscono restituendo `result_value`. Non in `pcodejump[]`. Il tipo è già adattato perché
`store_result` adatta all'assegnazione.

### D6. Lessico
`assume` diventa parola riservata (`TOK_ASSUME`, riga in `testiToken[]`, nel suggerimento sulle
parole riservate); `require`/`ensure` escono dal lexer e dalla grammatica (i loro token spariscono:
`cpl2.h` si rigenera e i codici dei token successivi cambiano, nessun problema perché tutto usa i
nomi `TOK_*`).

## Risks / Trade-offs

- [Righe vuote/di commento in testa] → da verificare sul lexer (D1); fixture con una riga vuota e
  un commento tra firma e `pre`.
- [`emit_rotate` di più intervalli] → spostare dal primo all'ultimo ricalcolando le posizioni, o
  raccogliere gli intervalli e ruotarli uno alla volta verso la fine; verificare con `./asm` che
  l'ordine dei `post` e le righe `LINE` siano giusti.
- [L'errore di un `post` cita la riga del `post`, ma dopo il `post` il p-code riprende senza
  `LINE`] → `ENDPROC` non può fallire; non serve una `LINE` dopo.
- [Un `pre` violato cita la riga del `pre`, non della chiamata] → coerente con `assert`; la colpa
  del chiamante si capisce dal messaggio.
- [`test/test_stm1.cpl` usa `pre`/`post` a livello di modulo] → aggiornato spostandoli in una proc.
