# Design

## Context

`LOADX`/`STOREX` su un'istanza provano la cache inline (`slotDichiarato`), poi `obj::load`/`store`
per nome. `instanceObj::load`/`store` delegano a `loadDirect`/`storeDirect`, che cercano il nome nel
layout della classe; se non c'e', oggi lanciano `name 'X' not found in istance of class C`. Questo
ramo d'errore e' l'unico punto da toccare: un campo vero non lo raggiunge mai.

I metodi speciali (`Init`, `Slice`, `Storeslice`) hanno gia' il modello da seguire: a `ENDCLASS`,
dopo `expandBaseClasses()` e `checkNomiBloccati()`, `checkMetodiSpeciali()` verifica la forma e
memorizza le posizioni; `legaMetodo(pos, ist)` lega il metodo senza materializzare lo slot;
`instanceObj::slice` chiama il metodo sullo stack di `interpCorrente`.

I nomi nudi nei metodi passano da `methVars::load/store` -> `inst->loadDirect/storeDirect`, che
restano invariati (decisione: niente accessori sul nome nudo).

## Goals / Non-Goals

**Goals:** accessori con costo zero sui campi e sui metodi; errori di forma e coerenza a fine
classe; nessun p-code nuovo.

**Non-Goals:** nome nudo nei metodi, accessori su `C.x`, interfacce `<a>` soddisfatte da
accessori, cache inline per gli accessori.

## Decisions

- **Tabella a fine classe** `classObj::accessori`: `unordered_map<int, coppia>` da intern di `X` a
  `{posGet, posSet}` (-1 se assente), costruita da un nuovo `checkAccessori()` chiamato in
  `pcodeEndClass` dopo `checkMetodiSpeciali()`. Scorre i nomi del layout della classe (propri ed
  ereditati, gia' espansi), riconosce i prefissi `get_`/`set_` con resto non vuoto, controlla la
  forma (`procType()`, `numParametri()`, parametro non variadico e non `@`), il conflitto con un
  membro `X` (`posizioneDi(X) >= 0`) e la coerenza dei tipi (`sottotipo` nei due sensi fra il
  risultato della firma di `get_X` e il tipo del parametro di `set_X`, presi da `firmaT`).
  Ricalcolata per ogni classe: ereditare la tabella della base non serve, perche' le posizioni
  sono gia' nel layout della derivata. Alternativa scartata: cercare `get_X` per nome a ogni
  accesso (concatenazione di stringhe e intern sul percorso dell'errore, e nessun controllo a fine
  classe).
- **Classe senza accessori**: la tabella vuota; `instanceObj::load` prova la tabella solo quando
  `loadDirect` ha gia' fallito, quindi un accesso riuscito non cambia di una istruzione. Il ramo
  nuovo va in una funzione `noinline` per non disturbare l'inlining di `load`/`store` (vedi le
  note di AGENTS.md su `storeSlot` e `interp::run`).
- **Chiamata**: come `instanceObj::slice`: `legaMetodo(pos, this)`, push del metodo e
  dell'eventuale argomento su `interpCorrente`, `call(n)`, risultato dalla cima. Il valore di
  `o.X := v` resta `v` perche' `pcodeStoreX` lascia comunque `val` sullo stack; `store` scarta il
  `nil` di `set_X`. L'istanza resta sullo stack di `LOADX`/`STOREX` durante la chiamata, quindi
  il GC la vede.
- **Cache inline**: dopo `load` per nome, `aggiornaCache` trova `posizioneDi(X) = -1` e la cache
  resta a -1; ogni accesso a un accessore passa da `load`. Va bene: costa una ricerca nel layout e
  una nella tabella, in piu' della chiamata. Una cache per accessori si aggiungera' se un profilo
  lo chiede.
- **Messaggi** in italiano come gli altri errori di classe, `class <modulo>.<Classe>: ...`; a fine
  classe `domain_error` come `checkMetodiSpeciali`, a runtime `domain_error`.

## Risks / Trade-offs

- [Un `get_x` aggiunto a una base rompe una derivata che ha il campo `x`] → e' la regola scelta
  (errore a fine classe della derivata), come per i nomi bloccati; il messaggio nomina la classe.
- [`o.x` su un accessore non e' piu' rapido di `o.get_x()`] → accettato; nessun impatto sui campi.
- [Un nome `get_...` gia' usato come attributo in codice esistente diventa un errore] → nessuna
  fixture e nessun sorgente della radice usa nomi `get_`/`set_` (verificato con grep).
