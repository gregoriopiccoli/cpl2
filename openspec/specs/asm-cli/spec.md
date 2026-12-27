# asm-cli Specification

## Purpose

Definisce il contratto della command line di `cpl2-asm`: da dove legge il p-code (file o
standard input), dove viene scritto il risultato, come riporta gli errori di uso e
con quale codice di uscita termina il processo.

## Requirements

### Requirement: Lettura dall'argomento file
Quando sulla command line e' indicato un percorso, `cpl2-asm` SHALL leggere il p-code da
quel file e SHALL NON leggere lo standard input.

#### Scenario: File indicato in command line
- **WHEN** l'utente esegue `./cpl2-asm fib.pcd`
- **THEN** `cpl2-asm` traduce il contenuto di `fib.pcd` e non legge lo standard input

#### Scenario: Il risultato finisce su stdout
- **WHEN** l'utente esegue `./cpl2-asm fib.pcd > out.txt`
- **THEN** `out.txt` contiene la listing prodotta dalla traduzione di `fib.pcd`

### Requirement: Compatibilita' della modalita' standard input
Senza argomenti `cpl2-asm` SHALL leggere dallo standard input e SHALL produrre lo stesso
risultato e gli stessi codici di uscita prodotti prima di questa change.

#### Scenario: Redirezione come pipeline esistente
- **WHEN** l'utente esegue `./cpl2-asm < fib.pcd`
- **THEN** lo standard output contiene la listing identica a quella che la stessa
  invocazione produceva prima della change

#### Scenario: Solo `-` indica lo standard input
- **WHEN** l'utente esegue `cat fib.pcd | ./cpl2-asm -`
- **THEN** `cpl2-asm` traduce lo standard input, come nella modalita' senza argomenti

### Requirement: Un solo percorso
`cpl2-asm` SHALL accettare al massimo un percorso. Se gli argomenti posizionali sono piu'
di uno, SHALL riportare la condizione su stderr, SHALL NON tradurre nulla e SHALL
terminare con codice di uscita 1.

#### Scenario: Due percorsi in command line
- **WHEN** l'utente esegue `./cpl2-asm a.pcd b.pcd`
- **THEN** su stderr compare un messaggio che segnala il troppi percorsi, non viene
  prodotta alcuna listing e il codice di uscita e' 1

### Requirement: L'output resta su stdout
In entrambe le modalità `cpl2-asm` SHALL scrivere il risultato solo sullo standard output e
SHALL NON creare alcun file.

#### Scenario: Nessun file prodotto in modalita' file
- **WHEN** l'utente esegue `./cpl2-asm fib.pcd` in una directory
- **THEN** lo standard output contiene la listing e nella directory non viene creato
  alcun file

### Requirement: Seconda prova con suffisso .pcd
Quando il percorso indicato sulla command line non esiste e il suo nome di base non
contiene alcun punto, `cpl2-asm` SHALL provare a leggere il p-file da quel percorso con
`.pcd` accodato. Il punto SHALL essere cercato solo nel nome di base, mai nella
directory, e la directory indicata SHALL essere conservata. Se la prima apertura ha
successo, il suffisso SHALL non essere provato e il percorso indicato SHALL essere
usato invariato.

#### Scenario: Nome senza estensione, il .pcd esiste
- **WHEN** l'utente esegue `./cpl2-asm mio` e il file `mio` non esiste ma `mio.pcd` si
- **THEN** `cpl2-asm` traduce il contenuto di `mio.pcd` sullo standard output e il codice
  di uscita e' quello della conversione riuscita

#### Scenario: Nome di base con un punto, nessun suffisso
- **WHEN** l'utente esegue `./cpl2-asm mio.bak` e il file `mio.bak` non esiste
- **THEN** `cpl2-asm` NON prova a caricare `mio.bak.pcd`, riporta l'errore sullo standard
  error e termina con codice di uscita 1

#### Scenario: Il punto nella directory non conta
- **WHEN** l'utente esegue `./cpl2-asm dir.d/mio` e `dir.d/mio` non esiste ma
  `dir.d/mio.pcd` si
- **THEN** `cpl2-asm` traduce il contenuto di `dir.d/mio.pcd`

#### Scenario: Il file indicato esiste, nessun suffisso
- **WHEN** l'utente esegue `./cpl2-asm mio` e il file `mio` esiste
- **THEN** `cpl2-asm` traduce `mio` e NON prova `mio.pcd`, anche se `mio.pcd` esiste

### Requirement: File non apribile
Se il percorso indicato non puo' essere aperto - ne' la prima prova ne', quando il
nome di base non contiene alcun punto, la seconda prova con `.pcd` accodato - `cpl2-asm`
SHALL riportare la condizione nominando il percorso digitato su stderr, SHALL NON
produrre output e SHALL terminare con codice di uscita 1.

#### Scenario: Percorso inesistente
- **WHEN** l'utente esegue `./cpl2-asm mancante.pcd` e il file non esiste
- **THEN** su stderr compare un messaggio che nomina `mancante.pcd`, lo standard output
  resta vuoto e il codice di uscita e' 1

#### Scenario: Il percorso non compare su stdout
- **WHEN** l'utente esegue `./cpl2-asm mancante.pcd` ridirigendo stderr su `/dev/null`
- **THEN** lo standard output non contiene alcun messaggio di errore

#### Scenario: Entrambe le prove falliscono, il nome digitato resta il nome dell'errore
- **WHEN** l'utente esegue `./cpl2-asm mancante` e non esistono ne' `mancante` ne'
  `mancante.pcd`
- **THEN** su stderr compare un messaggio che nomina `mancante` (senza suffisso) e il
  codice di uscita e' 1

### Requirement: Nessuna opzione dichiara asm
`cpl2-asm` SHALL non dichiarare opzioni: un argomento che comincia con `-` e non e' il solo
`-` e' un'opzione sconosciuta, SHALL essere segnalato su stderr nominandolo e `cpl2-asm`
SHALL terminare con codice di uscita 1 senza tradurre nulla; `--` SHALL terminare il
riconoscimento delle opzioni e ogni argomento successivo sara' un percorso.

#### Scenario: Opzione sconosciuta corta
- **WHEN** l'utente esegue `./cpl2-asm -b fib.pcd`
- **THEN** su stderr compare un messaggio che nomina `-b` come opzione sconosciuta,
  non viene prodotta alcuna listing e il codice di uscita e' 1

#### Scenario: Terminatore `--`
- **WHEN** l'utente esegue `./cpl2-asm -- -file.pcd` e il file `-file.pcd` esiste
- **THEN** `cpl2-asm` traduce il contenuto di `-file.pcd`, perche' dopo `--` gli argomenti
  sono percorsi

### Requirement: Codici di uscita della conversione invariati
Il codice di uscita che `cpl2-asm` restituisce quando la traduzione riesce o quando
l'input non e' p-code SHALL restare identico a quello di prima della change, sia in
modalita' file sia in modalita' standard input.

#### Scenario: Binario verso listing
- **WHEN** l'input contiene p-code binario (`#cpl2...`) e la traduzione riesce
- **THEN** il codice di uscita e' 2

#### Scenario: Listing verso binario
- **WHEN** l'input contiene una listing leggibile (`CPL2 PCODE VER:...`) e la
  traduzione riesce
- **THEN** il codice di uscita e' 1

#### Scenario: Input che non e' p-code
- **WHEN** la prima riga dell'input non e' ne' p-code binario ne' listing leggibile
- **THEN** il codice di uscita e' 0

### Requirement: Il messaggio di opzione sconosciuta di asm e' in inglese
Un'opzione sconosciuta passata ad `cpl2-asm` SHALL essere segnalata su stderr come
`unknown option: <opzione>`, lo stesso messaggio degli altri programmi del progetto.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `./cpl2-asm -b fib.pcd`
- **THEN** su stderr compare `unknown option: -b` e il codice di uscita e' 1
