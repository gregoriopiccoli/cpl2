# Design

## Context

I metodi built-in di un tipo sono in `tabellaMetodi` (`fabbriche` registrate da
`NATIVE_METHODS(<tipo>)`, `metodi` intern -> `cppFunc*` riempita da `cercaMetodo` alla prima
ricerca, a GC fermo). `strObj::load`, `arrayObj::load`, `dictObj::load`, `tupleObj::load` cercano il
nome e restituiscono `new metodoLegato(this, f)`, oppure `<tipo>: method 'X' not found`; i loro
`store` lanciano `<tipo>: i metodi non si assegnano`. Un metodo legato si esegue con
`cppFunc::chiamaSu(ricevente, cnt, interp, perNome)`, che legge gli argomenti dalla pila e mette il
risultato al posto del chiamato.

La change accessori (classi) ha fissato la regola: `o.X` senza membro `X` vale `get_X()`.

## Goals / Non-Goals

**Goals:** la stessa regola per i built-in; `Len` di str/array/dict/tuple come primo uso; nessun
costo in piu' per gli altri metodi.

**Non-Goals:** le altre proprieta' (`Year`, `Hour`, `Message`, ...): change successiva, sara'
solo una rinomina in `get_X`; accessori in scrittura per i built-in (`set_X`): nessun caso oggi.

## Decisions

- **`tabellaMetodi::accessori`** (`intern di X -> cppFunc*`): riempita in `cercaMetodo` quando la
  tabella diventa pronta, per ogni metodo `get_<X>` con `X` non vuoto e senza parametri (la firma
  del `cppFunc`). Una funzione `cercaAccessore(t, nome)` la consulta (dopo aver reso pronta la
  tabella). Alternativa scartata: concatenare `"get_"+nome` e internarlo a ogni accesso.
- **Ordine in `load`**: metodo `X` prima, accessore poi, errore infine. Gli altri metodi
  (`Left`, `Append`, ...) fanno esattamente la ricerca di oggi; solo `Len` (che non e' piu' un
  metodo) fa due ricerche, ma risparmia l'allocazione del `metodoLegato`.
- **Esecuzione**: una funzione comune `noinline` `eseguiAccessore(obj* ricevente, cppFunc* f)` usa
  la pila di `interpCorrente` come `instanceObj::slice`: mette un segnaposto (il ricevente stesso)
  nella posizione del chiamato, `f->chiamaSu(ricevente, 0, in, false)`, prende il risultato dalla
  cima e la ripristina. Il ricevente resta sulla pila di `LOADX` sotto, quindi il GC lo vede.
- **`store`**: se il nome e' un accessore, `<tipo>: X e' in sola lettura`; altrimenti il messaggio
  di oggi. Si controlla solo nel ramo di errore, quindi non costa niente.
- **Rinomina**: le quattro `BUILTIN_FUNC(int, Len, ())` diventano `BUILTIN_FUNC(int, get_Len, ())`
  / `END_BUILTIN(get_Len)`; il corpo di `str` passa gia' `"Len"` a `utf8Conta`, quindi il messaggio
  resta `Len: stringa UTF-8 non valida`. La stampa diventa `<func int str.get_Len() -- built-in>`.
- **Purpose delle spec**: le spec principali `string-methods`, `array-methods`, `dict-methods`,
  `tuple-methods` elencano `Len` fra i metodi nel `## Purpose`, che un delta non modifica: si
  ritoccano a mano (`Len` come accessore) quando si applica.

## Risks / Trade-offs

- [Programmi esistenti con `.Len()` si rompono] → voluto (BREAKING); il messaggio
  `call (with interpreter) not implemented` e' poco chiaro, ma e' quello di ogni chiamata di un
  `int`: migliorarlo e' fuori da questa change (una nota in `todo.md`).
- [Una classe utente con `get_Len` e un array si usano allo stesso modo solo con `x.Len`] → e' il
  punto della regola; `x.get_Len()` funziona per entrambi.
