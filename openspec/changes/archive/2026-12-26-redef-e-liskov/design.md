## Context

Discussione ed esempi: `liskov.cpl` e `c2.cpl`. Provato il 2026-12-26:
- in una copia dell'interprete che accetta la ridichiarazione con un tipo piu' stretto, `roommate := p` in un metodo di `Person` controlla gia' con il tipo dell'istanza (`Man`): ogni istanza usa i tipi del layout della sua classe;
- `class Animal not liskov` entra nella grammatica senza conflitti;
- con `x` di tipo `A!`, `x.p("ciao")` su `proc p(int a)` non da' nessuna riga in `verify`, nemmeno con `--all`;
- nei programmi di `test/` e `test/verifica/` 46 fra metodi ridefiniti e metodi di interfacce (escluso `Init`), e nessuno cambia la firma. Gli attributi delle interfacce e gli esempi dei manuali non sono stati misurati.

## Decisions

### `redef`

- **D1. Forma.** `redef <tipo> <nome>[, <nome>]...` nel corpo di una classe, senza valore e senza `const`, `local` o `default`. Contestuale come `state`: `passaToken` da' `TOK_REDEF` solo come prima parola di un'istruzione nel corpo di una classe. Li' oggi un nome e' sempre un errore di sintassi.
- **D2. P-code.** `<tipo> REDEF "<nome> <nome>"` (177), che toglie il tipo dalla pila e lo registra in `classObj::ristretti`. Il nome non e' un membro proprio: non entra nello scope della classe, non cambia le posizioni.
- **D3. Quando agisce.** In `expandBaseClasses`: la posizione ereditata nasce con il tipo ristretto. Letture, scritture e cache in linea non cambiano. Vale tutto quello che vale oggi per il tipo di un attributo: si controlla con `-c`, promozione e marcatura avvengono anche senza.
- **D4. Condizioni**, a `ENDCLASS` e anche senza `-c`: il nome e' un attributo ereditato (non un metodo, un enum, uno stato, un parametro di tipo); il tipo nuovo e' `sottotipo` di quello di ogni base che lo ha. Lo stesso tipo e' ammesso. L'attributo deve essere aperto (D11). Flag (`const`, `local`, stato) e origine restano quelli della base.
- **D5. Messaggi.**
  - `class m.Man: redef roomate: no base class has this attribute`
  - `class m.Man: redef RoomMate: it is not an attribute in base class m.Person`
  - `class m.B: redef x: str is not a subtype of int, its type in m.A`
  - del compilatore: `'redef' in a class without base classes`, `'redef' cannot be inside a with`, `name 'x' is already narrowed in this class`
- **D6. Due basi.** Lo stesso attributo (stessa origine) arrivato con due tipi diversi: `class m.C: attribute 'roommate' has different types in m.A and m.B: narrow it with redef`. Senza `redef` nelle basi i tipi sono sempre uguali, quindi nessun `.pcd` di oggi incontra la regola. Con il `redef` in `C` l'attributo deve essere aperto in tutte e due.
- **D7. Valore iniziale della base.** Nessuna regola: l'inizializzatore della base scrive nell'attributo ristretto e con `-c` puo' fallire, sulla sua riga. Chi prevede derivate lascia l'attributo a `nil`. `redef T x := e` si potra' aggiungere.
- **D8. Generici.** Il tipo puo' nominare i parametri della classe (`redef T valore`): si valuta a ogni istanziazione, come il tipo di un `var`.

### `not liskov`

- **D9. Forma.** `not liskov` dopo basi e `<I>`, prima di `native auto`. `liskov` e' contestuale: in quel punto `not` oggi e' un errore di sintassi. Un altro nome e' `after 'not' only 'liskov' is allowed, not 'x'`. La sola parola `liskov`, senza `not`, non e' ammessa: sarebbe una seconda grafia per la regola normale.
- **D10. P-code.** `LISKOV 1`, o `LISKOV 0` per una classe `not liskov` (178), prima dei membri di **ogni** classe. Una classe senza il pcode viene da un `.pcd` di prima: e' aperta, e non le si controlla niente nemmeno se la base e' stata ricompilata e non e' aperta. Per questo basta un pcode nuovo, senza cambiare `PCODE_VERSIONE` (come `FDIV`): `run()` non sa niente di versioni.
- **D11. Membro aperto o vincolato.** Un membro di `C` e' aperto se `C` e' `not liskov` (o di prima) e se e' aperto in ogni base e in ogni interfaccia di `C` che lo ha; altrimenti e' vincolato. Si calcola a `ENDCLASS` in un insieme di `classObj` (non un flag del layout: manderebbe ogni `STOREX` nel ramo lento). Conseguenze:
  - `Man(Person)`, con `Person not liskov`, restringe `roommate` e lo chiude per le sue derivate;
  - una classe `not liskov` sotto una normale apre solo i membri nuovi;
  - `verify` e l'interprete usano la stessa definizione.
- **D12. Con chi si confronta.** Ogni metodo **proprio** con quello dello stesso nome in ogni base diretta dove e' vincolato. La versione della base porta gia' i parametri aggiunti lungo la strada.
- **D13. Stessa firma.** Stesso genere (proc o func); per ogni parametro della base stessa posizione, stesso nome, stesso tipo (`sottotipo` nei due sensi), stesso modo (`@`, `...`, `*`), e un default se la base ne ha uno (il valore puo' cambiare). Risultato `sottotipo` di quello della base.
- **D14. Parametri aggiunti.** Dopo quelli della base; ognuno deve avere un default, essere variadico, oppure avere un tipo che accetta `nil`.
- **D15. Esclusi e metodi generici.** `Init` e i nomi nascosti sono esclusi. Di un metodo generico si confrontano genere, nomi, numero, modo e default dei parametri; i tipi dei parametri e del risultato no (un limite scritto nel manuale). I vincoli restano quelli di oggi: uguali o piu' larghi.
- **D16. Interfacce.** In `class C <I>` ogni metodo di `I` vincolato ha in `C` (proprio o ereditato) una firma che rispetta D13 e D14, e ogni attributo vincolato lo stesso tipo. Per D11 il membro resta vincolato in `C` anche se `C` e' `not liskov`, quindi le derivate di `C` non hanno bisogno di un controllo a parte.
- **D17. Messaggi.**
  - `class m.Boy: Mangia does not keep the signature of m.Man.Mangia: parameter c is m.Erba, not m.Cibo (allowed only if m.Man is 'not liskov')`
  - gli altri motivi: `it is a func, not a proc`, `parameter 1 is named y, not x`, `parameter b is missing`, `parameter c is by reference`, `parameter c needs a default value`, `the added parameter b needs a default value`, `the result is str, not a subtype of int`
  - `class m.Man: redef roommate: allowed only if m.Person is 'not liskov'`
  - `class m.C: attribute x is str, not int as in m.I (allowed only if m.I is 'not liskov')`
  - la classe da aprire e' la prima, risalendo, che vincola il membro: aprirla puo' non bastare se ce n'e' un'altra piu' in alto, e allora il messaggio seguente nomina quella.
- **D18. Le regole di oggi restano per tutte le classi**: `pure`, stati, vincoli dei generici, invarianti. `not liskov` non le toglie.
- **D19. Quando.** A `ENDCLASS`, sempre, anche senza `-c`. Nessun costo nelle chiamate.

### `verify`

- **D20. Le dichiarazioni.** `tabellaClasse` ripete D4-D6 e D10-D17 con gli stessi messaggi; un tipo che `verify` non modella rende l'obbligo `class C` `not proved`.
- **D21. La classe di un oggetto.** Per ogni classe chiesta una funzione SMT booleana `cls<n>(id)`, vera se l'oggetto e' di quella classe o di una derivata, con le implicazioni fra le classi chieste per lo stesso oggetto. `is C` e `case C` diventano condizioni su queste, cosi' dentro `case Lupo` contano solo `Lupo` e le sue derivate note. L'esito resta approssimato: mai `refuted` per questo.
- **D22. Chiamata su un ricevente non esatto**, metodo aperto. Si guardano il metodo della classe dichiarata e le ridefinizioni note, ognuna sulle classi che la usano. Se tutti accettano gli argomenti (numero, nomi, tipi) non esce nessuna riga; altrimenti
  `m:2: call of Animal.Mangia not proved` e `  reason: Mucca.Mangia takes Erba c, Lupo.Mangia takes Carne c`. Mai `refuted`: una derivata puo' anche allargare. Il silenzio non e' una dimostrazione, e il manuale lo dice.
- **D23. Chiamata su un ricevente non esatto**, metodo vincolato. Tutte le derivate, anche sconosciute, prendono quei parametri (tranne quelle di un `.pcd` di prima: un limite da scrivere nel manuale): gli obblighi `arguments of`, `type of p` sono quelli di una chiamata risolta, `proved` e `refuted` compresi. Il risultato e' un valore del tipo dichiarato nella base (o `nil` se lo ammette). Effetti e contratti restano sconosciuti.
- **D24. Il risultato, metodo aperto.** Se una ridefinizione nota ha un risultato non compatibile con quello della base, la riga di D22 lo dice (`B.f returns str`).
- **D25. Attributi ristretti.** Solo per gli attributi aperti: per gli altri nessuna derivata puo' restringere e resta tutto com'e'. Su un'istanza esatta il tipo e' quello della sua classe. Una scrittura su un ricevente non esatto, `this` compreso, deve andare bene anche per le classi note che lo restringono: altrimenti `type of roommate not proved` con `reason: Man.roommate is Man`. Senza questo `roommate := p` in `Person` resterebbe `proved`, e sarebbe falso. Nei metodi di `Man` una lettura da' un `Man` o `nil`.
- **D26. Altri moduli.** Contano le classi del modulo verificato e di quelli letti. Una derivata scritta in un modulo che importa quello verificato non si vede.

### Il resto

- **D27. `native auto`.** Il C++ scrive gli attributi semplici attraverso il sito: va provato che un `int` ristretto a `int!`, `float!` o a un tipo `with` sia controllato, anche dal metodo tradotto della base.
- **D28. Impronte.** `REDEF` e `LISKOV 0` entrano nell'impronta della classe (`hashClasse`) e nello schema del modulo tradotto. `LISKOV 1` no: le domande con esito `ok` e le librerie gia' costruite non devono cambiare impronta.
- **D29. `elaborate`.** `redef` e' un membro valido nel `code` di una classe; il suo scanner deve riconoscere l'intestazione con `not liskov`.

## Risks
- **Sorgenti che restringono**: si fermano alla dichiarazione, anche senza `-c`. Il messaggio dice quale classe aprire. `c2.cpl` va segnato dal suo autore (`Animal` e `Person`).
- **Una base di altri** non segnata non si puo' restringere: restano il parametro di tipo e il `pre` della base (`liskov.cpl` 7.1, 7.2).
- **Righe nuove in `verify`**: programmi che oggi danno `0 not proved` possono avere delle righe `call of`. E' lo scopo; `D22` le limita ai casi in cui una classe nota rifiuta.
- **Falsi `proved`**: D21 e D25 cambiano fatti usati ovunque. Servono programmi casuali con classi, contro l'interprete con `-c`, e la controprova su un `verify` guastato.
- **Inlining**: i campi nuovi di `classObj` in fondo, le funzioni nuove `noinline`; callgrind prima e dopo.
