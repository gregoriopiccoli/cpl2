## ADDED Requirements

### Requirement: verify accetta le classi con stati

`verify` SHALL analizzare un programma con classi che hanno blocchi `with` senza fermare nessuna
unità come `unsupported`. Le dichiarazioni degli stati e la protezione degli attributi SHALL non
avere effetto sull'analisi. Il pre implicito di un metodo SHALL essere un controllo opaco della
testa: rende il percorso approssimato, quindi non dà mai un `proved` sbagliato, e fa parte della
testa del metodo come i `pre` espliciti.

#### Scenario: classe con stati
- **WHEN** si esegue `./verify --all` su un programma con la classe `File` a stati e un `assert 1 + 1 = 2` nel modulo
- **THEN** nessuna riga del rapporto è `unsupported`, e l'`assert` è `proved`

#### Scenario: metodo protetto con un pre esplicito
- **WHEN** un metodo dentro un `with` ha `pre n > 0` e nel corpo `assert n > 0`
- **THEN** l'`assert` è `proved`, perché il pre esplicito resta un'ipotesi dell'unità
