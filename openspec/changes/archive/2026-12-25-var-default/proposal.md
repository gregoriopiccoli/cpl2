# Proposta: `var default`, il valore vuoto del tipo

## Why

Nel vecchio cpl `var default int i` faceva due cose: `i` partiva da 0 (non da `nil`) e il salvataggio non scriveva l'attributo finche' valeva 0. In cpl2
la prima si ottiene scrivendo `:= 0`, la seconda no: i file di `Save` contengono una riga per ogni attributo, anche vuoto. I sorgenti del vecchio cpl
che usano `default` non si compilano.

## What Changes

- **`var default T a, b`** dichiara `a` e `b` col valore vuoto di `T`: `0`, `0.0`, `false`, `""`, `[]`, `{}`, il 1 gennaio 2001 per una data, le
  00:00:00 per un orario (come il vecchio cpl). Vale ovunque si scriva `var`: modulo, corpi, blocchi, classi. Un contenitore e' nuovo ogni volta.
- **`Save` non scrive un attributo `var default` che ha quel valore.** `nil` invece si scrive (`i=nil`): e' un altro valore.
- **`Retrieve` non cambia**: un attributo che manca nel file ha gia' oggi il valore del suo inizializzatore.
- `default` non diventa una parola riservata: si riconosce solo subito dopo `var`.

## Impact

- `cpl2.gram`, `parser.c`, `interpreter.cpp`, `verify.cpp`, `traduci.c`, `misto.c`, `domande.c`, `elaborate.cpp`, test, manuali.
- **P-code**: tre pcode nuovi, nessun cambio di versione. I `.pcd` gia' compilati, e i file che salvano, restano uguali.
- **Sorgenti**: chi ha un *tipo* chiamato `default` e scrive `var default x` deve rinominarlo. Variabili, func e attributi con quel nome vanno bene.
