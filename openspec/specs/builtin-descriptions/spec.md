# builtin-descriptions Specification

## Purpose
I sorgenti `nativi/<modulo>.cpl`, che descrivono nella sintassi del linguaggio i moduli scritti in C++ dentro
l'interprete: l'intestazione `builtin module`, `native` al posto del corpo, il commento dopo ogni firma e il
controllo che firme ed esempi restino uguali al comportamento vero.

## Requirements

### Requirement: Intestazione di un modulo interno
Un sorgente la cui prima istruzione è `builtin module <nome>` SHALL descrivere il modulo interno `<nome>`,
scritto in C++ nell'interprete. `<nome>` SHALL essere `builtin`, `file`, `ipc`, `math`, `socket` o `time`; un altro nome SHALL
essere l'errore `'<nome>' is not a builtin module`. L'intestazione dopo un'altra istruzione SHALL essere
l'errore `'builtin module' must be the first statement`.

#### Scenario: descrizione di math
- **WHEN** si compila un sorgente con `builtin module math` e `func float Sqrt(float! x) pure native`
- **THEN** il compilatore non segnala errori ed esce con 0

#### Scenario: il modulo builtin
- **WHEN** un sorgente comincia con commenti, una riga vuota e poi `builtin module builtin`
- **THEN** l'intestazione è accettata

#### Scenario: nome inesistente
- **WHEN** un sorgente comincia con `builtin module matematica`
- **THEN** la compilazione fallisce con `'matematica' is not a builtin module`

#### Scenario: intestazione in ritardo
- **WHEN** un sorgente contiene `var int i` e poi `builtin module math`
- **THEN** la compilazione fallisce con `'builtin module' must be the first statement`

### Requirement: Nessuna descrizione nella sessione interattiva
Nella sessione interattiva l'intestazione SHALL essere l'errore
`'builtin module' is not allowed in the interactive session`, e la sessione SHALL continuare.

#### Scenario: intestazione in un pezzo
- **WHEN** a `./cpl2 -i` si danno le righe `builtin module math` e `? 2`
- **THEN** la prima è rifiutata con quel messaggio e la seconda stampa `2`

### Requirement: Una descrizione non produce p-code
Compilando un sorgente `builtin module` il compilatore SHALL NOT creare né modificare un `.pcd`, e leggendo
da stdin SHALL NOT scrivere niente su stdout. Gli errori SHALL essere segnalati e contati come in ogni altro
sorgente.

#### Scenario: nessun file scritto
- **WHEN** si esegue `./cpl2-comp nativi/math.cpl`
- **THEN** l'uscita è 0 e `nativi/math.pcd` non esiste

#### Scenario: import non legge la descrizione
- **WHEN** nella directory di un programma c'è un `math.cpl` descrittivo e il programma, con `--jit`, esegue `import math` e `? math.Sqr(3)`
- **THEN** stampa `9` e nessun `math.pcd` viene creato

### Requirement: native al posto del corpo
In un sorgente `builtin module` la firma di una func, di una proc o di un metodo SHALL finire con `native`,
dopo i modificatori e la freccia dei contratti, e SHALL NOT avere un corpo né `end`; `native ...` SHALL essere un
errore. `const <tipo> <nome> native` SHALL dichiarare una costante senza valore; in ogni altro sorgente SHALL
essere l'errore `a 'native' constant is allowed only in a builtin module`.

#### Scenario: con la freccia
- **WHEN** un modulo descrittivo contiene `func float Sqrt(float! x) pure not (x < 0) >> native`
- **THEN** la dichiarazione è accettata

#### Scenario: con una post
- **WHEN** un modulo descrittivo contiene `func int Size(str! name) >> result >= -1 native`
- **THEN** la dichiarazione è accettata

#### Scenario: costante
- **WHEN** un modulo descrittivo contiene `const float Pi native`
- **THEN** la dichiarazione è accettata senza `needs a value`

#### Scenario: in un programma
- **WHEN** un sorgente senza intestazione contiene `const int k native`
- **THEN** la compilazione fallisce con `a 'native' constant is allowed only in a builtin module`

### Requirement: Solo dichiarazioni in una descrizione
Un sorgente `builtin module` SHALL poter contenere solo firme con `native`, costanti con `native`, alias
`type` e classi fatte di sole firme con `native`. Ogni altra istruzione, compresa una func con un corpo, SHALL
essere l'errore `a builtin module can only contain declarations`.

#### Scenario: un'istruzione
- **WHEN** dopo `builtin module math` c'è `? 1`
- **THEN** la compilazione fallisce con `a builtin module can only contain declarations`

#### Scenario: una func con il corpo
- **WHEN** dopo `builtin module math` c'è `func int f() pure`, `result := 1`, `end`
- **THEN** la compilazione fallisce con `a builtin module can only contain declarations`

### Requirement: I metodi dei tipi del linguaggio
In un sorgente `builtin module` una classe SHALL potersi chiamare `str`, `array`, `dict`, `tuple`, `date`,
`datetime`, `clocktime` o `generator`, e descrivere i metodi di quel tipo. In ogni altro sorgente SHALL essere l'errore
`class '<nome>' is allowed only in a builtin module`.

#### Scenario: metodi di str
- **WHEN** un modulo descrittivo contiene `class str`, `func str Left(int! count) pure native`, `end`
- **THEN** la classe è accettata

#### Scenario: in un programma
- **WHEN** un sorgente senza intestazione contiene `class str` e `end`
- **THEN** la compilazione fallisce con `class 'str' is allowed only in a builtin module`

### Requirement: Nota per un sorgente con il nome di un modulo interno
Compilando un sorgente senza intestazione il cui nome base è `file`, `ipc`, `math`, `socket` o `time`, il compilatore SHALL
scrivere su stderr `note: '<nome>' is a built-in module: import <nome> never reads this file`. La nota SHALL
NOT contare fra gli errori, e il `.pcd` SHALL essere scritto come sempre.

#### Scenario: un math.cpl dell'utente
- **WHEN** si compila un `math.cpl` che contiene solo `? 1`
- **THEN** la nota è su stderr, il compilatore esce con 0 e `math.pcd` è scritto

### Requirement: Ogni built-in è descritto
La directory `nativi` SHALL contenere una descrizione per ogni modulo interno, con tutte e sole le funzioni,
i metodi e le costanti che l'interprete definisce. Ogni firma SHALL coincidere con quella vera: genere,
risultato, nomi e tipi dei parametri, valori di default.

#### Scenario: firme allineate
- **WHEN** si esegue `./nativi_test.sh`
- **THEN** ogni firma coincide con quella dell'interprete e lo script esce con 0

#### Scenario: un built-in nuovo non descritto
- **WHEN** l'interprete ha un metodo che non compare in `nativi`
- **THEN** `./nativi_test.sh` lo nomina ed esce con 1

### Requirement: Il commento dopo la firma
Dopo ogni firma di `nativi` un commento SHALL dire che cosa fa, il significato e i valori ammessi di ogni
parametro (`<parametro>: ...`) e, per una func, il valore di ritorno (`ritorna: ...`). Le righe
`esempio: <codice> -> <uscita>` ed `errore: <codice> -> <messaggio>` SHALL essere vere: `nativi_test.sh` SHALL
eseguirle e confrontare il risultato.

#### Scenario: esempi eseguiti
- **WHEN** un commento contiene `esempio: "pippo".Left(3) -> pip`
- **THEN** `./nativi_test.sh` esegue l'espressione e controlla che stampi `pip`

#### Scenario: un parametro non descritto
- **WHEN** il commento di una firma non ha la riga di un suo parametro
- **THEN** `./nativi_test.sh` nomina la firma e il parametro ed esce con 1

### Requirement: Descrizione del modulo socket

`builtin module socket` SHALL essere un'intestazione ammessa, e `nativi/socket.cpl` SHALL descrivere ogni firma del modulo. Un sorgente normale di nome `socket` SHALL dare la stessa nota degli altri moduli interni.

#### Scenario: sorgente con il nome del modulo
- **WHEN** si compila un `socket.cpl` senza intestazione
- **THEN** il compilatore scrive `note: 'socket' is a built-in module: import socket never reads this file`

### Requirement: Descrizione del modulo param
Le funzioni di `param` SHALL essere descritte in `nativi/param.cpl`, con le regole degli altri moduli interni.

#### Scenario: prova delle descrizioni
- **WHEN** si esegue `nativi_test.sh`
- **THEN** ogni firma di `param` e' descritta e uguale a quella dell'interprete

### Requirement: Descrizione del modulo zip

`builtin module zip` SHALL essere un'intestazione ammessa, e `nativi/zip.cpl` SHALL descrivere ogni firma e costante del modulo. Un sorgente normale di nome `zip` SHALL dare la stessa nota degli altri moduli interni.

#### Scenario: sorgente con il nome del modulo
- **WHEN** si compila un `zip.cpl` senza intestazione
- **THEN** il compilatore scrive `note: 'zip' is a built-in module: import zip never reads this file`

### Requirement: Descrizione del modulo os

`builtin module os` SHALL essere un'intestazione ammessa, e `nativi/os.cpl` SHALL descrivere ogni firma e costante del modulo. Un sorgente normale di nome `os` SHALL dare la stessa nota degli altri moduli interni.

#### Scenario: sorgente con il nome del modulo
- **WHEN** si compila un `os.cpl` senza intestazione
- **THEN** il compilatore scrive `note: 'os' is a built-in module: import os never reads this file`

### Requirement: Descrizione del modulo term

`builtin module term` SHALL essere un'intestazione ammessa, e `nativi/term.cpl` SHALL descrivere ogni firma del modulo. Un sorgente normale di nome `term` SHALL dare la stessa nota degli altri moduli interni.

#### Scenario: sorgente con il nome del modulo
- **WHEN** si compila un `term.cpl` senza intestazione
- **THEN** il compilatore scrive `note: 'term' is a built-in module: import term never reads this file`

### Requirement: Un evento nella descrizione di una classe

In una classe di un `builtin module` SHALL essere permessa la dichiarazione di un evento, `event nome(parametri) native`. `nativi/time.cpl` SHALL descrivere cosi' la classe `Timer`, e la prova delle descrizioni SHALL confrontarla con quella dell'interprete.

#### Scenario: la descrizione di time
- **WHEN** si compila `nativi/time.cpl`
- **THEN** il compilatore non segnala errori e non scrive p-code
