## MODIFIED Requirements

### Requirement: Derivazione del percorso di un modulo dal nome

Un nome di modulo è una sequenza di identificatori separati da punto. L'interprete SHALL
derivare il percorso del modulo sostituendo ogni punto con un separatore di directory,
accodando il suffisso `.pcd` e cercando il risultato prima nella directory del p-code che contiene
il comando `import`, poi nelle altre cartelle di ricerca (spec `module-search`). Un nome che e' un modulo nativo (`time`, `file`) SHALL essere risolto prima
di derivare il percorso: il modulo nativo vince su un file con lo stesso nome.

#### Scenario: Modulo nativo

- **WHEN** accanto al programma esiste `time.pcd` (che stampa un testo) e il programma esegue
  `import time` e `? time.Dict`
- **THEN** il file non viene letto ne' eseguito e viene stampato `[Date,Milliseconds]`

#### Scenario: Nome semplice

- **WHEN** un programma eseguito da `dir/mio.pcd` contiene `import a`
- **THEN** il primo file cercato è `dir/a.pcd`

#### Scenario: Nome puntato

- **WHEN** un programma eseguito da `dir/mio.pcd` contiene `import a.b.c`
- **THEN** il primo file cercato è `dir/a/b/c.pcd`

#### Scenario: Import dentro un modulo

- **WHEN** il modulo `dir/x/mod.pcd` contiene a sua volta `import a`
- **THEN** il primo file cercato è `dir/x/a.pcd`, nella directory del modulo che importa, e
  `dir/a.pcd` non si cerca, se `dir` non è fra le cartelle di `--path`

### Requirement: Nome completo di un modulo

Ogni modulo caricato da un file SHALL avere un nome completo: il percorso del file dalla cartella del programma principale, o
dalla cartella di ricerca in cui e' stato trovato (spec `module-search`), senza estensione e con i punti al posto dei separatori. Il nome completo SHALL non dipendere da chi importa il modulo ne' da come il nome e'
scritto nell'`import`. Il programma principale SHALL avere come nome completo il suo nome di modulo.

#### Scenario: importato da due cartelle
- **WHEN** il programma esegue `import geo.base` e `import geo.api`, e `geo/api` contiene `import base` e `? base`
- **THEN** `geo/api` stampa `<module geo.base>`

#### Scenario: moduli nella cartella del programma
- **WHEN** il programma esegue `import q1` e `? q1`
- **THEN** stampa `<module q1>`

#### Scenario: moduli di una libreria
- **WHEN** `lib/tui/campo` contiene `import lista` e `? lista`, e il programma importa `tui.campo` dalla libreria
- **THEN** stampa `<module tui.lista>`
