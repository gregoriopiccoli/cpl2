## MODIFIED Requirements

### Requirement: IMPORT carica i moduli e rimuove le stringhe

L'interprete SHALL eseguire `IMPORT` usando l'intero N del suo operando come numero di nomi
da consumare: SHALL caricare (o prendere dalla cache) ed eseguire, in ordine dal basso verso la
cima, il modulo nominato da ciascuna delle N stringhe in cima allo stack, quindi SHALL rimuoverle
lasciando intatto ciò che sta sotto di esse, senza stampare nulla. Per ogni modulo SHALL aggiungere
il simbolo descritto in `interpreter-modules`.

#### Scenario: Un solo modulo

- **WHEN** il programma esegue `import a`, dove il modulo `a` dichiara `var int x := 1`, e poi `? a.x`
- **THEN** l'output è `1` e il nome `a` non viene stampato dall'`import`

#### Scenario: Più moduli

- **WHEN** il programma esegue `import a, d.b.c` (`IMPORT 2` con `a` sotto `d.b.c`), dove `d/b/c`
  dichiara `var int y := 7`, e poi `? a.x, " ", d.b.c.y`
- **THEN** l'output è `1 7` ed entrambe le stringhe sono state rimosse dallo stack

#### Scenario: Stack pulito per il comando successivo

- **WHEN** il programma dichiara `var int z := 5`, esegue `import a` e poi `? z`
- **THEN** l'output è `5`: lo stack torna alla profondità che aveva prima di `IMPORTID`

### Requirement: IMPORTID, IMPORTIDX e IMPORT non sono più p-code non implementati

L'interprete SHALL riconoscere `IMPORTID`, `IMPORTIDX` e `IMPORT` nella fabbrica dei p-code:
l'esecuzione di un `.pcd` che contiene un comando `import` senza `from` non SHALL terminare con
l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 con import semplice

- **WHEN** viene eseguito il p-code compilato da un sorgente che contiene `import a` e il modulo `a`
  esiste
- **THEN** il programma si esegue senza l'errore `pcode not implemented` e termina con codice 0

#### Scenario: Programma cpl2 con nome puntato

- **WHEN** viene eseguito il p-code compilato da un sorgente che contiene `import a.b.c` seguito da
  `? a.b.c.y`, con il modulo `a/b/c` che dichiara `var int y := 7`
- **THEN** il programma si esegue senza l'errore `pcode not implemented` e stampa `7`
