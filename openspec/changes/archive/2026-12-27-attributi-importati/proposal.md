# verify: gli attributi delle classi importate

## Why
`var str s := "Ciao " + nome.text`, con `nome` un `tui.Field`, dava `operand not proved` e `type of s not proved: found any`: di una classe importata `verify` conosce i metodi e i contratti, ma non gli attributi. Con `tui` quasi ogni programma ne legge. Anche una classe del programma che deriva da una importata perdeva i suoi.

## What Changes
- Di un attributo di una classe di un modulo letto, o di una classe che ne deriva, `verify` conosce il **tipo dichiarato**. Leggerlo non e' piu' codice sconosciuto. Una scrittura ha l'obbligo `type of x`.
- Una stringa piu' un valore sconosciuto e' una stringa.
- Un tipo preso con `from q import C` vale come `q.C` nei parametri e negli attributi; un alias di un'unione di un altro modulo non si perde piu'.
- Corretto: leggere un attributo di tipo unione (`int|str`) dava un `refuted` falso, con il valore `false`.

## Capabilities

### New Capabilities
Nessuna.

### Modified Capabilities
- `contract-verifier`: gli attributi delle classi importate.

## Impact
`verify.cpp`. Compilatore, p-code e interprete non cambiano.
