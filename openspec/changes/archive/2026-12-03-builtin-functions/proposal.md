# Proposal

## Why

Il supporto ai built-in si ferma a `hello`, zero parametri: `cppFunc::getParms()` e' ancora lo
stub che toglie un solo elemento dallo stack, quindi qualunque built-in con argomenti
lascerebbe lo stack incoerente; inoltre una chiamata con parametri per nome non raggiunge
nemmeno un built-in, perche' `pcodeCallNamed` accetta solo `procObj`. Mancano quindi sia un
protocollo di chiamata vero (arita', parametri posizionali e per nome, tipo degli argomenti,
valore di ritorno) sia built-in utili con cui provarlo.

La change `typecheck-option` introduce il flag `tipocheckOpzione` e l'opzione
`--typecheck`/`-c`, ma un programma non ha modo di sapere se il check e' acceso ne' di
cambiarlo mentre gira: un built-in `typecheck` rende il flag osservabile e pilotabile dal
sorgente, e `At`/`RAt` danno due built-in con piu' parametri e un opzionale su cui il
protocollo si esercita davvero.

## What Changes

- Nuovo protocollo dei built-in: `builtinArgs` valida l'arita' (`min`..`max` parametri),
  abbina gli argomenti per posizione e per nome con le stesse regole di `named-parameters`,
  legge gli argomenti con tipo stretto (`bool`, `int`, `str`), distingue "parametro assente"
  da "parametro presente", toglie chiamato e argomenti dallo stack e vi lascia il solo
  risultato. `cppFunc::getParms()` sparisce.
- Macro sottili sopra `builtinArgs` (`BUILTIN_ARGS`/`BUILTINEND`, `ARG_*`, `RETURN_*`) che
  generano i due ingressi `call`/`callPerNome` e il corpo tipizzato; `BUILTIN(fn)` resta come
  scorciatoia per un built-in senza parametri durante la transizione.
- `obj::callPerNome()` come punto di dispatch virtuale: la chiamata con nomi arriva a
  proc/func/metodi (**invariato**) e ai built-in; ogni altro oggetto continua a fallire con
  l'errore di sempre.
- Nuovo built-in `typecheck([on])`: senza argomento restituisce se il check e' attivo senza
  cambiare nulla; con `on` (bool, anche `on:=...`) imposta il flag e restituisce il valore
  precedente. Parametro assente e `false` sono cose diverse.
- Nuovi built-in `At(find, source [, occorrenza:=1])` e `RAt(find, source [, occorrenza:=1])`:
  indice 0-based della `occorrenza`-esima presenza di `find` in `source`, da sinistra o da
  destra, contando anche le occorrenze sovrapposte; `-1` se non c'e'. `find` vuota e
  `occorrenza < 1` sono errori runtime.
- **BREAKING** `hello` viene eliminato: i fixture e la documentazione che lo usano come
  "built-in qualsiasi" passano a `typecheck`.
- La change si appoggia a `typecheck-option` (flag globale e opzione CLI) e ne supera la
  Non-Goal "nessun modo di spegnere il check una volta acceso": da qui il check si spegne e si
  riaccende a runtime dal sorgente.

## Capabilities

### New Capabilities

- `builtin-functions`: protocollo di chiamata dei built-in (arita', parametri posizionali e
  per nome, tipi stretti, valore di ritorno, pulizia dello stack), i built-in `At` e `RAt`,
  e la rimozione di `hello`.

### Modified Capabilities

- `named-parameters`: le chiamate con nomi valgono anche per i built-in che dichiarano i nomi
  dei propri parametri; lo scenario che oggi rifiuta `hello(x:=1)` cambia.
- `type-checking`: il built-in `typecheck` puo' leggere e impostare a runtime lo stesso flag
  dell'opzione `--typecheck`/`-c`, restituendo il valore precedente.

## Impact

- `cplobject.h`: `obj::callPerNome()` con l'errore di default.
- `interpreter.cpp`: `cppFunc`, `builtinArgs`, le macro, `pcodeCallNamed::exec`, la rimozione
  di `hello`, i tre built-in nuovi e la lettura/scrittura di `tipocheckOpzione`;
  `procParm::initParmsPerNome` viene rifattorizzato per condividere l'abbinamento con
  `builtinArgs`.
- `test/`: `nomi_bloccati`, `qualified_cache`, `thismodule`, `tm_uso` (e i loro `.out`) e
  `named_parm_err` passano da `hello` a `typecheck`/a un oggetto non chiamabile; nuovi
  fixture per `typecheck`, `At`, `RAt` e per gli errori di arita'/nome/tipo.
- `AGENTS.md` ("The only builtin is `hello`") e `primo.cpl`; nessuna modifica a grammatica,
  p-code, `emit.c`, `parser.c`, formato `.pcd` o `cli.c`.
- Dipendenza: `typecheck-option` deve essere applicata prima (fornisce `tipocheckOpzione`);
  la sua Non-Goal sul non poter spegnere il check va aggiornata nello stesso giro.
