# elaborate-skill Specification

## Purpose
Fissa come la skill `cpl2-elaborate` fa svolgere a un agente i segni `-?` ed esaminare i `=?`: le risposte passano sempre dal
comando `elaborate`, che le controlla, e chi scrive il codice non e' chi lo approva.

## Requirements

### Requirement: La skill passa da elaborate

La skill `cpl2-elaborate` SHALL consegnare ogni risposta con `cpl2-elaborate --answer`. SHALL vietare di scrivere a mano nel sorgente un esito o
un'impronta.

#### Scenario: domanda esaminata
- **WHEN** l'utente chiede di controllare i `=?` di un sorgente
- **THEN** gli esiti nel sorgente sono quelli scritti da `elaborate`

### Requirement: La skill non corregge il codice esaminato

Esaminando un `=?`, la skill SHALL vietare di cambiare le istruzioni esistenti; una correzione SHALL essere proposta all'utente.

#### Scenario: codice sbagliato
- **WHEN** il codice non fa quello che dice la frase
- **THEN** l'esito e' `ko`, il codice resta identico e la correzione e' descritta nella risposta all'utente

### Requirement: Frase ambigua

Se la frase si puo' leggere in due modi che danno esiti diversi, la skill SHALL far chiedere all'utente quale intende, prima di dare un esito.

#### Scenario: array vuoto non previsto
- **WHEN** la frase non dice che cosa fare con un array vuoto e l'esito dipende da quello
- **THEN** l'utente riceve la domanda

### Requirement: Chi scrive non approva

Dopo aver svolto un `-?`, la skill SHALL lasciare aperto il `=?` che ne risulta e dirlo all'utente.

#### Scenario: codice appena scritto
- **WHEN** la skill svolge un `-?`
- **THEN** nella stessa richiesta non assegna un esito a quel `=?`

### Requirement: Esecuzione con file

La skill SHALL vietare `--run` se l'utente non l'ha chiesto o approvato.

#### Scenario: programma che usa file
- **WHEN** `elaborate` risponde `not run: the program uses the module file`
- **THEN** la skill chiede all'utente prima di usare `--run`

### Requirement: Una classe con una frase vaga

Davanti al `-?` di una classe, se la frase e il codice che la usa non dicono quali operazioni servono, la skill SHALL far chiedere all'utente l'interfaccia prima
di scrivere, invece di inventarla.

#### Scenario: vettore senza operazioni
- **WHEN** l'utente chiede di svolgere `-? "vettore di float di dimensioni fisse"` e nessun codice usa la classe
- **THEN** l'agente chiede quali operazioni servono e non scrive ancora la classe

### Requirement: La skill e i tipi ?

La skill SHALL far sostituire i `?` a `cpl2-elaborate --types` e non a mano, e riferire quelli rimasti con il loro motivo.

#### Scenario: richiesta dell'utente
- **WHEN** l'utente chiede di dedurre i tipi di un sorgente
- **THEN** la skill lancia `cpl2-elaborate --types` e non cambia da se' le dichiarazioni

### Requirement: Le liste le riempie il comando

La skill SHALL riempire `reads ?` e `modifies ?` con `cpl2-elaborate --effects`, senza scrivere le liste a mano, e SHALL riferire il motivo di quelle rimaste.

#### Scenario: lista rimasta
- **WHEN** il comando lascia un `modifies ?`
- **THEN** la skill riporta la riga e il motivo
