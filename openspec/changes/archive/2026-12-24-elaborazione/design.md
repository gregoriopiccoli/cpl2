# Design

## Context

`-? "..."` e' oggi un'espressione che compila in `TODO`: se eseguita e' un errore. `typedhole.cpl` (4) propone di trasformarla, una volta
svolta, nel commento `--? "..." d=.. c=.. k=..`. Deciso ora: diventa `=?`, cosi' la richiesta resta un controllo.

Deciso con l'utente: il segno `=?`; `-?` svolto diventa `=?`; la risposta sta nel sorgente; il `test` che smentisce resta e fallisce.

## Decisioni

### D1. Dove sta =?

Prima istruzione di un corpo o di un `begin`, **prima** di `pre` e `post` (righe vuote e commenti ammessi). Una sola per corpo. Altrove:
`'=?' must be the first statement of a func, proc, method or begin block`. Con un corpo separato sta nel corpo (`... func f`), dove
c'e' il codice.

Non in testa a una classe o a un modulo: la frase sarebbe troppo larga per una risposta controllabile. Si puo' aggiungere dopo.

`=?` e' un token solo. Oggi a inizio istruzione e' un errore di sintassi; da provare che nessun sorgente valido contenga `=` e `?`
attaccati (`?` e' anche il tipo `any`).

### D2. L'esito

`=? "frase" [<esito> #<8 cifre esadecimali>]`, con esito `ok`, `ko`, `ask`. Le tre parole non diventano riservate: si controllano per nome,
come `auto` in `native auto`. `#` apre anche le date (`#2026-12-24#`): lo scanner legge un'impronta solo in un'istruzione che comincia
con `=?`.

| esito | significa | richiede |
|---|---|---|
| nessuno | aperta | |
| `ok` | nessun errore trovato | almeno un `post` o un test sul codice (una legge conta se un `test` la esegue), e nessuno che fallisce |
| `ko` | smentita | almeno un test o una legge che fallisce, o un `refuted` di `verify` nel codice della domanda |
| `ask` | la frase non basta | un commento con la domanda |

`ok` **non e' una dimostrazione**. Quanto e' solido lo dice il rapporto di `elaborate`: quanti `post` dimostrati da `verify`, quanti
test passati.

### D3. L'impronta

La calcola il compilatore, sul p-code, con la tecnica di `native auto` (`hashFunz`): non contano righe, commenti, spazi, nomi delle
etichette. Comprende la frase, il corpo con i suoi contratti, le costanti usate e le func e proc dello stesso modulo che il corpo nomina:

- una funzione chiamata che ha un suo `=?` conta con firma, contratti e frase: il suo codice lo sorveglia la sua domanda;
- le altre contano con tutto il corpo, e cosi' via per quelle che chiamano.

Non comprende leggi e test (aggiungerne uno a mano non deve far scadere niente), i metodi chiamati con il punto (il compilatore non
conosce la classe) e gli altri moduli (compila un file alla volta). Il manuale lo dice.

### D4. Il pcode

`QUESTION "<esito|open> <impronta scritta|-> <impronta calcolata> <frase>"`, all'inizio del corpo. Nessun effetto a runtime. Il compilatore
non confronta e non avvisa: compilare un `=?` scaduto non e' un errore. Confrontano `verify` ed `elaborate`, leggendo il `.pcd`.

### D5. verify

Una riga per ogni domanda non `ok`: `m:2: question "restituisce il massimo di a" open` (`outdated`, `ko`, `ask`); con `--all` anche `ok`.
Se il modulo ha domande, prima del riepilogo: `verify: questions: 1 open, 0 outdated, 0 ko, 0 ask, 2 ok`. **Non cambiano il codice
d'uscita ne' i conti**: una risposta di un assistente non e' una prova.

### D6. elaborate e l'assistente

```
./elaborate prog.cpl                 tutti i -?, i =? aperti e quelli scaduti
./elaborate --line 12 prog.cpl       solo quello della riga 12, qualunque esito abbia
./elaborate --list prog.cpl          li elenca; non chiama l'assistente e non scrive
./elaborate --dry-run prog.cpl       stampa il sorgente che scriverebbe
./elaborate --assistant "<comando>"  altrimenti la variabile CPL2_ASSISTANT
```

**Non c'e' un assistente predefinito**: il comando riceve il sorgente e puo' mandarlo a un servizio esterno, quindi lo sceglie l'utente.
Riceve la richiesta su stdin e risponde su stdout. **Non scrive file**: risponde con pezzi che `elaborate` mette al loro posto. Cosi'
"`=?` non cambia il codice" e' garantito dal programma, non dalla buona volonta' dell'assistente.

La risposta e' testo, una voce per riga (`code` fino a `end code`):

| voce | posto | per |
|---|---|---|
| `verdict ok\|ko\|ask` | riga di `=?` | `=?` |
| `comment <testo>` | sotto `=?` | tutti |
| `head <pre o post>` | sotto `=?`, dopo i commenti | tutti |
| `at <riga> <assert o invariant>` | prima di quella riga; `invariant` in testa al ciclo | `=?` (il codice di un `-?` li contiene gia') |
| `after <law o test>` | dopo l'`end` della func o proc del modulo | tutti |
| `code` ... `end code` | al posto di `-?` | `-?` |

Leggi e test esistono solo per func, proc e classi del modulo: per un metodo o un `begin` si usano `head` e `at`.

### D7. Due domande per =?

Prima richiesta: il codice **senza** la frase e senza commenti, "che cosa fa?". Seconda: la frase, il codice e la descrizione appena avuta.
Un assistente che legge subito la frase tende a confermarla.

### D8. Come si svolge -?

Solo quando e' un'istruzione. Dentro un'espressione (`x := -? "..."`) si segnala e si lascia.

- Unica istruzione del corpo, a parte `pre` e `post`: il codice va nel corpo e `=?` in testa, prima dei contratti.
- Altrimenti: `begin`, `=? "frase"`, il codice, `end`. Le variabili dichiarate nel blocco non si vedono dopo: quelle che servono vanno
  dichiarate prima del `-?`, e la richiesta lo dice all'assistente.

Il `=?` resta **aperto**: lo esamina il lancio successivo, anche con un altro assistente. Chi scrive il codice non lo approva nello
stesso passo.

### D9. I controlli prima di scrivere

Su una copia temporanea: il sorgente si compila; ogni voce contiene un'istruzione sola e del tipo ammesso; **nessun `assume`** aggiunto,
nemmeno nel codice di un `-?`; `verify`; test e leggi. L'esito deve rispettare la tabella di D2. Se qualcosa non torna, gli errori tornano
all'assistente, al massimo 3 tentativi; poi quel segno resta com'era e il rapporto dice perche'.

Il file si scrive una volta sola alla fine, con un `rename`, e solo se nel frattempo non e' cambiato.

### D10. Eseguire codice che nessuno ha letto

I test eseguono il programma, codice appena scritto dall'assistente compreso. Un programma cpl2 agisce fuori da se' solo con il modulo
`file` e con le librerie native. Quindi:

- si esegue sempre con `--no-native` e con un limite di 10 secondi;
- se il programma, o un modulo che importa, usa `file`, **non si esegue** senza `--run`: senza esecuzione un `ok` o un `ko` che si regge
  solo sui test non si scrive, e il rapporto lo dice.

## Rischi

- **Leggi deboli**: `ok` con prove che non distinguono il codice giusto da quello sbagliato. Provare le leggi su versioni alterate del
  codice (`typedhole.cpl` 4.5) e' il passo successivo naturale, non in questa change.
- **`pre` aggiunti**: cambiano il comportamento per chi chiama con valori prima accettati. Il rapporto li elenca a parte.
- **Contratti a runtime**: i `post` costano a ogni chiamata; le istruzioni per l'assistente chiedono una legge quando il controllo
  scorre un contenitore.
- **Windows**: `elaborate` usa la libreria standard come `jit.cpp`, ma il limite di tempo dipende dal sistema; da provare a parte.

## Da confermare

- Il limite di 3 tentativi e quello di 10 secondi sono scelte mie, facili da cambiare.
