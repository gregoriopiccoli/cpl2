# Disegno

- **D1. Dove si trova `Print`.** Nel solo ramo che oggi finisce in errore ("load not implemented", "method 'Print' not found", nome non trovato):
  `obj::load`, `caricaNativo`, e i `load` di moduli, `builtin`, classi, tipi enum e istanze. Restituisce un `metodoLegato` sul built-in `any.Print`, come
  il `Clone` di base. Letture e chiamate che oggi riescono non pagano niente.
- **D2. Vince il nome dichiarato.** Se un modulo dichiara una func `Print`, `q.Print()` e' la sua; se una classe `C` ha `Print`, `C.Print` e' il
  suo metodo letto dalla classe, non il testo di `C`. In quei casi il testo si ha con `Str(q)`, `Str(C)`.
- **D3. Un nome nudo non lo trova.** In un metodo di una classe senza `Print` si scrive `this.Print()`, come per `Clone`. `v.Dict` non lo elenca:
  lo ha ogni valore.
- **D4. nil.** `x.Print()` con `x` nil e' un errore, come ogni metodo; `Str(x)` da' `"nil"`. Vedi le domande aperte.
- **D5. Il metodo speciale.** Controllato a `ENDCLASS` da `checkMetodiSpeciali` (posizione in `classObj::posPrint`): func, senza parametri, non
  generica, `pure`. Il risultato deve essere una `str`, altrimenti `Print: the result is not a str` (senza il valore: stamparlo potrebbe ricominciare).
- **D6. Chi lo usa.** `?`, `??`, `Str`, `v.Print()`, le chiavi dei dict e i testi scelti dal programma (`raise(v)`, messaggi di `assert`, `pre`, `post`,
  `assume`, `invariant`), anche dentro un contenitore. I messaggi composti dall'interprete (`value <instance of m.punto> is not compatible with
  ...`) restano com'erano: un `Print` che fallisce nasconderebbe l'errore vero. `print()` resta la funzione unica; quei punti accendono un segno
  che `instanceObj::print` guarda, spento mentre `Print` gira.
- **D7. Ricorsione.** Un'istanza che si sta gia' stampando si stampa `<instance of m.C>`: cosi' `Str(this)` dentro `Print`, o due istanze che si
  riferiscono a vicenda, non fanno cadere l'interprete. Un array che contiene se stesso resta il difetto 61 di `todo.md`: non e' di questa change.
- **D8. Memoria.** Stampare ora puo' eseguire codice e allocare: chi stampa tiene i valori sullo stack (o bloccati) fino alla fine, e `dictObj::print`
  copia le voci prima di percorrerle, perche' `pure` non vieta di modificare un oggetto. `?` compone il testo prima di scriverlo: se un `Print`
  fallisce, la riga non esce a meta'. Prova con il GC a ogni allocazione.
- **D9. verify.** `v.Print()` e' una `str` non nil; con `v` nil certo e' un errore come per gli altri metodi. La forma di `Print` entra in
  `tabellaClasse`. Se il programma o un modulo importato ha una classe con `Print`, stampare un valore che puo' contenerla conta come una possibile
  modifica degli oggetti; altrimenti niente cambia.
- **D10. `native auto`.** `x.Print()` su scalari e contenitori e' `cpl2::rt::print`, come `Str`; per gli oggetti il passo lo fa l'interprete.
- **D11. Costo.** `?` guarda un segno in piu'; chiamate e accessi non cambiano. Da misurare con callgrind su `fib(22)` e sul ciclo di metodi.

## Domande aperte

1. **nil**: errore (proposto) o `"nil"`? Con l'errore `Str(x)` resta la forma che accetta tutto.

Fuori: `Print` con parametri (un formato), la conversione implicita con `+`, un `Print` per gli enum.
