# Design: serializzazione

## Context

Vedi `proposal.md` per il perche' e `serialization.cpl` per le note e le decisioni (D1-D8). Il modulo
nativo `file` (`interpreter.cpp`, dopo `NATIVE_METHODS(File)`) ha oggi `fileObj` (un `FILE*`, nome,
modo `'r'/'w'/'a'`), il tipo `fileType` (un `baseType` chiamabile) e i metodi in
`NATIVE_METHODS(File)`, che leggono e scrivono direttamente con `getc`/`fwrite`. `Clone`
(`copiaProfonda`) ha gia' lo schema "originale gia' visto -> copia" e la costruzione di un'istanza
senza `Init` (`copiaDiDefault`); la costruzione esegue gli inizializzatori con
`eseguiInizializzatori`, gli invarianti con `classObj::invariantiValgono`, gli attributi costanti si
scrivono con `instanceObj::inizializzaCostante`.

## Goals / Non-Goals

**Goals:**
- Un solo serializzatore e un solo lettore, indipendenti da dove vanno le righe (disco o memoria).
- Nessun costo per chi non serializza: niente nel percorso delle chiamate, niente p-code nuovo.
- Il giro `Save` -> `Retrieve` ridà un valore uguale, con le stesse condivisioni e gli stessi cicli.

**Non-Goals:**
- Istanze di classi generiche, `ToData`/`FromData`, attributi esclusi, il tipo dei contenitori
  marcati nel file, funzioni di modulo `file.Save(v, nome)`: fuori da questo passo (note, sezione 8).
- Rileggere ogni file scritto da `cpl` con contenitori prima di un `O<n>` (la numerazione di `cpl`
  conta solo le istanze: D5).
- `verify`: le chiamate restano opache.

## Decisions

### 1. Una classe C++ sola per File e MemFile

`fileObj` tiene le due forme: il file su disco (`FILE*`) e, con `memoria` vero, il testo in una
`std::string` con una posizione di lettura. Le operazioni sono sue (`aperto`, `leggibile`,
`scrivibile`, `leggiRiga`, `leggiTutto`, `scrivi`, `fine`, `chiudi`) e scelgono la forma con un test;
i metodi di `NATIVE_METHODS(File)` si riscrivono su di esse, con gli stessi messaggi, cosi' valgono
per tutti e due e `Save`/`Retrieve` si scrivono una volta. Il modo `'b'` e' lettura e scrittura
(`MemFile()`, `SetText`); `riga` conta le righe lette dall'apertura, per i messaggi di `Retrieve`.

Alternative scartate: una base astratta con due classi derivate (piu' codice per lo stesso risultato:
il costo di un test per operazione di I/O non conta); `MemFile` come classe cpl2 scritta nel
linguaggio (non potrebbe essere un sottotipo di un `baseType` e duplicherebbe il lettore).

### 2. MemFile sottotipo di File

`memFileType` e' un secondo tipo del modulo. `fileType::contieneValore` accetta i valori dei due
tipi (oggi `staIn` confronta `tipoDi()` con il tipo foglia: va guardato dove i `baseType` decidono
l'appartenenza) e `fileType::accettaSottotipo(memFileType)` e' vero, cosi' `sottotipo()`, `-c`,
`is`, `switch type` e i parametri funzionano senza casi speciali. I metodi si cercano prima nella
tabella `MemFile` (`SetText`, `Text`) e poi in `File`; `Dict` di un `MemFile` elenca le due tabelle.

### 3. Il serializzatore

Una funzione ricorsiva che scrive righe con le operazioni del punto 1, con una mappa `obj* -> numero`
(come `copiaProfonda::fatte`) assegnato prima del contenuto, e il percorso corrente (una pila di
pezzi `.a`, `[1]`, `["k"]`) per il messaggio di errore. Le forme dei valori semplici riusano le
stampe esistenti (`floatObj::print`, le stampe di date e ore) piu' la codifica delle stringhe; le
chiavi dei dizionari si ordinano come `Keys()`. Gli attributi di un'istanza sono i nomi del layout
della classe il cui slot di classe non e' un metodo, un template, uno stato o un enum, senza nomi con
un punto, in ordine alfabetico; il valore si legge come `loadDirect` (materializza). Le righe sono
accumulate in una stringa e scritte alla fine, cosi' un errore non lascia un valore a meta' nel file.
Le scritture di un attributo usano `instanceObj::inizializzaCostante` (lo `STORE_INIT`: materializza,
`storeSlot` con promozione e `-c`, ignora i flag di costante e di stato), poi `congela` se lo slot e'
costante.

### 4. Il lettore

Un parser a discesa ricorsiva su righe, con il numero di riga per i messaggi e un vettore `numero ->
oggetto` riempito alla creazione (prima del contenuto). Gli oggetti letti stanno in un vettore di
`lockgc_ptr` fino alla fine (come `copiaProfonda::bloccate`): non sono raggiungibili finche' non
sono nel loro contenitore. Un'istanza: il modulo con `theSys.loadModule` (`currentDir`, come un
`IMPORT`: la cartella del programma, o del modulo che si sta caricando), scelto come il prefisso piu'
lungo del nome che e' in cache, nativo o ha un file (i nomi dei moduli possono avere punti), la classe con `posizioneDi` nel modulo, un'istanza sul
layout della classe senza `Init`, `eseguiInizializzatori`, poi per ogni `nome=valore` la scrittura
con le regole di `storeDirect` (promozione, marcatura, `-c`), `inizializzaCostante` per i const
(congelamento compreso), senza `controllaGuardia` per gli attributi guardati. Gli invarianti si
controllano alla fine, per ogni istanza letta, in ordine di lettura. Un `nome=valore` la cui prima
riga del valore apre un contenitore o un'istanza continua sulle righe seguenti.

### 5. Gli enum ricordano dove sono dichiarati

`enumType` non sa il suo modulo: `ENUM` gli da' il contesto dichiarante (modulo, o classe e modulo),
per scrivere `e m.colore.rosso` / `e m.C.colore.rosso`. In lettura il valore si trova con `load` sul
modulo (e sulla classe), poi sull'enum.

## Risks / Trade-offs

- [Un riferimento `O<n>` a un contenitore non ancora completo, assegnato a un attributo tipizzato,
  viene marcato con gli elementi letti fin li'] -> e' il caso dei cicli fra contenitori tipizzati,
  raro; con `-c` un elemento letto dopo e' controllato dalla scrittura nel contenitore marcato.
- [Caricare il modulo di un programma principale lo riesegue (D8)] -> documentato nel manuale, con il
  consiglio di mettere le classi da salvare in un modulo.
- [I file con contenitori prima di un `O<n>` non coincidono con la numerazione di `cpl` (D5)] ->
  documentato; un file senza contenitori o senza riferimenti e' identico.
- [Riscrivere i metodi di `File` sull'interfaccia cambia codice gia' testato] -> `test/file_mod.cpl`
  deve passare senza cambiare il suo `.out`.

## Migration Plan

Nessuna: nessun cambiamento di p-code ne' di grammatica; i programmi esistenti non vedono differenze
(tranne `Dict` di un `File`, che elenca anche `Save` e `Retrieve`).
