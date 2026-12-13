# Design

## Context

Motivazione e forma in proposal.md e in `stati.cpl` sezione 10. Lo stato attuale che conta qui:

- I contratti di una funzione si compilano con una **cornice** (`corniceApri`/`corniceChiudi` in
  `parser.c`): `corpoApri` (azione di `corpo_eol ::= EOL`) emette `PURE` e `STATE_PRE` e apre la
  cornice; `pre` emette condizione, eventuale messaggio e `PRE n`; `post` registra il suo
  intervallo (che comincia con una `LINE` della riga del post, `postApri`) e `contrattiChiudi` lo
  sposta in fondo; i salvataggi di `old` vanno all'inizio della cornice, prima dei `pre`.
- `begin` fa lo stesso con `beginApri` (azione di `begin_apri ::= BEGIN [STR_CONST] EOL`) e
  `beginChiudi`, che riscrive i post con i nomi nascosti delle var del blocco (`riscriviCoda`).
- Le chiamate sono marcate `P` quando `parserState::inContratto > 0` (`contrattoApri`/
  `contrattoChiudi`).
- `corpo_eol` e `begin_apri` si riducono sul primo token della riga dopo: il loro p-code viene prima
  della `LINE` della riga successiva.
- Lo scanner riconosce gli operatori di due caratteri `<=`, `>=`, `:=` (`parser.c`, vicino a
  `TOK_GE`); `>` seguito da `>` oggi dà due `TOK_GT`, e `a > > b` non è un'espressione valida.
- Lemon oggi non ha conflitti e il progetto non usa dichiarazioni di precedenza.

## Goals / Non-Goals

**Goals:**
- La freccia si traduce interamente nel compilatore riusando la macchina dei contratti: nessun
  ramo nuovo nell'interprete o in `verify`.
- P-code identico per ogni sorgente senza `>>` (tutte le fixture).
- Zero conflitti di lemon.

**Non-Goals:**
- `>>` come operatore delle espressioni; `->` come sinonimo di `implies`.
- Messaggi a runtime con formato nuovo: si usa il `PRE 2`/`POST 2` che esiste.
- Contratti delle funzioni astratte, ereditarietà dei contratti, regole sullo stato di arrivo.

## Decisions

### D1. Il token `>>`

`TOK_FRECCIA`, riconosciuto dallo scanner come operatore di due caratteri accanto a `>=`, con
`[TOK_FRECCIA]="'>>'"` in `testiToken`. Nessun sorgente valido cambia significato: due `>` di fila
non erano mai un'espressione valida, e i tipi non chiudono due `<` di fila (i tipi annidati usano
`[]`; vincoli `U<ord>` e conformità `<I>` non si annidano).
Alternative: `->` (riservato a `implies`), `~>` e `{A}{B}` (scomodi sulla tastiera italiana), `=>`
(è l'implicazione altrove), `from/to`, parole nuove: vedi `stati.cpl` sezione 10.

### D2. Grammatica: un nonterminale vuoto prima della freccia apre il corpo

`corpoApri` deve venire **prima** della freccia: emette `PURE`/`STATE_PRE` e apre la cornice, dentro
la quale il pre di `A` deve stare dopo `STATE_PRE` e il post di `B` deve essere registrato.

```
funcdecl ::= funcname procparlist impl modif_funz(L) observer firma_fine freccia EOL stm_list END.
procdecl ::= procname procparlist impl modif_funz(L) observer firma_fine freccia EOL stm_list END.
firma_fine ::= .                          {corpoApri}
freccia ::= .
freccia ::= freccia_pre FRECCIA.          // A >>
freccia ::= freccia_pre freccia_dopo expr.  {chiude il post}
freccia ::= freccia_dopo expr.            {chiude il post}   // >> B
freccia_pre ::= freccia_pre_apri expr.    {contrattoChiudi; messaggio; PRE 1|2}
freccia_pre_apri ::= .                    {contrattoApri; ricorda l'inizio di A}
freccia_dopo ::= FRECCIA.                 {contrattoApri; postApri sulla riga di >>}
```

Le riduzioni vuote si distinguono per lookahead: `firma_fine` su EOL, `>>` o inizio di espressione;
`freccia ::= .` su EOL; `freccia_pre_apri` su un inizio di espressione. Dopo `freccia_pre FRECCIA`
il lookahead EOL chiude `A >>`, un inizio di espressione riduce `freccia_dopo`. Il ramo `ABSTRACT`
resta senza freccia: `A >> B abstract` è un errore di sintassi.

`firma_fine` si riduce sul token dopo la firma invece che sul primo token della riga dopo, ma in
entrambi i casi dopo `ENDPARM`/`IMPLEMENTS` e prima della `LINE` della prima riga del corpo: il
p-code senza freccia resta identico (da verificare su tutte le fixture). `corpo_eol` sparisce.
Alternativa scartata: compilare `A` e `B` prima di `corpoApri` e spostarli con `emit_rotate`:
servirebbe un terzo tipo di intervallo, e un `old` in `B` registrerebbe il salvataggio prima che
la cornice esista.

### D3. Il `begin`: l'etichetta vince per precedenza

```
begin_apri ::= begin_testa freccia EOL.
begin_testa ::= BEGIN.                    {beginApri(NULL)}
begin_testa ::= BEGIN STR_CONST.          {beginApri(etichetta)}
```

Dopo `BEGIN`, con lookahead `STR_CONST`, lemon vede un conflitto shift/reduce: spostare l'etichetta
o ridurre `begin_testa ::= BEGIN` perché `A` comincia con una stringa. Si risolve con due
dichiarazioni di precedenza (`BEGIN` più bassa di `STR_CONST`): vince lo shift, quindi una stringa
dopo `begin` è sempre l'etichetta e `A` che comincia con una stringa va tra parentesi. Le
precedenze risolvono solo conflitti, e oggi non ce ne sono altri: le altre tabelle non cambiano.
Lemon deve chiudere con zero conflitti.
Alternativa scartata: vietare la freccia dopo un'etichetta, perché è meno regolare e non toglie il
conflitto (`begin "x" ...` resta ambiguo con `A = "x" ...`).

### D4. Il messaggio è il testo della condizione

`A` si compila come `pre A : "<testo di A>"` (`STR_CONST` + `PRE 2`), `B` come `post B : "<testo di
B>"`: il runtime stampa già `pre: <msg>`/`post: <msg>`. Il testo si prende da
`parserState::rigaTesto`: per `A` dal byte del primo token (posizione in `passaToken` quando si
riduce `freccia_pre_apri`, cioè con il primo token di `A` come lookahead) al byte di `>>`; per `B`
dal primo token dopo `>>` alla fine dell'ultimo token prima del fine riga. Per questo `passaToken`
ricorda la fine dell'ultimo token passato, dalla posizione dello scanner: un commento `--` in fondo
alla riga resta fuori. Gli spazi agli estremi si tolgono. Se l'inizio e la fine non sono sulla stessa
riga (parentesi aperta su più righe) si emette `PRE 1`/`POST 1` (`pre failed`/`post failed`).
L'operando di `STR_CONST` è il resto della riga del p-code, quindi le virgolette di una stringa
nella condizione passano così come sono.
Costo: un `STR_CONST` valutato a ogni controllo, anche quando la condizione è vera (come ogni `pre
c : msg`); nessun costo sulle chiamate senza contratti.
Alternative: `pre failed` muto (meno utile, la freccia esiste per la leggibilità); un formato
nuovo come `pre failed: n >= 0` (servirebbe un operando nuovo di `PRE`, cioè un cambio del formato
del p-code).

### D5. Le righe degli errori

Il pre di `A` sta dopo la `LINE` della riga della firma (l'ultima riga della firma se i parametri
vanno a capo): un errore cita quella riga. Il post di `B` comincia con la sua `LINE`
(`postApri`): `passaToken` ricorda riga e byte di `>>` e `freccia_dopo` li mette in
`contrRiga` prima di chiamare `postApri`. Spostato in fondo al corpo, l'errore cita ancora la riga
della freccia.

### D6. Ordine con i contratti del corpo

`A` e `B` sono i primi della cornice: `A` viene prima dei `pre` del corpo (che si emettono dopo, sulle
loro righe) e dopo i salvataggi di `old` e `STATE_PRE`; l'intervallo di `B` è il primo registrato,
quindi `corniceChiudi` lo sposta in fondo per primo e viene controllato prima dei `post` del corpo.
In un `begin` `beginChiudi` riscrive anche `B` con i nomi nascosti delle var del blocco.

## Risks / Trade-offs

- [Lemon: un inizio di espressione dopo i modificatori entra in conflitto con una regola che oggi
  non vedo] → rigenerare e leggere `cpl2.out`; se servisse, una precedenza mirata come in D3.
- [`firma_fine` sposta di poco il punto in cui si emettono `PURE`/`STATE_PRE`] → confronto del
  p-code di tutte le fixture prima/dopo (byte per byte).
- [Il testo del messaggio dipende dallo scanner: tab, commenti, caratteri UTF-8] → si copia il testo
  così com'è tra due byte della riga, togliendo solo gli spazi e i tab agli estremi; un test con un
  commento in fondo alla riga.
- [`A` ripete la condizione del `with`: valutazione doppia del predicato] → accettato: il predicato
  è puro, costa ~1.330 `Ir` per livello solo dove lo si scrive.
- [Una freccia in una sessione interattiva su più righe] → nessun caso nuovo: una riga di firma con
  parentesi aperta è già un pezzo incompleto (`--repl` exit 2).

## Migration Plan

Nessuna: sintassi nuova, p-code e interprete invariati, i `.pcd` esistenti girano come prima.
