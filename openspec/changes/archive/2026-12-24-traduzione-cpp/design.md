## Context

Il compilatore non costruisce un albero: le azioni della grammatica emettono direttamente il p-code. Non conosce
i tipi delle espressioni. Una func `native ...` contiene gia', nel `.pcd`, il corpo cpl2 fra `NATIVE` e la sua
etichetta.

Provato prima di scrivere, con un prototipo (`esempi/prototipo.py`, 200 righe) che traduce il p-code:
- 12 func (ricorsione, cicli, `switch`, `and`/`or`, stringhe, `nil`, contratti) tradotte e compilate; 359 righe
  di uscita uguali a quelle di cpl2, di cui 60 errori con lo stesso messaggio;
- la grammatica con `native auto` e `native auto ...`: zero conflitti lemon;
- i tempi, su questa macchina, contratti compresi:

| | cpl2 | C++ tradotto |
|---|---|---|
| `fib(32)` | 873 ms | 19 ms |
| `primi(200000)` | 700 ms | 9 ms |
| `collatz` da 1 a 30000 | 337 ms | 8 ms |
| 5 milioni di giri con `float` | 720 ms | 10 ms |
| `contaVocali`, 5120 caratteri, 20 volte | 1028 ms | 184 ms |

Con le stringhe si guadagna meno: il tempo va nel contare i caratteri UTF-8, che era gia' C++.

## Goals / Non-Goals

**Goals:**
- tradurre func e proc di calcolo su `int`, `float`, `bool`, `str`;
- lo stesso risultato e gli stessi errori di cpl2;
- dire con chiarezza perche' un corpo non si traduce.

**Non-Goals:**
- array, dict, tuple, date, enum e istanze, anche solo come variabili locali: sono la change seguente, e la piu'
  utile dopo questa;
- metodi, generiche, parametri `@` e variadici;
- variabili del modulo, `?`, `try`/`catch`, `import` diversi da `math`;
- compilare il C++ da `--jit` o dal compilatore.

## Decisions

### D1. Si chiede con `native auto`
`native ...` vuol dire "il C++ lo scrivo io"; `native auto` "scrivilo tu dal mio corpo". Serve una parola: se il
compilatore traducesse ogni `native ...`, il suo corpo si scontrerebbe con quello scritto a mano.

`auto` non diventa riservata: vale solo dopo `native`. Il corpo sta sotto la firma e finisce con `end`, cosi' una
func esistente si traduce aggiungendo due parole; `native auto ...` lo mette altrove. Il `.pcd` e' identico a
quello di `native ...` con lo stesso corpo.

Alternativa scartata: un'opzione che traduce tutto il possibile. Non si saprebbe, leggendo il sorgente, che cosa
gira in C++, e una modifica al corpo potrebbe escludere una func in silenzio.

### D2. Si traduce il p-code, non il sorgente
Il traduttore (`traduci.c`) legge i pcode del corpo appena emessi. La pila diventa variabili C++ (`s0_i`,
`s1_f`), le etichette diventano `goto`. Un albero sintattico avrebbe dato un C++ piu' leggibile, ma chiede di
riscrivere le azioni della grammatica e di ripetere il significato di ogni costrutto; il p-code ha gia' deciso
ordine di valutazione, cortocircuiti, blocchi e nomi nascosti. Il C++ generato non e' fatto per essere letto: ogni
riga porta in un commento la riga del `.cpl`.

Le variabili si dichiarano tutte in testa, perche' in C++ un `goto` non puo' saltare una dichiarazione.

### D3. I tipi si ricavano eseguendo il p-code sui tipi
Ogni variabile ha il tipo dichiarato; ogni posizione della pila ha `int`, `float`, `bool`, `str`, con o senza
`nil`. Dove due rami si uniscono il tipo e' quello comune (`int` e `nil` danno `int` con `nil`); se non c'e'
(`iif(c, 1, "a")`), il corpo non si traduce. `iif(c, 1, 2.0)` e' escluso: in cpl2 il valore e' `int` o `float`
secondo il ramo, e la divisione cambia.

Un tipo sbagliato certo (`var int! k := "a"`) e' un errore di traduzione. Un `nil` possibile in un tipo con `!` si
controlla a runtime. Per lo stesso motivo non si traduce `math.Pow` fra due `int` con un esponente non scritto
direttamente: il risultato e' `int` o `float` secondo il valore.

### D4. Il comportamento e' quello di `-c`
Il C++ non puo' tenere una stringa in un `int`: i controlli di tipo ci sono sempre. L'unica differenza e' quindi
fra il C++ e cpl2 **senza** `-c`: `var int! z := nil` senza `-c` passa, in C++ e' `z: value nil is not compatible
with type int!`. Una func che finisce senza assegnare `result` torna invece `nil` senza `-c`, come in cpl2: lo
controlla l'interprete, alla riga dell'`end`.

Altre differenze, rare: una func dichiarata piu' avanti e chiamata prima della sua dichiarazione (in cpl2 `name not
found`), il segno di un `nan` nella stampa.

### D5. Ogni operazione e' quella dell'interprete
- `int`: `+ - *` controllati, `/ div mod` con i casi zero e `-1`, stessi messaggi.
- `float`: `gcc` su ARM fonde `a*b+c` in un'istruzione sola e cambia l'ultima cifra. Provato: la somma di 19
  termini dava `0.4115226337448559` invece di `0.411522633744856`. Il file generato disattiva la fusione
  (`#pragma GCC optimize("fp-contract=off")`, e il pragma standard per `clang`) e con `-ffast-math` non si
  compila (`#error`).
- `str` e `math`: il codice dei metodi si sposta dall'interprete in `cpl2_testo.h` e `cpl2_math.h`, inclusi da
  tutti e due. Due copie divergerebbero. Le funzioni piu' calde dell'interprete non sono toccate; si controlla con
  callgrind.

### D6. Interfaccia versione 2: riga e valore degli errori
Oggi un errore del C++ e' un testo, con la riga della dichiarazione. Per un corpo tradotto non basta: provato
sugli esempi, `raise("voto negativo")` non e' piu' preso da `catch (str s)`, e un trabocco indica la riga
sbagliata.

Le strutture della versione 1 non si toccano. Una libreria che dichiara la versione 2 riceve una struttura che
**comincia** con `cpl2_call` e aggiunge una funzione, `raise(ctx, riga, valore, messaggio, n)`: `valore` manca per
un errore a runtime, `messaggio` c'e' sempre: se `raise` non lo da' lo calcola il C++, con la stessa funzione che
stampa i `float` nell'interprete. `--native` dichiara la
versione 2 solo se c'e' almeno una func `native auto`: le altre librerie restano alla 1. Un interprete vecchio
rifiuta la 2 con il messaggio di oggi e usa il corpo cpl2.

### D7. Le chiamate fra func tradotte eseguono i contratti
In cpl2 `fib(n - 1)` riesegue `pre` e `post`; il C++ tradotto fa lo stesso, chiamando una funzione che li contiene.
Costa: `fib(32)` passa da 3 a 19 ms. Saltarli darebbe risultati diversi quando un contratto e' falso solo
nella ricorsione. Un contratto che non si traduce rende intraducibile solo chi chiama quella func. Il
corpo e i `post` sono due funzioni C++: un `post` che legge un parametro riassegnato dal corpo vedrebbe il valore
vecchio, e quindi non si traduce.

Una func `native auto` puo' chiamare ogni func o proc `native` del modulo, anche scritta a mano, e solo
quelle. Le chiamate sono risolte per nome: i nomi dichiarati da `func` sono costanti.

### D8. Un corpo intraducibile e' un errore, ma solo con `--native`
`errori.cpl:7: native 'a': cannot translate: 'contatore' is a module variable`. Conta come errore e i file C++ non
si scrivono; il `.pcd` si', ed e' valido. Una nota sarebbe facile da non vedere, e la func resterebbe lenta. Si
segnala un motivo per func, il primo. Senza `--native` non si dice niente: chi usa solo cpl2 non deve
preoccuparsene.

### D9. Costanti del modulo
Si leggono le `const` gia' dichiarate con un valore scritto direttamente (`const int! LIMITE := 1000`): il valore si
copia nel C++. Una costante calcolata non si traduce. Se si cambia il valore bisogna rifare la libreria, e la
firma e' la stessa: l'interprete non se ne accorge da solo. Per questo vale anche D10.

### D10. L'impronta del corpo
Cambiando il corpo cpl2 senza rifare la libreria si eseguirebbe la versione vecchia, senza avvisi. Con le func
scritte a mano e' inevitabile; qui no. La firma nella tabella della libreria e nell'operando di `NATIVE` diventa
`func int! (int!) #3f2a91c0`: un'impronta di corpo, contratti, costanti e func chiamate. Se non coincide vale la
regola delle firme diverse: una nota e il corpo cpl2. Nel messaggio l'impronta non si mostra: `native 'fib': the
cpl2 body has changed: the cpl2 body is used`.

L'impronta non dipende dai numeri di riga ne' dalle etichette: spostare la func non obbliga a rifare la libreria.
Le righe degli errori possono allora essere vecchie, finche' non si ricompila.

### D11. `verify`
Non cambia. Verifica il corpo cpl2, e qui il C++ viene da quello: `proved` vale per entrambi, a meno di errori
del traduttore.

## Risks / Trade-offs

- [Il traduttore sbaglia e le due versioni divergono] -> `native_test.sh` esegue ogni esempio con e senza libreria
  e confronta le uscite; in piu' un generatore di func casuali, con seme fisso, confronta valori, messaggi e
  righe.
- [Senza container molte func restano fuori] -> vero: un crivello o un ordinamento non si traducono. Si e'
  preferito provare prima la struttura su valori semplici.
- [Spostare i metodi di `str` cambia l'inlining di `run()`] -> e' gia' successo; si misura con callgrind prima e
  dopo.
- [Confronto fra stringhe] -> scrivendo il codice condiviso e' emerso un difetto dell'interprete: `"a" < "c"` dava
  `false`, perche' il risultato di `compare` si confrontava con `-1` e `1`. Corretto (`test/uguaglianza.cpl`).
- [Ricorsione infinita] -> fa cadere il programma, come gia' succede oggi in cpl2.
- [`math` dipende dalla libreria del sistema] -> interprete e libreria usano la stessa sul computer dove girano.
- [Windows] -> non provato, come `librerie-native`.
