## ADDED Requirements

### Requirement: Una risposta gia' scritta

`--line <n> --answer <file>` SHALL applicare al segno della riga `n` la risposta contenuta nel file (`-`: stdin), con gli stessi controlli di una
risposta dell'assistente, senza chiamarne uno.

#### Scenario: risposta accettata
- **WHEN** il file contiene `verdict ko` e un `test` che fallisce sul codice della domanda
- **THEN** il sorgente riceve il `test`, l'esito `ko` e l'impronta, e l'uscita e' 0

#### Scenario: assistente configurato
- **WHEN** `CPL2_ASSISTANT` e' impostata e si usa `--answer`
- **THEN** quel comando non viene lanciato

### Requirement: Risposta scritta rifiutata

Una risposta di `--answer` che non supera i controlli SHALL essere rifiutata al primo tentativo, con `rejected:` e il motivo, uscita 1 e sorgente
intatto.

#### Scenario: ok smentito da un test
- **WHEN** la risposta e' `verdict ok` e un test sul codice fallisce
- **THEN** il rapporto nomina il test, l'uscita e' 1 e il file non cambia

### Requirement: Combinazioni di --answer

`--answer` senza `--line`, o insieme a `--assistant`, `--list` o `--code`, SHALL essere un errore con uscita 2. SHALL potersi usare con
`--dry-run` e `--run`.

#### Scenario: riga mancante
- **WHEN** si usa `--answer` senza `--line`
- **THEN** l'errore e' `elaborate: --answer needs --line` e il file non cambia

### Requirement: Il codice senza la frase

`--line <n> --code` SHALL stampare il codice a cui si riferisce il `=?` di quella riga, senza la domanda, senza commenti e senza leggi e test, e SHALL
non scrivere il file ne' chiamare l'assistente.

#### Scenario: descrizione neutra
- **WHEN** si usa `--code` sulla riga di `=? "restituisce il massimo di a"`
- **THEN** l'uscita contiene il corpo della func e non contiene la frase
