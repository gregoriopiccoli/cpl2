# Decisioni

- **D1 La voce e' un oggetto, non un numero.** `MenuItem` ha l'evento `chosen()`: si osserva come `Button.pressed`, e una voce si sposta fra i menu senza toccare il codice che la esegue.
- **D2 Il menu aperto e' una finestra**, `MenuWindow`, messa sotto il suo titolo e aperta con `Run`. L'evento parte **dopo** che si e' chiusa: un osservatore puo' aprire altre finestre, e il menu non resta sotto.
- **D3 I tasti rapidi arrivano per ultimi.** Un tasto va prima al controllo con il fuoco; se nessuno lo usa, la finestra chiama `Shortcut` sui suoi controlli. Cosi' una lettera scritta in un campo non apre un menu. Con una finestra di dialogo aperta quelli di sotto non valgono.
- **D4 `MenuBar` non prende il fuoco con tab**: si apre con `f9` (l'attributo `key`), con un click o con il tasto di una voce.
- **D5 Una voce spenta e' scritta fra parentesi**: si vede anche senza colori.
- **D6 `Input` da' `nil` e `Choose` -1 se si preme esc**, come `Confirm` da' `false`.
- **D7 Lavori lunghi nell'esempio**: una finestra con `interval := 1` che a ogni `tick` fa un pezzo del lavoro. Lo schermo resta vivo, `esc` interrompe, e la libreria non ha bisogno di altro.
- **D8 I collegamenti simbolici.** Si cancella il collegamento, mai quello che indica. Una cartella raggiunta da un collegamento non si copia: si dice e si salta.
- **D9 Spostare** prova con `os.Rename`; se non si puo' (altro disco, cartella che c'e' gia') sposta i file uno per uno con `os.Move`, che toglie l'originale solo quando la copia e' completa, e toglie la cartella solo se e' rimasta vuota.
