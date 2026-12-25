## Context

Uno stato e' una proprieta' dell'**oggetto**, che puo' cambiare anche attraverso un altro nome (`g := f`, `g.Close()`). Per questo `state` e' un controllo in un punto, non un cambio del tipo
della variabile (il `redef` di `typedhole.cpl`, scartato). Oggi un tipo di stato si controlla all'assegnazione, e `switch type f` con `case File.Opened` funziona gia'.

Provato il 2026-12-25 sul compilatore: `state f...`, `state this...`, `state result...` a inizio istruzione e `switch state f` sono errori di sintassi; `state (f).x`, `state [f].Len` e
`switch state mod 2` sono validi, con `state` come nome.

## Decisions

### La parola `state`

- **D1. Contestuale.** `state` e' il comando solo come prima parola di un'istruzione, o subito dopo `switch`, quando la parola seguente **sulla stessa riga** e' un nome, `this`, `thismodule` o
  `result`. Altrimenti e' un nome qualunque. Due nomi di seguito in quelle posizioni oggi sono sempre un errore, quindi nessun programma che compila cambia significato. Lo scanner guarda
  avanti di una parola; `mod`, `div`, `and`, `or`, `is` sono parole riservate e non contano come nomi.
- **D2. Il limite.** Dopo `state` non si puo' cominciare con `(`, `[` o un letterale: `state (f).Opened` resta la chiamata di `state`. Un `\` subito dopo `state` non basta: il nome va sulla
  stessa riga.

### `state`

- **D3. Forma.** `state <oggetto>.<Stato>[, <oggetto>.<Stato>]...`. L'oggetto e' un `ref` qualsiasi (`this.log`, `files[0]`, `apri().x`); l'ultimo nome dopo il punto e' lo stato. Ammessa dove
  lo e' `assert`.
- **D4. Pcode.** `<oggetto> STATE "<Stato> <testo>"` (174), che toglie l'oggetto dalla pila. `<testo>` e' l'oggetto come e' scritto nel sorgente, per i messaggi; manca se sta su piu' righe
  (allora il messaggio dice `the value`).
- **D5. Quando fallisce.** Sempre attivo, anche senza `-c`, come `assert`:
  - `state: f is not in state m.File.Opened`
  - `state: f is nil`
  - `state: class m.File has no state Opend`
  - `state: f has no states: 5` (un valore che non e' un'istanza ne' un `File`)
- **D6. Purezza.** Le chiamate nell'oggetto hanno il flag `P`, come in un `assert`: controllare non deve cambiare niente.
- **D7. Attributi `bool`.** `state f.aperto` con `aperto` attributo e' `has no state`: per una condizione qualunque c'e' `assert`.

### `switch state`

- **D8. Forma.** Come `switch type`, ma ogni `case` elenca nomi di stato (uno solo, senza punti) o `nil`. `case Opened` compila in `CASE_STATE "<etichetta> Opened"` (175); `case nil` e' quello di
  `switch type`. I rami sono blocchi.
- **D9. Semantica.** Il selettore si valuta una volta. I `case` si provano in ordine e vince il primo vero: con stati annidati il piu' interno va scritto prima. Dopo il salto lo stato non si
  riguarda. Nessun `case` vero e nessun `else`: non succede niente, come negli altri `switch`.
- **D10. Errori.** Uno stato che la classe non ha e' `switch state: class m.File has no state Opend`, quando quel `case` viene provato. Un selettore senza stati e' `switch state: the value has
  no states: 5`. `nil` non sta in nessuno stato e non e' un errore: va al `case nil` o in `else`.

### Gli stati di `file.File`

- **D11. I nomi.** `Opened`; `Closed`; `Readable` (aperto in lettura) e `Writable` (aperto in scrittura), tutti e due dentro `Opened`. Un `MemFile` appena creato e' aperto, `Readable` e `Writable`.
- **D12. Il valore.** `f.Opened` e' un accessore built-in (`get_Opened`), quindi entra nelle tabelle, nelle descrizioni e nelle prove che ci sono gia'. E' in sola lettura.
- **D13. Il tipo.** `file.File.Opened` e' un tipo di genere `STATO` legato a `File`; `file.MemFile.Opened` a `MemFile`. `Readable <= Opened <= File`; `MemFile.X <= File.X`. Vale per `-c`, `is`,
  `switch type`, `catch` e i vincoli.
- **D14. `file.Open` non cambia**: ritorna un `File` o `nil`. I messaggi dei metodi (`Read: the file is not open for reading`) restano quelli.

### Lo stato del risultato

- **D15. Runtime.** Regola (proposta dal proprietario del progetto, 2026-12-25): con `-c` il tipo di `result` si verifica **alla fine della func**, qualunque sia il tipo. Oggi
  li' si guarda solo se e' `nil`, quindi `result := f` seguito da `f.Close()` restituisce un oggetto chiuso da una func che dichiara `File.Opened!`; lo stesso succede con un tipo `with` su
  un oggetto (`type C! with this.n > 0 positivo`, provato). `controllaFineFunc` toglie la condizione su `nil`: `result: value <...> is not compatible with type ...`, sulla riga dell'`end`.
  Il controllo a `result := ...` resta: segnala la riga giusta e fa la promozione `int` -> `float`. Dove il valore non puo' essere cambiato (tipi base, contenitori marcati) si puo'
  saltare il secondo controllo, perche' l'esito e' lo stesso. Un predicato `with` gira quindi due volte.
- **D16. verify, nella func.** L'obbligo `type of result` c'e' anche alla fine del corpo quando il valore puo' essere cambiato dopo l'assegnazione: stati e tipi `with` su un oggetto. Per gli
  altri tipi basta quello all'assegnazione.
- **D17. verify, da chi chiama.** Dopo una chiamata risolta il risultato e' `nil` (se il tipo lo ammette) o nello stato dichiarato. L'ipotesi si applica **prima** degli effetti dei `Done`
  automatici, che potrebbero gia' averlo cambiato. Senza D15 e D16 questa ipotesi darebbe dei `proved` falsi.

### verify

- **D18. `state`.** Obbligo `state f.Opened`, poi ipotesi, come un `assert`: `refuted` con un controesempio quando certo. Uno stato che la classe esatta non ha e' `refuted` con `error:`.
- **D19. `switch state`.** In ogni ramo si sa lo stato, come in `switch type`. Se la classe del selettore e' nota e c'e' un percorso su cui nessun `case` e' vero, manca `else` e il
  selettore non e' `nil`, l'obbligo `switch state covers every state` e' `not proved`, mai `refuted`: a runtime non e' un errore.
- **D20. I `File`.** Il modo di un file (chiuso, lettura, scrittura, tutti e due) e' una funzione SMT `modo(id, versione)`, come `fin` per i generatori. `Open` con un modo letterale, `Close` e il
  costruttore lo fissano; ogni codice sconosciuto lo dimentica. `file.Open("x", "r")` da' `nil` oppure un file aperto in lettura.
- **D21. Obblighi sui metodi.** `pre of File.Read` (e degli altri metodi che leggono o scrivono): il file e' aperto nel modo giusto; `pre of File.Open`: e' chiuso. Che il file esista su disco non
  si controlla. Un `File` ricevuto come parametro senza stato da' `not proved`: si dichiara `file.File.Readable! f`, oppure si scrive `state f.Readable`.

### Traduzione e `elaborate`

- **D22.** In `native auto` `STATE` e `CASE_STATE` sono passi dell'interprete (`misto.c`), con la loro riga in `effettoP`. L'impronta di `=?` comprende nome dello stato e testo, non le etichette.

## Risks

- **Falsi `proved` sui `File`.** Ogni via che cambia il modo senza passare da `Open` e `Close` deve far dimenticare. Si prova con programmi casuali confrontati con l'interprete, e guastando apposta
  `verify` per vedere che la prova se ne accorga (con `done_casuali.py` la prima versione non trovava niente).
- **Righe nuove in `verify`.** I programmi che usano `File` avranno obblighi `pre of File...` che prima non c'erano, alcuni `not proved`.
- **Costo.** `ENDFUNC` cambia solo con `-c`; `fib` e un ciclo di metodi si misurano prima e dopo.

## Non compreso

`redef`, transizioni dichiarate, stati di altri tipi nativi (generatori), sottostati dichiarati da una derivata, lo stato del risultato di una func di un altro modulo in `verify`.
