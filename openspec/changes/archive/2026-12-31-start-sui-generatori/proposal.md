## Why
Per far produrre dei valori a un thread oggi si scrive una proc che riceve il canale, spedisce e lo chiude, anche quando c'e' un errore. Un generatore che fa la stessa cosa esiste gia', ma `start` lo rifiuta. E chi dimentica `Close()`, o si ferma prima, lascia chi legge con `all threads are waiting` al posto dell'errore vero.

## What Changes
- `start g(x)`, con `g` generatore, esegue il corpo in un thread e da' un `channel[T]`: ogni `yield` spedisce il suo valore.
- Il canale si chiude da solo quando il corpo finisce.
- Un errore del corpo arriva a chi legge, dopo i valori prodotti prima, con la riga del corpo.
- Chi legge e chiude, o non usa piu' il canale, ferma il generatore al prossimo `yield`, in silenzio.

```
func ordine leggiOrdini(str! nome) generator
  for each str! riga in file.Open(nome)
    yield ordine(riga)
  end
end

for each ordine o in start leggiOrdini("a.txt")
  registra(o)
end
```

E una catena, uno stadio per thread:

```
for each ordine o in start valida(start leggiOrdini("a.txt"))
```

## Impact
- Nessuna sintassi, nessun pcode, nessuna versione nuova: `start g(x)` si compila gia', e si ferma a runtime con `is a generator`.
- Spec: un requisito cambiato in `threads`, requisiti nuovi in `threads`, `channels`, `object-handover`, `contract-verifier`.
- Codice: `turni.cpp`, `interpreter.cpp`, `verify.cpp`, manuali. In `native auto` il corpo tradotto resta quello di adesso.
- I calcoli non vanno piu' veloci: gira un thread alla volta. Si sovrappongono le attese: leggere un file di rete mentre si scrive altrove.
- Fuori da qui: catene parallele scritte senza `start` (`parllelism.cpl` 11.5), scegliere la capienza del canale nello `start`.
