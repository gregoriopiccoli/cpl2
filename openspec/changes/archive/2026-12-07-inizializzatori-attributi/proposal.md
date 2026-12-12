# Proposta: gli attributi si inizializzano per ogni istanza, prima di Init

## Why

Oggi `var T x := e` nel corpo di una classe valuta `e` **una sola volta**, quando si esegue la
dichiarazione della classe, e mette il valore nello slot della classe; ogni istanza lo copia alla
prima lettura o scrittura del membro. Le conseguenze:

- un contenitore o un oggetto è **condiviso** fra la classe e tutte le istanze:
  `var array[int] lista := []`, poi `c1.lista.Append(7)` fa vedere `[7]` anche a `c2.lista` e a
  `C.lista`;
- un inizializzatore che usa un altro attributo (`var int doppio := x * 2`) usa quello della classe,
  non quello dell'istanza;
- un inizializzatore non vede i nomi del modulo (`var int n := prossimo()` -> `name 'prossimo' not
  found in class m.C`) né può usare `this`;
- `Init` trova i valori calcolati alla dichiarazione, non per questa istanza.

La semantica attesa (quella di Java, C#, Kotlin) è che gli inizializzatori girino a ogni
costruzione, sull'istanza nuova, prima del costruttore.

## What Changes

- Il compilatore toglie gli inizializzatori dal corpo della classe (dove resta la dichiarazione con il
  tipo) e li raccoglie, nell'ordine del testo, in un **metodo nascosto** della classe.
- `C(args)` crea l'istanza, esegue i metodi nascosti delle classi della gerarchia (prima le basi,
  ogni classe una volta sola) e poi chiama `Init` come oggi.
- Un inizializzatore è codice di un metodo: vede l'istanza (`this`, gli attributi già inizializzati),
  i metodi e i nomi del modulo; non vede i parametri di `Init`.
- `C.x` letto dalla classe vale `nil` (la classe ha solo la dichiarazione).
- Tutti gli inizializzatori girano, anche quelli costanti: un'istanza appena costruita ha tutti gli
  attributi inizializzati materializzati, e la sua stampa li mostra.

## Capabilities

### New Capabilities

- `class-attribute-init`: gli inizializzatori degli attributi delle classi.

## Impact

- `cpl2.gram`, `parser.c`: un nonterminale fra `ASSIGN` e l'espressione di un `var` in un corpo di
  classe; lo spostamento degli inizializzatori in un metodo nascosto alla chiusura della classe
  (`emit_rotate`, come i `post`); `cpl2.c`/`cpl2.h` rigenerati.
- `interpreter.cpp`: `classObj` trova il proprio metodo nascosto a `ENDCLASS`, calcola l'elenco
  degli inizializzatori della gerarchia e lo esegue in `classObj::call`/`costruisci`; i nomi con un
  punto non si ereditano.
- Fixture: una nuova (`test/attributi_init.cpl`), e i `.out` che stampano istanze appena costruite
  (`istanza_print`, `istanza_layout`, `metodi_speciali`, ...) da ricontrollare uno per uno.
- `AGENTS.md`: il paragrafo delle istanze (materializzazione) e dei metodi speciali.
- I `.pcd` vecchi girano con la semantica vecchia (`VAR_STORE` nel corpo della classe).
