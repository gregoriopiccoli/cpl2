# Design

## Context

- `parse()` (`parser.c`), per ogni riga: `emit_line(n)`, poi i token della riga a `passaToken`, poi
  `TOK_EOL` (se nessuna parentesi è aperta).
- lemon riduce una regola quando vede il token che la segue; per una regola che finisce con `EOL`
  quel token è il primo della riga dopo, già preceduto dal suo `LINE`. Regole così che emettono un
  pcode che può fallire: `if_expr` (`IF_FALSE`, anche per `elseif`), `while_expr` (`IF_FALSE`),
  `foreach_head ... WITH expr EOL` (`IF_FALSE`), `for_head` (`FOR_TEST`), `catch_apri` (`CATCH`,
  già corretto con un `LINE` in più in `catchApri`). Le altre (`stm ::= expr EOL` -> `POP`, `else`,
  `case`, `trystart`) emettono codice che non fallisce.
- A runtime la riga di un errore è il primo `LINE` a ritroso dal `pc` dell'istruzione fallita.
- `valutaDefault` esegue il p-code del default (nell'elenco dei parametri del `PROC`) in una `run()`
  annidata con il `prg` del dichiarante: la posizione registrata è la riga del default.

## Goals / Non-Goals

**Goals:** ogni errore a runtime cita la riga del costrutto che ha fallito, con una regola valida per
ogni costrutto, presente e futuro; il messaggio della condizione non nomina un costrutto sbagliato;
nessun costo a runtime.

**Non-Goals:** stack trace; colonne negli errori a runtime; i messaggi di `and`/`or`/`not`; i test che
leggono `.pcd` vecchi copiati da `runtest` (q, q2, t2_class, check_names: change a parte).

## Decisions

### D1. Il LINE dopo il primo token della riga
Nel ciclo di `parse()` il `LINE n` non si emette più alla lettura della riga, ma subito dopo il
`passaToken` del **primo** token della riga n. Durante quel `passaToken` lemon fa le riduzioni che il
token provoca (il codice delle regole della riga prima, `EOL` compreso) e poi lo sposta; il `LINE`
arriva dopo, prima di qualsiasi codice dei token della riga n.

- Una riga senza token (vuota, solo commento) non emette un `LINE`; una riga che continua
  un'espressione fra parentesi lo emette dopo il suo primo token, come le altre.
- Caso limite: un letterale a inizio riga che lemon riduce già allo shift (`fact ::= INT_CONST`)
  emette la sua costante prima del `LINE`. Le costanti non falliscono a runtime; un letterale data
  non valido è un errore del compilatore, che usa le posizioni dei token e non i `LINE`.
- La toppa di `catchApri` (un `LINE` della riga del `catch` prima di `CATCH` e uno della riga corrente
  dopo) diventa inutile e si toglie con `parserState::catchRiga`.
- Le diagnostiche del compilatore non cambiano: usano le posizioni registrate da `passaToken`.
- `postApri` continua a emettere il `LINE` della riga del `post` all'inizio dell'intervallo che
  `contrattiChiudi` sposta in fondo al corpo.

Alternative scartate:
- una toppa per costrutto, come quella del `catch`: va ripetuta in ogni regola, e la prossima regola
  con `EOL` ripresenta il problema;
- ristrutturare la grammatica (`if_cond ::= IF expr` ridotta sull'`EOL`): costrutto per costrutto,
  con il rischio di conflitti lemon.

Prototipo (compilatore modificato nella scratchpad): `if`, `while`, `for each ... with` e `for` con
variabile `float` citano la riga giusta; nell'intera suite l'unica uscita che cambia è il caso `with`
di `foreach` (220 -> 219). Contratti (`post` spostati, salvataggi di `old.x`) e comprensioni
(`emit_rotate`) restano identici.

### D2. La riga di un errore in un default
Resta com'è: l'errore cita la riga dell'espressione di default (l'intestazione della funzione, o la
riga del default se l'elenco dei parametri va su più righe) e il modulo che dichiara la funzione,
come un errore nel corpo. Un errore di **binding** (valore non compatibile, parametro sconosciuto o
ripetuto, troppi parametri) cita la riga della chiamata. Si documenta in AGENTS.md e nella spec.
Citare la chiamata perderebbe l'informazione su quale espressione è sbagliata, e senza stack trace
non si possono avere tutte e due.

### D3. Il messaggio della condizione
`IF_FALSE` con un valore che non è `true`/`false` lancia `la condizione non e' un bool: <valore>`
(`print()` del valore), in tutti e due i percorsi (`p_if_false` in `ciclo()` e
`pcodeIfFalse::exec`). Il messaggio si costruisce in una funzione `noinline`, `[[noreturn]]`, così il
codice di `ciclo()` cresce di una sola chiamata nel ramo d'errore; callgrind prima e dopo.
Il valore nel messaggio aiuta (`la condizione non e' un bool: nil`); il costrutto lo dice la riga.

## Risks / Trade-offs

- [Cambia il p-code di ogni sorgente] → nessun effetto sui `.pcd` vecchi; `asm` e il round trip non
  dipendono dalla posizione dei `LINE`.
- [Un'azione futura che emette codice per la riga corrente nella riduzione provocata dal primo token]
  → impossibile: le riduzioni provocate da un token riguardano solo token già passati.
- [Il messaggio cambia] → solo `test/foreach.out` lo contiene; nessuna spec cita il testo.
