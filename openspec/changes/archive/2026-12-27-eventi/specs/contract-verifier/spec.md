## ADDED Requirements

### Requirement: Un osservatore mantiene il suo evento

Per ogni osservatore `verify` SHALL dare l'obbligo `modifies of <Classe>.<evento>`: che non modifichi gli attributi e le variabili del modulo di chi emette che il `modifies` dell'evento non nomina,
comprese le funzioni che chiama. Deciso senza risolutore: `refuted` con il nome e la riga, `not proved` se non si sa. Cambiare se stesso o il proprio modulo
SHALL essere permesso.

#### Scenario: cambia l'osservato
- **WHEN** l'evento `cambiato` di `Termometro` ha `modifies nil` e l'osservatore esegue `t.gradi := 0`
- **THEN** l'obbligo e' `refuted` e nomina `gradi`

#### Scenario: cambia se stesso
- **WHEN** l'osservatore scrive solo `testo`, un attributo della sua classe
- **THEN** l'obbligo e' `proved`

### Requirement: Il pre di un evento per chi osserva

Nel corpo di un osservatore il `pre` dell'evento SHALL essere un'ipotesi, con i nomi di chi emette letti sull'oggetto osservato, e alla fine l'obbligo
`pre of <Classe>.<evento> at the end`. Un `pre` dell'osservatore SHALL dare `pre of <osservatore> when observing <Classe>.<evento>`, che non e' `proved` se non
segue da quello dell'evento.

#### Scenario: il valore nuovo
- **WHEN** l'evento e' `cambiato(int! nuovo) modifies nil nuovo = gradi >>` e `proc aggiorna(int! v) observer t.cambiato` inizia con `assert v = t.gradi`
- **THEN** l'`assert` e' `proved`

### Requirement: Gli obblighi di chi emette

A ogni emissione `verify` SHALL dare gli obblighi `pre of <Classe>.<evento>` e, se la classe ha invarianti, `invariant of <Classe>`. Se il codice non gira
sicuramente sulla stessa istanza SHALL dare anche `emission of <Classe>.<evento>`, `refuted` quando e' certo che non puo' emettere.

#### Scenario: un oggetto a meta'
- **WHEN** una classe con `invariant a = b` esegue `a := 1`, emette, e poi `b := 1`
- **THEN** `invariant of` quella classe non e' `proved` sulla riga dell'emissione, e ha un controesempio possibile

#### Scenario: emettere da fuori
- **WHEN** il programma esegue `t.cambiato(5)` fuori da `Termometro`
- **THEN** `emission of Termometro.cambiato` e' `refuted` con il messaggio dell'interprete

### Requirement: Che cosa resta dopo un'emissione

Dopo un'emissione SHALL restare noti gli attributi della classe che emette e le variabili del suo modulo che `modifies` non nomina. Tutto il resto, compresi i
parametri `@`, SHALL essere sconosciuto. Senza `modifies` SHALL esserlo tutto.

#### Scenario: l'attributo resta
- **WHEN** un metodo esegue `gradi := g`, `cambiato(g)`, `assert gradi = g`, e `cambiato` ha `modifies nil`
- **THEN** l'`assert` e' `proved`

#### Scenario: la risposta
- **WHEN** un metodo esegue `chiusura(@no)` con `no` a `false`, poi `assert not no`
- **THEN** l'`assert` non e' `proved`

### Requirement: Un osservatore che non mantiene l'evento

Se per un osservatore dei moduli letti il rispetto di `modifies` non e' `proved`, cio' che si dimostra grazie a quella clausola SHALL essere
`proved assuming observers`, nascosto senza `--all` e contato nel riepilogo come le altre ipotesi.

#### Scenario: un osservatore sbagliato
- **WHEN** un osservatore di `cambiato` scrive `t.gradi`, e chi emette ha `assert gradi = g` dopo l'emissione
- **THEN** l'`assert` e' `proved assuming observers`
