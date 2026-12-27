---
name: cpl2-elaborate
description: Svolge i segni -? "..." (codice da scrivere) ed esamina i =? "..." (il codice fa quello che dice la frase?) nei sorgenti cpl2 (.cpl), consegnando ogni risposta al comando elaborate, che la controlla e la scrive. Da usare quando l'utente chiede di svolgere, elaborare o controllare i -? o i =? di un sorgente cpl2, o di verificare se una func fa quello che dice la sua domanda. Anche per dedurre il tipo delle variabili dichiarate con ? (var ? x := ...) o riempire le liste reads ? e modifies ? di una funzione.
---

# Svolgere i `-?` ed esaminare i `=?` di un sorgente cpl2

Tu decidi la risposta; **`elaborate` la controlla e la scrive nel sorgente**. Un `ok` vale solo per le prove che ha accanto, e quelle prove devono
averle rieseguite gli strumenti, non tu.

## Divieti

- **Non scrivere mai a mano** nel sorgente un esito (`ok`, `ko`, `ask`) o un'impronta (`#3f2a91c0`), né contratti, leggi e test della risposta:
  passa sempre da `cpl2-elaborate --answer`.
- Esaminando un `=?`, **non cambiare le istruzioni**. Se il codice è sbagliato l'esito è `ko`; la correzione proponila all'utente a parole e
  applicala solo se la chiede.
- Mai `assume`.
- Mai `--run` se l'utente non l'ha chiesto o approvato: esegue un programma che può leggere e scrivere file.
- Non esaminare nella stessa richiesta un `=?` nato da un `-?` che hai appena svolto: chi scrive il codice non lo approva. Lascialo aperto e
  dillo.
- Niente commit.

## Prima di cominciare

`cpl2-elaborate`, `cpl2-comp`, `cpl2-verify` e `cpl2` stanno nella stessa cartella, di solito la radice del repository di cpl2. Se non ci sono, `make`; se il
progetto è un altro, chiedi all'utente dove sono. Sotto, `$CPL2` è quella cartella.

Leggi, se non le conosci già:

- `$CPL2/docs/elaborazione in cpl2.md`, sezione 5: le voci della risposta e quale prova scegliere;
- `$CPL2/docs/cpl2 per LLM.md`: la sintassi (per un solo `=?` di solito bastano le sezioni 1, 5 e 11). cpl2 non è come i linguaggi che conosci (niente `return` né `break`): non andare a memoria.

Se il sorgente non è in un repository git, o ha modifiche non salvate in una commit, fanne una copia in una cartella temporanea: alla fine si
confronta con quella.

Poi l'elenco dei segni:

```sh
$CPL2/cpl2-elaborate --list prog.cpl
```

Lavora su quelli che l'utente ha indicato; altrimenti sui `-?`, sui `=?` `open` e sugli `outdated`. **Dall'ultimo al primo**: una risposta aggiunge
righe e sposta i segni che vengono dopo. Se hai dubbi sulle righe, rilancia `--list`.

## I tipi `?`

`var ? x := 1` chiede il tipo di `x`. Lo deduce il comando, senza una tua risposta:

```sh
$CPL2/cpl2-elaborate --types prog.cpl
```

Non sostituire i `?` a mano. Quelli rimasti (`left: ...`) riferiscili con il loro motivo; se l'utente vuole, proponi tu un tipo o `any`. Se ci sono anche
dei segni, fai prima i tipi: cambiano l'impronta delle domande. Riporta le righe `type of x not proved`: sono assegnazioni che ora si controllano solo
eseguendo con `-c`.

## Le liste `reads ?` e `modifies ?`

Anche queste le riempie il comando da solo, con le variabili del modulo e, nei metodi, gli attributi (`this.x`) che la funzione legge e modifica:

```sh
$CPL2/cpl2-elaborate --effects prog.cpl
```

Per quelle rimaste (`left: line 12: ...`) riferisci il motivo. Se l'utente vuole, proponi tu la lista leggendo il codice, ma digli che `verify` la darà
`not proved`.

## Un `=?`

1. **Che cosa fa il codice, senza sapere che cosa dovrebbe fare.**

   ```sh
   $CPL2/cpl2-elaborate --line 12 --code prog.cpl
   ```

   stampa il codice senza la frase e senza commenti. Dallo a un agente separato, con **solo** quel testo e questa richiesta: "di' che cosa fa davvero
   questo codice cpl2, compresi i casi insoliti (nil, zero, negativi, contenitori vuoti); non indovinare lo scopo e non cercare altri
   file". Se non puoi usare agenti, scrivi tu la descrizione prima di confrontarla: è un controllo più debole,
   perché la frase l'hai già letta in `--list`. Dillo nel resoconto.
2. **Confronta** la descrizione con la frase. Cerca il caso che la smentisce, non quello che la conferma.
3. **Se la frase si può leggere in due modi** che danno esiti diversi (l'array vuoto? gli elementi uguali?), chiedi all'utente quale intende.
   Se non c'è nessuno a cui chiedere, lascia il segno aperto e riporta la domanda alla fine. `verdict ask`, con la domanda in un
   `comment`, solo se l'utente vuole che resti scritta nel sorgente.
4. Se vuoi fare delle prove, in una cartella temporanea, su una copia.
5. **Scrivi la risposta** in un file temporaneo, una voce per riga e nient'altro:

   ```
   verdict ko
   comment con soli valori negativi restituisce 0
   after test trovaMax([-3, -1]) = -1
   ```

   Poche prove, perché restano nel sorgente: una o due leggi, un `for each` con al massimo 8 campioni, al massimo 3 `test` singoli. Una legge conta
   solo se un `test` la esegue, e la func dev'essere `pure`. Metodi e `begin` non hanno leggi né test: usa `head` e `at`.
   Per una **classe** vedi sotto.
   Nel `comment` di' solo quello che le prove eseguono davvero: "provato su 8 anni", non "giusto per tutti gli anni".
6. **Consegnala**:

   ```sh
   $CPL2/cpl2-elaborate --line 12 --answer risposta.txt prog.cpl
   ```

   Se è `rejected`, il messaggio dice perché. Prima di correggere la risposta chiediti se il rifiuto ti sta dicendo che **l'esito** è sbagliato: un
   `ok` smentito da un test di solito è un `ko`. Non togliere una prova solo perché fallisce. Dopo 3 rifiuti fermati e riferisci.

### Il `=?` di una classe

La domanda riguarda tutta la classe, e per `ok` serve almeno una legge eseguita da un `test C for each [...]`. Le leggi hanno il corpo:

```
verdict ok
comment provato con dimensione 3
head invariant v.Len <= dim
at 9 post result = v[i]
after law fvector.scrive(int! i, float! x)
  var fvector[3] a := fvector[3]()
  a[i] := x
  post a[i] = x
end law
after test fvector for each [0, 2, 1.5]
```

`head` accetta solo `invariant`; `at` con `pre` o `post` vuole la riga della testata di un metodo. In un `post` si chiamano solo metodi `pure`: il
risultato degli altri mettilo prima in una variabile. Ogni parametro delle leggi vuole un campione del suo tipo, o la legge viene saltata e la risposta
rifiutata. Al massimo tre leggi. Una classe generica è provata solo con gli argomenti che le leggi scrivono: dillo nel `comment` e nel resoconto.

Se anche i metodi hanno domande, esamina prima quelle.

Se dopo un esito accettato vuoi cambiare il testo di un commento, puoi farlo a mano: i commenti non contano per l'impronta. Per cambiare
l'esito o le prove rilancia `--answer`: quelle già nel sorgente non vengono ripetute, ma quelle superate vanno tolte a mano, e solo se le hai
aggiunte tu.

Il rapporto può elencare degli `overflow refuted` accanto all'esito: dicono che con numeri enormi il calcolo si ferma con un errore. Riferiscili,
ma da soli non bastano per un `ko`, a meno che la frase parli di quei casi.

Se l'esecuzione è rifiutata perché il programma usa `file`, chiedi all'utente prima di aggiungere `--run`.

## Un `-?`

1. Leggi la frase, il corpo in cui sta e chi lo chiama. Se la richiesta è ambigua, chiedi.
2. Scrivi la risposta: il codice, i contratti in `head` e, per una func o proc del modulo, uno o due `after test`.

   ```
   code
   result := settimane * 7
   end code
   head post result = settimane * 7
   after test giorni(2) = 14
   ```

   Il codice prende solo il posto del segno: niente testata, niente `end` del corpo. Se il `-?` è in mezzo ad altre istruzioni finisce in un `begin`:
   le variabili dichiarate lì dentro dopo non si vedono, quindi assegna quelle dichiarate prima.
3. Consegnala con `--answer`, come sopra. La frase diventa un `=?` aperto: resta così.

### Il corpo di una classe

`-?` può essere tutto il corpo di una classe. **Prima di scrivere, decidi quali operazioni servono**: quelle che la frase nomina, quelle che chiedono le
basi e le interfacce della testata, quelle che il resto del sorgente usa. Se non bastano a dirlo («vettore di float di dimensioni fisse», e nessuno lo
usa ancora), chiedi all'utente quali vuole: non inventare l'interfaccia.

Il `code` contiene solo i membri (attributi, metodi, invarianti, enum, stati), con `pre` e `post` nei metodi: niente testata, `end` finale, `native`,
leggi o test.

Un `-?` dentro un'espressione (`x := -? "..."`) `elaborate` non lo svolge: dillo, e proponi all'utente di riscriverlo come istruzione.

## Alla fine

Riferisci in breve, per ogni segno: l'esito; per un `ko` il caso che smentisce, la correzione che proponi, e che il `test` aggiunto
fallirà con `--laws` finché il codice non è corretto; i `pre` aggiunti
(`new condition for the callers`), perché cambiano che cosa può passare chi chiama; i segni rimasti aperti e perché. Di un `ok` di' su che cosa si
regge: non è una dimostrazione. Ricorda che `git diff`, o il confronto con la copia,
mostra tutto quello che è stato aggiunto.
