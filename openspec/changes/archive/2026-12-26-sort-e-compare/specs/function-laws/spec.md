## ADDED Requirements

### Requirement: Le leggi di una funzione generica
`law [T] f.nome(<parametri>)` SHALL dichiarare una legge della func o proc generica `f` del modulo, nella forma a una riga o con il corpo. I nomi fra quadre SHALL valere come tipi nella legge e corrispondere per posizione ai parametri di `f`. Un numero diverso SHALL essere un errore di compilazione.

#### Scenario: una legge generica
- **WHEN** si compila `func [T] int! compare(T a, T b) pure abstract` e `law [T] compare.opposti(T a, T b) compare(a, b) = -compare(b, a)`
- **THEN** non ci sono errori

#### Scenario: numero sbagliato
- **WHEN** si compila `law [T, U] compare.x(T a, U b) true`
- **THEN** il compilatore segnala che `compare` ha un solo parametro di tipo

#### Scenario: soggetto non generico
- **WHEN** `somma` non e' generica e si compila `law [T] somma.x(T a) true`
- **THEN** il compilatore segnala un errore
