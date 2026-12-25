# Design

**D1. La riga** e' `* --- <header> Vers. <major>.<minor>`, come nel vecchio cpl. Comincia con `*`: nessun valore di `Save` comincia cosi'. In lettura si cerca
l'**ultimo** ` Vers. `, quindi il nome puo' contenerlo. Il vecchio cpl accettava qualunque riga con ` Vers. `; qui servono anche l'inizio `* --- ` e due numeri interi.

**D2. Versioni compatibili** (la regola del vecchio cpl): stesso nome, e `major` del file minore di quello chiesto, oppure uguale con `minor` del file non maggiore.
Un programma legge i file della sua versione e di quelle prima.

**D3. Errori di `RetrieveHeader`**: `RetrieveHeader: d.txt:1: wrong header: expected "Magazzino"`, `... wrong major version: 3, expected at most 2`, `... wrong minor
version: 2.5, expected at most 2.1`; alla fine del file `RetrieveHeader: end of file`. Con `raiseerror := false` danno tutti `false`. La riga e' comunque
consumata, come nel vecchio cpl: per guardare senza leggere c'e' `QueryHeader`.

**D4. `QueryHeader`** legge la prima riga del file, dovunque sia la lettura, e la rimette dov'era, con il conto delle righe. Se non e' un'intestazione (o il file e'
vuoto) da' `false` e non tocca le variabili. Un parametro non passato si ignora.

**D5. Il BOM.** Il vecchio `SaveHeader` lo scriveva; cpl2 no, come per U+FFFC. In lettura si salta, quindi le intestazioni dei vecchi file si leggono.

**D6. `SaveHeader`** rifiuta cio' che non si rileggerebbe: un nome con un a capo o un ritorno carrello, un numero negativo.

**D7. Riferimenti nei built-in.** Macro `P_REF_STR(nome)`, `P_REF_INT(nome)`; nel corpo un `refObj*`, `nullptr` se non passato. Controlli e messaggi di `legaPassato`: `by
reference: pass @name`, tipi uguali. Una chiamata con `@` passa gia' da `callPerNome`. La firma stampa `str@ header`.

**D8. `verify`**: i metodi di un `File` non sono risolti, quindi basta la tabella delle firme; una chiamata a un built-in con riferimenti sarebbe comunque opaca e
rende arbitrarie le variabili passate.
