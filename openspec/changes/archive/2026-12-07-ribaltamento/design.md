# Design

## Context

Argomenti di una chiamata (`cpl2.gram`): `par_list` somma il valore di ogni `par_expr`; un
argomento per nome o `@v` vale `1000000+k` e la somma tiene il flag una volta sola
(`if (N>1000000) N=1000000+N%1000000`). `ref LPAR par_list RPAR` emette `CALL N`. In
`makePCode` un `CALL` con il flag diventa `pcodeCallNamed` (codice interno `P_CALL_NAMED` 250, mai
emesso), che fa `stack[sp-n]->callPerNome(n)`; `NAMEDPARM x` mette sulla pila un `nomeParmObj`
creato al caricamento. Ogni chiamabile implementa `callPerNome` (proc/func/metodi, `cppFunc`,
`metodoLegato`, `classObj`); il default di `obj` lancia `named parameters are allowed only calling
proc, func or methods`. I dict conservano le chiavi come stringhe (`print()` della chiave).

Verificato con lemon su una copia della grammatica: `par_expr ::= lexpr NOT` non da' conflitti
(`!` dopo un'espressione oggi non ha significato; `T!` compare solo nei tipi).

## Goals / Non-Goals

**Goals:** `x!` su qualsiasi espressione, qualsiasi numero per chiamata; costo zero per le chiamate
senza `!`, posizionali e per nome; riuso integrale dell'abbinamento per nome.

**Non-Goals:** `!` nei costruttori tipizzati (`array_list`, non `par_list`), ribaltamento per
referenza, controllo a compile time del tipo del contenitore.

## Decisions

- **Grammatica**: `par_expr(N) ::= lexpr NOT. {emit(P_RIBALTA);N=3000001;}`. L'operando di `CALL`
  diventa `flag*1000000 + conteggio`, con flag come insieme di bit: 1 = argomenti per nome (oggi),
  2 = ribaltamento. `par_list` combina `(fP|fQ)*1000000 + cP+cQ` invece della somma attuale (con
  i soli valori di oggi da' lo stesso risultato, quindi il p-code senza `!` resta identico). Un
  `!` imposta 3: anche il ramo per nome, cosi' `@v` e `x:=` nella stessa chiamata restano gestiti.
- **P-code `RIBALTA`** (137, senza operando, non in `pcodejump[]`): sostituisce il valore in cima
  con un marcatore `ribaltaObj{obj* valore}` (tracciato). Il controllo del tipo si fa
  all'espansione, cosi' l'errore e' sulla riga della chiamata comunque.
- **Chiamata**: `makePCode` controlla prima il flag 2: `CALL` con operando >= 2000000 diventa
  `pcodeCallRibalta` (codice interno 251, stampato `CALL <operando>`); i `CALL` di oggi non
  cambiano classe, quindi `pcodeCall`, `pcodeCallNamed` e `pcodejump[]` restano uguali.
  `pcodeCallRibalta::exec` (fuori linea):
  1. scorre gli `n` argomenti sopra il chiamato e li **ricopia in fondo alla pila**, sostituendo
     ogni marcatore con l'espansione: array/tupla -> gli elementi; dict -> per ogni voce un
     `nomeParmObj` nuovo (chiave internata) e il valore; altro -> `ribaltamento: <valore> non e'
     un array, una tupla o un dict`. Gli originali restano sulla pila mentre si allocano i nuovi
     `nomeParmObj`, quindi il GC vede tutto.
  2. sposta il blocco espanso al posto degli originali e aggiorna `sp`: `n'` argomenti.
  3. se fra gli `n'` c'e' un `nomeParmObj` o un `refObj` chiama `callPerNome(n')`, altrimenti
     `call(n')`: una chiamata che dopo l'espansione e' posizionale va per la strada posizionale,
     cosi' funziona anche con un chiamabile che non accetta nomi (classe senza `Init`) e non paga
     l'abbinamento per nome.
- **Ordine del dict**: quello della hash map; non conta perche' le voci diventano argomenti per
  nome. Una chiave che non e' un nome valido (`"1a"`) semplicemente non trova un parametro.
- **Messaggi**: in italiano come gli altri errori del runtime (`ribaltamento: ...`); gli errori di
  abbinamento restano quelli inglesi di oggi.

## Risks / Trade-offs

- [`n'` puo' essere grande: un array di 10000 elementi diventa 10000 argomenti] → accettato, e' la
  semantica; la pila e' un `vector` che cresce.
- [`x!` con `x` espressione che inizia con `!`/`not` (`p(!a!)`)] → si legge `(not a)!`, che e' un
  bool e da' l'errore di ribaltamento; nessuna ambiguita' per il parser.
- [`P_CALL_NAMED`/`P_CALL_RIBALTA` sono codici interni sopra `MAX_PCODE`] → come oggi, mai emessi
  e mai letti da un `.pcd`.
