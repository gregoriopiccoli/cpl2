## ADDED Requirements

### Requirement: Print in verify

`verify` SHALL trattare `v.Print()` come una `str` non nil e controllare la forma di un `Print` di classe nell'obbligo `class C`, con il messaggio
dell'interprete.

#### Scenario: risultato non nil
- **WHEN** `var str! s := (5).Print()`
- **THEN** `type of s` non e' confutato

#### Scenario: Print non pura
- **WHEN** una classe del modulo dichiara `Print` senza `pure`
- **THEN** `class C` e' `refuted`
