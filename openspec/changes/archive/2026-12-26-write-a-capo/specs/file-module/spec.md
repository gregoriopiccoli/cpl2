## MODIFIED Requirements

### Requirement: Scrivere

`f.Write(text := "", newline := true)` SHALL scrivere `text` seguito da `\n`, e senza `\n` se `newline` e' `false`; `f.WriteLine(s)` SHALL scrivere `s` seguita da `\n`. Il file SHALL essere aperto in `"w"` o `"a"`: su un file chiuso o aperto in lettura SHALL essere l'errore `<metodo>: the file is not open for writing`.

#### Scenario: scrittura e accodamento
- **WHEN** il programma apre `a.txt` in `"w"`, esegue `Write("uno")` e `Write("du", false)`, chiude, apre in `"a"`, esegue `Write("e")`, chiude, e poi legge tutto con `ReadAll()`
- **THEN** il testo letto e' `uno\ndue\n`

#### Scenario: scrittura su un file in lettura
- **WHEN** il programma apre un file esistente in `"r"` ed esegue `Write("x")`
- **THEN** l'esecuzione fallisce con `Write: the file is not open for writing`

### Requirement: Scrivere in un Pipe

`Write(data := "", newline := true)` SHALL scrivere il testo e andare a capo se `newline` e' `true`; `WriteLine(data)` SHALL andare a capo sempre. Se il programma lanciato non legge piu', SHALL essere un errore a runtime che si puo' prendere con `try`, senza terminare cpl2 per un segnale.

#### Scenario: programma gia' finito
- **WHEN** il programma lanciato e' finito e cpl2 esegue `p.Write("x")`
- **THEN** l'errore e' `Write: the program is no longer reading`
