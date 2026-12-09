## MODIFIED Requirements

### Requirement: pre e post solo in testa al corpo
Il compilatore SHALL accettare `pre <cond> [: <msg>]` e `post <cond> [: <msg>]` solo come prime
istruzioni del corpo di una func, proc o metodo, o di un blocco `begin`, in qualsiasi ordine tra loro e
separati eventualmente da righe vuote o di commento. Un `pre` o un `post` dopo un'altra istruzione o
fuori da un corpo o da un `begin` SHALL essere un errore di compilazione posizionato e contato nel
codice di uscita: `'pre' must be at the start of a func, proc, method or begin block` (e lo stesso con
`'post'`).

#### Scenario: testa del corpo
- **WHEN** si compila `proc p(int i)` con corpo `pre i>=0`, `post i>=0`, `? i`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: pre a metà corpo
- **WHEN** si compila `proc p(int i)` con corpo `? i` seguito da `pre i>=0`
- **THEN** il compilatore segnala `'pre' must be at the start of a func, proc, method or begin block` sulla riga del `pre` ed esce con codice diverso da 0

#### Scenario: post a livello di modulo
- **WHEN** si compila un modulo che contiene `post x>0` fuori da ogni corpo e da ogni `begin`
- **THEN** il compilatore segnala `'post' must be at the start of a func, proc, method or begin block`

#### Scenario: testa di un begin
- **WHEN** si compila un modulo con `begin`, `pre x>0`, `post x>0`, `? x`, `end`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: pre a metà di un begin
- **WHEN** si compila un `begin` con `? x` seguito da `pre x>0`
- **THEN** il compilatore segnala `'pre' must be at the start of a func, proc, method or begin block` sulla riga del `pre`
