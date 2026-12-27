# events Specification

## Purpose
Gli eventi di una classe o di un modulo: come si dichiarano e si emettono, chi puo' farlo, che cosa si controlla a ogni emissione e come un osservatore ferma gli altri con `until`.

## Requirements

### Requirement: La dichiarazione di un evento

`event nome(parametri)` SHALL dichiarare un evento in una classe o in un modulo, senza corpo. Dopo i parametri, in quest'ordine, SHALL poter avere
`modifies <lista>`, un `pre` con la freccia (`A >>`) e `until <cond>`. Un parametro variadico, un `post`, `reads`, `pure`, `local`, i parametri di tipo e i nomi
`Init` e `Done` in una classe SHALL essere errori di compilazione.

#### Scenario: un evento completo
- **WHEN** una classe dichiara `event chiusura(bool!@ annulla := false) modifies nil aperta >> until annulla`
- **THEN** il sorgente si compila

#### Scenario: un post
- **WHEN** un evento ha `>> aperta`
- **THEN** il compilatore da' un errore

### Requirement: Emettere un evento

Chiamare un evento SHALL eseguire, uno alla volta e nell'ordine di collegamento, gli osservatori collegati all'inizio dell'emissione, saltando chi si e'
scollegato nel frattempo. Il controllo torna a chi emette quando hanno finito. Senza osservatori la chiamata SHALL non fare niente.

#### Scenario: due osservatori
- **WHEN** due pannelli osservano `t.cambiato`, e `t.imposta(5)` esegue `cambiato(5)`
- **THEN** i due metodi girano con `5`, prima quello collegato per primo

#### Scenario: nessun osservatore
- **WHEN** nessuno osserva `w` e `w.chiudi()` esegue `chiusura(@no)` con `no` a `false`
- **THEN** `no` resta `false`

### Requirement: Chi puo' emettere

Un evento di una classe SHALL poter essere emesso solo dal codice che gira sulla stessa istanza, quello di un modulo solo dal codice del modulo.
Altrimenti la chiamata SHALL essere un errore a runtime che nomina l'evento e chi lo dichiara, anche attraverso una variabile.

#### Scenario: da fuori
- **WHEN** il programma esegue `t.cambiato(5)`
- **THEN** si ferma con un errore che nomina `cambiato` e `Termometro`

#### Scenario: da una derivata
- **WHEN** un metodo di `class Preciso(Termometro)` esegue `cambiato(5)`
- **THEN** gli osservatori girano

### Requirement: Fermare gli osservatori con until

Con `until cond` la condizione SHALL valutarsi dopo ogni osservatore; quando e' vera i successivi SHALL non girare. SHALL vedere i parametri dell'evento e i
nomi di chi emette, e poter chiamare solo funzioni pure. Senza `until` SHALL girare tutti.

#### Scenario: il primo risponde
- **WHEN** l'evento ha `until annulla` e il primo di due osservatori mette `annulla` a `true`
- **THEN** il secondo non gira e chi emette trova `true`

### Requirement: Il pre di un evento

Con i contratti accesi il `pre` SHALL controllarsi prima degli osservatori, anche se non ce ne sono, e di nuovo dopo ognuno, tranne quando `until` ferma il
giro. L'errore SHALL essere sulla riga della dichiarazione dell'evento.

#### Scenario: un pre falso
- **WHEN** `event cambiato(int! nuovo) nuovo = gradi >>` si emette con `cambiato(gradi + 1)` e `-c`
- **THEN** il programma si ferma con `pre: nuovo = gradi`, sulla riga di `event cambiato`

#### Scenario: un osservatore lo rompe
- **WHEN** il primo di due osservatori di quell'evento esegue `t.gradi := 0` e il valore passato e' `5`
- **THEN** il programma si ferma con `pre: nuovo = gradi` e il secondo non gira

### Requirement: Il pre dell'evento nel corpo di un osservatore

Con i contratti accesi il `pre` dell'evento SHALL controllarsi anche all'inizio di un osservatore chiamato a mano, sull'oggetto osservato. SHALL non controllarsi se
la variabile osservata e' `nil`, o se il `pre` nomina un parametro che l'osservatore tralascia.

#### Scenario: chiamato a mano
- **WHEN** `t.gradi` e' `0` e il programma esegue `p.aggiorna(7)`, con `aggiorna(int! v) observer t.cambiato`
- **THEN** si ferma con `pre: nuovo = gradi`

### Requirement: Gli invarianti quando si emette

Con i contratti accesi, gli invarianti della classe che emette SHALL controllarsi a ogni emissione, prima degli osservatori e anche se non ce ne sono.

#### Scenario: un oggetto a meta'
- **WHEN** una classe con `invariant x = y` esegue `x := x + 1` e poi emette `mossa`
- **THEN** il programma si ferma con un errore che nomina `mossa` e la riga dell'invariante

### Requirement: Un errore in un osservatore

Un errore non preso in un osservatore SHALL arrivare a chi emette, e gli osservatori successivi SHALL non girare.

#### Scenario: raise
- **WHEN** il primo di due osservatori esegue `raise("no")`, e l'emissione sta in un `try` con un `catch`
- **THEN** il `catch` prende l'errore e il secondo osservatore non gira
