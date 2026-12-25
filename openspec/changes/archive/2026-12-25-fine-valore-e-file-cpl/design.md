# Design

## Che cosa fa il vecchio cpl (letto in `cplmarsh.cpp`, `cplfile.cpp`, `cplenv.cpp`, `utf8utils.cpp`)

- `Save` scrive U+FFFC (byte `EF BF BC`, senza a capo), il valore, `*--*`. Il carattere sta davanti all'**intero valore salvato**, di qualunque tipo: la
  prima riga di un'istanza e' quindi `<U+FFFC>Im.C`. Un'istanza **dentro** un'altra non ce l'ha: `a=Im.C`. Con l'opzione `ansi` non c'e' mai.
- Ci sono **due** righe di fine: `*--*`, scritta da ogni `Save` e controllata da ogni `Retrieve`; `*----*`, scritta da `SaveTerm()` e letta da
  `RetrieveTerm()`. E' la seconda che regge la crescita: `Retrieve` su `*----*` da' `nil`.
- L'intenzione e' di non avanzare (`UGet`), ma la riga "restituita" sta nell'oggetto `CPL_Marsh`, distrutto alla fine di `Retrieve`: in questo sorgente,
  a quanto si legge, la riga va persa e un `RetrieveTerm` successivo non la trova. Non provato: non c'e' un eseguibile. Qui si fa quello che si voleva.

## Decisioni

**D1. `*--*` dopo ogni `Save`.** Una riga, dopo l'ultima del valore, scritta nello stesso colpo. Nessun valore comincia con `*`.

**D2. `Retrieve` la pretende.** Se la riga dopo il valore e' un'altra, o il file e' finito: `Retrieve: d.txt:4: '*--*' expected at the end of the value`.
Un controllo che accetta la mancanza non controlla niente. Costo: i file scritti da cpl2 finora vanno riscritti o completati. *Alternativa*: accettare la
mancanza e lasciare la riga dov'e'; i file di prima si leggono, ma un file troncato dopo un valore semplice passa. Il controllo viene prima degli
invarianti di classe.

**D3. `SaveTerm()` e `RetrieveTerm()`**, due proc di `File` (e `MemFile`). `RetrieveTerm` su un'altra riga: `RetrieveTerm: d.txt:7: '*----*' expected`; alla fine
del file `RetrieveTerm: end of file`. Come nel vecchio cpl non salta i valori rimasti: un programma vecchio che legge un gruppo cresciuto se ne accorge.

**D4. `Retrieve(any fallback)`.** Solo quando la riga corrente e' `*----*`: restituisce `fallback` e lascia la lettura e il conto delle righe dov'erano. `nil`
quando manca, come il vecchio cpl; il nome e' quello di `dict.Get`. Alla fine del file resta l'errore `Retrieve: end of file`: senza `SaveTerm` non si sa se il file
e' piu' vecchio o troncato. Su `*--*` da solo e' `invalid line`: quella riga chiude un valore che `Retrieve` ha gia' letto per intero.

**D5. Restituire la riga.** `fileObj` guarda se il primo carattere e' `*` (`getc`/`ungetc`); solo allora ricorda la posizione (`fgetpos`), legge la riga e, se
e' `*----*`, torna indietro (`fsetpos`); per un `MemFile` e' `pos`. Le altre letture non pagano niente. Su un file che non si riposiziona (una pipe):
errore `Retrieve: <file>: cannot go back`.

**D6. Riconoscere il vecchio formato.** `Retrieve` guarda i primi tre byte della riga: `EF BF BC` = vecchio cpl, per quel valore soltanto, cosi' un file puo'
contenerne di entrambi. Se la riga comincia con il BOM (`EF BB BF`, scritto da `WriteBOM`) lo salta. Nel vecchio formato:

| riga | valore |
|---|---|
| `Nil`, `True`, `False` | `nil`, `true`, `false` |
| `12`, `-7`, `L12` | `int` |
| con `.` (anche `3.`, `1.e+020`) o esponente | `float`; `1.#INF`, `-1.#INF`, `1.#QNAN`, `-1.#IND` e simili: infinito o nan |
| `'testo` | stringa **senza** sequenze `\`: `\` e' un carattere; U+FDEF e' un a capo |
| `#2026-12-20`, `#10:30:00`, i due insieme | come in cpl2 |
| `#--`, `#::`, `#-:` | `nil`: date non valide, che cpl2 non ha |
| `[`, `[]`, `{`, `{}`, `O<n>` | come in cpl2, con la stessa numerazione; la chiave di un dizionario e' `'chiave` |
| `Im.C` ... `I` | l'istanza, con le regole di cpl2 (nomi dei moduli, attributi, invarianti) |
| `Cm.C`, `Bint`, `B[`, ... | errore: `cannot read a class or a type: Cm.C` |

`lettore` tiene un solo `bool vecchio`: cambiano le foglie, non i contenitori ne' le istanze. Una riga nel formato sbagliato (`nil` in un valore vecchio) e' `invalid line`.

**D7. Attributi omessi.** Il vecchio cpl non scrive gli attributi `const` ne' quelli col valore di default: prendono l'inizializzatore della classe di cpl2,
come gia' oggi. Se la classe portata in cpl2 ha un default diverso, il valore cambia: si documenta.

**D8. `SaveHeader`/`RetrieveHeader`** non si fanno: la riga `* --- Header Vers. 1.0` si legge con `Read()`. Fuori anche i file `ansi`.

**D9. `verify`, `nativi/file.cpl`.** Le tre firme (`Retrieve(any fallback)`, `SaveTerm()`, `RetrieveTerm()`), `Retrieve` puo' dare `nil`. `Dict` di un `File` elenca i due nomi nuovi.

## Rischi

- Il vecchio formato e' ricavato dal **sorgente**: nello zip non ci sono file salvati. Le prove usano file costruiti a mano; una prova con un file vero resta
  un compito aperto.
