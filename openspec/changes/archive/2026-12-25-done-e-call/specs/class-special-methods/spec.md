## ADDED Requirements

### Requirement: Call esegue la chiamata di un'istanza

Se la classe di `i` ha un metodo `Call`, `i(args)` SHALL essere `i.Call(args)`, con le stesse regole per default, nomi, `@`, variadici e spread. Il valore SHALL essere quello di `Call`.

#### Scenario: func con stato
- **WHEN** `Call(int! passo := 1)` aumenta un attributo che parte da 0 e lo restituisce, e si esegue `? c(), " ", c(passo := 5)`
- **THEN** viene stampato `1 6`

#### Scenario: ridefinizione
- **WHEN** una classe derivata ridefinisce `Call` e si chiama una sua istanza
- **THEN** viene eseguita la versione della derivata

### Requirement: Un'istanza senza Call non si chiama

Chiamare un'istanza la cui classe non ha `Call` SHALL essere l'errore `class <m>.C: Call not defined`.

#### Scenario: classe senza Call
- **WHEN** `i` e' un'istanza di `m.C`, senza `Call`, e si esegue `i(1)`
- **THEN** l'errore e' `class m.C: Call not defined`

### Requirement: La forma di Call si controlla alla chiusura della classe

`Call` SHALL essere una func o una proc non generica; altrimenti la chiusura della classe SHALL fallire con `class <m>.C: Call must be a func or a proc` o `class <m>.C: Call cannot be generic`.

#### Scenario: attributo
- **WHEN** una classe `C` del modulo `m` dichiara `var int Call`
- **THEN** l'errore e' `class m.C: Call must be a func or a proc`
