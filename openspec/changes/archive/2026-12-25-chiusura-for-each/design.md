## Context

Oggi la testa e' `LABEL T`, `FOREACH_NEXT F`, `[<with> IF_FALSE T]`, corpo, `GOTO T`, `LABEL F`, `POP`. L'iteratore resta sulla pila fino a `LABEL F`, quindi
da qualunque punto del corpo si puo' uscire saltando a `F`. La grammatica con le clausole in qualunque ordine e' stata provata su una copia: nessun
conflitto di lemon.

## Decisions

- **D1. P-code**, tutto con pcode esistenti:

  ```
  LABEL T
  FOREACH_NEXT F
  <while> IF_FALSE F
  <with>  IF_FALSE T
  corpo
  GOTO T                 (con until: <until> IF_FALSE T)
  LABEL F
  POP
  ```

- **D2. Il `while` si valuta prima del `with`, comunque siano scritti.** In `with v mod 7 = 0 while v < 100` il ciclo si chiude al primo valore da 100 in
  su, anche se il filtro lo salterebbe: con l'ordine opposto, su un generatore infinito, il risultato dipenderebbe da quali elementi passano il filtro.
  Se `with` e' scritto prima, i due pezzi si scambiano con `emit_rotate` nella testa, dove nessuno ha ancora registrato posizioni.
- **D3. `until` si valuta solo dopo il corpo**: un elemento saltato dal `with` non lo valuta. E' la regola di `repeat ... until`.
- **D4. `until` e' scritto nella testa ma va in fondo.** Il suo p-code si stacca dal buffer con `emit_stacca` appena compilato e si rimette in fondo dopo il
  corpo, preceduto dalla `LINE` della testa: era l'ultimo pezzo del buffer e torna a esserlo, quindi nessuna posizione registrata cambia. Scartato
  l'altro modo (lasciarlo dov'e' e girarci intorno con i salti): nascerebbero due teste di ciclo intrecciate, che `verify` non sa analizzare.
- **D5. Che cosa vedono.** Le variabili del ciclo e i nomi esterni; **non** le variabili dichiarate nel corpo, neppure `until` (a differenza di `repeat`: qui la
  condizione e' scritta prima del corpo). Per una somma la variabile si dichiara prima del ciclo.
- **D6. Le variabili dopo il ciclo** (solo se dichiarate fuori): con `while` contengono l'elemento che lo ha chiuso, con `until` l'ultimo elaborato.
- **D7. Invarianti.** L'invariante si valuta prima di `FOREACH_NEXT`, quindi l'uscita di `while` e' coperta, quella di `until` no. Per un ciclo con `until` e
  almeno un invariante, fra `IF_FALSE T` e `LABEL F` va una copia degli invarianti, con label nuove: la si raggiunge solo uscendo con `until`. Cosi' vale la
  regola di oggi: all'ingresso, dopo ogni giro e all'uscita, una volta sola per giro.
- **D8. `verify`.** I salti nuovi sono gia' gestiti; dopo il ciclo si sa per quale via si e' usciti. Il difetto da correggere e' un `IF_FALSE`
  all'indietro verso una testa con invarianti (il filtro `with`): oggi non da' l'obbligo che da' il `GOTO` di fine giro. Riprodotto:

  ```
  for each int! v in [1, 2] with filtra(v)      -- filtra assegna conta := 5
    invariant conta = 0                          -- verify: proved; interprete: invariant failed
  ```

- **D9. Comprensioni.** `until` si valuta dopo aver aggiunto l'elemento, quindi l'elemento che chiude e' nel risultato; quello che rende falso `while` no.
- **D10. Quantificatori: niente.** Si fermano gia' da soli, e la condizione si scrive nel predicato.

## Risks / Trade-offs

- Un `until` sul solo elemento insieme a un `with` puo' non chiudere mai, se gli elementi giusti sono sempre saltati (D3): va detto nel manuale. Per chiudere
  sul valore c'e' `while`.
- Nella visita parallela `{k: v for each a:b in A : B while ...}` una chiusura anticipata non arriva all'errore delle lunghezze diverse: e' voluto.
- Costo a runtime: solo la condizione scritta; gli altri cicli non cambiano.
