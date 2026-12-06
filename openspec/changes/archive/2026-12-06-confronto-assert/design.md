## Context

Vedi proposal.md - Why. Stato attuale:

- Grammatica (`cpl2.gram`): `rexpr ::= term LT term LT term` (e `LE LE`, `LT LE`, `LE LT`) emette
  i tre termini in ordine e poi `LT_LT`/`LE_LE`/`LT_LE`/`LE_LT` (pcode 14-17); `assert_stm ::=
  ASSERT expr` emette `ASSERT 1`, `ASSERT expr COLON expr` emette condizione, messaggio e
  `ASSERT 2`. `assert_stm` e' uno `stm`: vale al livello del modulo e nei corpi.
- Interprete: nessuno dei cinque pcode e' in `makePCode()`, quindi cadono in `pcodeNotImpl`.
  `pcodeLt`/`pcodeLe` tolgono due valori e chiamano `obj1->lt(obj2)`/`le(obj2)`, che restituiscono
  `theTrue`/`theFalse` o lanciano l'errore del tipo (`date < with a non date`, ...).
- Gli errori a runtime sono eccezioni C++ riportate una volta da `main` con la riga del pcode che
  fallisce (`thePosizioneErrore`).

## Goals / Non-Goals

**Goals:**
- Nessun cambio di grammatica, compilatore o formato del p-code: i `.pcd` gia' compilati che
  contengono questi pcode girano.

**Non-Goals:**
- Catene piu' lunghe, `>`/`>=`, `pre`/`post`/`require`/`ensure`/`assume`/`invariant`, un'opzione
  per spegnere gli assert.

## Decisions

**D1. Un pcode di confronto concatenato riusa `lt`/`le` dei valori.** `LT_LT` & c. tolgono tre
valori `a b c`, calcolano `a op1 b` e `b op2 c` con `lt`/`le` e lasciano `theTrue` se entrambi sono
`theTrue`. Una sola classe template sui due operatori (`pcodeCatena<op1,op2>`) per i quattro pcode.
Cosi' tipi, promozione int/float, confronti di date e orari e messaggi d'errore sono quelli dei
confronti singoli. Il secondo confronto si calcola anche quando il primo e' falso: i valori sono
gia' sullo stack (la grammatica valuta i tre termini prima del pcode) e cosi' un errore di tipo nel
secondo confronto non dipende dal valore del primo. Alternativa scartata: riscrivere la grammatica
in `a op b and b op c` con un temporaneo per il termine centrale: cambierebbe il p-code dei sorgenti
esistenti e servirebbe una variabile nascosta.

**D2. `ASSERT n`.** Con `n=2` toglie il messaggio, poi toglie la condizione: `theTrue` prosegue,
`theFalse` lancia `domain_error` con `assert fallito` (n=1) o `assert: ` + `print()` del messaggio
(n=2), ogni altro valore lancia `assert: la condizione non e' un bool`. Il messaggio e' gia' stato
valutato anche quando la condizione e' vera (ordine fissato dalla grammatica): e' accettabile per un
messaggio, che di solito e' una costante. La riga riportata e' quella dell'`assert`, perche'
l'eccezione parte dal pcode `ASSERT`.

**D3. Sempre attivo.** Un'opzione per spegnerlo (come `-c` per il check di tipo) si potra'
aggiungere quando ci saranno `require`/`ensure`; oggi un `assert` spento non farebbe risparmiare
niente di misurabile e renderebbe i test meno utili.

**D4. Fuori da `pcodejump[]`.** Nessuno dei cinque pcode e' sul percorso caldo dei programmi
misurati (`fib`, `cnt10000000`).

## Risks / Trade-offs

- [Un programma che contava sul messaggio non valutato con la condizione vera] → non esiste
  ancora: oggi `assert` non gira affatto.
- [Chi si aspetta il corto circuito di Python in `a<b<c`] → la spec lo dice esplicitamente (tutti
  e tre i termini si valutano); per il corto circuito si scrive `a<b and b<c`.
