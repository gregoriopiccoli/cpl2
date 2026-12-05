# Design

## Context

`pcodeProgram` possiede i suoi pcode (`vector<pcode*> prg`): `release()` li distrugge con
`delete` e svuota anche `labelPos`, e il distruttore chiama `release()`. I pcode delle costanti
(`pcodeIntConst`, `pcodeStrConst`, `pcodeFloatConst`, ...) tengono il valore in un
`lockgc_ptr`, che lo sblocca solo nel distruttore del pcode. `loadPcd` invece, sia all'inizio
sia nel ramo "has errors", usa `prg.clear()`: i puntatori spariscono, i pcode non vengono mai
distrutti e le costanti restano bloccate. A fine processo `main` trova oggetti nel GC e stampa
il report su stdout. Il ramo "has errors" legge poi `prg[prg.size()-1]` anche quando nessuna riga
è stata letta (file con la sola intestazione): accesso fuori dal vettore, segmentation fault.

## Goals / Non-Goals

**Goals:**
- Nessun pcode scartato da `loadPcd` resta vivo; nessun accesso a un vettore vuoto.

**Non-Goals:**
- Cambiare il messaggio `has errors!` o il fatto che esca su stderr.
- Cambiare quando `main` stampa il report del GC: con oggetti rimasti lo stampa ancora, ed è
  giusto che lo faccia per una perdita vera.
- Validare altro del contenuto (pcode sconosciuti, label fuori intervallo).

## Decisions

**D1 — `release()` al posto di `prg.clear()` in `loadPcd`.** All'inizio del caricamento e nel
ramo d'errore si chiama `release()`, che distrugge i pcode e svuota anche `labelPos` (oggi resta
con le posizioni del caricamento fallito). È l'operazione che il distruttore usa già, quindi non
si aggiunge un secondo modo di liberare i pcode.
- *Alternativa scartata:* far possedere i pcode a `unique_ptr`. Cambierebbe il tipo di `prg`
  usato in tutto il file per correggere due righe.

**D2 — Il controllo della fine guarda prima che ci sia almeno un pcode.** La condizione diventa
"il vettore è vuoto, oppure l'ultimo non è `PCODEEND 0`": un file con la sola intestazione è un
p-code incompleto e prende il ramo "has errors" come gli altri.

## Risks / Trade-offs

- [Un pcode con un distruttore che oggi non è mai stato eseguito dopo un caricamento fallito] →
  sono gli stessi distruttori che girano a ogni fine programma tramite `release()`; nessun
  percorso nuovo.
