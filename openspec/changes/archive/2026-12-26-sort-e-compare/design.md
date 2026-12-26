# Design

## Decisioni
- **D1. La dichiarazione e' obbligatoria** (confermato). `Sort(f)` vuole una func che dichiara `<Compare[X]>`, controllata sempre, come ogni argomento di un built-in. Se l'array e' marcato `array[S]`, `S` deve essere un sottotipo di `X`: un `Compare[Persona]` ordina un `array[Studente]`. Un array aperto accetta ogni `Compare[X]`; se un elemento non e' un `X` lo dice, con `-c`, la chiamata del confronto. Un metodo legato a un'istanza non puo' dichiararlo: non si puo' passare.
- **D2. Il risultato e' l'array stesso**, come nel vecchio cpl (`d.Keys().Sort()`). `b := a.Sort()` quindi non copia: per una copia `a.Clone().Sort()`. Va detto nel manuale.
- **D3. L'ordine e' stabile** (merge sort su una copia degli elementi). Un confronto incoerente da' un ordine qualunque, ma finisce sempre e non perde elementi. La copia si scrive nell'array solo alla fine, quindi un errore nel confronto lascia l'array com'era.
- **D4. Ordine naturale**: quello di `<`; `nil` per primi, come nel vecchio cpl, e `nan` per ultimi. Valori che `<` non confronta (istanze, bool, enum, `1` con `"a"`) danno l'errore di `<`. Con una funzione anche i `nil` li confronta lei: chi non li vuole dichiara `<Compare[int!]>` e ordina un `array[int!]`.
- **D5. Il valore del confronto** deve essere -1, 0 o 1, sempre controllato: `Sort: the comparison gave 5, expected -1, 0 or 1`. Il vecchio cpl guardava solo il segno, quindi un confronto scritto `a - b` va cambiato.
- **D6. Un confronto e' `pure`**, perche' lo e' l'astratta: non puo' assegnare variabili mentre l'array si ordina. Puo' pero' ancora modificare un oggetto ricevuto: se la lunghezza dell'array cambia, l'errore e' `Sort: the array was modified by the comparison`.
- **D7. Le tre leggi**: `valori` (-1, 0 o 1), `opposti` (`compare(a, b) = -compare(b, a)`, da cui `compare(a, a) = 0`) e `transitiva`. Con queste anche "uguale" e' coerente: se `a` e `b` sono uguali si confrontano allo stesso modo con ogni `c`.
- **D8. `Compare` e' scritta in cpl2**, non in C++: un piccolo sorgente (`predefiniti.cpl`) il cui p-code sta in un file generato e committato, come `cpl2.c`, cosi' l'interprete si costruisce anche senza `make`. Una prova controlla che sia aggiornato. Si carica in un modulo interno alla prima lettura di `Compare`; se complica la lettura dei nomi, all'avvio, misurando il costo. Un nome `Compare` del programma nasconde quello predefinito, come per ogni built-in.
- **D9. Una legge generica** e' la solita funzione nascosta `law.f.nome` preceduta da `GENERIC_FUNC`: nessun pcode nuovo. I parametri di tipo si abbinano per posizione a quelli di `f`, e il compilatore ne controlla il numero. L'istanziazione di un'astratta ricorda la generica e gli argomenti; il test istanzia con quelli ogni legge. Una legge senza `[T]` su una func generica vale per ogni istanziazione.
- **D10. `verify`**: la dichiarazione `<Compare[X]>` si legge dal p-code; l'obbligo `argument order of array.Sort` e' `proved` o `refuted` quando i tipi si conoscono. `Sort` conta come una modifica dell'array (`modifiable`), non ne cambia la lunghezza, e il risultato e' lo stesso oggetto. Che l'array sia ordinato non e' un fatto noto, e le leggi generiche non sono ipotesi.
- **D11. `native auto`**: `Sort` e' un passo dell'interprete.

## Rischi
- `tracciaBlocchi` riconosce la legge con un corpo dalla parentesi che chiude i parametri: `[T]` prima del nome non deve confonderla.
- Il confronto esegue codice e puo' far partire il GC: gli elementi copiati devono essere raggiungibili fino alla fine. Provare con l'interprete che raccoglie a ogni allocazione.
- Una seconda chiamata nel percorso caldo puo' cambiare l'inlining: misurare con callgrind.

## Non incluso
Metodi come confronti, `Sort` per chiave, ordine inverso con un parametro, `Compare` come metodo speciale delle classi, leggi generiche come ipotesi di `verify`, `test max for each` su una func generica senza argomenti di tipo.
