## ADDED Requirements

### Requirement: verify segue il modo di un Pipe

`verify` SHALL conoscere il modo di un `file.Pipe` creato nella funzione e dare un obbligo `pre of Pipe.<metodo>` per ogni metodo che richiede un canale in lettura o in scrittura. Dopo `os.Exec` il modo dei `Pipe` passati SHALL dipendere dal risultato: aperti se non e' `nil`.

#### Scenario: Pipe mai aperto
- **WHEN** una proc esegue `var file.Pipe! p := file.Pipe()` e poi `p.Read()`
- **THEN** `pre of Pipe.Read` e' `refuted`

#### Scenario: risultato controllato
- **WHEN** `p.ReadAll()` e' nel ramo di `if os.Exec("ls", wait := true, output := p) = 0`
- **THEN** `pre of Pipe.ReadAll` e' `proved`

### Requirement: Le funzioni di os non cambiano le variabili

Per `verify` una funzione del modulo `os` SHALL lasciare com'erano le variabili dei moduli, gli attributi e i contenitori, salvo i `Pipe` e i `File` passati a `Exec`. I risultati che possono mancare SHALL poter essere `nil`.

#### Scenario: variabile del modulo
- **WHEN** una proc esegue `n := 1`, poi `os.Exec("ls", wait := true)`, poi `assert n = 1`, con `n` variabile del modulo
- **THEN** l'`assert` e' `proved`

#### Scenario: risultato che puo' mancare
- **WHEN** una proc esegue `var int! c := os.Exec("ls", wait := true)`
- **THEN** `type of c` e' `not proved`
