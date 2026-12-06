## Context

Vedi proposal.md - Why. Stato attuale:

- `diag(fmt, ...)` in `parser.c` scrive su stderr con il prefisso `<sorgente>: ` se `srcFile` e'
  noto. Tutte le diagnostiche del compilatore passano da li', compresa l'azione `%syntax_error` di
  `cpl2.gram`, che conosce solo `sState->lineNo`.
- `parse()` legge una riga per volta (`fgets`, massimo 2000 byte), la passa allo scanner
  (`scannerStatus`: riga, indice `i`, contatore `nPar`) e manda al parser ogni token e poi `EOL`,
  ma solo se `nPar==0`.
- `parser.c` e' l'unica unita' di traduzione del compilatore e include `cpl2.c`: le tabelle e le
  funzioni statiche di lemon (`yy_find_shift_action`, `yy_find_reduce_action`, `yyRuleInfoLhs`,
  `yyRuleInfoNRhs`, `YY_MIN_REDUCE`, ...) sono visibili al codice scritto dopo l'`#include`.
- Quando lemon chiama `%syntax_error` ha gia' eseguito le riduzioni che il token rifiutato ha
  provocato, comprese quelle **di default** (azione di uno stato quando il token non e' in tabella):
  lo stato in cima alla pila puo' essere piu' avanti di quello in cui il token andava giudicato.
- Senza simbolo `error` nella grammatica, lemon scarta il token sbagliato e non segnala altri errori
  finche' non ha spostato tre token.
- I tre messaggi di errore sulle opzioni sono scritti quattro volte (`parser.c`, `interpreter.cpp`,
  `asm.c` solo il primo, `runtest.c`), uguali e in italiano.

## Goals / Non-Goals

**Goals:**
- Un errore di sintassi dice dove (riga, colonna, riga del sorgente con il segno), cosa ha trovato e
  cosa si aspettava, piu' le note sulle strutture aperte e un suggerimento quando lo sbaglio e' noto.
- Nessuna dipendenza nuova da una versione di lemon: senza le funzioni interne attese il messaggio
  perde solo gli attesi.
- Il p-code dei sorgenti corretti resta byte per byte quello di oggi.

**Non-Goals:**
- Il recupero dopo un errore (simbolo `error`, risincronizzazione sulla riga) e la finestra di tre
  token di lemon: change successiva.
- Confrontare automaticamente lo stderr del compilatore in `runtest` (una forma `.err` dei test):
  le diagnostiche si verificano a mano con i comandi dei task.
- I messaggi dell'interprete diversi da quelli sulle opzioni, le istruzioni d'uso.

## Decisions

**D1. Una sola funzione per le diagnostiche con posizione.** `diagPos(riga, colonna, fmt, ...)`
scrive `<sorgente>:<riga>:<colonna>: ` (o `<riga>:<colonna>: ` in stdin) e il messaggio; `diag`
resta per quelle senza posizione (file non apribili, opzioni). La riga del sorgente con il segno la
scrive `mostraRiga(riga, colonna)` solo se `riga` e' quella corrente, di cui `parserState` tiene il
testo: per gli errori di sintassi e' sempre cosi'. Il segno ricopia del prefisso i caratteri di
tabulazione e mette uno spazio per ogni altro carattere UTF-8, quindi resta allineato.

**D2. Posizione di ogni token in `parserState`.** Lo scanner registra l'indice in byte d'inizio del
token; `parse()` lo copia in `parserState` (`tokRiga`, `tokByte`) prima di ogni `Parse()`, `EOL`
compreso (indice = fine della riga senza `\r\n`). La colonna si calcola solo quando serve, contando
i byte che non sono di continuazione UTF-8. Le diagnostiche emesse da un'azione della grammatica
(data/ora non valide, `this` fuori da un metodo) arrivano alla riduzione, cioe' quando il parser ha
gia' letto il token seguente: lo scanner ricorda quindi anche la posizione dell'ultimo `DATE_CONST`
e dell'ultimo `THIS`. Due letterali data di fila senza niente in mezzo sono gia' un errore di
sintassi, quindi "l'ultimo" e' sempre quello giusto.

**D3. I token attesi da una simulazione sulle tabelle di lemon, sullo stato prima del token.**
Prima di ogni `Parse()`, `parse()` copia in `parserState` gli stati della pila del parser (sono
pochi numeri piccoli: profondita' tipica 10-30). In `%syntax_error` l'azione chiama
`erroreSintassi(sState, yymajor, TOKEN)`; per ogni terminale `t` una funzione simula il parser
sulla copia: azione di shift -> `t` e' atteso; riduzione -> toglie `-yyRuleInfoNRhs[r]` stati, va
allo stato di `yy_find_reduce_action` sul simbolo `yyRuleInfoLhs[r]` (uno shift-reduce si traduce in
un'altra riduzione, come fa `yy_reduce`), e continua; errore -> non atteso. Le azioni della
grammatica non vengono eseguite, quindi niente p-code e niente scope toccati.
Alternativa scartata: usare la pila al momento di `%syntax_error`, gia' ridotta di default: per
`var int y = 3` direbbe solo "end of line".
Alternativa scartata: copiare l'intero `yyParser` e ridargli il token: eseguirebbe le azioni.
Il codice sta dopo `#include "cpl2.c"` ed e' compilato solo se lemon definisce le macro della forma
attesa (`YY_MIN_SHIFTREDUCE`, `YY_MIN_REDUCE`, `YY_ACCEPT_ACTION`, `YYNRULE_WITH_ACTION`, che
accompagna `yyRuleInfoLhs`/`yyRuleInfoNRhs`); altrimenti `erroreSintassi` non elenca attesi.

**D4. Testo dei token e categorie in una tabella del compilatore.** `yyTokenName` di lemon esiste
solo senza `NDEBUG` e ha i nomi della grammatica (`LPAR`), non il testo: una tabella
`codice -> testo` in `parser.c` dice `'('`, `'end'`, `end of line`. Per il token trovato servono
anche le classi con valore (`name 'x'`, `number 12`, `string "ab"`, `date literal #...#`) e le
parole riservate (`reserved word 'class'`). Le categorie degli attesi sono insiemi di codici scritti
a mano: se gli attesi contengono il nucleo di una categoria (per un'espressione `INT_CONST`, `ID`,
`LPAR`; per un tipo `INT`, `STR`, `ARRAY`) i suoi membri spariscono dalla lista e al loro posto va il
nome; un `ID` atteso fuori da un'espressione e' `a name`. Lista in ordine fisso, al piu' sei voci,
oltre si chiude con `, ...`. Un codice senza testo in tabella si scrive `token <n>`, e un task lo
verifica per tutti i codici di `cpl2.h`.

**D5. Pila delle parentesi nello scanner al posto di `nPar`.** Elementi `{carattere, riga, byte}`;
il fine riga si sospende con la pila non vuota, come oggi con `nPar>0`. Una chiusura del tipo
sbagliato toglie la cima e la ricorda per la nota; una chiusura con la pila vuota non fa niente, e
cosi' `nPar` non va piu' sotto zero (oggi spegne il fine riga per il resto del file). La nota usa
la posizione salvata: la riga dell'apertura e' spesso un'altra, quindi senza riga del sorgente.

**D6. Pila dei blocchi nello scanner, solo per la nota di fine file.** Il primo token di
un'istruzione (dopo un `EOL` passato al parser o un `;`) apre un blocco se e' `if`, `for`, `while`,
`switch`, `try`, `func`, `proc`, `class` (chiusi da `end`) o `repeat` (chiuso da `until`); `end` o
`until` all'inizio di un'istruzione tolgono la cima; `abstract` nella stessa istruzione la toglie
(`func ... abstract` non ha corpo). Alternativa scartata: spingere i blocchi dalle azioni della
grammatica: `IF` non ha una testa che si riduca prima del corpo, servirebbero regole nuove e il p-code
deve restare identico. Lo scanner basta perche' la nota e' un aiuto, non una regola.

**D7. Suggerimenti in `erroreSintassi`.** Con il token trovato, gli attesi di D3 e gli ultimi due
token (anche loro in `parserState`): `=` trovato con `:=` fra gli attesi; una parola riservata
trovata con `ID` fra gli attesi; `:=` trovato con `ID` atteso subito dopo `var <nome>` (il nome e'
stato preso per un tipo). Una riga `hint:` al piu'.

**D8. I testi delle opzioni in `cli.c`.** `cliMessaggioErrore(const cliScansione*, char* buf,
size_t n)` scrive il messaggio inglese nel buffer del chiamante (`cli.c` non alloca e resta C e C++);
i quattro programmi lo stampano ciascuno a modo suo (`diag`, `cerr`, `fprintf`).

**D9. Conteggio.** `erroreSintassi` incrementa `errors` una volta; note e suggerimenti escono solo
insieme a un errore riportato (dentro la finestra di silenzio di lemon non esce niente).

## Risks / Trade-offs

- [Una versione di lemon con le funzioni interne di forma diversa] → il blocco di D3 si compila solo
  con le macro attese; con il lemon installato si verifica che gli attesi compaiano (task), con uno
  diverso il messaggio perde gli attesi ma resta corretto.
- [La pila dei blocchi sbaglia su una forma non prevista] → la nota esce solo con un errore a fine
  file; i casi di `test/` (tutti corretti) non devono produrne, verificato compilandoli.
- [Un token nuovo senza testo in tabella] → `token <n>` e il task di controllo; `AGENTS.md` lo dice
  nella ricetta per i token nuovi.
- [Testi cambiati nei commenti dei fixture e nelle spec] → aggiornati nella change; i test di sola
  compilazione guardano solo il codice d'uscita.
