## ADDED Requirements

### Requirement: Gli argomenti di un built-in sono obblighi

Una chiamata posizionale (`CALL n` senza i flag `N` e `S`) a un built-in riconosciuto (di `builtin`,
un metodo di un tipo base o contenitore su un ricevente di genere noto, una funzione di un modulo
nativo importato) SHALL dare, per ogni parametro passato, l'obbligo `argument <param> of <f>`:
l'argomento appartiene al tipo del parametro con le regole che l'interprete applica sempre ai
built-in (promozione int -> float compresa).

#### Scenario: nil in un parametro str!
- **WHEN** una `proc p(int! i, str s)` esegue `var int k := At(i, s)`
- **THEN** il rapporto contiene `argument source of At refuted` con controesempio `s = nil` e `argument find of At refuted`

#### Scenario: argomenti giusti
- **WHEN** una `proc r(str s)` esegue `if s <> nil` e dentro `? At(s, "casa")`, e si verifica con `--all`
- **THEN** l'obbligo `argument find of At` e' `proved`

### Requirement: Parametri mancanti e in piu' di un built-in

Un parametro `T!` senza default non passato SHALL dare l'obbligo `argument <param> of <f>` sul
valore `nil`, confutato. Una chiamata con piu' argomenti dei parametri SHALL dare l'obbligo
`arguments of <f>`, confutato (l'interprete: `too many parameters calling <f>`). Sono errori
certi: la verifica continua dopo.

#### Scenario: troppi argomenti
- **WHEN** si esegue `? At("a", "b", 1, 2)`
- **THEN** il rapporto contiene `arguments of At refuted`

#### Scenario: parametro mancante
- **WHEN** si esegue `? At("a")`
- **THEN** il rapporto contiene `argument source of At refuted`

### Requirement: Il risultato di un built-in ha il tipo dichiarato

Il risultato di una chiamata a un built-in riconosciuto SHALL essere un valore qualunque del tipo
del risultato dichiarato nella firma, non `nil` tranne per un risultato `any` e per `file.Open`; un
`proc` da' `nil`.

#### Scenario: risultato int
- **WHEN** una `proc q(str! s)` esegue `var int! k := At("a", s)` e si verifica con `--all`
- **THEN** il rapporto non contiene `type of k not proved` (l'obbligo vale per costruzione e non si elenca)

### Requirement: Le chiamate ai built-in puri non hanno effetti

Una chiamata a un built-in puro SHALL lasciare invariate le variabili di modulo e i valori passati
con `@`. Una chiamata a un built-in non puro (`typecheck`, le funzioni dei moduli `time` e `file`,
i metodi di `File`) SHALL avere gli effetti di una chiamata qualunque.

#### Scenario: variabile di modulo dopo un built-in puro
- **WHEN** il codice di modulo esegue `var int g := 1`, poi `var int k0 := At("a", "casa")`, poi `assert g = 1`, con una `proc` del modulo che assegna `g`
- **THEN** l'`assert` e' `proved`

### Requirement: La tabella dei built-in e' quella dell'interprete

Le firme dei built-in che `verify` conosce SHALL essere quelle che l'interprete stampa per gli
stessi built-in; ogni nome elencato da `Dict` di `builtin`, dei tipi con metodi e dei moduli nativi
SHALL essere nella tabella. Un test della suite di `verify` lo controlla.

#### Scenario: un built-in nuovo
- **WHEN** l'interprete ha un built-in che la tabella di `verify` non ha
- **THEN** `verify_test.sh` fallisce nominando il built-in
