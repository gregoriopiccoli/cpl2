## Context

```cpp
obj* intObj::div(const obj* o) const {
  if (!is_int(o)) return floatDiv(value,to_float(o,"integer / with a non integer"));
  const intObj* oo=static_cast<const intObj*>(o);
  return new intObj(value/oo->value);          // /0 e INT_MIN/-1: comportamento indefinito
}
```

`idiv` e `mod` sono uguali dopo `check_int`. Il resto delle funzioni di `intObj` lancia
`domain_error` per gli operandi sbagliati, e `main` riporta l'eccezione come errore runtime.

## Decisions

- **Un controllo in ciascuna delle tre funzioni**, dopo il ramo float (che resta IEEE) e prima
  della divisione: `if (oo->value==0) throw domain_error("divisione intera per zero");`. Un
  aiutante inline comune (`divisioneIntera(a,b)` / `restoIntero(a,b)`) tiene la regola in un
  punto, anche per l'overflow.
- **Messaggio unico in italiano** per `/`, `div` e `mod`: `divisione intera per zero`, come i
  messaggi recenti (`index fuori dai limiti`); l'operatore si vede dalla riga riportata.
- **`INT_MIN / -1`**: stesso trattamento del meno unario (`-INT_MIN` fa il giro e resta
  `INT_MIN`): quoziente `INT_MIN`, resto `0`, senza eccezione. Alternativa scartata: un errore
  di overflow, che il resto dell'aritmetica intera (`+`, `-`, `*` fanno il giro) non ha.
- **Costo:** un confronto per divisione, sul ramo intero; nessun effetto su `+ - *` e sul
  dispatch.

## Risks / Trade-offs

- [Un programma che contava sullo `0` di ARM ora si ferma] -> era un valore casuale della
  piattaforma, non un comportamento definito.
