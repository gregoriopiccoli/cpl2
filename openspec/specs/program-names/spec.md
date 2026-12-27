# program-names Specification

## Purpose
I nomi dei programmi di cpl2, il comando nel testo d'uso, i prefissi dei loro messaggi e come `cpl2-elaborate` trova gli altri.

## Requirements

### Requirement: I nomi dei programmi

I programmi di cpl2 SHALL chiamarsi `cpl2` (interprete), `cpl2-comp` (compilatore), `cpl2-verify` (verificatore), `cpl2-elaborate` (elaboratore) e `cpl2-asm` (listato del p-code), con `.exe` su Windows. `make` SHALL NOT costruire programmi con i nomi di prima.

#### Scenario: costruzione
- **WHEN** si esegue `make` in una copia pulita del progetto
- **THEN** esistono `cpl2`, `cpl2-comp`, `cpl2-verify`, `cpl2-elaborate`, `cpl2-asm`, e non esistono `interpreter`, `compiler`, `verify`, `elaborate`, `asm`

#### Scenario: compilare ed eseguire
- **WHEN** si esegue `./cpl2-comp fib.cpl` e poi `./cpl2 fib`
- **THEN** `fib.cpl` viene compilato in `fib.pcd` ed eseguito

### Requirement: Il testo d'uso dice il comando

La riga `usage:` di ogni programma SHALL cominciare con il nome del programma da scrivere.

#### Scenario: il verificatore
- **WHEN** si esegue `./cpl2-verify --help`
- **THEN** la prima riga e' `usage: cpl2-verify [options] <file.pcd>`

### Requirement: I prefissi dei messaggi

I messaggi di `cpl2-verify`, `cpl2-elaborate` e quelli di `--jit` SHALL tenere i prefissi `verify:`, `elaborate:` e `jit:`.

#### Scenario: il riepilogo
- **WHEN** si esegue `./cpl2-verify prog` e tutti i 3 obblighi sono dimostrati
- **THEN** l'ultima riga e' `verify: 3 proved, 0 refuted, 0 not proved`

### Requirement: I programmi accanto

`cpl2-elaborate` SHALL usare `cpl2-comp`, `cpl2-verify` e `cpl2` della cartella del proprio eseguibile. Se ne manca uno SHALL fermarsi prima di modificare il sorgente.

#### Scenario: manca il verificatore
- **WHEN** la cartella contiene `cpl2-elaborate`, `cpl2-comp` e `cpl2`, ma non `cpl2-verify`
- **THEN** `cpl2-elaborate m.cpl` esce con 2 e il messaggio nomina `cpl2-verify`
