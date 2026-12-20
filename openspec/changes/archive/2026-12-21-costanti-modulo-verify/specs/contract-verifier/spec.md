## MODIFIED Requirements

### Requirement: Le funzioni si verificano una alla volta
Ogni `func`, `proc` e metodo, e il codice di livello modulo, SHALL essere verificato da solo:
all'ingresso valgono i tipi dichiarati dei parametri e i `pre`; in uscita si dimostrano i `post`.
I parametri non `@` sono valori fissati; le variabili di modulo lette in una funzione hanno un
valore qualunque del loro tipo dichiarato, salvo le costanti con valore noto (requisito "Le
costanti del modulo nelle funzioni").

#### Scenario: post dimostrato
- **WHEN** si verifica `func int maxi(int! a, int! b)` con `post result >= a and result >= b` e il corpo `if a > b` `result := a` `else` `result := b` `end`
- **THEN** l'obbligo `post` è `proved`

#### Scenario: post confutato
- **WHEN** si verifica `func int f(int! a)` con `post result > a` e il corpo `result := a`
- **THEN** il rapporto contiene `f:<riga>: post refuted` e `  counterexample: a = <n>`

## ADDED Requirements

### Requirement: Le costanti del modulo nelle funzioni
Una costante del modulo (`const`, o `var ... const`) il cui valore alla dichiarazione è noto in
ogni unità — `nil`, un intero o un booleano letterale, una stringa con il suo testo, un valore non
nil di genere `float`, `date`, `datetime` o `clocktime` — SHALL essere letta in una func o proc con
quel valore, esatto. Una costante con un altro valore, o di un tipo `with`, SHALL restare un valore
qualunque del suo tipo dichiarato, come una variabile.

#### Scenario: una costante intera
- **WHEN** il modulo dichiara `const int zzz := 100` e si verifica `func int! g(int! i)` con il corpo `result := i + zzz`
- **THEN** l'obbligo `operand` della riga è `proved`, l'obbligo `overflow` è `refuted` con `  counterexample: i = <n>` e nessun controesempio nomina `zzz`

#### Scenario: una costante stringa vuota
- **WHEN** il modulo dichiara `const str s := ""` e una `proc p(str! t)` esegue `? At(s, t)`
- **THEN** il rapporto contiene `pre of At refuted`

#### Scenario: una costante calcolata
- **WHEN** il modulo dichiara `const int k := f()`, con `f` una func di risultato `int`, e una func esegue `result := k + 1`
- **THEN** l'obbligo `operand` è `not proved`, come per una variabile

#### Scenario: una costante letta per nome
- **WHEN** una func dichiarata prima di `const int zzz := 100` legge `zzz` e il modulo la chiama dopo la dichiarazione
- **THEN** la lettura vale `100` come nelle func dichiarate dopo

### Requirement: Le costanti del modulo non cambiano dopo una chiamata
Una costante del modulo letta con il suo valore noto SHALL mantenerlo dopo ogni chiamata, ciclo o
`try` della funzione in verifica, e SHALL NOT comparire fra gli ingressi di un controesempio.

#### Scenario: costante dopo una chiamata
- **WHEN** il modulo dichiara `const int k := 3` e una func esegue `q()` (una proc qualsiasi) e poi `assert k = 3`
- **THEN** l'`assert` è `proved`

### Requirement: Le costanti del modulo nei metodi
In un metodo una costante del modulo con valore noto SHALL valere quel valore quando la classe
blocca il nome (lo usa nudo, per cui nessuna classe della gerarchia può avere un membro con quel
nome); altrimenti SHALL restare un valore qualunque del suo tipo.

#### Scenario: costante in un metodo
- **WHEN** il modulo dichiara `const int lim := 10` e un metodo della classe `C` esegue `assert lim > 0`
- **THEN** l'`assert` è `proved`
