# Proposal

## Why

Il letterale data accettato oggi e' solo `#YYYYMMDD`, senza `#` di chiusura. L'esempio di
riferimento `datetime.cpl` scrive invece le date come `#...#` e in quattro forme:
`#20261011#`, `#2026-10-11#`, `#2026/10/11#`, `#2026.10.11#`. Con lo scanner attuale tutte e
quattro falliscono (`costante data terminata male`), quindi il file che descrive la sintassi
voluta non compila. Le costanti date devono accettare quelle quattro forme, con il `#` finale
obbligatorio.

## What Changes

- **BREAKING**: il letterale data diventa `#...#`; il `#` di chiusura e' obbligatorio. La forma
  precedente `#20261011` non e' piu' valida e va aggiornata nei test e nella documentazione.
- Il contenuto del letterale accetta quattro forme, tutte a larghezza fissa:
  `YYYYMMDD`, `YYYY-MM-DD`, `YYYY/MM/DD`, `YYYY.MM.DD` (anno quattro cifre, mese e giorno due).
  I quattro esempi di `datetime.cpl` compilano tutti.
- All'interno di un letterale il separatore deve essere uniforme: le forme miste
  (`#2026-10/11#`) sono rifiutate dal compilatore.
- La validazione di calendario resta quella attuale (mese 1-12, giorno valido per il mese,
  bisestile gregoriano, anno `0000` ammesso); la diagnostica nomina il letterale come scritto,
  `#` compresi, e conta nel codice di uscita.
- Il p-code resta `DATE_CONST <YYYYMMDD>` con le otto cifre canoniche, senza separatori e senza
  `#`: le quattro forme producono lo stesso operando, `asm` e interprete non cambiano.
- `test/date.cpl` passa alla nuova sintassi (tutti i letterali con `#` finale) e si aggiunge una
  fixture dedicata alle quattro forme, con lo stesso output ISO.
- `AGENTS.md` documenta la nuova sintassi e il `#` finale obbligatorio.

Fuori perimetro: `datetime` e `clocktime` (le righe commentate di `datetime.cpl`), forme a
larghezza variabile (`#2026-1-1#`), separatori misti, `_` dentro le date, aritmetica,
conversioni e `case` con costanti data.

## Capabilities

### New Capabilities

<Nessuna: il comportamento resta nella capability `date-type` gia' esistente.>

### Modified Capabilities

- `date-type`: il requisito sul letterale data cambia da `#YYYYMMDD` a `#...#` con quattro forme
  e `#` finale obbligatorio; aggiunta dei casi di separatore misto e di `#` finale mancante.

## Impact

- `parser.c`: ramo `#` di `tokenize()` (raccolta fino al `#` di chiusura), validazione delle
  quattro forme e canonicalizzazione a otto cifre; diagnostica aggiornata.
- `cpl2.gram`: nessuna modifica se il token resta `TOK_DATE_CONST` con operando canonico; nessuna
  rigenerazione di `cpl2.c`/`cpl2.h`/`cpl2.out`.
- `interpreter.cpp` e `pcodes.h`/`pcodes.c`: nessuna modifica; `DATE_CONST` continua a ricevere
  otto cifre.
- `test/date.cpl` + `test/date.out`: letterali aggiornati alla nuova sintassi.
- Nuova fixture `test/date_forms.cpl` + `test/date_forms.out` per le quattro forme.
- `AGENTS.md`: paragrafo sulle date aggiornato con la nuova sintassi.
