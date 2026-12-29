# Disegno

    class Conta <Iterable[int]>
      var int! n := 0
      func int! Next()
        n := n + 1
        result := n
      end
      func bool! Eof()
        result := n >= 3
      end
      proc Close()
        n := 3
      end
    end
    for each int! x in Conta()                 -- 1 2 3

- **D1. Un'interfaccia dichiarata**, non due nomi speciali. Deciso dal proprietario del progetto (2026-12-29): i dubbi sui nomi spariscono, perche' conta solo chi la dichiara. Un'istanza con `Next` ed `Eof` ma senza
  `<Iterable[T]>` resta `for each on a non-iterable value`.
- **D2. Dove sta.** In `predefiniti.cpl`, come `Compare`: si carica alla prima lettura di un nome che nessuno ha dichiarato, quindi un `Iterable` del programma vince e chi non la usa non paga.
- **D3. Il ciclo.** A ogni giro `Eof()`; se e' falso `Next()`. L'elemento segue le regole di sempre (tipo della variabile, promozione, `with`, `while`, `until`). `nil` e' un elemento come gli altri: la fine la dice solo `Eof`. Vale in
  comprehension, `all`/`exists` e cicli paralleli, che usano lo stesso iteratore. Un `Eof` che non da' un bool e' un errore.
- **D4. La posizione sta nell'oggetto.** Il ciclo non torna all'inizio: un secondo riprende da dove e' arrivato il primo, due annidati sullo stesso oggetto si dividono gli elementi. E' cio' che fanno gia' i generatori.
- **D5. `Close` non lo chiama il ciclo.** Un ciclo interrotto (`while`, `until`, un errore) lascia l'oggetto aperto, e si puo' riprendere: e' la regola dei generatori. `Close` e' nell'interfaccia perche' chi riceve un `Iterable`
  possa chiuderlo senza sapere che cos'e'. Chi non ha niente da chiudere scrive una proc vuota.
  **Chiamata nel corpo, fa finire il ciclo** (deciso dal proprietario del progetto, 2026-12-29: `Close` serve a chiudere in anticipo, e la chiama chi vuole farlo). Per le classi, i generatori e `ResultSet` viene da se': dopo `Close`, `Eof()` e'
  `true`. Un file chiuso invece in `Eof()` da' un errore: l'iteratore di file e pipe controlla all'inizio che siano aperti in lettura, e poi un file chiuso e' la fine del ciclo.
- **D6. Niente chiave**: `for each v, k` e' un errore, come con un generatore.
- **D7. Il parametro di tipo.** Oggi `class Conta <Iterable[int]>` e' `does not implement Iterable[int].T`: l'interfaccia chiede anche `T`, che e' un membro costante. Si toglie dai membri richiesti in `checkImplementClasses` e in `tabellaClasse` di
  `verify` (vanno cambiati insieme). Per derivazione e delega `T` continua a passare com'e' oggi.
  Un contratto dell'interfaccia che nomina `T` ora lo trova anche in chi la implementa soltanto (`classeDelTemplate` guardava solo le basi).
- **D8. I valori nativi.** Il tipo `Iterable[U]` contiene i `generator[T]` con `T` sottotipo di `U`, e `File`, `MemFile`, `Pipe` se `str!` e' sottotipo di `U`: `is`, `switch type`, parametri, `-c`. Riconosce l'interfaccia predefinita dal template,
  non dal nome. Anche l'inferenza: `func [T] int! quanti(Iterable[T]! r)` deduce `T` da un generatore o da un file. Il `Socket` resta fuori: non ha `Eof`. Array e dict anche: non hanno `Next`.
- **D9. Nessuna varianza**, come per ogni classe generica: una classe `<Iterable[Derivata]>` non e' un `Iterable[Base]`. Un `generator` invece si', perche' gia' oggi e' covariante. Il manuale lo dice.
- **D10. `Next` dei file** e' `Read` con un altro nome, anche negli errori (`Next: end of file`). Cominciare un `for each` su un file chiuso e' un errore; chiuderlo nel corpo no (D5).
- **D11. `sqlite`.** `Rows()` si toglie: un modo solo. Gli esempi e i manuali seguono. `Connection.Query[T](sql)` si scorre direttamente.
- **D12. `verify`.** Una classe conosciuta che dichiara `Iterable` da' `for each` dimostrato, una che certamente non la dichiara `refuted`; ogni giro ha gli effetti di una chiamata, come per i generatori. L'elemento ha il tipo della variabile. File e pipe chiedono
  di essere aperti in lettura, a ogni giro, come `Zip`.
  Un parametro `P x` puo' essere di una derivata che dichiara `Iterable`: il suo `for each`, prima `refuted`, e' `not proved` con gli effetti di una chiamata. Un parametro `Iterable[T]` resta un tipo che `verify` non conosce: `not proved`.
  L'`Eof` di una classe dichiarato `bool` e non `bool!` puo' dare `nil`, che ferma il ciclo: anche li' `not proved`.
- **D13. `native auto`.** Il ciclo resta un passo dell'interprete.
- **D14. Prove.** Programmi casuali contro un modello: la stessa sequenza da un array, un generatore, una classe e un file, con `with`/`while`/`until`, cicli ripresi, annidati e paralleli. GC a ogni allocazione. Callgrind sui cicli di oggi, che non devono pagare.

Fuori: chiudere da soli alla fine del ciclo, tornare all'inizio, una chiave, `Iterable` per array e dict.
