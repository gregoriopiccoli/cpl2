## ADDED Requirements

### Requirement: Le funzioni del modulo param
`verify` SHALL considerare ignoti gli argomenti del programma: `param.Param` e `param.Val` possono dare `nil`, le altre funzioni di `param` no, e nessuna modifica le variabili del programma.

#### Scenario: opzione che puo' mancare
- **WHEN** si verifica `var str! s := param.Val("o")`
- **THEN** `type of s` non e' `proved`, mentre per `var bool! b := param.Opt("o")` non resta nessun obbligo da dimostrare

### Requirement: Il risultato di un built-in che puo' dare nil
Il risultato di un built-in che in qualche caso da' `nil` (`param.Val`, `Socket.Recv`, `Socket.ReadLine`, `file.Open`...) SHALL essere considerato possibilmente `nil`, anche quando il suo tipo e' `str`.

#### Scenario: lettura da un socket
- **WHEN** si verifica `var str! s := k.Recv()` con `k` un `socket.Socket!`
- **THEN** `type of s` non e' `proved`
