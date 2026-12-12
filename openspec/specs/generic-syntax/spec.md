# generic-syntax Specification

## Purpose
Fissa la sintassi dei generici di cpl2: i parametri di tipo di func, proc e class, i loro vincoli,
i tipi nominali con argomenti nell'ereditarietà e nella conformità, il generico istanziato usato
come tipo, e che cosa il compilatore ne fa finché la semantica non c'è.

## Requirements

### Requirement: Parametri di tipo
Una `func`, una `proc` e una `class` SHALL poter dichiarare, subito dopo la parola chiave, una
lista non vuota di parametri di tipo tra `[` e `]`, separati da virgole, ciascuno un nome:
`func [T1, T2] int f()`, `proc [T] p()`, `class [T] C`.

#### Scenario: due parametri su una func
- **WHEN** si compila un sorgente con `func [T1, T2] int fff()`, `result := 0`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: lista vuota
- **WHEN** si compila `proc [] p()`, `end`
- **THEN** il compilatore segnala un errore di sintassi e il codice d'uscita è diverso da 0

### Requirement: Vincolo di un parametro di tipo
Un parametro di tipo SHALL poter essere seguito da un vincolo `<n1, ..., nk>`, una lista non vuota
di tipi nominali da cui il parametro deve derivare. Il vincolo si scrive come la conformità di una
classe o di una func. Parametri con e senza vincolo si possono mescolare nella stessa lista.

#### Scenario: un vincolo semplice
- **WHEN** si compila `func [T1<sortable>, T2] int fff()`, `result := 0`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: più vincoli, nome qualificato
- **WHEN** si compila `proc [K<m.ord, stampabile>, V] p()`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: vincolo vuoto
- **WHEN** si compila `proc [T<>] p()`, `end`
- **THEN** il compilatore segnala un errore di sintassi

#### Scenario: un vincolo deve essere un nome
- **WHEN** si compila `proc [T<int|float>] p()`, `end`
- **THEN** il compilatore segnala un errore di sintassi

### Requirement: Tipo nominale con argomenti
Dove si scrive un tipo nominale (in un vincolo, nella conformità `<...>` e nell'ereditarietà
`(...)`) SHALL essere ammesso anche un nome, semplice o qualificato, seguito da una lista non vuota
di tipi tra `[` e `]`. Gli argomenti sono tipi completi (unioni, `!`, `with`, contenitori, firme,
tipi nominali con argomenti). Un nome di parametro dopo un argomento non è ammesso.

#### Scenario: argomento nel vincolo
- **WHEN** si compila `proc [T<aa[base], bb>] p()`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: argomenti annidati e con predicato
- **WHEN** si compila `proc [T<aa[bb[int], int with this>0]>] p()`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: generico annidato in un'unione e in un array
- **WHEN** si compila `class c <aa[bb[int]|str, array[cc[int]]]>`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: conformità di una classe
- **WHEN** si compila `class mia <aaa[int]>`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: conformità di una func
- **WHEN** si compila `func int rev(int a, int b) <compare[int]>`, `result := 0`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: ereditarietà
- **WHEN** si compila `class mia(aaa[int], m.bbb[str, any]) <ccc[int]>`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: nome di parametro nell'argomento
- **WHEN** si compila `class mia <aaa[int x]>`, `end`
- **THEN** il compilatore segnala un errore di sintassi

#### Scenario: argomenti vuoti
- **WHEN** si compila `class mia <aaa[]>`, `end`
- **THEN** il compilatore segnala un errore di sintassi

### Requirement: Un generico istanziato è un tipo
Un nome, semplice o qualificato, seguito da una lista non vuota di tipi tra `[` e `]` SHALL essere
un tipo ovunque se ne scrive uno: dichiarazioni di variabili, parametri, risultato di una func,
alias `type`, elementi di `array`/`dict`/`tuple`, alternative di un'unione, `!`, firme, `is`.

#### Scenario: variabile e parametri
- **WHEN** si compila `var aa[int] v1` e `proc p4(aa[int] a, m.bb[str]! b)`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: dentro contenitori, unioni, firme e is
- **WHEN** si compila `var array[aa[int]]|str v2`, `var (aa[int]: bb[str]) v4` e `var any v3 := (1 is aa[int])`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: alias
- **WHEN** si compila `type m.aa[int] alias1`
- **THEN** il compilatore termina con codice d'uscita 0

### Requirement: Le forme generiche girano
Classi, func, proc e metodi con parametri di tipo e i tipi nominali con argomenti SHALL girare con la
semantica di `generic-classes`, `generic-functions` e `generic-methods`; nessuno SHALL emettere un
`COMMENT`. I nomi citati nei vincoli e negli argomenti SHALL essere letti prima, quindi un nome che
non esiste dà `name not found`.

#### Scenario: classe conforme a un generico
- **WHEN** si compila ed esegue un programma con `class aaa`, `end`, `class mia <aaa[int]>`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr una riga che contiene `class m.aaa is not generic`

#### Scenario: metodo generico con vincolo
- **WHEN** si compila ed esegue un programma con `class sortable`, `end`, `class c`, `func [T<sortable>] int f()`, `result := 0`, `end`, `end`, `? "dopo"`
- **THEN** stampa `dopo` e l'esecuzione termina con codice d'uscita 0

#### Scenario: func con vincolo
- **WHEN** si compila ed esegue un programma con `class sortable`, `end`, `func [T<sortable>] int f()`, `result := 0`, `end`, `? "dopo"`
- **THEN** stampa `dopo` e l'esecuzione termina con codice d'uscita 0

#### Scenario: variabile di tipo generico
- **WHEN** si compila ed esegue un programma con `class aa`, `end`, `var aa[int] x`, `? "dopo"`
- **THEN** l'esecuzione termina con codice d'uscita 1, su stderr `class m.aa is not generic` e su stdout niente

#### Scenario: nome del vincolo inesistente
- **WHEN** si compila ed esegue un programma con solo `class mia <aaa[int]>`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `aaa name not found`

#### Scenario: classe generica dichiarata
- **WHEN** si compila ed esegue un programma con `class [T] mia`, `end`, `? "dopo"`
- **THEN** stampa `dopo` e l'esecuzione termina con codice d'uscita 0

### Requirement: Il p-code senza generici non cambia
Un sorgente che non usa parametri di tipo né generici istanziati SHALL produrre lo stesso
p-code, byte per byte, di prima della change. In particolare l'ereditarietà `(a, b)` e la
conformità `<a, b>` con nomi semplici o qualificati continuano a girare come prima.

#### Scenario: fixture esistenti
- **WHEN** si compila ogni `.cpl` di `test/` con il compilatore di prima e con quello nuovo
- **THEN** i due `.pcd` di ogni sorgente sono identici

#### Scenario: conformità con nomi semplici
- **WHEN** si esegue un programma con `class a`, `end`, `class b <a>`, `end`, `? (b() is a)`
- **THEN** stampa `true`

### Requirement: Diagnostica dopo un parametro di tipo
Un errore di sintassi subito dopo il nome di un parametro di tipo SHALL elencare tra i token attesi
anche `'<'`, oltre a `','` e `']'`.

#### Scenario: token inatteso dopo il parametro
- **WHEN** si compila `proc [T int] p()`, `end`
- **THEN** il messaggio è `syntax error: unexpected reserved word 'int', expected ...`, e la lista contiene `'<'`, `','` e `']'`
