# this-module Specification

## Purpose

Definisce la parola chiave `thismodule`, che vale il modulo in cui e' scritto il codice e
permette di raggiungere i nomi del proprio modulo anche quando un locale, un parametro o un
campo d'istanza li copre.

## Requirements

### Requirement: thismodule vale il modulo in cui e' scritto
L'espressione `thismodule` SHALL valere il contesto del modulo che contiene il sorgente in cui
compare, allo stesso modo in cui il simbolo creato da `import` vale il modulo importato. Al
livello del modulo, in una func/proc, in un metodo e nel corpo di una classe il valore SHALL
essere lo stesso: il modulo del sorgente.

#### Scenario: stampa al livello del modulo
- **WHEN** il programma principale `tm_uso.cpl` esegue `? thismodule`
- **THEN** stampa `<module tm_uso>`

#### Scenario: dentro un modulo importato
- **WHEN** il modulo `tm_mod` dichiara `func any chi() result := thismodule end` e il programma esegue `? tm_mod.chi()`
- **THEN** stampa `<module tm_mod>`

#### Scenario: stesso valore del simbolo di import
- **WHEN** il modulo `tm_mod` dichiara `var int n := 1` e la sua `func int leggi() result := thismodule.n end`, e il programma esegue `tm_mod.n := 5` e poi `? tm_mod.leggi()`
- **THEN** stampa `5`

### Requirement: thismodule e' lessicale nei metodi ereditati
In un metodo `thismodule` SHALL valere il modulo in cui il metodo e' scritto, non quello della
classe dell'istanza su cui viene eseguito: un metodo ereditato da una classe di un altro modulo
SHALL vedere il modulo della classe base.

#### Scenario: metodo ereditato da un altro modulo
- **WHEN** `tm_mod` dichiara `var int soglia := 10` e `class B` con `func int s() result := thismodule.soglia end`, il programma dichiara `var int soglia := 99` e `class D(tm_mod.B)`, e stampa `D().s()`
- **THEN** stampa `10`

#### Scenario: metodo scritto nella derivata
- **WHEN** nello stesso programma `class D(tm_mod.B)` dichiara anche `func int t() result := thismodule.soglia end` e il programma stampa `D().t()`
- **THEN** stampa `99`

### Requirement: thismodule.nome raggiunge un nome di modulo coperto
`thismodule.nome` SHALL leggere il nome del modulo anche quando nello scope in cui e' scritto
lo stesso nome e' un parametro, una variabile locale o un campo dell'istanza; il nome nudo
SHALL continuare a indicare cio' che indica oggi.

#### Scenario: coperto da un parametro
- **WHEN** il modulo dichiara `var int x := 7` e `func int f(int x) result := x*100+thismodule.x end`, e il programma stampa `f(3)`
- **THEN** stampa `307`

#### Scenario: coperto da una variabile locale
- **WHEN** il modulo dichiara `var int x := 7` e una proc esegue `var int x := 1` e poi `? x, thismodule.x`
- **THEN** stampa `17`

#### Scenario: coperto da un campo d'istanza
- **WHEN** il modulo dichiara `var int limite := 5` e `class C` dichiara `var int limite := 50` e `func int l() result := limite+thismodule.limite end`, e il programma stampa `C().l()`
- **THEN** stampa `55`

### Requirement: thismodule.nome := valore assegna il nome di modulo
`thismodule.nome := valore` SHALL assegnare il nome del modulo con le stesse regole
dell'assegnamento qualificato a un modulo importato: promozione int -> float secondo il tipo
dichiarato, controllo di tipo con `--typecheck`, valore lasciato come risultato
dell'espressione.

#### Scenario: assegnamento da una proc con parametro omonimo
- **WHEN** il modulo dichiara `var int g := 0` e `proc set(int g) thismodule.g := g end`, e il programma esegue `set(4)` e poi `? g`
- **THEN** stampa `4`

#### Scenario: assegnamento da un metodo con campo omonimo
- **WHEN** il modulo dichiara `var int cont := 0` e `class K` dichiara `var int cont := 0` e `proc inc() cont := cont+1; thismodule.cont := thismodule.cont+10 end`; il programma esegue `var any k := K()`, esegue due volte `k.inc()` e stampa `k.cont, ' ', cont`
- **THEN** stampa `2 20`

#### Scenario: promozione su un float del modulo
- **WHEN** il modulo dichiara `var float f := 0.5` e una proc esegue `thismodule.f := 3` e poi il programma stampa `f`
- **THEN** stampa `3.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` il modulo dichiara `var int g := 0` e una proc esegue `thismodule.g := "a"`
- **THEN** l'esecuzione fallisce con lo stesso messaggio di `g := "a"` (`g: il valore a non e' compatibile con il tipo int`)

### Requirement: thismodule si comporta come un riferimento
`thismodule` SHALL essere usabile ovunque e' ammesso un riferimento: qualificato in lettura o
scrittura, seguito da una chiamata (`thismodule.f(1)`), memorizzato in una variabile, passato
come argomento, stampato. Un nome assente SHALL dare lo stesso errore dell'accesso qualificato
al modulo per nome e i builtin SHALL restare raggiungibili come da un modulo importato.

#### Scenario: chiamata qualificata
- **WHEN** il modulo dichiara `func int doppio(int n) result := 2*n end` e una func con un parametro `doppio` esegue `result := thismodule.doppio(21)`
- **THEN** la func restituisce `42`

#### Scenario: valore memorizzato e passato
- **WHEN** il modulo dichiara `var int x := 7` e `func int leggi(any m) result := m.x end`, e il programma esegue `var any m := thismodule` e poi `? leggi(m)`
- **THEN** stampa `7`

#### Scenario: builtin
- **WHEN** il programma esegue `? thismodule.typecheck`
- **THEN** stampa `<func bool builtin.typecheck(bool on) -- built-in>`

#### Scenario: nome assente
- **WHEN** il modulo non dichiara `k` e il programma esegue `? thismodule.k`
- **THEN** l'esecuzione fallisce con lo stesso messaggio che si ottiene leggendo `k` per nome nel modulo

### Requirement: un accesso tramite thismodule non blocca il nome nella classe
Un nome usato da un metodo **solo** nella forma `thismodule.nome` SHALL NOT essere bloccato
dalla classe: una derivata SHALL poter dichiarare un membro con quel nome. Un uso nudo dello
stesso nome nello stesso metodo SHALL continuare a bloccarlo come oggi.

#### Scenario: solo uso qualificato
- **WHEN** il modulo dichiara `var int limite := 10` e `class B` con `func bool ok(int v) result := v<thismodule.limite end`, e `class D(B)` dichiara `var int limite := 99`
- **THEN** `D` viene creata senza errori e `D().ok(50)` restituisce `false`

#### Scenario: uso nudo e qualificato
- **WHEN** nello stesso caso il metodo di `B` usa anche `limite` nudo
- **THEN** la creazione di `D` fallisce come oggi, con `limite` bloccato da `B`

### Requirement: thismodule e' una parola riservata
`thismodule` SHALL essere una parola chiave: SHALL NOT poter essere dichiarato come nome
(variabile, parametro, func/proc, classe, membro) ne' essere il destinatario di un
assegnamento nudo. Questi usi SHALL essere errori di sintassi del compilatore.

#### Scenario: dichiarazione rifiutata
- **WHEN** si compila un sorgente che contiene `var int thismodule := 1`
- **THEN** il compilatore segnala su stderr `syntax error: unexpected reserved word 'thismodule'` ed esce con un codice diverso da 0

#### Scenario: assegnamento nudo rifiutato
- **WHEN** si compila un sorgente che contiene `thismodule := 1`
- **THEN** il compilatore segnala un errore di sintassi

### Requirement: compatibilita' del p-code
`thismodule` SHALL essere compilato in un p-code nuovo e dedicato; il p-code prodotto per i
sorgenti che non usano `thismodule` SHALL restare byte per byte quello di oggi, e i `.pcd`
esistenti SHALL continuare a girare con lo stesso output.

#### Scenario: sorgente senza thismodule
- **WHEN** si ricompila una fixture esistente di `test/` che non usa `thismodule`
- **THEN** il `.pcd` prodotto e' identico a quello prodotto dal compilatore prima del change

#### Scenario: .pcd nuovo su un interprete vecchio
- **WHEN** un `.pcd` che usa `thismodule` viene eseguito da un interprete precedente al change
- **THEN** l'esecuzione si ferma con l'errore `pcode not implemented` (l'interprete vecchio non conosce il codice 123)
