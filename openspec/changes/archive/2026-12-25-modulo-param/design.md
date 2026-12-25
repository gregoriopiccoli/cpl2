## Com'era
Nella guida `Param(0)` e' "il nome del programma". Nel sorgente (`CPLHostApp::Param`) la numerazione e' quella di tutta la riga: con `cpl conta dati.txt -v`, `Param(0)` e' l'interprete, `Param(1)` e' `conta`, `Param(2)` e' `dati.txt`. `Count()` conta anche il nome del programma e vale `2`. L'interprete prendeva le sue opzioni in qualunque punto della riga e ignorava quelle che non conosceva, quindi un programma non poteva avere una sua opzione `-typecheck`.

## Decisioni

### D1. Dopo il nome del programma, tutto e' del programma
`./interpreter -c conta dati.txt -v`: `-c` e' dell'interprete, `dati.txt` e `-v` del programma. E' la regola di Python e di Node, e lascia al programma ogni opzione, anche `-c` e `-h`.

Costo: oggi `./interpreter prog -c` accende il controllo dei tipi, e con questa regola `-c` diventa un argomento. Nei manuali c'e' un solo esempio cosi' (`docs/leggi in cpl2.md`), nelle spec sei scenari. Per non far passare la cosa in silenzio c'e' D2.

Alternativa scartata: gli argomenti solo dopo `--` (`./interpreter prog -- dati.txt -v`). Non cambia niente di oggi, ma ogni riga si allunga e chi dimentica `--` ha le istruzioni d'uso. Anche `--` dopo il nome del programma e' un argomento come gli altri.

Con `-i prog a b` gli argomenti valgono anche nella sessione; con `-b` a ogni giro. `-i` senza programma non ne ha. Con `-t` niente cambia.

### D2. La nota
Se c'era almeno un argomento e nessuno ha importato `param`, alla fine su stderr compare `note: prog does not import param: its arguments are ignored: -c`. Il codice di uscita non cambia.

### D3. I numeri di `Param` e `Count` sono quelli del vecchio interprete
`Param(1)` e' il programma e `Param(2)` il primo argomento; `Count()` comprende il programma. Seguire la guida (`Param(0)` = programma) renderebbe sbagliati di uno, senza errori, tutti i programmi portati dal vecchio cpl. Le opzioni dell'interprete, che nel vecchio comparivano con `full := true`, qui non ci sono.

Con `./interpreter -c conta dati.txt -v altro`:

| | `full := false` | `full := true` |
|---|---|---|
| `Count` | `3` | `4` |
| `Param(0)` | l'interprete | l'interprete |
| `Param(1)` | `conta` | `conta` |
| `Param(2)` | `dati.txt` | `dati.txt` |
| `Param(3)` | `altro` | `-v` |
| `Param(9)` | `nil` | `nil` |

### D4. `Args()` per i programmi nuovi
`param.Args()` da' `["dati.txt", "-v", "altro"]`, senza interprete e programma. Si scorre con `for each` e si conta con `.Len`. E' un array nuovo a ogni chiamata.

### D5. `Opt` e `Val`
- `Opt("v")` e `Opt("-v")` cercano l'argomento `-v` intero. Senza trattino si accetta anche la forma lunga: `Opt("verbose")` trova `-verbose` e `--verbose`.
- `Val("o")` da' il testo dopo il nome: `-o=x` e `-ox` danno `x`, `-o` da solo `""`, assente `nil`. Il vecchio cpl prendeva il primo argomento che comincia con `-o`, quindi `-output=x -o=y` dava `utput=x`. Qui si cerca prima un argomento `-o` intero o `-o=...`, e solo dopo la forma attaccata.
- `-o x`, con lo spazio, non e' riconosciuto: `x` resta un argomento a parte, come nel vecchio.
- Il valore e' testo: un numero si ottiene con `IntVal(param.Val("n"), 10)`, che va bene anche se l'opzione manca.
- Un nome vuoto e' un errore: `Opt: name cannot be empty`.

### D6. `RunningProgram` e `WorkingPath`
Percorsi assoluti: il file dell'interprete, e la directory del programma principale con la barra finale (`/home/x/prog/`), cosi' si attacca il nome di un file. Senza programma (`-i`) e' la directory corrente.

### D7. Le funzioni sono pure
Gli argomenti non cambiano mentre il programma gira: si possono usare in un `pre` e in una func `pure`, a differenza di `time` e `file`.

### D8. `verify`, `elaborate`, C++
- `verify`: gli argomenti sono ignoti. `Param`, `Val` possono essere `nil`; `Opt`, `Count`, `Args`, `RunningProgram`, `WorkingPath` no; `Count` e' almeno `0`.
- `elaborate` esegue il programma senza argomenti; `param` non e' un modulo pericoloso.
- `native auto`: passi dell'interprete.

### D9. Codifica
Gli argomenti sono UTF-8 come arrivano dal sistema. Su Windows si leggono con `GetCommandLineW`; da provare li', come per gli altri moduli.

## Non fatto
La descrizione delle opzioni con l'aiuto generato, i caratteri jolly espansi su Windows (il vecchio cpl lo faceva), un codice di uscita scelto dal programma.
