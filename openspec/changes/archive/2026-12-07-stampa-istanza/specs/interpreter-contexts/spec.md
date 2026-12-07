# Spec Delta

## MODIFIED Requirements

### Requirement: Un'istanza usa le posizioni della sua classe
Le posizioni di un'istanza SHALL essere quelle della sua classe: i membri propri nell'ordine del
corpo, poi quelli ereditati, uguali per tutte le istanze della classe e indipendenti dall'ordine
in cui i membri vengono usati.

#### Scenario: stampa nell'ordine della classe
- **WHEN** `class P` dichiara `var int x := 1`, `var str nome := "a"` e `var int z := 3`, il programma crea `var P p := P()`, legge `p.z`, poi `p.x`, assegna `p.nome := "b"` e stampa `? p.x, p.nome, p.z`
- **THEN** stampa `1b3`

#### Scenario: stesse posizioni in ogni istanza
- **WHEN** due istanze della stessa classe usano i membri in ordine diverso
- **THEN** ogni membro ha la stessa posizione in entrambe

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
- **THEN** il messaggio e' `<nome>: il valore <instance of m.A> non e' compatibile con il tipo <class m.D>`, senza la lista dei campi
