# code-questions Specification

## Purpose
Le domande `=?` nel sorgente: dove si scrivono, il loro esito, l'impronta che dice quando l'esito e' scaduto.

## Requirements

### Requirement: La domanda =?

`=? "<frase>"` SHALL essere ammesso come prima istruzione del corpo di una func, di una proc, di un metodo o di un blocco `begin`, prima di
`pre` e `post`, e come prima riga del corpo di una classe; righe vuote e commenti prima SHALL essere ammessi. A runtime SHALL non avere effetto.

#### Scenario: in testa a una func
- **WHEN** `func int doppio(int n)` ha nel corpo `=? "il doppio di n"`, poi `pre n > 0` e `result := n * 2`
- **THEN** si compila e `doppio(4)` vale `8`

#### Scenario: in un blocco
- **WHEN** un blocco `begin` comincia con `=? "ordina a"`
- **THEN** si compila senza errori

### Requirement: Posizione sbagliata

Un `=?` in ogni altra posizione, o un secondo nello stesso corpo, SHALL essere l'errore di compilazione `'=?' must be the first statement of a
func, proc, method, class or begin block`.

#### Scenario: dopo un'istruzione
- **WHEN** nel corpo di una func `=?` viene dopo `result := 0`
- **THEN** la compilazione fallisce con quel messaggio

#### Scenario: al livello del modulo
- **WHEN** `=?` sta fuori da ogni corpo
- **THEN** la compilazione fallisce con quel messaggio

#### Scenario: dopo un attributo
- **WHEN** nel corpo di una classe `=?` viene dopo `var int x`
- **THEN** la compilazione fallisce con quel messaggio

### Requirement: L'esito sulla riga della domanda

Dopo la frase SHALL essere ammesso un esito, `ok`, `ko` o `ask`, seguito da `#` e 8 cifre esadecimali. Un'altra parola SHALL essere
l'errore `after '=?' only 'ok', 'ko' or 'ask' is allowed, not '<parola>'`. Le tre parole SHALL restare nomi utilizzabili altrove.

#### Scenario: esito valido
- **WHEN** un corpo comincia con `=? "il doppio di n" ok #3f2a91c0`
- **THEN** si compila senza errori

#### Scenario: parola sconosciuta
- **WHEN** l'esito e' `forse #3f2a91c0`
- **THEN** la compilazione fallisce con `after '=?' only 'ok', 'ko' or 'ask' is allowed, not 'forse'`

#### Scenario: ok come nome
- **WHEN** un sorgente dichiara `var bool ok := true`
- **THEN** si compila senza errori

### Requirement: L'impronta

Il compilatore SHALL calcolare un'impronta di frase, corpo, contratti, costanti usate e func e proc dello stesso modulo nominate dal corpo.
Righe vuote, commenti, spazi e posizione nel sorgente SHALL non cambiarla.

#### Scenario: codice cambiato
- **WHEN** in un corpo con esito `ok` si cambia `n * 2` in `n * 3`
- **THEN** l'impronta calcolata e' diversa da quella scritta

#### Scenario: commento aggiunto
- **WHEN** nello stesso corpo si aggiungono un commento e una riga vuota
- **THEN** l'impronta calcolata non cambia

### Requirement: Le funzioni chiamate nell'impronta

Una funzione del modulo nominata dal corpo SHALL contare con firma, contratti e frase se ha un suo `=?`, altrimenti con tutto il corpo e le
funzioni che nomina.

#### Scenario: funzione chiamata senza domanda
- **WHEN** `f` ha un `=?` e chiama `g`, che non ne ha, e cambia il corpo di `g`
- **THEN** cambia l'impronta di `f`

#### Scenario: funzione chiamata con una domanda
- **WHEN** anche `g` ha un `=?` e cambia solo il suo corpo
- **THEN** cambia l'impronta di `g` e non quella di `f`

### Requirement: Compatibilita' del p-code

Un sorgente senza `=?` SHALL dare lo stesso `.pcd` di prima. Un esito scaduto SHALL non essere un errore di compilazione.

#### Scenario: esito scaduto
- **WHEN** si compila un corpo cambiato dopo l'esito `ok`
- **THEN** la compilazione riesce senza messaggi

### Requirement: =? e la traduzione in C++

In un corpo `native auto`, `=?` SHALL non cambiare il C++ generato ne' l'impronta con cui si riconosce la libreria.

#### Scenario: domanda aggiunta dopo la compilazione della libreria
- **WHEN** si aggiunge `=?` a una func `native auto` gia' compilata con `--build` e si ricompila solo il `.pcd`
- **THEN** l'interprete usa ancora la libreria

### Requirement: La domanda di una classe

`=?` in testa al corpo di una classe, anche generica, SHALL riguardare l'intera classe, con lo stesso esito e la stessa impronta scritta delle altre
domande. I metodi SHALL poter avere anche le loro. `verify` SHALL elencarla come le altre.

#### Scenario: classe e metodo con una domanda
- **WHEN** una classe comincia con `=? "una pila"` e il suo metodo `Push` con `=? "aggiunge in cima"`
- **THEN** si compila, la classe si usa come prima e `verify` elenca due domande `open`

### Requirement: L'impronta di una classe

L'impronta di una classe SHALL comprendere la frase, la testata, gli attributi, gli stati, gli invarianti, i metodi, le classi base dello stesso
modulo e le dichiarazioni del modulo nominate. Un metodo o una base con un suo `=?` SHALL contare senza i corpi. Commenti, spazi, leggi e
test SHALL non cambiarla.

#### Scenario: metodo cambiato
- **WHEN** cambia il corpo di un metodo senza domanda
- **THEN** l'impronta calcolata della classe cambia

#### Scenario: metodo con una sua domanda
- **WHEN** cambia solo il corpo di un metodo che ha un suo `=?`
- **THEN** cambia l'impronta del metodo e non quella della classe

#### Scenario: classe base cambiata
- **WHEN** cambia un metodo della classe base, dichiarata nello stesso modulo e senza domande
- **THEN** l'impronta calcolata della classe derivata cambia

### Requirement: Una classe da scrivere

`-? "<frase>"` SHALL essere ammesso come unica riga del corpo di una classe. Dichiararla SHALL non avere altri effetti; costruirne un'istanza SHALL essere
l'errore `program not implemented: ToDo <frase>`. Accanto ad altri membri SHALL essere l'errore di compilazione `'-?' must be the only statement
of a class body`.

#### Scenario: classe dichiarata e non usata
- **WHEN** il programma dichiara una classe con il solo `-? "una pila"` e poi esegue `? 1`
- **THEN** l'output e' `1`

#### Scenario: istanza
- **WHEN** lo stesso programma costruisce un'istanza della classe
- **THEN** si ferma con `program not implemented: ToDo una pila`

#### Scenario: accanto a un attributo
- **WHEN** il corpo contiene `var int x` e `-? "una pila"`
- **THEN** la compilazione fallisce con quel messaggio

### Requirement: redef e not liskov nell'impronta di una classe
L'impronta della domanda di una classe SHALL cambiare quando si aggiunge, si toglie o si cambia un `redef` o la scritta `not liskov`, nella classe o in una sua base dello stesso modulo. Per una classe che non li usa SHALL restare quella di prima.

#### Scenario: si aggiunge not liskov
- **WHEN** una classe ha una domanda con esito `ok` e si aggiunge `not liskov` alla sua intestazione
- **THEN** la domanda torna aperta

#### Scenario: domande gia' scritte
- **WHEN** si ricompila con il compilatore nuovo un sorgente con una classe la cui domanda ha esito `ok`
- **THEN** la domanda resta `ok`

### Requirement: liskov su un membro nell'impronta di una classe
L'impronta della domanda di una classe `not liskov` SHALL cambiare quando si aggiunge o si toglie `liskov` a un suo membro o a uno di una sua base dello stesso modulo. In una classe normale la parola senza motivo SHALL NOT cambiare l'impronta. Un motivo aggiunto, tolto o cambiato SHALL cambiarla.

#### Scenario: si promette un metodo
- **WHEN** una classe `not liskov` ha una domanda con esito `ok` e si aggiunge `liskov` a un suo metodo
- **THEN** la domanda torna aperta

#### Scenario: una classe normale
- **WHEN** si aggiunge `liskov` a un metodo di una classe che non e' `not liskov`
- **THEN** la domanda resta `ok`
