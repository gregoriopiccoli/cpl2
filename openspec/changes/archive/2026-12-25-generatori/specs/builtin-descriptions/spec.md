## MODIFIED Requirements

### Requirement: I metodi dei tipi del linguaggio
In un sorgente `builtin module` una classe SHALL potersi chiamare `str`, `array`, `dict`, `tuple`, `date`,
`datetime`, `clocktime` o `generator`, e descrivere i metodi di quel tipo. In ogni altro sorgente SHALL essere l'errore
`class '<nome>' is allowed only in a builtin module`.

#### Scenario: metodi di str
- **WHEN** un modulo descrittivo contiene `class str`, `func str Left(int! count) pure native`, `end`
- **THEN** la classe è accettata

#### Scenario: in un programma
- **WHEN** un sorgente senza intestazione contiene `class str` e `end`
- **THEN** la compilazione fallisce con `class 'str' is allowed only in a builtin module`
