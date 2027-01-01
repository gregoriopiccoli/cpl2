// Segna nell'albero il documento che si vede, anche quando ci si arriva da un collegamento dentro un altro documento, e lo mette
// nell'indirizzo (#tui in cpl2.md): ricaricando la pagina si resta li'. Senza questo file l'albero funziona lo stesso.
const documento = document.querySelector('iframe');
function segna() {
  let dove;
  try { dove = decodeURIComponent(documento.contentWindow.location.pathname); } catch (e) { return; }   // un sito esterno
  for (const a of document.querySelectorAll('nav a')) {
    const questo = decodeURIComponent(a.pathname) === dove;
    a.classList.toggle('scelto', questo);
    if (questo) {
      for (let p = a.closest('details'); p; p = p.parentElement.closest('details')) p.open = true;
      a.scrollIntoView({ block: 'nearest' });
      document.title = a.textContent;
      history.replaceState(null, '', '#' + encodeURI(dove.slice(6)));
    }
  }
}
documento.addEventListener('load', segna);
const chiesto = decodeURIComponent(location.hash.slice(1));
for (const a of document.querySelectorAll('nav a'))
  if (chiesto && decodeURIComponent(a.pathname) === '/file/' + chiesto) documento.contentWindow.location.replace(a.href);
