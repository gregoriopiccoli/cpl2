# Spec Delta

## ADDED Requirements

### Requirement: I casi di errore a runtime sono test eseguiti
Ogni caso che deve fallire a runtime con un'istruzione che un `try` può contenere SHALL stare nel test
completo della sua funzionalità (`x.cpl` con `x.out`), in un `try` che dopo l'istruzione stampa
`NON FALLITO` e con un `catch (error err)` che stampa `err.Line()` e `err.Message()`, così `runtest`
ne controlla messaggio e riga.

#### Scenario: un caso convertito
- **WHEN** `test/int_div.cpl` contiene il caso `? 1 / 0` in un `try` con la sentinella e il `catch` descritto
- **THEN** `runtest` passa se `test/int_div.out` contiene `<riga>: divisione intera per zero` e fallisce se l'errore non scatta più (compare `NON FALLITO`)

### Requirement: x_err.cpl tiene solo i casi manuali
Il file `x_err.cpl` SHALL restare un test di sola compilazione con i soli casi che un `try` non può
prendere, verificati a mano: gli errori di una dichiarazione (`class`, `type`, `enum`, `import`,
`from`), gli errori del compilatore e un errore non preso con l'uscita attesa su stderr.

#### Scenario: un caso che resta manuale
- **WHEN** un caso fallisce solo alla creazione di una classe (nomi bloccati)
- **THEN** resta in `test/nomi_bloccati_err.cpl` con l'attesa nel commento, e `runtest` lo compila soltanto
