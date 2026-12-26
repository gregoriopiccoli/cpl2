## MODIFIED Requirements

### Requirement: Una ridefinizione mantiene i post della base
Un metodo che ne ridefinisce un altro SHALL rispettare, oltre ai suoi, i `post` promessi dalle basi e dalle interfacce della sua classe. Si SHALL controllare a ogni uscita normale, dopo i suoi `post` e prima degli invarianti, quando si controllano i contratti, comunque il metodo sia chiamato. Un `post` falso SHALL fermare la chiamata sulla riga del `post` con `<m>.<D>.<metodo> does not keep the post of <m>.<C>.<metodo>`, seguito da `: <msg>` se il `post` ha un messaggio.

#### Scenario: una commissione
- **WHEN** `Conto.Preleva(int! amount)` ha `post saldo = old.saldo - amount` e `ConCommissione` lo ridefinisce togliendo `amount + 1`
- **THEN** `ConCommissione().Preleva(10)` fallisce con `m.ConCommissione.Preleva does not keep the post of m.Conto.Preleva`

#### Scenario: un'interfaccia
- **WHEN** `class C2(Fermo) <Crescente>` ha il metodo `g` dalla base `Fermo`, che non rispetta il `post` di `Crescente.g`
- **THEN** `C2().g(1)` fallisce, mentre `Fermo().g(1)` no
