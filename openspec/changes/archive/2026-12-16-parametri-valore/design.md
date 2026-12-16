# Design

## Context

Vedi proposal.md e le note in fondo a `deptypes.cpl` (2026-12-14), di cui questa change sceglie il
significato A. Stato di oggi:

- **Grammatica**: `generic_par ::= ID | ID LT nomtipo_list GT`; i parametri arrivano a
  `parTipoAggiungi(nome, k)` come `"T:k"` (k = vincoli già emessi) e finiscono nell'operando di
  `GENERIC_CLASS "nome T:0 U:1"` (`classeApri`) o `GENERIC_FUNC "T:0 U:1"` (`genericoFunzione`). Gli
  argomenti sono `targ_list` (solo `type`) in `btype`/`nomtipo ::= ... LSQ targ_list RSQ` e nelle
  regole di `ref` (`ref LSQ kwt [COMMA targ_list] RSQ`, `ref LSQ expr COMMA targ_list RSQ`,
  `ref LSQ expr RSQ` = `SLICE`, che su un template istanzia). Un nome come argomento è già `LOAD n`,
  quindi passa il valore.
- **Runtime**: `templateObj` ha `parametri` e `vincoli`; `istanzia` controlla numero, "è un tipo",
  vincoli, poi la cache (sottotipo nei due versi), poi `istanziaClasse` (parametri come primi
  membri costanti, senza tipo dichiarato, in `parametriTipo`) o `istanziaFunzione` (un
  `contestoTipi`). `LOAD_PARTIPO` legge il membro dalla classe della gerarchia
  (`classeDelTemplate`). L'inferenza (`schemaFirma`, `variabileTipo`, `modelloIstanza`,
  `legamiTipo`) lega tipi; `deduciModello` legge i membri parametro della classe istanziata e
  chiama `deduciTipo` su ciascuno.
- **verify**: `vincoliGenerico` somma i `:k`, i nomi dei parametri sono `w.substr(0,w.find(':'))`;
  le generiche senza vincoli entrano in `funcGeneriche` e le loro chiamate sono risolte
  sostituendo i tipi.

Vincolo di progetto: un `.pcd` di ogni versione da 0.0.2 deve girare invariato.

## Goals / Non-Goals

**Goals:**
- riusare la macchina dei generici: un parametro valore è un parametro come gli altri che, nei
  punti dove oggi si chiede "è un tipo?", chiede "sta nel tipo dichiarato?";
- nessun pcode nuovo, nessun costo fuori da dichiarazione, istanziazione e inferenza;
- nessun cambio di versione del p-code.

**Non-Goals:**
- espressioni calcolate negli argomenti, forma implicita, inferenza nei costruttori, significato B
  (vedi proposal, "Fuori da questa change");
- `verify` che ragioni sui valori dei parametri (resta opaco).

## Decisions

### D1. Sintassi: `generic_par ::= type ID`

Si aggiunge la regola accanto alle due esistenti. Dopo un `ID` il token seguente decide: `,`/`]`
(parametro di tipo), `<` (vincolo), un altro `ID` o `.`/`[` (inizio di un tipo nominale). Gli
altri tipi (`int`, `array[...]`, `(int)`...) cominciano con un token che non è `ID`. Il tipo `with`
scritto direttamente (`[int with this>0 dim]`: un'espressione seguita da un `ID`) rischia
conflitti: si prova con lemon; se ne dà, il parametro usa `btype`/`btype not_tipo` invece di `type`
e il `with` passa da un alias (è l'unica forma richiesta dalle spec). **Esito (applicazione)**: lemon non dà conflitti né con `type ID` né con i letterali in `targ`,
anche con il `with` scritto direttamente (`[int with this>0 k]`): nessun ripiego. Alternativa scartata: una
parola chiave (`[T, val int dim]`), inutile se la grammatica regge e diversa dall'esempio.

### D2. Operando: `dim=1`

L'azione di `generic_par ::= type ID` chiama `parTipoAggiungi` con un marcatore di parametro
valore; il p-code del tipo è già stato emesso (un oggetto sulla pila, come un vincolo). Nell'operando
il parametro è `<nome>=1` (`"vector T:0 dim=1"`, `"T:0 n=1"`): `=` distingue il genere, il numero è
quanti oggetti stanno sulla pila (sempre 1, stessa forma di `:k`). I nomi non contengono né `:` né
`=`. Nello scope del compilatore il parametro valore va in `partipo` come un parametro di tipo
(costante, `LOAD_PARTIPO` nei metodi, `LOAD` per nome nelle func) e in un secondo elenco
(`partipoValore`) che serve solo a scegliere il messaggio di `controllaNonParTipo` (`'n' is a value
parameter and cannot be declared`).

**Versioni precedenti**: `pcodeGenericClass`/`pcodeGenericFunc` leggono ogni parola come oggi e
riconoscono `=` in più; un operando senza `=` (tutto il p-code 0.0.2 scritto finora) si legge
esattamente come prima, quindi non serve una tabella di versioni né una traduzione al caricamento.
È lo stesso caso della lettera `P` di `CALL`: il p-code vecchio non contiene mai la forma nuova.
**Niente bump di `PCODE_VERSIONE`.** Un interprete vecchio con un `.pcd` nuovo leggerebbe `dim=1`
come un nome di parametro con zero vincoli (lascia il tipo sulla pila): non è un caso da sostenere,
come per `P`. Test: un `.pcd` scritto dal compilatore di prima (generiche di classe e di func
istanziate) tenuto fra le fixture e confrontato (task 5.2).

### D3. Argomenti letterali: `targ`

`targ_list` passa da `type` a `targ`, con `targ ::= type | INT_CONST | MINUS INT_CONST | STR_CONST |
TRUE | FALSE | DATE_CONST`; le azioni emettono come nelle espressioni (`emitIntConst` per i
controlli dei letterali interi, con il caso `-9223372036854775808` di `emitMenoUnario`;
`emitDateConst`). Nelle regole di `ref` il primo argomento `expr` copre già i letterali
(`f[10]` è `SLICE`, `f[10, int]` è `ref LSQ expr COMMA targ_list`), `kwt COMMA targ_list` prende
i letterali dopo un tipo. Nessuno di questi token comincia un tipo, quindi non ci si aspettano
conflitti; il criterio è lemon senza conflitti. Espressioni calcolate escluse: `(n+1)` in posizione
di tipo è una firma.

### D4. `templateObj`: tipi dei parametri valore

`templateObj` ottiene `vector<obj*> tipiValore` (uno per parametro, `nullptr` per un parametro di
tipo; tracciati). `pcodeGenericClass`/`pcodeGenericFunc` prendono dalla pila, nell'ordine, i
vincoli di ogni parametro di tipo e il tipo di ogni parametro valore.

- **Alla dichiarazione** (`controllaVincoli`, prima di dichiarare il nome) il tipo di un parametro
  valore deve essere ammesso (`tipoValoreAmmesso`, ricorsivo su `NOT`, `UNIONE`, `WITH` sulla base):
  generi `INT`, `STR`, `BOOL`, `DATE`, `DATETIME`, `CLOCKTIME`, `ENUM`; altrimenti `<parola> m.v:
  <tipo> cannot be the type of a value parameter` (`nomeArgomento`). Un template come tipo dà
  `erroreGenerico` come per i vincoli.
- **`istanzia`**: il controllo "è un tipo" e i vincoli restano per i parametri di tipo; per un
  parametro valore `staIn(tipo, argomento, verifica{regolaIs, intp=interpCorrente})`, cioè le
  regole di `is` con il predicato `with` eseguito; altrimenti `... : <valore> is not a valid value
  for <tipo> <nome>`. Un valore che non appartiene comprende un tipo passato al posto del valore
  (`str` non è un `int`). Il controllo viene dopo il controllo dei segnaposto (D7) e prima della cache.
- **Cache**: per posizione, parametro di tipo come oggi; parametro valore con `valoriUguali(a,b)`:
  `a->tipoDi()==b->tipoDi()` e `eq` vero (enum per identità, stringhe, date, interi). Stesso
  helper per i legami dell'inferenza.
- **Nome**: `stampaArgomento(i, a)`: per un parametro valore `print()` del valore, una stringa fra
  `"` (`strObj`); per un tipo `nomeArgomento`. `print()` del template mostra `int dim` per un
  parametro valore (`stampaTipo` del tipo).
- **Membro**: `istanziaClasse`/`istanziaFunzione` aggiungono il parametro valore con il suo tipo
  dichiarato (i parametri di tipo restano senza), costante, e in `parametriTipo`, così
  `expandBaseClasses`, `Dict`, `LOAD_PARTIPO`, `classeDelTemplate` e `deduciModello` non cambiano.

Alternativa scartata: un oggetto "argomento valore" che avvolge il valore per farlo sembrare un
tipo; complica stampa, membro e inferenza senza vantaggi.

### D5. Messaggi

Tutti in inglese, sul modello di quelli esistenti: `class m.v: float cannot be the type of a value
parameter`, `class m.vector: "dieci" is not a valid value for int dim`, `cannot infer n of proc
m.p: 10 and 20` (il formato attuale di `lega`, con i valori stampati come nel nome), le due
ridefinizioni (D8). Il messaggio d'uniformità "più parlante" proposto nelle note (`p: b is
vector[int,20], but n is 10 from a`) è scartato: richiederebbe di portare in `lega` quale parametro
ha dato ogni legame, per un guadagno piccolo; il formato attuale è coerente con i tipi.

### D6. Il parametro nel corpo: niente di nuovo

Il compilatore tratta `dim` come `T` (D2): nei metodi `LOAD_PARTIPO "vector dim"`, nelle func `LOAD
dim` dal `contestoTipi`, nei metodi generici `LOAD_PARTIPO "n"`. L'assegnazione è già rifiutata da
`controllaAssegnabile` (parametri costanti). Nelle func pure è già una lettura ammessa.

### D7. Inferenza

- `schemaFirma` lega anche un parametro valore a una `variabileTipo`, con un flag `valore=true`. Il
  segnaposto resta di genere `SEGNAPOSTO`, così `contieneSegnaposto` riconosce `vector[T,n]` e
  `istanzia` restituisce un `modelloIstanza` prima di qualunque controllo (anche quello del valore).
- `legamiTipo::deduci` (valore di un argomento contro il tipo del parametro): una `variabileTipo`
  di valore scritta direttamente come tipo di un parametro (`n x`, privo di senso) non lega nulla;
  l'istanziazione darà poi l'errore del tipo del parametro.
- `legamiTipo::deduciTipo` (da `deduciModello`, con `S` = il membro della classe istanziata): una
  `variabileTipo` di valore lega `S`, che lì è il valore (10).
- `lega(k, x)`: per un parametro valore confronto con `valoriUguali`, niente allargamento
  `int`/`float`, conflitto `cannot infer n of ...: 10 and 20` (valori stampati come in D4).
- Un argomento concreto di un modello (`vector[int,10] a` in una generica con `T` da dedurre) non
  si confronta: `deduciTipo` con un `P` che non è un tipo non fa nulla, come oggi; se la classe non
  coincide il controllo dei parametri con `-c` lo rifiuta.

Il caso int/float per i tipi dentro un modello resta com'è (Non-Goal, segnalato in AGENTS.md).

### D8. Ridefinizione dei metodi generici

In `expandBaseClasses`, nel blocco "due template" che già confronta numero di parametri e vincoli:
per ogni posizione, se uno dei due ha `tipiValore[i]` e l'altro no, `p has a value parameter n in
m.A but not in m.B` (il nome è quello del parametro valore, da chi ce l'ha; se è la ridefinizione ad
averlo si scambiano le classi nel messaggio); se entrambi, i tipi devono essere uguali (`sottotipo`
nei due versi), altrimenti `the value parameter n of p is int in m.A but str in m.B`. Il confronto
dei vincoli salta le posizioni valore.

### D9. verify

- `vincoliGenerico` conta anche i `=k` (gli oggetti sulla pila).
- Nomi dei parametri in `Unita::parTipo`: `w.substr(0, w.find_first_of(":="))`.
- Una func generica con un parametro valore non entra in `funcGeneriche` (come una con vincoli):
  chiamate non risolte. Nel corpo il parametro valore è un nome dichiarato con un valore opaco
  (nessun obbligo `name n`). Test `test/verifica/parametri_valore.cpl` + `.ver`.

## Risks / Trade-offs

- [Conflitti lemon con `type ID` o con `targ`] → si prova per primo (task 2.1); ripiego `btype ID` e
  `with` via alias (D1); per `targ` ripiego: letterali solo in `btype`/`nomtipo`, non dopo `kwt`.
- [Un interprete vecchio legge male un `.pcd` nuovo] → accettato come per `P`; nessun requisito di
  compatibilità in avanti.
- [`gcc` cambia l'inlining sul percorso di chiamata toccando `templateObj`/`istanzia`] → nessuna
  modifica a `procObj::call`, `initParms`, `run`; misura callgrind prima e dopo (task 1.1, 6.3).
- [Stringhe con `"` nel nome dell'istanziazione] → stampate così come sono: solo estetica.
- [Il valore `with` gira all'istanziazione e può lanciare] → l'errore esce da `istanzia` prima della
  cache, sulla riga dell'istanziazione, come un vincolo violato.

## Migration Plan

Niente da migrare: sorgenti e `.pcd` esistenti girano invariati, il p-code dei sorgenti senza
parametri valore è identico byte per byte (verificato con `cmp`).
