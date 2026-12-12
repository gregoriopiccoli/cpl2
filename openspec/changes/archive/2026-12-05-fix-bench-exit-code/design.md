# Design

## Context

`benchPcd(fn)` oggi è un ciclo nanobench attorno a `runModule(fn)` + `theSys.unloadModules()`
e restituisce sempre 0: il valore di `runModule` (0 caricato, 1 no) viene ignorato, e la
diagnostica di `pcodeProgram::loadPcd` esce a ogni iterazione. Un errore a runtime invece è
già gestito: l'eccezione esce dal ciclo, `main` stampa una riga e restituisce 1 senza tabella
(nanobench stampa la tabella solo a fine `run`). Con `--jit`, `main` chiama già
`jitControlla(percorso)` prima di `benchPcd`.

## Goals / Non-Goals

**Goals:**
- Un file non caricabile con `-b`: una diagnostica, nessuna tabella, codice 1.
- Nessun costo dentro la misura e nessuna esecuzione in più del programma.

**Non-Goals:**
- Cambiare il ciclo misurato (`runModule` + `unloadModules`) o il formato della tabella.
- Gestire un modulo importato che non si carica: è un errore a runtime (`import failed`), già
  coperto dal requisito dei codici d'uscita degli errori a runtime.

## Decisions

**D1 — Caricamento di prova in `benchPcd`, fuori dalla misura.** Prima di `Bench().run`,
`benchPcd` fa `pcodeProgram prova; if (!prova.loadPcd(fn)) return 1;` e poi butta `prova`: il
caricamento non esegue niente, stampa la diagnostica una volta e decide il codice. Dopo, il
ciclo resta identico e la funzione restituisce 0.
- *Alternativa scartata:* un'esecuzione di riscaldamento con `runModule(fn)` fuori dalla misura.
  Eseguirebbe il programma una volta in più, con il suo output su stdout: cambierebbe ciò che
  `-b` stampa.
- *Alternativa scartata:* controllo in `main` invece che in `benchPcd`. Le chiamate dirette di
  `test_cc_translation()` (`--test`) resterebbero scoperte; dentro `benchPcd` la regola vale per
  ogni chiamante.

**D2 — Il caricamento di prova usa `loadPcd` direttamente, non `caricaModulo`.** `caricaModulo`
metterebbe il modulo nella cache di `sys` e lo eseguirebbe; `loadPcd` legge solo il file. Il
file viene letto due volte (prova + prima iterazione), costo trascurabile e fuori dalla misura.

## Risks / Trade-offs

- [Il file cambia fra la prova e la misura] → caso irrilevante per uno strumento di misura
  manuale; la misura riporterebbe la diagnostica come oggi.
- [Costo di un caricamento in più] → una lettura del file, fuori dal ciclo misurato.
