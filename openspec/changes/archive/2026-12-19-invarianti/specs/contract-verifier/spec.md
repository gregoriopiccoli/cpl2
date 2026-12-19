## ADDED Requirements

### Requirement: verify usa gli invarianti di ciclo
Per un ciclo con invarianti `verify` SHALL: dare un obbligo `invariant` all'ingresso del ciclo (sullo
stato prima del primo test) e uno alla fine di ogni giro (sullo stato del salto all'indietro), sulla
riga dell'invariante; e, alla testa del ciclo, dopo aver reso qualunque cio' che il ciclo scrive,
SHALL assumere gli invarianti come ipotesi.

#### Scenario: un post dimostrato grazie all'invariante
- **WHEN** `func int! conta(int! n)` con `pre n >= 0`, `var int! i := 0`, `while i < n` con `invariant 0 <= i <= n` e corpo `i := i + 1`, poi `result := i` e `post result = n`
- **THEN** l'obbligo `post` e' `proved` e i due obblighi `invariant` sono `proved`

#### Scenario: un invariante che non si conserva
- **WHEN** un ciclo ha `invariant i <= 3` e il corpo incrementa `i` senza limite
- **THEN** l'obbligo `invariant` della fine del giro non e' `proved`

### Requirement: verify e gli invarianti di classe
`verify` SHALL NOT dare obblighi nuovi per gli invarianti di classe: le loro funzioni nascoste SHALL
essere unita' come le altre e `CLASS_INVARIANT` SHALL essere un no-op.

#### Scenario: una classe con invariante
- **WHEN** `verify --all` legge un modulo con una classe che ha `invariant saldo >= 0`
- **THEN** non compare nessun obbligo `invariant` per la classe e la verifica delle altre unita' non cambia
