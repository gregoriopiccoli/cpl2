DA FARE: (26)

31. semplificare raise con una cosa del tipo "check 0<=l<dim : 'Out of bound'"
30. implementare il verifier che cambia le call mettendo il flag "non controllato"
29. ribaltamento x! anche nei costruttori tipizzati (array[int](a!), dict[int](d!)), se servira'
28. le altre proprieta' dei built-in come accessori get_X (Year, Month, Day, DayOfWeek, DayOfYear,
    IsLeapYear, DaysInMonth, Hour, Minute, Second, Millisecond, Date, Time, Value, Message,
    Module, Line); un messaggio piu' chiaro di "call (with interpreter) not implemented" quando
    si chiama un valore non chiamabile (es. s.Len())
27. accessori get_X/set_X anche sul nome nudo X nei metodi (ora solo o.X e this.X), e una coppia
    get/set che soddisfa un campo di un'interfaccia <a> (purelexical.cpl 1347)
26. le istanze come chiavi di dict: la chiave e' il print(), e tutte le istanze di una classe
    stampano `<instance of m.C>`, quindi finiscono sotto la stessa chiave
13. fare ridefinizione di variabili (cambio tipo)

FATTO:

34. verify: un "pre of f" confutato stampa il controesempio con gli ingressi del chiamante (prima
    non stampava niente: chiamataRisolta non passava gli ingressi alla testa del chiamato); caso
    preDaIngresso in test/verifica/chiamate.cpl e in controesempi.cpl
33. manuali in docs/: aggiornati tipi, parametri, classi, generici, moduli, contratti (abstract,
    local, attributi const, stati delle classi, funzioni pure, freccia A >> B, post in coda,
    obblighi di verify) e rivisti i "Cosa non c'è ancora"; nuovo manuale "verify in cpl2.md";
    riferimento ai manuali in AGENTS.md
32. "post" anche in fondo a una proc/func, non solo all'inizio (change post-in-coda)
15. fare chiamata a metodi da classe da cui si eredita
14. fare metodi che devono essere ridefiniti per doppia eredità
25. variabili definite in un blocco
9. fare try-catch e usarlo anche per il check degli errori
22. fare i parametri per referenza
23. Init delle classi
21. generare gli interi sempre con "makeInt"
18. fare clocktime e datetime
20. fare --jit
19.  implementare  "from <module> import ..."
16. fare metodi di date: Year(),Month(),Day()
17. fare metodi di dizionari: Len, Has
4. la sintassi per i "tipi dipendenti": `type <base> with <predicato> <nome>` e la variante `not`
   girano. Il predicato e' p-code eseguito al controllo di tipo (con `--typecheck`), con `this`
   legato al valore controllato in sola lettura e i nomi del modulo dichiarante visibili; `is`
   lo valuta sempre. Restano fuori: le closure nel predicato (nessun frame esterno), una guardia
   alla ricorsione e `require`/`ensure` (change with-types: `test/with_types.cpl`,
   `test/with_types_stato.cpl`, `test/with_types_err.cpl`)

8. fare parametri posizionali
12. fare ridefinizione di metodi
3. pCode delle classi
10. fare esecuzione di import
11. check di tipo nelle assegnazioni: ogni variabile porta il tipo dichiarato e le
    scritture (STORE, STOREX, VAR_STORE, legatura dei parametri) verificano la
    compatibilita' — or/union, `any`/`?`, tipi `not` che rifiutano il nil — ma il check
    e' spento di default e si accende solo con `--typecheck`/`-c` (e col built-in
    `typecheck()` da sorgente); collaudo manuale dei rifiuti con `-c`
    (change type-checking: `test/type_check.cpl`, `test/type_check_err.cpl`)

7. non da errore quando dovrebbe aggiungere un nome che esiste già 
6. parametri con valori di default
1. specificare i file da compilare in cli
2. specificare i file da eseguire in cli
5. test test test test -> runner dei test `runtest` (change add-test-runner): coppia `.cpl`+`.out`
   per directory, confronto byte per byte sullo standard output, codice di uscita 0/1.
   Restano fuori perimetro: un formato di test piu' ricco (esito atteso, argomenti, stdin,
   timeout), il confronto dei listing p-code dentro il sorgente (resta manuale con `./asm < x.pcd`),
   il difetto noto di `benchPcd()` e il ramo `--test`/`-t` dell'interprete (convive con `runtest`).

