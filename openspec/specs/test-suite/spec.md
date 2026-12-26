# test-suite Specification

## Purpose

Definisce il sistema di test del progetto cpl2: quali file formano un test, come il test viene
eseguito e con quale esito, e come `runtest` riporta il risultato di un giro su una directory.

## Requirements

### Requirement: Selezione dei test in una directory

`runtest` SHALL prendere come argomento una directory e SHALL considerare test ogni file `.cpl`
di quella directory: se ha accanto un file `.out` con lo stesso nome di base e' un test completo,
altrimenti e' un test di sola compilazione (requirements "Test di sola compilazione").
`runtest` SHALL NOT ricorrere nelle sottodirectory, salvo la sola `pcd_vecchi` (requisito "P-code
conservato delle versioni precedenti"), dove non cerca sorgenti da compilare.

#### Scenario: Coppia completa

- **WHEN** l'utente esegue `./runtest` e nella directory `test` esistono `parm_default.cpl` e `parm_default.out`
- **THEN** `runtest` esegue `parm_default.cpl` come test e ne riporta l'esito

#### Scenario: Sorgente senza output atteso

- **WHEN** nella directory dei test esiste `test_expr1.cpl` e non esiste `test_expr1.out`
- **THEN** `runtest` compila `test_expr1.cpl` come test di sola compilazione, non lo esegue e lo conta nel rapporto

#### Scenario: Directory indicata come argomento

- **WHEN** l'utente esegue `./runtest tmp/prove` e in quella directory esistono una coppia `.cpl`/`.out`
- **THEN** `runtest` esegue i test di `tmp/prove` e non quelli di `test`

#### Scenario: Directory senza coppie

- **WHEN** l'utente esegue `./runtest` su una directory che non contiene alcun file `.cpl`
- **THEN** `runtest` non compila e non esegue alcun test e termina con codice di uscita 0

### Requirement: Output atteso senza sorgente

Un file `.out` che non ha accanto un corrispondente `.cpl` SHALL essere segnalato da `runtest`
nominandolo, e SHALL contare come fallimento del giro di test.

#### Scenario: Output atteso orfano

- **WHEN** nella directory dei test esistono `orfano.out` e non esiste `orfano.cpl`
- **THEN** `runtest` segnala `orfano.out` e il giro termina con codice di uscita 1

### Requirement: Esecuzione di un test

Per ogni test `runtest` SHALL compilare il file `.cpl` con il binario `compiler`, come farebbe
l'utente dalla command line, e SHALL eseguire con il binario `interpreter` il p-code prodotto dal
compilatore, con il check di tipo nelle assegnazioni acceso (opzione `--typecheck`) e la
ricompilazione dei moduli importati (opzione `--jit`). `runtest` SHALL catturare l'output
dell'esecuzione per confrontarlo con il file `.out`.

#### Scenario: Compilazione del sorgente

- **WHEN** `runtest` esegue il test `parm_default`
- **THEN** invoca `compiler` sul file `.cpl` del test e ottiene il `.pcd` corrispondente

#### Scenario: Esecuzione del p-code prodotto

- **WHEN** la compilazione di un test e' riuscita
- **THEN** `runtest` esegue con `interpreter` il `.pcd` appena prodotto dal compilatore, non un `.pcd` preesistente ne' un altro file

#### Scenario: Output catturato

- **WHEN** `runtest` esegue il p-code di un test
- **THEN** l'output dell'esecuzione viene catturato per il confronto, senza essere mostrato come output del giro di test

#### Scenario: Check di tipo acceso

- **WHEN** `runtest` esegue il p-code di un test completo
- **THEN** l'interprete gira con il check di tipo acceso, esattamente come `./interpreter --typecheck --jit` sul `.pcd` del test, senza che l'utente debba passare alcuna opzione a `runtest`

#### Scenario: Assegnazione rifiutata dal check di tipo

- **WHEN** il programma di un test completo assegna a una variabile `int` un valore `str`
- **THEN** l'esecuzione si interrompe con l'errore di tipo, il test e' contato fra quelli falliti e gli altri test vengono eseguiti comunque

#### Scenario: Assegnazioni compatibili con il check acceso

- **WHEN** `runtest` esegue `type_check.cpl`, le cui assegnazioni sono tutte compatibili con i tipi dichiarati
- **THEN** l'output catturato coincide con `type_check.out` e il test e' superato

### Requirement: Confronto con l'output atteso

`runtest` SHALL confrontare l'output catturato con il contenuto del file `.out` byte per byte,
senza normalizzazioni, senza rimozione di spazi e senza interpretazione. Output uguale SHALL
rendere il test superato; output diverso SHALL rendere il test fallito.

#### Scenario: Output uguale

- **WHEN** l'esecuzione di un test produce esattamente il contenuto del suo file `.out`
- **THEN** `runtest` conta il test fra quelli superati

#### Scenario: Output diverso

- **WHEN** l'esecuzione di un test produce un output diverso dal contenuto del suo file `.out`
- **THEN** `runtest` conta il test fra quelli falliti

#### Scenario: Differenza di soli spazi bianchi

- **WHEN** l'output catturato differisce dal file `.out` solo per spazi o righe vuote finali
- **THEN** `runtest` conta il test fra quelli falliti

### Requirement: Isolamento ed esito di ogni test

Ogni test SHALL essere eseguito indipendentemente dagli altri: un test che non compila, che non si
esegue o il cui output non corrisponde SHALL essere contato come fallito senza interrompere il
giro di test, e gli altri test SHALL essere eseguiti comunque, fino all'ultimo.

#### Scenario: Test fallito e test successivi

- **WHEN** il primo test della directory fallisce e ne esistono altri con output corrispondente
- **THEN** `runtest` segnala il primo come fallito, esegue tutti gli altri e conta questi ultimi fra quelli superati

#### Scenario: Test il cui sorgente non compila

- **WHEN** un test ha un `.cpl` con un errore di sintassi
- **THEN** il test e' contato fra quelli falliti e gli altri test vengono eseguiti comunque

#### Scenario: Test il cui p-code non si esegue

- **WHEN** l'esecuzione del p-code di un test termina con codice di uscita diverso da 0
- **THEN** il test e' contato fra quelli falliti e gli altri test vengono eseguiti comunque

### Requirement: Ripetibilita' del giro di test

`runtest` SHALL scrivere i file che produce — i `.pcd` compilati e gli output catturati — in una
posizione di appoggio, e SHALL non lasciare alcun file nella directory dei test ne' modificare i
file che vi trova. La directory di appoggio SHALL essere rimossa alla fine del giro, anche se il
giro termina con test falliti.

#### Scenario: Nessun file lasciato nei test

- **WHEN** `runtest` esegue un giro su `test`
- **THEN** al termine `test` non contiene file nuovi rispetto a quelli che conteneva prima, e il file `.pcd` eventualmente gia' presente non e' stato modificato

#### Scenario: File di appoggio rimossi dopo un fallimento

- **WHEN** un giro termina con almeno un test fallito
- **THEN** i file prodotti da `runtest` sono stati rimossi come in un giro riuscito

#### Scenario: Due giri consecutivi

- **WHEN** l'utente esegue `./runtest` due volte di seguito
- **THEN** i due giri riportano lo stesso esito e il secondo non trova file lasciati dal primo

### Requirement: Rapporto finale del giro di test

Alla fine del giro `runtest` SHALL riportare il numero di test superati e il numero di test
falliti, e SHALL nominare ogni test fallito; SHALL terminare con codice di uscita 0 quando tutti i
test sono superati e con codice di uscita 1 quando almeno un test e' fallito.

#### Scenario: Tutti i test superati

- **WHEN** ogni test della directory produce un output uguale al proprio `.out`
- **THEN** `runtest` riporta il totale dei test superati, non nomina alcun fallimento e termina con codice 0

#### Scenario: Almeno un test fallito

- **WHEN** uno o piu' test producono un output diverso dal proprio `.out`
- **THEN** `runtest` nomina i test falliti, riporta il conteggio dei superati e dei falliti e termina con codice 1

#### Scenario: Esito leggibile da uno script

- **WHEN** l'utente esegue `./runtest > /dev/null` e uno dei test fallisce
- **THEN** il codice di uscita e' comunque 1, perche' il riporto del rapporto non finisce sullo standard output in modo esclusivo

### Requirement: Nessuna interazione con la modalita' di misura

`runtest` SHALL eseguire i test in modalita' normale e SHALL NOT usare l'opzione di misura
dell'interprete, ne' confrontare l'output di una misura con un file `.out`. Le sole opzioni che
`runtest` SHALL passare all'interprete sono `--check` e `--jit` per i test completi, `--typecheck` per i `.pcd`
conservati, cosi' che i `test` di una fixture girino e un test fallito faccia fallire la fixture.

#### Scenario: Nessuna tabella di misura nel confronto

- **WHEN** `runtest` esegue il p-code di un test
- **THEN** lo standard output catturato e' quello di una singola esecuzione, senza la tabella dei tempi di nanobench

#### Scenario: Nessun report del GC nel confronto

- **WHEN** `runtest` esegue il p-code di un test
- **THEN** lo standard output catturato non contiene il report del GC, perche' `runtest` non passa `--gc` all'interprete

#### Scenario: I test di una fixture girano

- **WHEN** una fixture completa contiene un `test` che fallisce
- **THEN** l'interprete termina con codice 1 e `runtest` conta la fixture come fallita

### Requirement: Test di sola compilazione

Un file `.cpl` della directory dei test che non abbia accanto un file `.out` con lo stesso nome di
base SHALL essere compilato con il binario `compiler` come un test qualunque, e SHALL essere
contato nel rapporto. `runtest` SHALL NOT eseguire con `./interpreter` il p-code di un test di
sola compilazione. La compilazione riuscita SHALL rendere il test superato; una compilazione
fallita o terminata in modo anomalo SHALL renderlo fallito, nominandolo nel rapporto, senza
interrompere il giro.

#### Scenario: Sorgente che compila

- **WHEN** nella directory dei test esiste `simple_class.cpl` senza `simple_class.out` e `compiler` lo compila con esito 0
- **THEN** `runtest` conta `simple_class` fra i test superati senza aver mai invocato `./interpreter` su di esso

#### Scenario: Sorgente che non compila

- **WHEN** nella directory dei test esiste un `.cpl` senza `.out` che produce errori di sintassi
- **THEN** `runtest` lo nomina come fallito e compila comunque gli altri test della directory

#### Scenario: Test completo e test di sola compilazione nello stesso giro

- **WHEN** la directory dei test contiene sia una coppia `.cpl`/`.out` sia un `.cpl` senza `.out`, entrambi validi
- **THEN** il primo viene compilato, eseguito e confrontato con il `.out`, il secondo viene solo compilato, e il rapporto li conta entrambi fra i superati

### Requirement: I messaggi sulle opzioni di runtest sono in inglese
Un errore nella riga di comando di `runtest` SHALL essere segnalato su stderr con uno dei messaggi
`unknown option: <opzione>`, `option <opzione> requires a value`,
`option <opzione> does not take a value: <value>`, gli stessi degli altri programmi del progetto.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `./runtest -z`
- **THEN** su stderr compare `unknown option: -z` e il codice di uscita non e' 0

### Requirement: I casi di errore a runtime sono test eseguiti
Ogni caso che deve fallire a runtime con un'istruzione che un `try` può contenere SHALL stare nel test
completo della sua funzionalità (`x.cpl` con `x.out`), in un `try` che dopo l'istruzione stampa
`NON FALLITO` e con un `catch (error err)` che stampa `err.Line()` e `err.Message()`, così `runtest`
ne controlla messaggio e riga.

#### Scenario: un caso convertito
- **WHEN** `test/int_div.cpl` contiene il caso `? 1 / 0` in un `try` con la sentinella e il `catch` descritto
- **THEN** `runtest` passa se `test/int_div.out` contiene `<riga>: integer division by zero` e fallisce se l'errore non scatta più (compare `NON FALLITO`)

### Requirement: x_err.cpl tiene solo i casi manuali
Il file `x_err.cpl` SHALL restare un test di sola compilazione con i soli casi che un `try` non può
prendere, verificati a mano: gli errori di una dichiarazione (`class`, `type`, `enum`, `import`,
`from`), gli errori del compilatore e un errore non preso con l'uscita attesa su stderr.

#### Scenario: un caso che resta manuale
- **WHEN** un caso fallisce solo alla creazione di una classe (nomi bloccati)
- **THEN** resta in `test/nomi_bloccati_err.cpl` con l'attesa nel commento, e `runtest` lo compila soltanto

### Requirement: I moduli importati si compilano dal sorgente
Un modulo importato da un test SHALL essere eseguito dal p-code compilato durante il giro dal suo
`.cpl`, qualunque sia il suo nome e che abbia o no un `.out`; un `.pcd` presente nella directory dei
test SHALL NOT essere letto.

#### Scenario: modulo di sola compilazione
- **WHEN** il test completo `q` importa `q1`, che non ha un `.out`, e nella directory dei test non c'e' `q1.pcd`
- **THEN** `q` e' superato

#### Scenario: .pcd vecchio nella directory dei test
- **WHEN** nella directory dei test c'e' un `q1.pcd` compilato da un sorgente diverso da `q1.cpl`
- **THEN** `q` esegue il p-code di `q1.cpl` e l'esito non cambia

### Requirement: Un test completo gira nella directory temporanea

`runtest` SHALL eseguire l'interprete di ogni test completo con la directory temporanea del giro come
directory corrente, cosi' che i file che il programma crea con un percorso relativo finiscano li' e
vengano rimossi con essa. La directory di test e quella da cui si lancia `runtest` SHALL NOT ricevere
file scritti dai programmi.

#### Scenario: file scritto da un test
- **WHEN** un test completo scrive `prova.txt` con il modulo `file` e `runtest` termina
- **THEN** ne' la directory di test ne' la directory corrente di `runtest` contengono `prova.txt`

### Requirement: P-code conservato delle versioni precedenti

Ogni `<dir>/pcd_vecchi/<x>.pcd` con accanto `<x>.out` SHALL essere copiato byte per byte nella
directory temporanea ed eseguito senza ricompilarlo e senza `--jit` (`./interpreter --typecheck
<x>.pcd`, con la sua directory temporanea come directory corrente), confrontando lo standard output
con `<x>.out` come per un test completo. Questi test SHALL girare dopo i test completi ed essere
riportati come `pcd_vecchi/<x>`.

#### Scenario: p-code conservato eseguito com'e'
- **WHEN** `pcd_vecchi/v.pcd` stampa `7`, `pcd_vecchi/v.out` contiene `7` e `pcd_vecchi/v.cpl` e' un sorgente diverso
- **THEN** `runtest` riporta `PASSED pcd_vecchi/v`, senza compilare `v.cpl`

### Requirement: Il p-code conservato ha bisogno del suo output e non si ricompila
Un `.pcd` di `pcd_vecchi` senza `.out` SHALL contare come fallimento. Un `<x>.cpl` accanto e' solo
documentazione: `runtest` SHALL NOT compilarlo.

#### Scenario: p-code conservato senza output atteso
- **WHEN** `pcd_vecchi/w.pcd` non ha accanto `w.out`
- **THEN** `runtest` riporta `FAILED pcd_vecchi/w: kept p-code without a matching .out` e termina con codice di uscita 1

#### Scenario: il sorgente accanto non si compila
- **WHEN** `pcd_vecchi/v.cpl` contiene un errore di compilazione e `pcd_vecchi/v.pcd` con `v.out` e' corretto
- **THEN** `runtest` riporta `PASSED pcd_vecchi/v`

### Requirement: Un registro dei server per ogni esecuzione dei test

`runtest` SHALL eseguire i test completi con `CPL2_IPC_DIR` in una sua cartella temporanea, cosi' che non vedano i server dell'utente ne' quelli di un'altra esecuzione.

#### Scenario: due esecuzioni insieme
- **WHEN** due `runtest` girano nello stesso momento e un test registra il server `conto`
- **THEN** la `Register` riesce in tutti e due
