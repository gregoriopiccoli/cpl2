# elaborate-tool Specification

## Purpose
Il comando `elaborate`, che con un assistente scelto dall'utente svolge i `-?` ed esamina i `=?`, accettando solo risposte sostenute da prove.

## Requirements

### Requirement: Il comando elaborate

`./cpl2-elaborate <sorgente>` SHALL elaborare i `-?` che sono istruzioni e i `=?` aperti o scaduti di quel sorgente. `--line <n>` SHALL limitarsi al
segno di quella riga, qualunque esito abbia. Compilatore, interprete e `verify` SHALL non chiamare mai l'assistente.

#### Scenario: esito ancora valido
- **WHEN** l'unico `=?` del sorgente e' `ok` e non scaduto
- **THEN** `elaborate` non chiama l'assistente e non cambia il file

#### Scenario: una riga sola
- **WHEN** il sorgente ha due `=?` aperti e si usa `--line` con la riga del secondo
- **THEN** solo il secondo riceve un esito

### Requirement: Elenco e prova senza scrivere

`--list` SHALL elencare i segni senza chiamare l'assistente. `--dry-run` SHALL stampare su stdout il sorgente risultante. Nessuno dei due SHALL
scrivere il file.

#### Scenario: elenco
- **WHEN** si usa `--list` senza un assistente configurato
- **THEN** l'elenco e' stampato e l'uscita e' 0

### Requirement: L'assistente e' scelto dall'utente

L'assistente SHALL essere il comando di `--assistant` o della variabile `CPL2_ASSISTANT`; riceve la richiesta su stdin e risponde su stdout.
Senza, SHALL essere l'errore `elaborate: no assistant: use --assistant or set CPL2_ASSISTANT`, uscita 2.

#### Scenario: assistente mancante
- **WHEN** non c'e' ne' l'opzione ne' la variabile e il sorgente ha un `=?` aperto
- **THEN** l'errore e' quello indicato e il file non cambia

### Requirement: L'esame di =? non cambia il codice

Esaminando un `=?`, `elaborate` SHALL solo aggiungere righe e riscrivere l'esito sulla riga della domanda. Ogni altra riga esistente SHALL
restare identica.

#### Scenario: assistente che propone una correzione
- **WHEN** la risposta a un `=?` contiene una voce `code`
- **THEN** la risposta e' rifiutata e le istruzioni restano quelle di prima

### Requirement: Il posto delle prove

`pre`, `post` e commenti SHALL andare sotto `=?`, `assert` e `invariant` nel punto indicato, leggi e test dopo l'`end` della func o proc. Per un
metodo o un blocco `begin` leggi e test SHALL essere rifiutati.

#### Scenario: func smentita
- **WHEN** la risposta su `trovaMax` ha `verdict ko` e `after test trovaMax([-3,-1]) = -1`, e il test fallisce
- **THEN** la riga diventa `=? "restituisce il massimo di a" ko #<impronta>` e il test e' dopo l'`end`

#### Scenario: legge per un metodo
- **WHEN** la risposta su un metodo contiene una `law`
- **THEN** la risposta e' rifiutata

### Requirement: L'esito richiede prove

Per una func, una proc, un metodo o un blocco, `ok` SHALL richiedere almeno un `post` o un test su quel codice (una legge conta se un `test` la esegue) e nessuno che fallisce; `ko` almeno un test o una legge che
fallisce, o un obbligo `refuted` nel codice della domanda; `ask` un commento.

#### Scenario: ok senza prove
- **WHEN** la risposta e' solo `verdict ok` e il codice non ha contratti, leggi ne' test
- **THEN** l'esito non viene scritto

#### Scenario: ko non dimostrato
- **WHEN** la risposta e' `verdict ko` ma test e leggi passano e `verify` non confuta niente
- **THEN** l'esito non viene scritto

### Requirement: Lo svolgimento di -?

Un `-?` svolto nel corpo di una func, di una proc, di un metodo o di un blocco SHALL essere sostituito dal codice, con la sua frase in un `=?` senza esito: in testa al corpo se `-?` ne era l'unica
istruzione oltre ai contratti, altrimenti in testa a un blocco `begin` che contiene il codice.

#### Scenario: corpo intero
- **WHEN** il corpo di una func e' solo `-? "il doppio di n"` e la risposta e' `result := n * 2`
- **THEN** il corpo diventa `=? "il doppio di n"` e `result := n * 2`

#### Scenario: in mezzo a un corpo
- **WHEN** `-?` viene dopo altre istruzioni
- **THEN** al suo posto c'e' un `begin` con il `=?` e il codice

### Requirement: -? dentro un'espressione

Un `-?` usato come valore SHALL essere segnalato e lasciato com'e'.

#### Scenario: assegnazione
- **WHEN** il sorgente contiene `x := -? "la media"`
- **THEN** il rapporto lo nomina e la riga non cambia

### Requirement: Controlli prima di scrivere

Il risultato SHALL compilarsi e non aggiungere `assume`. Una risposta rifiutata SHALL tornare all'assistente con il motivo, al massimo 3
tentativi; poi quel segno SHALL restare com'era, il rapporto dirne il motivo e l'uscita essere 1.

#### Scenario: assume nel codice generato
- **WHEN** ogni risposta a un `-?` contiene `assume n > 0`
- **THEN** dopo 3 tentativi il `-?` e' ancora nel sorgente

### Requirement: Scrittura del file

Il sorgente SHALL essere scritto una volta sola, alla fine, e solo se non e' cambiato dall'inizio; altrimenti SHALL essere un errore e il
file restare com'e'.

#### Scenario: file modificato durante l'elaborazione
- **WHEN** l'utente salva il sorgente mentre l'assistente lavora
- **THEN** `elaborate` non lo sovrascrive

### Requirement: Esecuzione delle prove

Test e leggi SHALL girare con `--no-native` e un limite di 10 secondi. Se il programma o un modulo importato usa `file`, SHALL girare solo con
`--run`; senza esecuzione un esito che si regge solo su test o leggi SHALL non essere scritto.

#### Scenario: programma che usa file
- **WHEN** il sorgente contiene `import file` e manca `--run`
- **THEN** il programma non viene eseguito e il rapporto lo dice

#### Scenario: ciclo infinito
- **WHEN** il codice generato non termina
- **THEN** l'esecuzione e' interrotta e la risposta rifiutata

### Requirement: Una risposta gia' scritta

`--line <n> --answer <file>` SHALL applicare al segno della riga `n` la risposta contenuta nel file (`-`: stdin), con gli stessi controlli di una
risposta dell'assistente, senza chiamarne uno.

#### Scenario: risposta accettata
- **WHEN** il file contiene `verdict ko` e un `test` che fallisce sul codice della domanda
- **THEN** il sorgente riceve il `test`, l'esito `ko` e l'impronta, e l'uscita e' 0

#### Scenario: assistente configurato
- **WHEN** `CPL2_ASSISTANT` e' impostata e si usa `--answer`
- **THEN** quel comando non viene lanciato

### Requirement: Risposta scritta rifiutata

Una risposta di `--answer` che non supera i controlli SHALL essere rifiutata al primo tentativo, con `rejected:` e il motivo, uscita 1 e sorgente
intatto.

#### Scenario: ok smentito da un test
- **WHEN** la risposta e' `verdict ok` e un test sul codice fallisce
- **THEN** il rapporto nomina il test, l'uscita e' 1 e il file non cambia

### Requirement: Combinazioni di --answer

`--answer` senza `--line`, o insieme a `--assistant`, `--list` o `--code`, SHALL essere un errore con uscita 2. SHALL potersi usare con
`--dry-run` e `--run`.

#### Scenario: riga mancante
- **WHEN** si usa `--answer` senza `--line`
- **THEN** l'errore e' `elaborate: --answer needs --line` e il file non cambia

### Requirement: Il codice senza la frase

`--line <n> --code` SHALL stampare il codice a cui si riferisce il `=?` di quella riga, senza la domanda, senza commenti e senza leggi e test, e SHALL
non scrivere il file ne' chiamare l'assistente.

#### Scenario: descrizione neutra
- **WHEN** si usa `--code` sulla riga di `=? "restituisce il massimo di a"`
- **THEN** l'uscita contiene il corpo della func e non contiene la frase

### Requirement: Lo svolgimento di una classe

Un `-?` che e' il corpo di una classe SHALL essere sostituito dai membri della risposta, con la sua frase in un `=?` senza esito come prima riga della classe. La
testata SHALL restare identica. Un `code` che contiene `assume`, `=?`, `-?`, `native`, `class` o `import` SHALL essere rifiutato.

#### Scenario: classe generica
- **WHEN** il corpo di `class [int dim] fvector` e' solo `-? "vettore di float"` e la risposta contiene un attributo e tre metodi
- **THEN** la classe comincia con `=? "vettore di float"`, seguito da quei membri, e il programma si compila

### Requirement: Le prove di una classe

Esaminando il `=?` di una classe SHALL essere ammessi `invariant` sotto la domanda, `pre` e `post` in testa a un suo metodo, `assert` e `invariant` nei corpi, e
leggi e test sulla classe dopo il suo `end`. Le istruzioni esistenti SHALL restare identiche.

#### Scenario: invariante aggiunto
- **WHEN** la risposta contiene `head invariant n >= 0`
- **THEN** l'invariante e' subito sotto la domanda e le altre righe non cambiano

#### Scenario: post di un metodo
- **WHEN** la risposta contiene `at <riga> post result >= 0` e quella riga e' la testata di un metodo della classe
- **THEN** il `post` e' in testa al corpo di quel metodo

### Requirement: L'esito di una classe

Per una classe `ok` SHALL richiedere almeno un `test <classe> for each [...]` eseguito, nessuna legge della classe rimasta senza campioni e nessuna legge, test o
contratto smentito; `post`, invarianti e un `test` che costruisce soltanto SHALL non bastare. `ko` e `ask` SHALL seguire le regole delle altre domande.

#### Scenario: solo un invariante
- **WHEN** la risposta e' `verdict ok` con un invariante e senza `test`
- **THEN** l'esito non viene scritto

#### Scenario: legge saltata
- **WHEN** la risposta `verdict ok` ha una legge con un parametro `str!` e solo campioni interi
- **THEN** l'esito non viene scritto e il rapporto nomina la legge

#### Scenario: legge eseguita
- **WHEN** la risposta contiene una legge sulla classe e un `test` con i campioni, e passa
- **THEN** l'esito `ok` e' scritto con l'impronta

### Requirement: Leggi con corpo nella risposta

`after law <soggetto>.<nome>(<parametri>)` senza condizione SHALL aprire una legge con corpo, chiusa da una riga `end law`. SHALL essere ammessa per le func, le
proc e le classi del modulo. Un `assume` nel corpo o un altro soggetto SHALL farla rifiutare.

#### Scenario: legge che modifica un'istanza
- **WHEN** la risposta contiene `after law pila.push(int! x)`, le righe del corpo con un `post` e `end law`
- **THEN** la legge e' dopo l'`end` della classe, chiusa da `end`

### Requirement: Il tipo ? di una variabile

`elaborate` SHALL sostituire il `?` che e' il tipo di una variabile (`var`, `const`, attributi, variabili di cicli, comprensioni e quantificatori) con
il tipo del suo valore, senza assistente e prima dei segni. `any` SHALL restare. `--types` SHALL fare solo questo.

#### Scenario: valore iniziale
- **WHEN** il sorgente ha `var ? x := 1` e `var any y := 1`
- **THEN** diventano `var int x := 1` e `var any y := 1`

#### Scenario: variabile di un ciclo
- **WHEN** `m` e' un `dict[str]` e il ciclo e' `for each ? v, ? k in m`
- **THEN** la testa diventa `for each str v, str k in m`

### Requirement: Un tipo che non va bene non si scrive

Una sostituzione SHALL restare solo se il sorgente si compila e `verify` non confuta niente di nuovo. Un `?` senza valore, dal tipo ignoto, o con nomi
di tipi diversi SHALL restare, con il motivo nel rapporto e uscita 1.

#### Scenario: scrittura successiva di un altro tipo
- **WHEN** dopo `var ? a := 1` c'e' `a := "x"`
- **THEN** il `?` resta e il rapporto riporta l'obbligo confutato

#### Scenario: lista con tipi diversi
- **WHEN** il sorgente ha `var ? r := 1, s := "a"`
- **THEN** il `?` resta

### Requirement: Assegnazioni non dimostrate

Il rapporto SHALL elencare gli obblighi `type of` che le sostituzioni aggiungono e che `verify` non dimostra.

#### Scenario: risultato di un metodo
- **WHEN** `v` e' un parametro di classe `punto` e `var ? a := v.area()` diventa `var int a := v.area()`
- **THEN** sotto quella riga c'e' `type of a not proved`

### Requirement: Le liste reads ? e modifies ?

`elaborate` SHALL sostituire il `?` di `reads ?` e `modifies ?` con la lista calcolata da `verify`, senza assistente, dopo i tipi e prima dei segni. Una
variabile letta e modificata SHALL comparire in tutte e due. Una lista che supera la larghezza della riga SHALL continuare sulla riga dopo con `\`. `--effects`
SHALL fare solo questo.

#### Scenario: due liste
- **WHEN** la firma e' `func int! f(int! n) reads ? modifies ?` e la funzione legge `totale` e incrementa `letti`
- **THEN** diventa `func int! f(int! n) reads letti, totale modifies letti`

#### Scenario: nessuna variabile
- **WHEN** una proc con `modifies ?` non modifica variabili di moduli
- **THEN** la clausola diventa `modifies nil`

### Requirement: Una lista che non si conosce resta

Se `verify` non segue tutto il codice della funzione il `?` SHALL restare, con il motivo nel rapporto e uscita 1.

#### Scenario: chiamata di un valore
- **WHEN** una proc con `modifies ?` chiama una variabile `any`
- **THEN** il `?` resta e il rapporto dice `modifies ? of boh left: line 18: a call that verify does not follow`

### Requirement: Le liste e le domande

Riempire una lista SHALL non cambiare l'impronta delle domande `=?`.

#### Scenario: domanda nella stessa funzione
- **WHEN** una proc con `modifies ?` ha una domanda `=?` con un esito
- **THEN** dopo `cpl2-elaborate --effects` l'esito non e' scaduto

### Requirement: I programmi che usano la rete non si eseguono da soli

Se il programma o un modulo importato importa `socket`, `elaborate` SHALL eseguire test e leggi solo con `--run`, e altrimenti SHALL dire perche' non li ha eseguiti.

#### Scenario: senza --run
- **WHEN** `elaborate` esamina un programma che importa `socket`
- **THEN** non lo esegue e scrive `not run: the program uses the module socket (--run to run it)`

### Requirement: I programmi che usano ipc non si eseguono da soli

Se il programma o un modulo importato importa `ipc`, `elaborate` SHALL eseguire test e leggi solo con `--run`, e altrimenti SHALL dire perche' non li ha eseguiti.

#### Scenario: senza --run
- **WHEN** `elaborate` esamina un programma che importa `ipc`
- **THEN** non lo esegue e scrive `not run: the program uses the module ipc (--run to run it)`

### Requirement: I programmi che usano zip non si eseguono da soli

Se il programma o un modulo importato importa `zip`, `elaborate` SHALL eseguire test e leggi solo con `--run`, e altrimenti SHALL dire perche' non li ha eseguiti.

#### Scenario: senza --run
- **WHEN** `elaborate` esamina un programma che importa `zip`
- **THEN** non lo esegue e scrive `not run: the program uses the module zip (--run to run it)`

### Requirement: I programmi che usano os non si eseguono da soli

Se il programma o un modulo importato importa `os`, `elaborate` SHALL eseguire test e leggi solo con `--run`, e altrimenti SHALL dire perche' non li ha eseguiti.

#### Scenario: senza --run
- **WHEN** `elaborate` esamina un programma che importa `os`
- **THEN** non lo esegue e scrive `not run: the program uses the module os (--run to run it)`

### Requirement: Gli attributi nelle liste riempite

Al posto di `reads ?` e `modifies ?` di un metodo `elaborate` SHALL scrivere anche gli attributi, come `this.x`, uno per uno.

#### Scenario: un metodo con un attributo
- **WHEN** `func int! add1(int! i) reads ? modifies ?` esegue `xxx := yyy` e `zzz := xxx`, con `zzz` attributo
- **THEN** la firma diventa `func int! add1(int! i) reads xxx, yyy modifies this.zzz, xxx`

### Requirement: I programmi che usano term non si eseguono da soli

Se il programma o un modulo importato importa `term`, `elaborate` SHALL eseguire test e leggi solo con `--run`, e altrimenti SHALL dire perche' non li ha eseguiti.

#### Scenario: senza --run
- **WHEN** `elaborate` esamina un programma che importa `term`
- **THEN** non lo esegue e scrive `not run: the program uses the module term (--run to run it)`

### Requirement: Moduli di libreria in elaborate

`elaborate` SHALL trovare i moduli importati come l'interprete, comprese le cartelle di `--path` e `lib`, e passare quelle cartelle a `verify` e all'interprete. Un programma che usa `file`, `socket`, `ipc`, `zip`, `os` o `term` attraverso un modulo di libreria SHALL non essere eseguito senza `--run`.

#### Scenario: la libreria usa i file
- **WHEN** il programma importa `archivio`, che sta in `lib/` ed esegue `import file`, e si lancia `elaborate` senza `--run`
- **THEN** il rapporto contiene `not run: the program uses the module file (--run to run it)`
