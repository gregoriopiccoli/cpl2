## MODIFIED Requirements

### Requirement: I blocchi sono scope delle variabili
Una `var` dichiarata in un blocco SHALL essere visibile dalla dichiarazione alla fine del blocco.
Sono blocchi: i rami di `if`/`elseif`/`else`, i corpi di `while`, `repeat`, `for`, `for each`, i
rami di `switch` (`case`, `else`), i corpi di `try`, `catch`, `finally`, il corpo di `begin`. La
condizione di `until` SHALL vedere le variabili del corpo del `repeat`.

#### Scenario: dichiarazione dopo il blocco
- **WHEN** un programma contiene `if true`, `var int x := 100`, `else`, `var int y := 200`, `end` e poi `var int x, y` e `? x, y`
- **THEN** il programma termina senza errori e stampa `nilnil`

#### Scenario: stesso nome in due rami
- **WHEN** il ramo `then` di un `if` dichiara `var int x := 1` e il ramo `else` dichiara `var str x := "a"`
- **THEN** la compilazione riesce e ogni ramo usa la propria `x`

#### Scenario: fuori dal blocco il nome non esiste
- **WHEN** un `if true` dichiara `var int z := 1` e dopo l'`end` il programma esegue `? z`
- **THEN** l'esecuzione fallisce con `z name not found`

#### Scenario: until vede il corpo
- **WHEN** un `repeat` dichiara `var int k := i` e termina con `until k >= 3`
- **THEN** il ciclo termina quando `k` vale 3

#### Scenario: begin
- **WHEN** un `begin` dichiara `var int w := 1` e dopo l'`end` il programma dichiara `var str w := "a"` e lo stampa
- **THEN** la compilazione riesce e viene stampato `a`
