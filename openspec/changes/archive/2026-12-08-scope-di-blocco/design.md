# Design: scope di blocco

## Context

- Il compilatore tiene una pila di scope (`parserState::scopi`): in fondo il modulo
  (`SCOPE_MODULO`), sopra i corpi di func/proc/metodo (`SCOPE_FUNZIONE`) e i corpi di classe
  (`SCOPE_CLASSE`). `scope::nomi` e' l'elenco dei nomi del contesto a runtime in ordine di posizione;
  `emitLoadNome`/`emitStoreNome` emettono `LOAD_LOCAL`/`STORE_LOCAL <nome> <pos>` per un nome gia'
  dichiarato nello scope in cima, `LOAD_MODULE`/`STORE_MODULE` da una func del modulo, altrimenti
  `LOAD`/`STORE`.
- A runtime `VAR`/`VAR_STORE` dichiarano il nome nel contesto corrente (`add`: `name already in
  context` se c'e' gia'). I frame sono pre-dimensionati: `makeProcOrFunc` costruisce il layout dai
  `PARM*`, `VAR`, `VAR_STORE` e `CATCH` del corpo; uno slot non dichiarato vale `theUninit` ed e'
  invisibile.
- `CATCH "e Ln"` dichiara `e` e il nome nascosto `catch.e`, che permette di ridichiarare `e` quando il
  `catch` si riesegue; i nomi con il punto (`old.x`, `catch.e`, `campi.init`) sono gia' usati come
  nomi che il sorgente non puo' scrivere, e `Dict` li esclude.
- Le teste dei blocchi sono non terminali che si riducono prima del corpo (`if_expr`, `if_else`,
  `if_elseif`, `while_expr`, `repeat_tok`, `for_head`, `foreach_head`, `case_head`, `else_tok`,
  `trystart`, `catch_apri`, `finally_apri`); le code si riducono dopo lo `stm_list` del corpo.

## Goals / Non-Goals

**Goals:** una variabile dichiarata in un blocco vive fino alla fine del blocco; si puo' dichiarare in
un ciclo; nessun costo a runtime sul percorso caldo (stessi pcode per letture e scritture, stesse
posizioni).

**Non-Goals:** shadowing (vietato); controllo in compilazione delle doppie dichiarazioni al livello
della funzione o del modulo (resta a runtime); liberare il valore di una variabile di blocco alla
fine del blocco (resta nello slot fino al ritorno della funzione, o per sempre al livello del
modulo); scope per i blocchi di classe o per le espressioni.

## Decisions

### D1. Lo scope e' solo del compilatore: nomi nascosti

Una `var x` in un blocco diventa il nome `x.<n>`, `<n>` un contatore per sorgente (1, 2, ...). Il
nome nascosto si aggiunge a `scope::nomi` dello scope di funzione o di modulo (e quindi ha una
posizione nel frame o nel modulo, come gli altri); la pila dei blocchi dello scope ricorda le coppie
(nome visibile, nome nascosto) di ogni blocco aperto. La risoluzione di un nome cerca prima nei
blocchi aperti, dal piu' interno, poi come oggi; tutto il resto (`LOAD_LOCAL`, posizioni, frame
pre-dimensionati, `LOAD_MODULE` dalle func) non cambia. Fuori dal blocco `x` non si risolve piu' nel
nome nascosto: `var int x` dopo l'`end` dichiara un altro nome.

*Alternativa scartata:* un pcode a fine blocco che rimette gli slot a `theUninit`. Costa
un'istruzione a ogni uscita (a ogni giro di un ciclo) e un'eccezione che esce dal blocco lascia le
variabili dichiarate: servirebbe una pulizia anche in ogni `catch`.

### D2. Ridichiarare a ogni giro: BLOCK_VAR e BLOCK_VAR_STORE

Al secondo giro di un ciclo `x.1` e' gia' dichiarata. Le dichiarazioni di blocco si compilano in
`BLOCK_VAR <nome>` / `BLOCK_VAR_STORE <nome>` (140, 141, `MAX_PCODE` 141, non in `pcodejump[]`):
come `VAR`/`VAR_STORE`, ma se il nome e' gia' dichiarato nel contesto corrente gli assegnano il
nuovo valore e tipo (`contextObj::ridichiara`, quello del `catch`), senza errore. E' lecito perche'
il compilatore garantisce che il nome nascosto e' dichiarato solo da quella istruzione. Stesso costo
di `VAR_STORE` (una ricerca della posizione, poi scrittura). `makeProcOrFunc` conta anche questi due
codici nel layout del frame.

*Alternativa scartata:* un flag nell'operando di `VAR_STORE`: l'operando e' il nome e i pcode con due
parti costano un parsing a ogni caricamento; due codici separati sono piu' semplici e leggibili con
`asm`.

### D3. Quali blocchi

Si apre un blocco nell'azione di ogni testa e si chiude nell'azione che segue il corpo:
- `if`: dopo `if_expr` fino alla riduzione successiva (`if_elseif`, `if_else` o `if_stm`); `else`
  fino a `if_stm`;
- `while`, `for`, `for each`: dopo la testa fino alla coda (`while_stm`, `for_stm`, `foreach_stm`);
- `repeat`: dopo `repeat_tok` fino a `repeat_stm`, quindi la condizione di `until` vede le variabili
  del corpo (si chiude dopo la condizione);
- `switch`: ogni `case_head` fino alla riduzione di `switch_case_list` che lo contiene; `else_tok`
  fino a `switch_stm`;
- `try`: `trystart` fino a `try_corpo`; ogni `catch_apri` fino a `catch_catch`; `finally_apri` fino a
  `finally_part`.

La variabile di un `for`/`for each` non e' dichiarata dal ciclo (la regola non cambia): se e' una
variabile di blocco, `FOR_TO`/`FOR_NEXT`/`FOREACH_VAR`/`FOREACH_KEY` portano il nome nascosto, come
`LOADREF` per `@x` e le comprehension (`foreachTesta`).

### D4. Errori in compilazione

Alla dichiarazione di una variabile di blocco il compilatore controlla:
- lo stesso nome visibile gia' nel blocco corrente -> `name 'x' is already declared in this block`;
- lo stesso nome in un blocco aperto esterno, o tra i nomi visibili gia' dichiarati nello scope di
  funzione o di modulo corrente (parametri compresi) -> `name 'x' is already declared outside this
  block`.

Diagnostica con posizione (`diagPos` sul nome), contata in `errors`; il p-code si emette comunque.
Dentro una func un nome del modulo **non** conta (come oggi una `var` della func puo' avere il nome
di una variabile del modulo). Nella sessione interattiva il compilatore non vede i pezzi precedenti:
una variabile di blocco con il nome di una variabile del modulo dichiarata in un pezzo precedente
non e' segnalata e la nasconde nel blocco.

### D5. La variabile del catch

`catch (T e)` dichiara una variabile del blocco del `catch` (`e.<n>`): `CATCH "e.<n> Ln"`. A runtime
`CATCH` ridichiara un nome con il punto se c'e' gia' (come `BLOCK_VAR`); la regola di `catch.e` resta
solo per il p-code vecchio (un `CATCH` senza punto continua a funzionare come prima). Il compilatore
non dichiara piu' `catch.e` e `makeProcOrFunc` non lo aggiunge per un nome con il punto.

### D6. Il nome visibile nei messaggi

Una funzione `nomeVisibile(intern)` toglie il suffisso `.<cifre>` (solo cifre: `old.x` resta
`old.x`). La usano i messaggi che citano una variabile: `checkTipoLento` (`x: value ... is not
compatible ...`), gli errori di `for`/`for each`, `LOADREF` e i messaggi dei parametri per
referenza che nominano la variabile del chiamante. L'elenco esatto si trova cercando i messaggi che
concatenano un nome di variabile.

## Risks / Trade-offs

- [Un fixture che usa la variabile di un catch dopo il blocco, o una `var e` prima di un `catch (T
  e)`] -> si aggiornano `test/eccezioni.cpl` e simili; e' il cambiamento voluto.
- [Inlining fragile su `run()`/`procObj::call`] -> nessuna modifica ai pcode caldi; callgrind su
  `fib(22)` e sul ciclo di metodi prima e dopo.
- [Il valore resta nello slot dopo il blocco] -> il GC lo vede finche' la funzione non ritorna (o
  per sempre al livello del modulo); accettato.
