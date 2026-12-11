# Design

## Context

Motivazione: vedi proposal.md. Lo stato attuale rilevante:

- **Dichiarazione.** I vincoli si compilano come p-code di tipi prima di `GENERIC_CLASS` /
  `GENERIC_FUNC` (operando `"T:k U:j"`, `k` vincoli per parametro). `pcodeGenericClass::exec` e
  `pcodeGenericFunc::exec` creano il `templateObj`, copiano i vincoli dalla pila in
  `templateObj::vincoli` (un vettore per parametro), dichiarano il nome e tolgono i vincoli dalla
  pila. Nessun controllo sui vincoli.
- **Istanziazione.** `templateObj::istanzia` controlla `sottotipo(argomento, vincolo)` per ogni
  vincolo. Un template come vincolo non ha sottotipi (rifiuta tutto); un valore che non è un tipo dà
  `does not satisfy the constraint 3`; un `withType` è sottotipo solo di sé stesso (`sottotipo`: "with
  uguali solo per identità").
- **Ridefinizioni.** `classObj::expandBaseClasses` (a `ENDCLASS`), per un nome proprio che c'è anche in
  una base diretta, controlla oggi che i due siano metodi e che siano generici tutti e due o nessuno
  (`templateDiMetodo()`); `daDove` dà la classe che definisce la versione della base. La versione
  vista nella base diretta è già la sua ridefinizione più recente, quindi il confronto con le basi
  dirette basta (ogni base è stata controllata a sua volta).
- Le dichiarazioni (`class`, `func`, `proc`) non possono stare in un `try`: un errore alla
  dichiarazione si prova solo con un programma che si ferma.

## Goals / Non-Goals

**Goals:**
- un vincolo insoddisfacibile o malformato è un errore alla dichiarazione, con un messaggio chiaro;
- le ridefinizioni dei metodi generici possono allargare i vincoli ma non restringerli, e hanno lo
  stesso numero di parametri di tipo;
- nessun costo su chiamate, istanziazioni e p-code.

**Non-Goals:**
- `T<pila>` come "una qualunque istanziazione di `pila`";
- vincoli che nominano i parametri (`[T<comparabile[T]>]`);
- vincoli scritti come tipi non nominali (`[T<float>]` resta un errore di sintassi: si passa da un
  alias);
- controllare i vincoli di un metodo generico contro un'interfaccia `<I>` (le interfacce non
  controllano le firme);
- avvisi su `inherited(x)` oltre il vincolo della base (dipende dagli argomenti della chiamata).

## Decisions

### D1. Il controllo alla dichiarazione: `controllaVincoli(templateObj*)`
Una funzione `noinline`, chiamata da `pcodeGenericClass::exec` e `pcodeGenericFunc::exec` dopo aver
riempito `vincoli` e prima di `context->add`: se fallisce il nome non viene dichiarato. Per ogni
vincolo `V` visita `V`, le alternative di un'unione (`orType::alts`) e la base di un `T!`
(`notType::inter`):
- `templateObj` → `erroreGenerico()` del template del vincolo (`class m.pila is generic: give its
  type arguments`);
- non un tipo (`comeTipo()==nullptr`) e non `any` (`theNil`, che è un tipo) → `<parola> <nomeLungo>:
  <V print> is not a type`, il messaggio dell'argomento di tipo che non è un tipo;
- genere `WITH` → `<parola> <nomeLungo>: a with type cannot be a constraint`.

La riga dell'errore è quella della dichiarazione (il `LINE` prima dei vincoli). I vincoli restano
sulla pila: l'eccezione la tronca come per ogni errore. Il `templateObj` non dichiarato resta senza
riferimenti e lo raccoglie il GC.

### D2. Le ridefinizioni a `ENDCLASS`
In `expandBaseClasses`, nel ramo "nome proprio ridefinito" dopo il controllo "generico da una parte
sola", quando i due sono template (`esistente` della classe, `v` della base `d`):
1. `parametri.size()` diversi → `class <C>: <m> takes <n> type parameters in <daDove(v)> but <k> in
   <C>`;
2. per ogni parametro `i` e ogni vincolo `W` di `esistente->vincoli[i]`: se nessun `V` di
   `v->vincoli[i]` ha `sottotipo(V, W)` → `class <C>: the constraint <nomeArgomento(W)> of <nome del
   parametro della ridefinizione> in <m> is narrower than in <daDove(v)>`.

Un vincolo della base senza corrispondenti nella ridefinizione va bene (la ridefinizione è più
larga), e così una ridefinizione senza vincoli. Nessun vincolo nella base e uno nella ridefinizione
è "più stretto". Il controllo è sufficiente, non necessario: con vincoli che sono nomi di classi o
alias il caso perso (un vincolo implicato dall'intersezione di più vincoli della base) non si
presenta in pratica.

In una classe generica i vincoli dei metodi sono quelli dell'istanziazione (il corpo gira per ogni
istanziazione), quindi `[U<T>]` si confronta con il `T` effettivo.

### D3. Test
Gli errori alla dichiarazione e a `ENDCLASS` non stanno in un `try`: vanno nei fixture `_err`
compile-only (uno solo non preso per file, gli altri nei commenti, verificati a mano come da
convenzione). I casi positivi (vincolo più largo, tolto, istanziato, unioni di classi) e
`inherited(x)` oltre il vincolo della base (un errore di chiamata, che un `try` prende) vanno nei
fixture completi.

## Risks / Trade-offs

- **Programmi che oggi si dichiarano e smettono di farlo:** un template, un valore o un `with` come
  vincolo, e le ridefinizioni più strette. Erano già inutilizzabili (il vincolo non si soddisfaceva,
  o la chiamata attraverso la base falliva); un modulo che dichiarava questi template senza usarli
  ora si ferma alla dichiarazione.
- **`inherited` oltre il vincolo della base** resta un errore a runtime: è il prezzo di permettere
  vincoli più larghi.
