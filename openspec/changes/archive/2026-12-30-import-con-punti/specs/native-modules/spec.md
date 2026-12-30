## MODIFIED Requirements

### Requirement: Un modulo nativo ha la precedenza su un file con lo stesso nome

Quando il nome scritto nell'`import` e' quello di un modulo nativo, `import` SHALL usarlo da qualunque cartella e SHALL NOT cercare
né caricare il file `.pcd` derivato da quel nome, anche quando quel file e' il programma principale.

#### Scenario: file omonimo ignorato
- **WHEN** nella directory del programma esiste `time.pcd` che stampa `caricato` e il programma
  esegue `import time` e poi `? time.Date`
- **THEN** non stampa `caricato` e stampa la firma di `Date`

#### Scenario: programma con il nome di un modulo nativo
- **WHEN** il programma principale `time.pcd` esegue `import time` e poi `? (time.Milliseconds() is int)`
- **THEN** stampa `true`

#### Scenario: file omonimo in una sottocartella
- **WHEN** `geo/math.pcd` dichiara `x` uguale a `7` e il programma esegue `import geo.math` e `? geo.math.x`
- **THEN** stampa `7`
