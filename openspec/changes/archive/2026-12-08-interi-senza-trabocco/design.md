# Design: interi senza trabocco

## Context

Motivazione: `proposal.md`. Requisiti: `specs/integer-overflow/spec.md` e il requisito modificato
in `specs/interpreter-pcodes/spec.md`.

Stato dopo `interi-64-bit` (prerequisito):
- `basetypes.cpp`: `intObj::value` è `int64_t`; `plus`/`minus`/`mult`/`uminus` e
  `quozienteIntero` (`b==-1`) fanno il giro a 64 bit passando da `uint64_t`, senza comportamento
  indefinito.
- Il percorso caldo di `run()` (`p_plus`, ...) chiama i metodi virtuali `plus`/`minus`/`mult`
  dell'oggetto, quindi il controllo sta in un posto solo. `FOR_NEXT` usa `plus`.
- `INT_CONST` si carica con `strtoll`, che satura fuori intervallo. Il compilatore passa il testo
  del letterale com'è (`fact ::= INT_CONST`, `case_const ::= MINUS INT_CONST` lo prefissa con
  `-`); `-9223372036854775808` in un'espressione è `INT_CONST 9223372036854775808` + `UMINUS`, e
  oggi funziona solo perché la saturazione e il giro si compensano.

## Goals / Non-Goals

**Goals:**
- Una semantica definita e controllata per `int`: risultato matematico, oppure `integer overflow`.
- Nessun costo misurabile oltre un salto per operazione.

**Non-Goals:**
- Interi a precisione arbitraria.
- Built-in che oggi fanno calcoli interni (`time.Milliseconds()` oltre 24,8 giorni resta com'è,
  documentato come non gestito).

## Decisions

### D1. `__builtin_add_overflow` e compagni

`plus`: `int64_t r; if (__builtin_add_overflow(value,oo->value,&r)) erroreTrabocco(); return
nuovoInt(r);`, e lo stesso per `minus` (`sub`) e `mult` (`mul`). `uminus`: `value==INT_MIN` è
un errore (`INT64_MIN`). `quozienteIntero`: `a==INT64_MIN && b==-1` è un errore. `restoIntero` resta com'è
(`b==-1` dà 0). `erroreTrabocco()` è `[[noreturn]]`, `noinline`/`cold`, e lancia `domain_error("integer
overflow")`, come `integer division by zero`. gcc e clang hanno i builtin; per MSVC (`--jit` è
portabile, ma l'interprete si compila con MinGW) non serve un'alternativa.

*Alternativa scartata:* fare i conti in `__int128` e confrontare. Funziona anche, ma su ARM64 e
x86 i builtin diventano l'istruzione e il salto sul flag.

### D2. I letterali nel compilatore

`fact ::= INT_CONST` controlla il testo (solo cifre: basta la lunghezza e un confronto con
`"9223372036854775807"`). Oltre `9223372036854775808` è subito `integer constant out of range: <letterale>`.
`9223372036854775808` si emette come `INT_CONST 9223372036854775808` e si segna come **pendente** in `parserState`
(`intMinPos`: posizione del pcode nel buffer; riga e colonna del letterale).
- L'azione di `fact ::= MINUS fact`, se l'ultimo pcode emesso è quel letterale pendente, lo
  sostituisce con `INT_CONST -9223372036854775808` (un aiuto in `emit.c` che tronca il buffer a una
  posizione), non emette `UMINUS` e cancella il pendente.
- `passaToken`, dopo aver passato a lemon il token che segue il letterale (a quel punto le
  riduzioni di `fact ::= INT_CONST` e dell'eventuale `MINUS fact` sono già avvenute), segnala il
  pendente rimasto con `integer constant out of range: 9223372036854775808` alla sua posizione: è
  il caso del meno binario (`0 - 9223372036854775808`) o di nessun meno.
- `case_const ::= MINUS INT_CONST` usa lo stesso controllo del testo, ammettendo `9223372036854775808`.

*Alternativa scartata (provata):* una regola `fact ::= MINUS INT_CONST`. Lemon dà 32 conflitti
reduce/reduce con `fact ::= INT_CONST` dopo `MINUS` (oggi la grammatica ne ha 0).

### D3. Il caricamento

`pcodeIntConst` si costruisce con `strtoll`, controllando `errno` (`ERANGE`) e la fine del testo; fuori intervallo il
caricamento fallisce come un pcode malformato (`<file> has errors!`). Il percorso esiste già per i
`DATE_CONST` non validi: si usa lo stesso.

### D4. Il `for`

`FOR_NEXT` resta `plus`, quindi ottiene l'errore da solo. Un `for i := a to 9223372036854775807` si ferma
con `integer overflow` dopo l'ultimo giro, perché il valore "dopo la fine" (che `AGENTS.md`
documenta come contenuto della variabile dopo il ciclo) non esiste. Si accetta: è il caso limite,
e oggi è un ciclo infinito. Il verificatore lo vedrà come obbligo sul `FOR_NEXT`.

## Risks / Trade-offs

- [Costo sul percorso caldo] → Un `jo`/`b.vs` dopo l'operazione. Si misura `fib(22)` con
  callgrind; `AGENTS.md` mette in guardia sull'inlining fragile (`erroreTrabocco` fuori linea).
- [Programmi che contavano sul giro (hash, PRNG)] → Nessuna fixture lo fa. Diventa un errore
  visibile; un'eventuale aritmetica modulare esplicita è un'altra change.
- [Il ripiegamento di `-9223372036854775808` dipende dall'ordine delle riduzioni] → La fixture
  prova `-9223372036854775808`, `-9223372036854775808 + 1`, `(-9223372036854775808)`,
  `0 - 9223372036854775808` e `case -9223372036854775808`.

## Migration Plan

Nessuna per le fixture tranne `test/int_div.cpl` (il caso `INT_MIN / -1`, ora in `try`) e
`test/int64.cpl` (i casi del giro, ora in `try`). Un `.pcd` vecchio con
`INT_CONST 9223372036854775808` + `UMINUS` non si carica più: va ricompilato.
