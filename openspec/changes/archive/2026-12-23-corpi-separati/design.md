# Design: corpi separati

## Context

Motivazione: `proposal.md`. Requisiti: `specs/separate-bodies/spec.md`.

L'idea di partenza era un `GOTO` nel punto di dichiarazione e una `LABEL` dove sta il corpo. Ma
`makeProcOrFunc` scorre il p-code dalla firma a `ENDFUNC`/`ENDPROC` per costruire il layout del frame
e per leggere `PURE`, `STATE_PRE` e `ABSTRACT`; `pcodeGenericFunc` cerca la fine nello stesso modo, e
`verify` divide così il programma in unità.

## Goals / Non-Goals

**Goals:** stesso comportamento del corpo sul posto; interprete, `verify` e formato invariati; stesso
`.pcd` di oggi per i sorgenti che non usano `...`.

**Non-Goals:**
- Ripetere la firma nel corpo. Per una func (`... func int doppio(int i)`) lemon dà un conflitto: dopo
  `... func x.` non si sa se `x` è una classe o il modulo di un tipo. Si potrà riprendere a parte.
- Corpi in un altro file; `pre`/`post` su più righe nella dichiarazione; `law` ed `event`.

## Decisions

### D1. Il corpo lo sposta il compilatore

Il p-code del corpo finisce tra la testata e `ENDFUNC`/`ENDPROC`, come se fosse scritto lì. È la
tecnica già usata per `post`, `old` e inizializzatori. Scartato `GOTO`/`LABEL`: obbligherebbe a
modificare interprete, generici e `verify`, senza vantaggi.

### D2. Grammatica

```
funcdecl ::= funcname procparlist impl modif_funz(L) observer firma_fine freccia PUNTINI.
procdecl ::= procname procparlist impl modif_funz(L) observer firma_fine freccia PUNTINI.
cmd      ::= ripresa EOL stm_list END EOL.
ripresa  ::= PUNTINI FUNC ripresa_nome.      ripresa ::= PUNTINI PROC ripresa_nome.
ripresa_nome ::= ID.                         ripresa_nome ::= ID DOT ID.
```

Provata il 2026-12-23 su una copia di `cpl2.gram`: zero conflitti con il token `PUNTINI` (usato anche
dal variadico `T a ...`), 8 conflitti con `DOT DOT DOT`, perché dopo la condizione della freccia `.`
può continuare l'espressione.

### D3. Sospendere e riprendere

Alla dichiarazione con `...`:
1. il p-code dall'inizio del corpo (`cornice.inizio`) in poi, cioè `old` e contratti della freccia, si
   stacca dal buffer e si conserva con gli intervalli e i nomi `old` della cornice, resi relativi.
   `PURE` e `STATE_PRE` sono emessi prima della cornice e restano dove sono;
2. si conservano lo scope della funzione e quello della classe (membri, basi, parametri di tipo,
   costanti, `local`), che oggi `scopeChiudi` libera;
3. si ricorda la destinazione e si emettono subito `ENDFUNC`/`ENDPROC`, `LOCAL` e `IMPLEMENTS_FUNC`.

Alla ripresa si riaprono gli scope, si riattacca il pezzo in fondo al buffer, si compila il corpo e
`contrattiChiudi` lavora come oggi. Il risultato è un intervallo in fondo al buffer.

### D4. Gli inserimenti si fanno a fine sorgente

Alla chiusura di una ripresa il corpo si stacca subito dal buffer. Inserirlo subito al suo posto renderebbe sbagliate le posizioni ancora in uso (`classeSospesa.pos`, altre
destinazioni). A fine sorgente si inseriscono corpi e `CLASSUSE` in ordine di posizione, **dall'ultimo al primo**. La posizione di una dichiarazione in una
classe va aggiornata quando `campiInitChiudi` sposta gli inizializzatori.

### D5. Nomi

Il corpo si compila con i nomi del modulo dichiarati fino alla ripresa. Il p-code può quindi differire
da quello sul posto nelle `LINE` e nel modo di leggere un nome del modulo (`LOAD_MODULE` invece di
`LOAD`); il risultato è lo stesso, perché `LOAD_MODULE` ricade sulla ricerca per nome. Un'assegnazione
a una costante dichiarata nel frattempo diventa un errore di compilazione invece che a runtime.
I nomi del modulo usati da un corpo di metodo entrano nel `CLASSUSE` della sua classe, quindi l'elenco
dei nomi usati si chiude a fine sorgente, non a `ENDCLASS`.

### D6. Diagnostica

- `tracciaBlocchi`: `...` fuori da parentesi su una riga `func`/`proc` chiude il blocco, come
  `abstract`; `... func`/`... proc` a inizio istruzione lo apre.
- `testaCorpo`: la riga di ripresa apre la testa dei contratti, quella con `...` no.
- `frecciaPostChiudi`: il testo del messaggio finisce prima di `...`.
- Con `--repl` dichiarazione e corpo stanno nello stesso pezzo; un corpo mancante rende il pezzo
  incompleto (codice 2), altrimenti nella sessione la forma non si potrebbe usare: una dichiarazione da
  sola sarebbe subito un errore.

## Risks / Trade-offs

- **I parametri non si vedono nel corpo.** È il prezzo della forma; il corpo sul posto resta valido e
  per i metodi brevi è ancora il più chiaro.
- **Posizioni del buffer dimenticate** → confronto automatico di ogni fixture con il corpo sul posto, e
  dei `.pcd` esistenti byte per byte.
- **Durata degli scope** → conservarli tutti fino a fine sorgente, senza copie parziali.
