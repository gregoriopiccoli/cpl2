## ADDED Requirements

### Requirement: Un nome che esclude nil non si legge prima di avere un valore

Con `--typecheck`/`-c`, leggere un nome (variabile, attributo, nome di un modulo, parametro `@`) il cui tipo dichiarato esclude `nil` e che vale ancora `nil` SHALL essere l'errore `<nome>: used before being assigned` sulla riga della lettura. Senza l'opzione il controllo SHALL NOT esserci.

#### Scenario: stampa prima dell'assegnazione
- **WHEN** un programma dichiara `var int! i` e poi esegue `? i`, con `-c`
- **THEN** si ferma con `i: used before being assigned` sulla riga di `? i`

#### Scenario: assegnata in tutti i rami
- **WHEN** `var int! i` e' seguita da un `if` che la assegna in ogni ramo e poi letta
- **THEN** non c'e' nessun errore

#### Scenario: senza -c
- **WHEN** lo stesso programma gira senza opzioni
- **THEN** `? i` stampa `nil`

### Requirement: Passare un riferimento non e' una lettura

Passare `@i` SHALL essere permesso anche se `i` non ha ancora un valore.

#### Scenario: parametro di uscita
- **WHEN** `var int! q` e' passata come `@q` a una proc che la assegna, e poi letta
- **THEN** non c'e' nessun errore

### Requirement: Gli attributi che escludono nil hanno un valore alla fine della costruzione

Con `--typecheck`/`-c`, finita la costruzione e prima degli invarianti, un attributo il cui tipo esclude `nil` e che vale `nil` SHALL dare l'errore `<Classe>: attribute <x> has no value` sulla riga della costruzione. Gli attributi dichiarati dentro un `with` di classe SHALL essere esclusi.

#### Scenario: Init che dimentica un attributo
- **WHEN** `class C` ha `var int! a` e un `Init` che non la assegna, e si esegue `C()` con `-c`
- **THEN** l'errore e' `C: attribute a has no value`

#### Scenario: attributo protetto da uno stato
- **WHEN** l'attributo `T!` senza valore e' dentro un `with` della classe
- **THEN** la costruzione riesce, e leggerlo prima di assegnarlo e' `a: used before being assigned`
