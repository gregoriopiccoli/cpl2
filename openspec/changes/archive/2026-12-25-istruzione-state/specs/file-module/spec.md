## ADDED Requirements

### Requirement: Gli stati di un File

Un `File` SHALL avere gli stati `Opened`, `Closed`, `Readable` e `Writable`, che si leggono come `bool` (`f.Opened`), si usano in `state` e `switch state` e non si possono assegnare.

#### Scenario: file aperto in lettura
- **WHEN** `f` e' stato aperto con il modo `"r"`
- **THEN** `f.Opened` e `f.Readable` sono `true`, `f.Closed` e `f.Writable` sono `false`

#### Scenario: file chiuso
- **WHEN** il programma esegue `f.Close()`
- **THEN** `f.Closed` e' `true` e gli altri sono `false`

#### Scenario: MemFile appena creato
- **WHEN** il programma crea `file.MemFile()`
- **THEN** `Opened`, `Readable` e `Writable` sono `true`

### Requirement: Gli stati di un File come tipi

`file.File.Opened`, `Closed`, `Readable` e `Writable` SHALL essere tipi. `Readable` e `Writable` SHALL essere sottotipi di `Opened`, e ognuno sottotipo di `file.File`; lo stesso vale per
`file.MemFile`, i cui stati sono sottotipi di quelli di `file.File`.

#### Scenario: parametro
- **WHEN** una proc ha il parametro `file.File.Readable! f` e riceve un file chiuso, con `--typecheck`
- **THEN** la chiamata da' un errore di tipo

#### Scenario: is
- **WHEN** `f` e' aperto in scrittura
- **THEN** `(f is file.File.Opened)` e' `true` e `(f is file.File.Readable)` e' `false`
