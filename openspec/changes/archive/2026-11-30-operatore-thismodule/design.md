# Design

## Context

Motivazione e perimetro: vedi `proposal.md`; comportamento: `specs/this-module/spec.md`.

Stato attuale rilevante:

- Ogni modulo ha il proprio `pcodeProgram` (`sys::loadModule` crea `prg` e il `moduleObj` che
  lo possiede; il programma principale passa anch'esso da `runModule` -> `loadModule`). Ogni
  `procObj` porta il `prg` in cui e' scritto e `guardiaChiamata` lo imposta e lo ripristina
  sull'`interp` a ogni chiamata, anche per `methObj`/`methFuncObj` (che copiano il `prg` del
  metodo originale). Quindi `interpreter.prg` e' sempre il programma del sorgente che sta
  eseguendo: e' gia' un'informazione lessicale.
- `pcodeProgram` non sa a quale modulo appartiene (ha solo `nome`, per i messaggi d'errore).
- `ref ::= RESULT.` / `ref ::= INHERITED.` sono il modello per un riferimento-parola-chiave;
  `ref DOT ID` emette `LOADX`, `aexpr ::= ref DOT ID ASSIGN expr` emette `STOREX`.
- `LOADX`/`STOREX` hanno l'inline cache, che colpisce su ogni `contextObj` che risponde
  `contestoPosizionale()` (un `moduleObj` lo fa).
- I nomi bloccati (`CLASSUSE`) si raccolgono in `emitAccessoNome`, cioe' solo per i nomi nudi.

## Goals / Non-Goals

**Goals:**
- `thismodule` costa un push di un puntatore; `thismodule.x` costa quanto `modulo.x`.
- Nessun cambiamento al p-code dei sorgenti che non usano la parola chiave.

**Non-Goals:**
- `thismodule` dentro `dottedid` (nomi di tipo, basi di classe come `class D(thismodule.B)`):
  la base nel proprio modulo si scrive gia' con il nome nudo.
- Ottimizzare `thismodule.x` in `LOAD_MODULE`/`LOAD_LOCAL` a compile time: possibile in
  seguito (il compilatore conosce la posizione nello scope del modulo), ma non serve ora.
- Inserirlo in `pcodejump[]`.

## Decisions

### D1. Il modulo si ricava dal programma in esecuzione, non dalla catena dei contesti

`pcodeProgram` riceve un campo `contextObj* modulo` (puntatore non posseduto), impostato da
`sys::loadModule` subito dopo aver creato il `moduleObj`, e da `runPCode` con il suo contesto
(percorso usato da `runPcd`). `THISMODULE` spinge `interpreter.prg->modulo`; se e' `nullptr`
(un `pcodeProgram` costruito a mano, come nei rami `--test`) lancia `domain_error`
(`thismodule: il programma non appartiene a un modulo`), riportato da `main` come ogni errore
a runtime.

Perche': `prg` e' lessicale per costruzione (vedi Context), quindi un metodo ereditato da
`m1.B` eseguito su un'istanza di `m2.D` vede `m1` senza nessuna logica in piu'. Costo O(1).

Alternativa scartata: risalire `superlevel` dal contesto corrente fino al livello il cui
`superlevel` e' `theBuiltIn`. Oggi darebbe lo stesso risultato (frame di func -> modulo; frame
di metodo -> home = modulo della classe; corpo di classe -> classe -> modulo), ma dipende dal
fatto che ogni frame futuro (closure, `with`, funzioni al volo) costruisca la catena giusta, e
costa un ciclo a ogni uso.

GC: il modulo e' bloccato da `loadModule` per tutta la vita del processo (e il contesto di
`runPCode` e' un `lockgc_ptr` che vive piu' del programma), quindi il puntatore grezzo non
serve tracciarlo e non crea un ciclo di possesso (il `moduleObj` possiede il `prg`, non il
contrario).

### D2. Grammatica: `ref ::= THISMODULE.`

Una regola accanto a `RESULT`/`INHERITED`, azione `emit(P_THISMODULE)`. Tutto il resto viene
gratis dalle regole esistenti di `ref`: `ref DOT ID` (lettura, `LOADX`), `ref DOT ID ASSIGN
expr` (scrittura, `STOREX`), `ref LPAR ... RPAR` (chiamata), `fact ::= ref` (valore). Non c'e'
una regola `THISMODULE ASSIGN expr`, quindi `thismodule := 1` e' un errore di sintassi. Il
lexer di `parser.c` riconosce `"thismodule"` -> `TOK_THISMODULE`, come le altre parole
chiave; nelle posizioni in cui la grammatica vuole un `ID` (dichiarazioni) diventa un errore
di sintassi. `lemon` deve chiudere senza conflitti; `cpl2.c`/`cpl2.h` si rigenerano e si
committano come escono.

### D3. Nuovo pcode `THISMODULE` 123, senza operando

`P_THISMODULE 123`, `MAX_PCODE 123`, `pcodetxt` = `"THISMODULE"`, classe
`pcodeThisModule` con `exec` che fa il push, `case` in `makePCode`. Nessun operando: il
modulo non si puo' conoscere a compile time (il nome con cui il modulo viene caricato lo
decide chi importa) e non serve. Alternativa scartata: riusare `LOAD` con un nome riservato
nel contesto di ogni modulo — aggiungerebbe un nome visibile (e stampato) a ogni modulo e
cambierebbe il layout.

### D4. Nessun blocco del nome (CLASSUSE): nessuna modifica al compilatore

`thismodule.limite` emette `THISMODULE` + `LOADX limite`; `emitAccessoNome` non viene mai
chiamato per `limite`, quindi il nome non finisce in `usati` e non entra in `CLASSUSE`. Il
comportamento richiesto dalla spec e' quindi gia' quello naturale: il lavoro e' solo
verificarlo con un test (anche nel caso misto nudo + qualificato, dove il nudo blocca).

### D5. Errori e cache ereditati da LOADX/STOREX

Nessun codice nuovo per promozione, `--typecheck`, nome assente, builtin: sono quelli di
`LOADX`/`STOREX` sul `moduleObj`. L'inline cache colpisce gia' (il modulo risponde
`contestoPosizionale()`), e a ogni esecuzione la stessa riga vede sempre lo stesso modulo.

## Risks / Trade-offs

- [`thismodule` diventa riservato e rompe un sorgente che lo usa come nome] -> nessuna
  fixture lo usa (verificato con grep); il rischio e' accettato e segnato BREAKING.
- [Il nome stampato del programma principale (`<module tm_uso>`) dipende dal nome del file
  che `runModule` riceve] -> `runtest` copia il sorgente in `<tmp>/<nome>.cpl` e passa
  `<tmp>/<nome>` all'interprete, quindi il nome del test si conserva (`runtest.c`).
- [Un futuro `pcodeProgram` creato fuori da `loadModule`/`runPCode` dimentica `modulo`] ->
  errore esplicito invece di un crash (D1); da annotare in `AGENTS.md`.
- [`thismodule.x` e' piu' lento del nudo `x` (LOADX con cache contro `LOAD_LOCAL`/
  `LOAD_MODULE`)] -> accettabile: si usa solo quando il nudo e' coperto; l'ottimizzazione a
  compile time e' rimandata (Non-Goals).

## Migration Plan

Nessuna migrazione: i `.pcd` vecchi girano invariati; quelli nuovi richiedono l'interprete
nuovo. Rollback = revert del commit (compilatore, interprete e `cpl2.c`/`cpl2.h` insieme).
