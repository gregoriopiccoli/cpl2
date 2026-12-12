## MODIFIED Requirements

### Requirement: La variabile del catch
`catch (T e)` SHALL dichiarare `e` come variabile del blocco del `catch`, con il tipo `T` e il valore
preso, visibile solo nel ramo. Se il `catch` si esegue di nuovo (in un ciclo) `e` SHALL essere
dichiarata di nuovo senza errori; dopo il blocco `e` non esiste. Per `catch (error e)` il valore è
l'`error`; per ogni altro tipo è il valore lanciato (per un errore a runtime, l'`error` stesso).

#### Scenario: due catch con lo stesso nome
- **WHEN** in un ciclo un `try` lancia alternativamente `raise("a")` e `raise(1)` con `catch (str e)` e `catch (int e)` che stampano `e`
- **THEN** stampa i valori senza errori

### Requirement: Il catch non sovrascrive una variabile non sua
Se `e` è già dichiarata nello stesso corpo fuori dal `catch` (`var`, parametro, variabile di un
blocco esterno), `catch (T e)` SHALL essere un errore di compilazione `name 'e' is already declared
outside this block`.

#### Scenario: catch su una variabile dichiarata con var
- **WHEN** il programma dichiara `var array[int] e := []` e poi un `try` con `catch (int e)`
- **THEN** il compilatore stampa `name 'e' is already declared outside this block` ed esce con 1

#### Scenario: var dopo un catch con lo stesso nome
- **WHEN** dopo un blocco con `catch (int e)` eseguito il programma esegue `var int e := 1` e `? e`
- **THEN** stampa `1`
