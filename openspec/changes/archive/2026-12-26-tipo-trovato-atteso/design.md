# Design
- **D1. Una riga a parte**, come `reason:` e `counterexample:`, subito sotto l'obbligo: la riga dell'obbligo resta com'era, e `elaborate`, che ne legge la fine, non cambia.
- **D2. Il tipo trovato e' quello dei valori che falliscono.** Quali etichette (nil, int, bool, altro) puo' avere il valore quando l'obbligo e' falso lo dice il solver, solo per gli obblighi da stampare: `int x` in `int! y` da' `found nil`, `int|str u` in `int z` da' `found str`.
- **D3. `any` se non si sa.** `nil` si nomina solo quando e' l'unico valore sbagliato: un tipo senza `!` lo comprende gia'.
- **D4. Nomi visti dal programma verificato**: `Erba`, `q.Erba`, anche per gli argomenti di una func di `q`.
- **D5. Niente riga** se uno dei due tipi non si sa scrivere, se sono uguali (il motivo e' un altro), o se c'e' gia' `reason:` con le classi derivate.
