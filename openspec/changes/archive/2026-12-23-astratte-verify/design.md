# Design: verify segnala le chiamate di una func o proc astratta

## Context

Motivazione e perimetro: `proposal.md`. Lo stato di `verify.cpp` che conta qui:

- Un'astratta è un'unità come le altre: `dividiInUnita` la chiude ad `ABSTRACT` (`fineCorrispondente`),
  quindi `prg[u.fine].code == P_ABSTRACT`, corpo vuoto, nessun `pre`/`post`. `astratteModulo` ne
  tiene i nomi (per il tipo nominale `@a`); `risultatoAllaFine` già la riconosce così.
- Le chiamate si risolvono in tre punti di `chiamata()`, tutti dopo `preparaLegame(...) == 1`: la func
  del modulo (`callee.func`, `funcModulo`), il metodo di un ricevente esatto (`callee.metodo` +
  `callee.ric`, unità `<origine>.<m>`), l'istanziazione di una generica; più `chiamataAltroModulo()`
  per un chiamato con `modF` di un altro modulo (`q.p()`, `from q import p`, metodi di `q.C`). Oggi in
  tutti e tre un'astratta passa da `chiamataRisolta` come una func vuota: nessun obbligo.
- Il valore di una func del modulo porta `func`, `di = "&f"`, `esatta`. Una variabile dichiarata con il
  tipo di un'astratta (`T_CLS` `"@f"`) lo conserva: `adatta` non tocca un valore in uno slot `T_CLS`,
  `segnaClasse` mette `di` solo se è vuoto. Un parametro `t1 f` invece è un valore opaco con `di =
  "@t1"` e nessun `func`: finisce nel ramo "valore del tipo di un'astratta", che resta com'è.
- `obbligoFisso(nome, 0, errore)` registra un obbligo deciso senza solver (solo in `M_UNITA`, fuori da
  leggi e invarianti), stampato `refuted` + `  error: <errore>`, senza toccare il cammino.

## Goals / Non-Goals

**Goals:**
- L'obbligo certo `implementation of f` in ogni chiamata che `verify` risolve verso un'astratta.
- Nessun cambiamento per le chiamate che oggi non si risolvono (`@a` opaco, `this.m()`, `inherited`).

**Non-Goals:**
- Cambiare l'interprete: il suo errore resta sulla riga della dichiarazione dell'astratta.
- Controllare che una classe concreta ridefinisca i suoi metodi astratti (non lo fa neppure
  l'interprete).

## Decisions

**D1. Il controllo è dopo l'abbinamento, prima della risoluzione.** In ciascuno dei quattro punti, quando
`preparaLegame` restituisce 1 e l'unità è astratta (`prg[g.fine].code == P_ABSTRACT`, una funzione
`astratta(const Unita&)`), si registra `obbligoFisso("implementation of " + nome, 0, "abstract function
called")` e poi si prosegue con `chiamataRisolta` come oggi. Così l'ordine è quello dell'interprete
(`initParms`, poi `ABSTRACT`): un errore di abbinamento rende `preparaLegame` diverso da 1 e l'astratta
non si segnala; i `type of` sui parametri li dà `chiamataRisolta`, nella stessa riga.
*Alternativa:* intercettare in `chiamataRisolta`. Scartata: è chiamata anche per le teste e le code
(`M_TESTA`/`M_CODA`), e da lì il nome dell'obbligo cambia a seconda del chiamante.

**D2. Dopo l'errore la chiamata resta risolta.** Proseguire con `chiamataRisolta` dà il risultato di oggi
(un valore del tipo del risultato o nil, le applicazioni delle astratte pure, nessun effetto oltre a
quelli di una chiamata), e la verifica continua come dopo ogni errore certo (`erroreCerto`: si
controlla il resto come se l'errore fosse corretto). Non serve un ramo nuovo per il risultato.
*Alternativa:* chiudere il cammino. Scartata: contraddice la regola "un errore certo non ferma la
verifica".

**D3. Il nome dell'obbligo.** `implementation of <nome>`, con il nome dell'unità come per `pre of`: `p`,
`A.m` per un metodo (la classe che lo dichiara: `<origine>.m`), `q.p` per un altro modulo (il prefisso
`qual` già passato a `chiamataRisolta`). L'obbligo dice ciò che deve valere: il chiamato ha
un'implementazione. *Alternative:* `abstract p` (dice l'errore, non l'obbligo, contro la convenzione
degli altri nomi), `call of p` (troppo generico).

**D4. Solo errori certi (decisione del proprietario, 2026-12-23).** Il ramo `callee.di[0] == '@'` (un
valore di cui si sa solo il tipo astratto) non cambia: nessun `not proved`. Resta corretto: l'obbligo
`type of result` di `t3` in `pf.cpl` è `proved` perché una chiamata che fallisce non viola niente.

**D5. Un'astratta usata come tipo di una variabile (scoperto applicando).** `var f k := f` non
conservava l'identità: il tipo `f` arriva a `VAR_STORE` come valore (`LOAD_MODULE f`), e `tipoDa` non
lo riconosceva come tipo, quindi lo slot era `T_UNK` e il valore diventava nuovo. `tipoDa` ora dà
`T_CLS` `"@f"` per un valore `func` di un'astratta del modulo, come già faceva `valutaTipi` per i tipi
dei parametri. Nessuna `.ver` esistente cambia.

## Risks / Trade-offs

- [La riga dell'errore differisce fra `verify` (la chiamata) e l'interprete (la dichiarazione)] → è così
  anche per `pre of f`; in `controesempi.out` la riga attesa è quella della dichiarazione, e il
  manuale lo dice.
- [Una variabile di modulo con l'astratta, letta in una funzione, è un valore qualunque del suo tipo] →
  nessun obbligo lì (D4); in una funzione la variabile si conosce solo se è una costante portabile, e
  una func non lo è.
- [Una generica astratta (`func [T] T f(T x) abstract`) istanziata e chiamata] → coperta dal punto
  delle istanziazioni se la generica è senza vincoli (le uniche risolte); con vincoli resta opaca.
- [Le `.ver` esistenti] → nessuna fixture di `test/verifica/` chiama un'astratta in modo risolto
  (`astratte.cpl`, `astratte_tipo.cpl` le usano solo come tipi o valori `@a`): le `.ver` non dovrebbero
  cambiare; si controlla con `verify_test.sh`.

## Migration Plan

Nessuna: `verify` solo, nessun formato cambia. Un programma che chiamava un'astratta ora ha una riga
`refuted` in più ed esce con 1, come l'interprete che su quella chiamata si ferma.
