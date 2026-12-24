# Design

## Context

La change elaborazione (D1) aveva escluso le classi: "la frase sarebbe troppo larga per una risposta controllabile. Si puo' aggiungere dopo". Il
rischio resta, e le decisioni D5 e D8 servono a contenerlo. Deciso con l'utente (2026-12-24): `=?` sulla classe, e non una domanda per ogni metodo
generato, perche' le frasi dei metodi le scriverebbe lo stesso assistente che poi le controlla.

Provato prima di scrivere (2026-12-24):

- `-?` nei metodi di una classe generica si svolge gia' oggi, un metodo alla volta;
- una legge con corpo su una classe **non generica** funziona gia' (`law C.x(...)`, istanza locale, `post`, `test C for each [...]`);
- la forma su una riga no, se `Init` non e' `pure`: `fvector is not pure`;
- su una classe **generica** la legge si compila, ma `test` risponde `test fvector: not a func, proc or class`.

## Goals / Non-Goals

**Goals:** farsi scrivere una classe intera, generica o no; controllare la frase dell'utente, non quelle dell'assistente.

**Non-Goals:**

- `=?` in testa a un modulo; `-?` al livello del modulo ("scrivimi una classe" senza la sua testata);
- `-?` accanto ad altri membri ("aggiungi i metodi per..."): vedi Open Questions;
- leggi di func generiche e di metodi; `test C[3](...)`;
- migliorare `verify` sulle classi generiche: i loro invarianti restano non verificati.

## Decisions

### D1. Dove sta `=?`

Prima istruzione del corpo della classe, dopo l'intera testata (basi, `<I>`, `native auto`); righe vuote e commenti ammessi prima. Una per classe.
Dentro un `with` di classe resta un errore. I metodi possono avere le loro domande, come oggi. Il messaggio di posizione nomina anche `class`.

In `testaCorpo` la fine della riga `class` accende `primaIstr` (non `testa`: `pre` e `post` non c'entrano). `domanda()` oggi chiede una cornice dei
contratti, che una classe non ha: per una classe registra la domanda senza cornice.

### D2. `-?` nel corpo di una classe

`classcmd ::= MINUS QUESTIONMARK STR_CONST`: nessun membro comincia con `-`, quindi niente conflitti (da confermare con lemon). Il compilatore lo
accetta solo come unica riga del corpo, altrimenti `'-?' must be the only statement of a class body`.

A runtime si comporta come in una func, dove si ferma chi la **chiama** e non chi la dichiara: `TODO` va fra gli inizializzatori degli attributi
(`campi.init`), quindi `C()` da' `program not implemented: ToDo <frase>` e il resto del programma gira. *Alternativa scartata:* `TODO` nel corpo
della classe, che fermerebbe ogni programma che la dichiara, anche senza usarla.

### D3. P-code

`QUESTION` subito dopo `INHERIT`/`IMPLEMENTS`, nel corpo della classe. Il pcode esiste gia' e non fa niente: nessun cambio di versione. I sorgenti
senza domande di classe danno lo stesso `.pcd`. Da controllare chi legge i corpi di classe: `leggiClassi` di `verify`, `pcodeGenericClass`,
`numeraCorpo` e `traduci.c` (che gia' salta `QUESTION`).

### D4. L'impronta di una classe

Dal `LINE` della testata fino a `ENDCLASS`. Conta la frase, la testata (basi, conformita', parametri e vincoli dei generici), gli attributi, gli stati, gli
invarianti e i metodi; poi, come per una func, le dichiarazioni del modulo nominate. Tre regole:

- un **metodo con una sua `=?`** conta con firma, contratti e frase, come una func chiamata: il suo corpo lo sorveglia la sua domanda;
- una **classe base dello stesso modulo** conta, e cosi' le sue basi: ereditarne un metodo cambiato cambia la classe. Se la base ha una sua `=?`
  conta con la frase, gli attributi, e le firme e i contratti dei metodi;
- `CLASSUSE` non conta: dipende da quali nomi dichiara il modulo, non dal codice.

`improntaDomande` oggi risale dal `QUESTION` fino a `FUNC`, `PROC` o `BEGIN`: deve fermarsi anche su `CLASS`/`GENERIC_CLASS`, altrimenti prenderebbe la
func che precede la classe.

### D5. Quando un esito e' accettato

| esito | per una func (oggi) | per una classe |
|---|---|---|
| `ok` | un `post` o un `test`, niente che fallisce | un **`test C for each` eseguito**, nessuna legge saltata, niente che fallisce |
| `ko` | una legge o un `test` che fallisce, o un `refuted` nel codice | lo stesso, nelle righe della classe |
| `ask` | un commento | lo stesso |

Per una func un `post` parla di ogni risultato. Per una classe un `post` su un metodo, o un invariante, lascia fuori gli altri metodi: basterebbe
`post true` su uno per approvare dieci. Un `test` di una classe esegue le leggi, che costruiscono istanze e le usano. Non e' una dimostrazione nemmeno
questo, e il manuale lo ripete.

Precisato scrivendo il codice: `test C()` costruisce soltanto, quindi non conta; una legge senza campioni adatti e' `skipped` e il test passa lo stesso,
quindi la risposta e' rifiutata. Trovato e corretto anche per le func: un `test f for each` senza leggi (`no laws`) contava come eseguito.

Conseguenza: se il programma usa `file` e manca `--run`, una classe non puo' avere `ok`.

### D6. Le voci della risposta

| voce | `=?` di classe | `-?` di classe |
|---|---|---|
| `head invariant <cond>` | sotto la domanda | sotto la domanda |
| `head pre`, `head post` | rifiutata | rifiutata |
| `at <riga> pre\|post` | nuova: la riga e' la testata di un metodo **della classe**; va in testa al suo corpo, dopo la sua `=?` | no |
| `at <riga> assert\|invariant` | come oggi, nei corpi dei metodi | no |
| `after law\|test` | sulla classe | sulla classe |
| `code` ... `end code` | rifiutata | i membri della classe |

Nel `code` di una classe i `pre` e i `post` stanno nei metodi. Restano vietati `assume`, `=?`, `-?`; in piu' `native`, `class`, `import`, `law` e `test`
(questi ultimi con `after`). `after law` oggi accetta una riga sola, ma una classe con un `Init` non `pure` ha bisogno della **forma con corpo**: la voce
diventa `law` senza condizione, con le righe del corpo chiuse da `end law`:

```
after law fvector.scrive(int! i, float! x)
  var fvector[3] a := fvector[3]()
  a[i] := x
  post a[i] = x
end law
after test fvector for each [0, 2, 1.5]
```

La forma con corpo vale anche per le func: non c'e' motivo di vietarla. `elaborate` scrive `end` al posto di `end law`, e controlla che il nome sia quello del
soggetto e che nel corpo non ci sia `assume`.

### D7. `test` su una classe generica

In `eseguiTest` il valore del soggetto puo' essere il `templateObj` di una classe: le leggi si cercano nel modulo che lo dichiara, e l'ultimo parametro
della legge riceve il template. Nel corpo `fvector[3]` lo istanzia, con la cache e i controlli di sempre. Vale solo per i template di classe: per una func generica il
messaggio resta quello di oggi. Le leggi delle classi `<I>` di un generico non si cercano: la conformita' si conosce solo sull'istanziazione.

Una legge prova solo le istanziazioni che scrive (`fvector[3]`, non ogni `dim`): va detto nel manuale e nella richiesta all'assistente.

*Alternativa:* nessuna modifica all'interprete, e una func di prova generata accanto alla classe. Funziona gia' oggi, ma lascia nel modulo un nome in piu',
e il `test` parlerebbe di quella func e non della classe.

### D8. Le richieste all'assistente

Per `-?`: la testata con basi e interfacce, il sorgente che usa la classe (dice quali operazioni servono), e l'invito a scrivere **solo** quello che la frase o
il sorgente chiedono. Per `=?`: la descrizione cieca riguarda l'intera classe (`--code` toglie anche le domande dei metodi), poi leggi che usino piu' metodi insieme.

Frase vaga ("vettore di float di dimensioni fisse": con la somma? con `Eq`?): `elaborate` da solo non puo' chiedere, e svolge il minimo; la skill invece
chiede all'utente prima di scrivere.

### D9. `analizza` in `elaborate.cpp`

La classe diventa una `Unita` di tipo `'c'` con testata e fine. Oggi le istruzioni nel corpo di una classe risultano del modulo, e il codice che cerca l'unita' di un
metodo (`padre`) o decide per il blocco `begin` va rivisto con questo in mente: e' il punto con piu' rischio di rompere i casi esistenti, coperti da
`elaborate_test.sh`.

## Risks / Trade-offs

- **Un `ok` su una classe promette piu' di quanto provi.** → `test` obbligatorio (D5); il rapporto dice quante leggi e quanti `test`; il manuale lo ripete.
- **Risposte lunghe, rifiutate piu' spesso.** → Gli stessi 3 tentativi; con `--answer` si corregge a mano. Da misurare con assistenti veri, solo con il consenso
  dell'utente.
- **L'impronta scade spesso:** ogni modifica a un metodo riapre la domanda della classe. → E' voluto; dare ai metodi le loro domande la rende piu' stabile.
- **`verify` dice poco sulle classi generiche.** → Fuori da questa change; le prove sono i `test`.

## Decisioni sulle domande aperte (2026-12-24, confermate dall'utente)

1. `-?` accanto a membri gia' scritti (gli attributi, per esempio) sarebbe comodo, ma la frase parlerebbe solo di una parte della classe mentre `=?` in testa
   parla di tutta. Confermato: non ora.
2. `ok` con il solo `test` eseguito (D5) e' piu' severo che per le func. Confermato: serve il `test`.
