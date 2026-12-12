# Spec Delta

## MODIFIED Requirements

### Requirement: Valore e tipo dichiarato sono associati alla stessa posizione
Per ogni posizione il contenitore SHALL conservare il valore corrente e il tipo dichiarato
del nome. Leggere, assegnare e controllare il tipo per nome o per posizione SHALL dare lo
stesso risultato.

#### Scenario: assegnamento con check di tipo invariato
- **WHEN** con `--typecheck` si esegue `var int i := 1` e poi `i := "a"`
- **THEN** l'assegnamento e' rifiutato con lo stesso messaggio di oggi (`i: value a is not compatible with type int`)

#### Scenario: promozione int -> float invariata
- **WHEN** si esegue `var float f := 1` e poi `? f`
- **THEN** viene stampato `1.0`, con e senza `--typecheck`

### Requirement: Il contenuto di un contenitore si stampa in ordine di posizione
La rappresentazione stampabile di un contenitore che elenca i suoi nomi (il container
generico) SHALL elencarli in ordine di posizione, e non nell'ordine interno di una tabella hash.
Un'istanza SHALL NOT elencare i suoi membri: si stampa `<instance of <modulo>.<Classe>>`, con la
classe qualificata dal modulo che la dichiara, qualunque membro sia stato letto, assegnato o
inizializzato.

#### Scenario: stampa di un'istanza
- **WHEN** di un'istanza di `class P` del modulo `m` (campi `x`, `nome`, `z`) si leggono `p.z` e poi `p.x`, e si esegue `? p`
- **THEN** viene stampato `<instance of m.P>`

#### Scenario: stampa di un'istanza appena creata
- **WHEN** il modulo `m` esegue `? P()`
- **THEN** viene stampato `<instance of m.P>`, la stessa riga di un'istanza di cui sono stati usati i membri

#### Scenario: stampa di un'istanza di una classe derivata
- **WHEN** `class D(A)` e' dichiarata nel modulo `m`, e di un'istanza di `D` si chiamano metodi, si leggono e si assegnano campi propri ed ereditati, e si esegue `? d`
- **THEN** viene stampato `<instance of m.D>`

#### Scenario: istanza in un messaggio d'errore
- **WHEN** nel modulo `m`, con `--typecheck`, si assegna un'istanza di `A` con il campo `a` gia' letto a una variabile dichiarata `D`, con `D` classe non legata ad `A`
- **THEN** il messaggio e' `<nome>: value <instance of m.A> is not compatible with type <class m.D>`, senza la lista dei campi
