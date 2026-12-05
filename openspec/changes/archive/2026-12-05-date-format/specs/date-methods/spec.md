## ADDED Requirements

### Requirement: Format sostituisce i token del pattern

`d.Format(pattern)` SHALL leggere il pattern da sinistra a destra e sostituire, a ogni
posizione, il token più lungo che vi comincia: `YYYY` (anno a 4 cifre), `YY` (ultime 2 cifre
dell'anno), `MMMM`/`MMM` (nome del mese intero/abbreviato), `MM`/`M` (mese con/senza zero),
`DD`/`D` (giorno con/senza zero), `dddd`/`ddd` (nome del giorno della settimana
intero/abbreviato).

#### Scenario: formato italiano numerico
- **WHEN** il programma esegue `? #2026-10-04#.Format("DD/MM/YYYY")`
- **THEN** stampa `04/10/2026`

#### Scenario: senza zeri
- **WHEN** il programma esegue `? #2026-03-03#.Format("D/M/YY")`
- **THEN** stampa `3/3/26`

#### Scenario: nomi
- **WHEN** il programma esegue `? #2026-10-04#.Format("dddd D MMMM YYYY")`
- **THEN** stampa `domenica 4 ottobre 2026`

#### Scenario: nomi abbreviati
- **WHEN** il programma esegue `? #2026-03-03#.Format("ddd D MMM")`
- **THEN** stampa `mar 3 mar`

#### Scenario: anno a due cifre con zero
- **WHEN** il programma esegue `? #0005-01-09#.Format("YY")`
- **THEN** stampa `05`

### Requirement: Il testo del pattern fuori dai token

Il testo fra `[` e `]` SHALL essere copiato senza le parentesi e senza interpretarlo; ogni altro
carattere che non inizia un token SHALL essere copiato così com'è, anche se non ASCII. Una
lettera maiuscola `D`, `M`, `Y` fuori dalle parentesi SHALL essere interpretata come token.

#### Scenario: testo letterale
- **WHEN** il programma esegue `? #2026-10-04#.Format("[Data:] DD.MM")`
- **THEN** stampa `Data: 04.10`

#### Scenario: lettere fuori dalle parentesi
- **WHEN** il programma esegue `? #2026-10-04#.Format("Data DD")`
- **THEN** stampa `4ata 04`, perché la `D` di `Data` è il token del giorno

#### Scenario: caratteri non ASCII
- **WHEN** il programma esegue `? #2026-10-04#.Format("D·MMM — YYYY")`
- **THEN** stampa `4·ott — 2026`

### Requirement: Format senza pattern scrive l'ISO

Il parametro `pattern` SHALL valere `"YYYY-MM-DD"` quando non è passato o vale `nil`, così che
`d.Format()` dia lo stesso testo della stampa della data.

#### Scenario: senza argomento
- **WHEN** il programma esegue `? #0005-01-09#.Format()` e `? #0005-01-09#.Format(nil)`
- **THEN** stampa `0005-01-09` due volte

#### Scenario: firma
- **WHEN** il programma esegue `? #2026-10-04#.Format`
- **THEN** stampa `<func str date.Format(str pattern:="YYYY-MM-DD") -- built-in>`

### Requirement: I nomi di Format sono italiani e minuscoli

I nomi dei mesi SHALL essere `gennaio febbraio marzo aprile maggio giugno luglio agosto settembre
ottobre novembre dicembre`, quelli dei giorni da lunedì `lunedì martedì mercoledì giovedì
venerdì sabato domenica`; le forme abbreviate SHALL essere le prime tre lettere (`gen`… `dic`,
`lun`… `dom`). Tutti in minuscolo e indipendenti dal locale del sistema.

#### Scenario: un giorno accentato
- **WHEN** il programma esegue `? #2026-10-07#.Format("dddd")`
- **THEN** stampa `mercoledì`

#### Scenario: tutti i mesi abbreviati
- **WHEN** il programma stampa `Format("MMM")` per il giorno 1 di ogni mese del 2026
- **THEN** stampa nell'ordine `gen feb mar apr mag giu lug ago set ott nov dic`

### Requirement: Una parentesi non chiusa è un errore

Una `[` nel pattern senza una `]` successiva SHALL far fallire l'esecuzione con
`Format: [ non chiusa nel pattern`. Una `]` senza `[` SHALL essere copiata come testo.

#### Scenario: parentesi aperta
- **WHEN** il programma esegue `? #2026-10-04#.Format("[giorno D")`
- **THEN** l'esecuzione fallisce con `Format: [ non chiusa nel pattern`

#### Scenario: parentesi chiusa da sola
- **WHEN** il programma esegue `? #2026-10-04#.Format("D]")`
- **THEN** stampa `4]`
