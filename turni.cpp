// I thread a turno (change thread-a-turno), incluso da interpreter.cpp. Un thread alla volta esegue p-code: chi ha il
// turno e' il solo a toccare oggetti cpl2, il GC e le variabili globali dell'interprete. Il turno passa nelle attese
// (attesa.h, Join, own) e, se qualcuno aspetta da qualche millisecondo, fra una riga e l'altra: chi aspetta cambia la voce
// di LINE nella tabella dei salti (interp::armaDone), quindi un programma senza thread non paga nessun test.
//
// Le parti: lo stato di un thread e il passaggio del turno; la cessione degli oggetti; start; thread, Join e JoinAny;
// shared e own; la fine del programma.
#include <condition_variable>
#include <deque>
#include <functional>
#include <list>
#include <mutex>
#include <thread>
#include <typeinfo>
#ifndef _WIN32
#include <pthread.h>
#endif

class threadObj;

// --- liberi ed esclusivi (change thread-insieme) ---
// I thread girano insieme, liberi. Per le cose rare (il GC, start, la fine di un thread, una tabella da creare) uno chiede il
// momento esclusivo (insieme::esclusivo): aspetta che tutti gli altri siano fermi a una riga, in un'attesa o in
// un'allocazione, cioe' dove il GC puo' passare. Entrarci e' quindi come allocare: quello che non e' raggiungibile va
// tenuto. Uscirne no. Una variabile globale nuova, che resta impostata mentre gira del p-code, dev'essere thread_local

typedef pair<contextObj*,int> chiaveOwn;                   // una variabile shared: il modulo e la posizione
struct filo;
class channelObj;
struct segnale;
// una func che start max esegue nel thread che l'ha lanciata (change start-max)
struct postoStart {
  bool leggero=false;                                      // niente da cedere: una chiamata come le altre (change start-max-veloce)
  bool testa=true;                                         // i parametri e i pre: un errore e' ancora di chi fa start
  const procObj* chiamato=nullptr;
  int dopoTesta=0;
  const interp* di=nullptr;                                // chi ha fatto start: la riga della cessione
  size_t basi[4]={0,0,0,0},nudi=0;                         // i frame che c'erano gia'
  vector<obj*> tieni;                                      // come in filo
  vector<channelObj*> tenuti;
  postoStart* prima=nullptr;                               // uno dentro l'altro
  bool secondario=false,guarda=false;                      // i segni del thread, da rimettere
  threadObj* accoda=nullptr;                               // start pool: finita la testa il lavoro si mette da parte
  threadObj* riprende=nullptr;                             // e qui riparte, dopo la testa
};
struct attesaOwn {filo* f;vector<chiaveOwn> k;bool daProvare;bool avuto;};
struct ownAperto {                                         // l'own in corso di un thread
  bool aperto=false;
  bool cambiate=false;                                     // il corpo e' cominciato: chi aspetta le variabili riprova
  std::list<attesaOwn>::iterator qui;                      // la sua voce in theAttese, con le variabili
  pcodeProgram* prg=nullptr;                               // dove sta OWN
  int pc=0;
};
struct filo {
  std::atomic<long> id{0};
  bool libero=false;                                       // gira insieme agli altri, senza il turno
  int prof=0;                                              // i momenti esclusivi aperti
  gc::Heap* heap=nullptr;
  std::condition_variable cv;
  bool inCoda=false;                                       // sta in thePronti
  bool interna=false;                                      // aspetta un altro thread o una variabile
  bool stallo=false;                                       // nessuno puo' piu' andare avanti: tocca a lui dirlo
  threadObj* t=nullptr;                                    // nullptr: il principale
  // l'avvio: finche' testa vale, chi ha fatto start aspetta che i parametri siano legati
  bool testa=false;
  filo* padre=nullptr;
  procObj* chiamato=nullptr;
  int dopoTesta=0;                                         // il pc dell'ultimo pre della testa
  int cessione=0;                                          // l'indice in theCessioni
  int checkIniziale=0;                                     // quello di chi ha fatto start
  int* check=nullptr;                                      // il suo tipocheckOpzione, finche' vive
  std::exception_ptr erroreTesta;
  std::unique_ptr<interp> in;
  int n=0;
  bool perNome=false;
  vector<obj*> tieni;                                      // i gusci delle istanze: qualcuno sulla pila C++ li indica ancora
  vector<chiaveOwn> possiede;
  ownAperto own;
  postoStart* posto=nullptr;                               // la func che gira sul posto, la piu' interna
  channelObj* canale=nullptr;                              // start di un generatore (change start-sui-generatori): dove vanno i
														   // valori; nullptr se nessuno lo usa piu'. Non lo tiene vivo
  bool sospeso=false;                                      // fermo a un yield: il canale e' pieno
  vector<channelObj*> tenuti;                              // i canali di cui tiene un elemento, dopo un Eof (change canali)
  bool delPool=false,occupa=false;                         // esegue i lavori del pool; conta fra quelli in corso (change start-pool)
  bool tenuto=false;                                       // il lavoro di prima era minuscolo: il suo posto resta chiuso per un poco
  segnale* attende=nullptr;                                // un thread del pool senza lavoro: come svegliarlo
  bool nascoste=false;                                     // ha un own, ma sta girando la testa di uno start pool
#ifdef _WIN32
  std::thread os;
#else
  pthread_t os{};
#endif
};

static std::mutex theLucchetto;                            // protegge theTurno, thePronti, theEsterni, theAttivi
static filo thePrincipale;
static filo* theTurno=&thePrincipale;                      // chi ha il momento esclusivo; nullptr: nessuno
static std::deque<filo*> thePronti;
static int theEsterni=0;                                   // quanti sono liberi, o aspettano qualcosa da fuori
static std::atomic<bool> theFine{false};                   // il principale si e' fermato: gli altri smettono
static thread_local filo* ilMioFilo=&thePrincipale;
static vector<filo*> theFili;                              // i secondari non ancora finiti
static vector<filo*> theUsciti;                            // finiti: manca solo di aspettare il thread del sistema
static filo* theAspettaTutti=nullptr;                      // il principale, alla fine del programma
static std::atomic<uint64_t> theOrdineFine{0};
// i posti occupati per start max: lo leggono tutti a ogni chiamata, senza fermare nessuno, quindi sta da solo nella sua linea di cache
alignas(128) static struct {std::atomic<int64_t> n{0};char vuoto[120];} theQuanti_;
static std::atomic<int64_t>& theQuanti=theQuanti_.n;
// start pool: i lavori non ancora partiti (bloccati), quanti occupano un posto, i thread che aspettano un lavoro. Si toccano con
// theLuPool; nel momento esclusivo si possono leggere e scrivere senza, salvo per svegliare
static std::mutex theLuPool;
static std::deque<threadObj*> theCoda;
static int64_t theOccupati=0;
static vector<filo*> theOziosi;
static vector<threadObj*> theFalliti;                      // bloccati: alla fine si guarda se qualcuno ha chiesto l'errore

bool filoVivo(long id){
  if (id==1) return true;
  for (filo* f:theFili) if (f->id==id) return true;
  return false;
}

typedef std::unique_lock<std::mutex> chiuso;
static int theAttivi=0;                                    // i liberi che stanno girando
static std::condition_variable theFermi,theRiparte;
static bool thePrincipaleFermo=false;                      // il principale e' libero ma aspetta: i Done li vedra' dopo
// chiede ai liberi di fermarsi: a una riga, o nei cicli dei corpi tradotti in C++ (cpl2_stop)
static void chiediSosta(){
  interp::armaDone(true);
  __atomic_store_n(&theSosta.wanted,1,__ATOMIC_RELAXED);
}
static void dai(filo* f){theTurno=f;f->cv.notify_one();}
static void inCoda(filo* f){f->inCoda=true;f->interna=false;thePronti.push_back(f);f->cv.notify_one();}
static void passa(){                                       // il momento esclusivo a chi aspetta da piu' tempo
  if (thePronti.empty()) {theTurno=nullptr;theRiparte.notify_all();return;}
  filo* f=thePronti.front();
  thePronti.pop_front();
  f->inCoda=false;
  dai(f);
}
static void spazzaMio(){gc::Heap* h=gc::mioHeap;if (h!=nullptr && h->sporco) stdGC().sweep(h);}
// aspetta il momento esclusivo, e che gli altri siano fermi
static void attendiTurno(filo* me,chiuso& l){
  if (theAttivi>0) chiediSosta();
  while (theTurno!=me) me->cv.wait(l);
  while (theAttivi>0) {chiediSosta();theFermi.wait(l);}
  l.unlock();spazzaMio();l.lock();                         // prima di creare qualunque oggetto
  if (me->testa || (me==&thePrincipale && !theDoneInCorso && !theDoneInAttesa.empty())) interp::armaDone(true);
}
static void dopoIlTurno(filo* me){
  if (theFine && me!=&thePrincipale) throw filoFermato{};
}

static bool siPuo(){return theTurno==nullptr && thePronti.empty();}
static void riparti(filo* me,chiuso& l){
  while (!siPuo()) theRiparte.wait(l);
  theAttivi++;
  if (me==&thePrincipale) {
	thePrincipaleFermo=false;
	if (!theDoneInCorso && !theDoneInAttesa.empty()) interp::armaDone(true);
  }
}
static void fermati(filo* me){
  if (me==&thePrincipale) thePrincipaleFermo=true;
  if (--theAttivi==0) theFermi.notify_all();
}
static void entraEsclusivo(){
  filo* me=ilMioFilo;
  if (me->prof++!=0 || !me->libero) return;
  chiuso l(theLucchetto);
  me->libero=false;
  theEsterni--;
  fermati(me);
  if (theTurno==nullptr) theTurno=me; else inCoda(me);
  attendiTurno(me,l);
}
// torna libero senza aspettare: il prossimo in coda aspetta che si fermi a una riga. Cosi' chi restituisce un oggetto
// creato nel momento esclusivo non deve tenerlo
static void esceEsclusivo(){
  filo* me=ilMioFilo;
  if (--me->prof!=0 || !attesa::attiva()) return;
  chiuso l(theLucchetto);
  me->libero=true;
  theEsterni++;
  theAttivi++;
  if (me==&thePrincipale) thePrincipaleFermo=false;
  if (!thePronti.empty()) chiediSosta();
  passa();
}
static void sosta(){                                       // un thread libero a una riga
  filo* me=ilMioFilo;
  {
	chiuso l(theLucchetto);
	if (!siPuo()) {fermati(me);riparti(me,l);}
	if (!theFine) {                                        // chi si deve fermare per sempre lo trova a ogni riga
	  __atomic_store_n(&theSosta.wanted,0,__ATOMIC_RELAXED);
#ifndef SOSTA_A_OGNI_RIGA
	  if (theDoneInAttesa.empty() || theDoneInCorso || thePrincipaleFermo) interp::armaDone(false);
#endif
	}
  }
#ifdef SOSTA_A_OGNI_RIGA
  static thread_local unsigned quante=(unsigned)me->id*7919;                    // per le prove: ordini diversi
  if (((quante=quante*1103515245u+12345u)>>16)%8==0) std::this_thread::yield();
#endif
  spazzaMio();
}
static void sostaNativa(){if (ilMioFilo->libero) sosta();} // un ciclo di un corpo tradotto
static void lasciaTurno(){
  filo* me=ilMioFilo;
  chiuso l(theLucchetto);
  if (me->libero) {fermati(me);return;}
  theEsterni++;
  passa();
}
static void riprendiTurno(){
  filo* me=ilMioFilo;
  if (me->libero) {{chiuso l(theLucchetto);riparti(me,l);}spazzaMio();dopoIlTurno(me);return;}
  {
	chiuso l(theLucchetto);
	theEsterni--;
	if (theTurno==nullptr) theTurno=me; else inCoda(me);
	attendiTurno(me,l);
  }
  dopoIlTurno(me);
}
static bool dafermare(){return theFine && ilMioFilo!=&thePrincipale;}
static void fineAMano(){dopoIlTurno(ilMioFilo);}
// intorno a un corpo scritto a mano: non tocca l'heap, quindi gira come un'attesa, senza fermare il GC degli altri
static void entraAMano(const cpl2_library* l){
  if (ilMioFilo->libero) lasciaTurno();
  lucchettoDi(l).lock();
}
static void esceAMano(const cpl2_library* l){
  filo* me=ilMioFilo;
  lucchettoDi(l).unlock();
  if (!me->libero) return;
  {chiuso c(theLucchetto);riparti(me,c);}
  spazzaMio();
}

// chi ha il turno rimette in coda f, che stava in un'attesa interna
static void sveglia(filo* f){
  if (f==nullptr) return;
  chiuso l(theLucchetto);
  if (f->interna) {inCoda(f);if (theTurno==nullptr) passa();}
}
// typecheck(si): il controllo dei tipi si accende o si spegne in tutti i thread. Nel momento esclusivo
static void perTuttiIFili(bool si){
  tipocheckOpzione=si;
  if (thePrincipale.check!=nullptr) *thePrincipale.check=si;
  for (filo* f:theFili) if (f->check!=nullptr) *f->check=si; else f->checkIniziale=si;
}
// prima di dire che nessuno puo' andare avanti: un generatore fermo su un canale che nessuno usa piu' puo' finire
static void cercaAbbandonati(){
  if (theAspettaTutti!=nullptr || std::none_of(theFili.begin(),theFili.end(),[](filo* f){return f->sospeso;})) return;
  {chiuso l(theLucchetto);if (!thePronti.empty() || theEsterni!=0) return;}
  stdGC().collect();
}
// chi ha il turno sta per lasciarlo, addormentandosi o finendo. Se tutti gli altri dormono nessuno li svegliera'
static void nessunoVaAvanti(){
  if (!thePronti.empty() || theEsterni!=0) return;
  if (thePrincipale.interna && theAspettaTutti==nullptr) {
	thePrincipale.stallo=true;inCoda(&thePrincipale);return;
  }
  // alla fine del programma: prima i generatori che nessuno legge, che si fermano senza errori
  bool sospesi=std::any_of(theFili.begin(),theFili.end(),[](filo* f){return f->interna && f->sospeso;});
  for (filo* f:theFili) if (f->interna && (f->sospeso || !sospesi)) {f->stallo=true;inCoda(f);}
}
// aspetta che un altro thread faccia sveglia(me). Se nessuno puo' piu' andare avanti l'errore e' del principale; quando
// il principale aspetta soltanto la fine degli altri, e' di loro
static const auto PAZIENZA=std::chrono::milliseconds(20);  // poi la strada lenta, che riconosce gli stalli
static bool veloce(){return attesa::attiva() && ilMioFilo->libero;}
// un contatore con chi aspetta che cambi. L'attesa si fa da fermi, senza guardare niente altro
struct segnale {
  std::condition_variable cv;
  std::atomic<long> n{0};
  int chi=0;
  bool scatta(){n++;return chi>0;}                         // con il lucchetto; true: cv.notify_one() dopo averlo lasciato
  void avanti(bool uno){n++;if (chi>0) {if (uno) cv.notify_one(); else cv.notify_all();}}   // con il lucchetto
};
static bool aspettaSegnale(std::mutex& m,segnale& g,long visto,std::chrono::microseconds quanto=PAZIENZA){
  for (int i=0;i<40;i++) {                                 // spesso basta un istante
	for (int k=0;k<20;k++) std::atomic_signal_fence(std::memory_order_seq_cst);
	if (g.n.load(std::memory_order_relaxed)!=visto) return true;
  }
  lasciaTurno();
  bool si;
  {
	std::unique_lock<std::mutex> l(m);
	g.chi++;
	si=g.cv.wait_for(l,quanto,[&]{return g.n!=visto;});
	g.chi--;
  }
  riprendiTurno();
  return si;
}
static void avanza();
static void dormiInterno(){
  filo* me=ilMioFilo;
  const bool occupava=me->occupa;
  if (me->occupa) {me->occupa=false;theOccupati--;}         // chi aspetta lascia il posto agli altri lavori del pool
  struct riprendi {filo* me;bool si;~riprendi(){if (si) {me->occupa=true;theOccupati++;}}} r{me,occupava};
  avanza();
  cercaAbbandonati();
  if (me->sospeso && me->canale==nullptr) return;
  {
	chiuso l(theLucchetto);
	me->interna=true;
	nessunoVaAvanti();
	passa();
	attendiTurno(me,l);
  }
  dopoIlTurno(me);
  if (me->stallo) {me->stallo=false;throw domain_error("all threads are waiting");}
}

static void testaFinita(interp& in);
// un LINE con la tabella dei salti armata: la fine della testa di start, i Done in attesa, qualcuno che chiede di fermarsi
__attribute__((noinline,cold)) static void rigaLenta(interp& in){
  filo* me=ilMioFilo;
  dopoIlTurno(me);
  if (me->testa) {testaFinita(in);if (!me->libero) return;}
  if (me==&thePrincipale && !theDoneInCorso && !theDoneInAttesa.empty()) {
	if (!me->libero) interp::armaDone(false);
	eseguiDoneInAttesa(in);
  }
  if (me->libero) {sosta();dopoIlTurno(me);}
  else if (!attesa::attiva()) interp::armaDone(false);
}

// --- la cessione ---

// il messaggio di una cessione, con la riga di adesso; quelli uguali hanno lo stesso numero
static int nuovaCessione(const string& che,const interp& in){
  posizioneErrore p;
  p.prg=in.prg;p.pc=in.pc;
  string m="the value was "+che+" at "+in.prg->nome+":"+to_string(p.riga());
  static ankerl::unordered_dense::map<string,int> gia;
  std::lock_guard<std::mutex> l_(theLuCessioni);
  auto [it,nuova]=gia.try_emplace(m,(int)theCessioni.size());
  if (nuova) theCessioni.push_back(m);
  return it->second;
}

// un contenitore marcato con un tipo di valori immutabili non si visita
static bool tipoImmutabile(const obj* t){
  const tipo* tp=t?t->comeTipo():nullptr;
  if (tp==nullptr) return false;
  switch (tp->genere()) {
	case genereTipo::NOT: return tipoImmutabile(static_cast<const notType*>(t)->inter());
	case genereTipo::WITH: return tipoImmutabile(static_cast<const withType*>(t)->tipoBase());
	case genereTipo::ENUM: return true;
	case genereTipo::UNIONE:
	  for (const obj* o:static_cast<const orType*>(t)->alts()) if (!tipoImmutabile(o)) return false;
	  return true;
	case genereTipo::BASE:
	  return t==(const obj*)theIntType.get() || t==(const obj*)theStrType.get() || t==(const obj*)theBoolType.get() ||
		t==(const obj*)theFloatType.get() || t==(const obj*)theDateType.get() || t==(const obj*)theDateTimeType.get() ||
		t==(const obj*)theClockTimeType.get();
	default: return false;
  }
}

// Sposta in oggetti nuovi tutto quello che si puo' modificare e che le radici raggiungono, e lascia dei gusci al posto dei
// vecchi. Prima si guarda se si puo' (e un errore non ha spostato niente), poi si creano gli oggetti, poi si sposta senza
// piu' allocare. Le radici sono i posti da cui si parte, e alla fine indicano gli oggetti nuovi
struct cessione {
  typedef std::function<void(obj*&)> su;
  int k;                                                   // il messaggio dei gusci
  long da,a;                                               // chi cede e chi riceve; a 0: una variabile shared
  bool saltaGusci;                                         // la fine di own: un guscio dentro la variabile resta tale
  ankerl::unordered_dense::map<obj*,obj*> nuovi;
  vector<obj*> lista;
  cessione(int kk,long dd,long aa,bool s):k{kk},da{dd},a{aa},saltaGusci{s}{}

  void visita(obj* o){
	if (o==nullptr) return;
	switch (o->cessione()) {
	  case obj::COMUNE: return;
	  case obj::RIFIUTATO: throw domain_error(o->print()+" cannot be handed over to a thread");
	  case obj::SPOSTATO: break;
	}
	if (o->ceduta()) {if (saltaGusci) return;erroreCeduto(o->ceduta());}
	if (!nuovi.try_emplace(o,nullptr).second) return;
	lista.push_back(o);
	const std::type_info& t=typeid(*o);
	if (t==typeid(instanceObj)) {
	  instanceObj* i=static_cast<instanceObj*>(o);
	  if (i->osservatori!=nullptr && !i->osservatori->v.empty())
		throw domain_error(i->print()+" has observers: it cannot be handed over to a thread");
	  if (timerAcceso(i)) throw domain_error("an active Timer cannot be handed over to a thread");
	}
	else if (t==typeid(generatorObj)) {
	  if (static_cast<generatorObj*>(o)->iniziato) throw domain_error("a generator already started cannot be handed over to a thread");
	}
	if (conPadrone* p=dynamic_cast<conPadrone*>(o)) if (p->filo!=da && p->filo!=0 && filoVivo(p->filo)) {
	  p->altroFilo(t==typeid(fileObj)?fileObj::CHE:t==typeid(socketObj)?socketObj::CHE:t==typeid(zipObj)?zipObj::CHE:
				   t==typeid(pipeObj)?pipeObj::CHE:generatorObj::CHE);
	}
  }
  // f su ogni riferimento di o. Per un'istanza, i metodi gia' legati a lei tornano da legare
  template<class F> static void figli(obj* o,F f){
	const std::type_info& t=typeid(*o);
	if (t==typeid(arrayObj)) {
	  arrayObj* a=static_cast<arrayObj*>(o);
	  if (a->marchio==nullptr || !tipoImmutabile(static_cast<const arrayType*>(a->marchio)->elem())) for (obj*& x:a->a) f(x);
	}
	else if (t==typeid(dictObj)) {
	  dictObj* d=static_cast<dictObj*>(o);
	  if (d->marchio==nullptr || !tipoImmutabile(static_cast<const dictType*>(d->marchio)->elem())) for (auto& [c,x]:d->valori()) f(x);
	}
	else if (t==typeid(tupleObj)) {for (obj*& x:static_cast<tupleObj*>(o)->a) f(x);}
	else if (t==typeid(instanceObj)) {
	  instanceObj* i=static_cast<instanceObj*>(o);
	  vector<obj*>& v=i->slotTutti();
	  const classObj* c=i->classe();
	  for (size_t p=0;p<v.size();p++) {
		if (v[p]==theUninit) continue;
		obj* m=(int)p<c->dimensione()?c->slot((int)p):nullptr;
		if (m!=nullptr && (m->procType()!=0 || m->templateDiMetodo())) v[p]=theUninit;
		else f(v[p]);
	  }
	}
	else if (t==typeid(erroreObj)) f(static_cast<erroreObj*>(o)->valore);
	else if (t==typeid(generatorObj)) {
	  generatorObj* g=static_cast<generatorObj*>(o);
	  if (g->frame!=nullptr) contesto(g->frame,f);
	}
  }
  // un frame: gli slot, le celle dei parametri @ non passati e, in un metodo, l'istanza
  template<class F> static void contesto(contextObj* c,F f){
	for (obj*& x:c->slotTutti()) {
	  if (x!=nullptr && typeid(*x)==typeid(refObj)) f(static_cast<refObj*>(x)->ctx->slotTutti()[static_cast<refObj*>(x)->pos]);
	  else f(x);
	}
	if (methVars* m=dynamic_cast<methVars*>(c)) m->rilega(f);
	else if (methFuncVars* n=dynamic_cast<methFuncVars*>(c)) n->rilega(f);
  }
  obj* crea(obj* o){
	const std::type_info& t=typeid(*o);
	if (t==typeid(arrayObj)) return new arrayObj();
	if (t==typeid(dictObj)) return new dictObj();
	if (t==typeid(tupleObj)) return new tupleObj(0);
	if (t==typeid(instanceObj)) return new instanceObj(static_cast<instanceObj*>(o)->classe());
	if (t==typeid(erroreObj)) {erroreObj* e=static_cast<erroreObj*>(o);return new erroreObj(e->valore,e->messaggio,e->modulo,e->riga);}
	if (t==typeid(fileObj)) return new fileObj(static_cast<fileObj*>(o)->memoria);
	if (t==typeid(socketObj)) return new socketObj();
	if (t==typeid(zipObj)) return new zipObj();
	if (t==typeid(pipeObj)) return new pipeObj();
	if (t==typeid(generatorObj)) {generatorObj* g=static_cast<generatorObj*>(o);return new generatorObj(g->tipoG,g->func,g->prg,g->pc);}
	throw domain_error(o->print()+" cannot be handed over to a thread");
  }
  void sposta(obj* o,obj* n){
	const std::type_info& t=typeid(*o);
	if (conPadrone* p=dynamic_cast<conPadrone*>(o)) {p->guscio=k;dynamic_cast<conPadrone*>(n)->filo=a;}
	if (t==typeid(arrayObj)) {
	  arrayObj *x=static_cast<arrayObj*>(o),*y=static_cast<arrayObj*>(n);
	  y->a.swap(x->a);y->marchio=x->marchio;x->congelato=true;x->guscio=k;
	}
	else if (t==typeid(dictObj)) {
	  dictObj *x=static_cast<dictObj*>(o),*y=static_cast<dictObj*>(n);
	  std::swap(y->map,x->map);y->marchio=x->marchio;x->congelato=true;x->guscio=k;
	}
	else if (t==typeid(tupleObj)) {
	  tupleObj *x=static_cast<tupleObj*>(o),*y=static_cast<tupleObj*>(n);
	  y->a.swap(x->a);x->congelato=true;x->guscio=k;
	}
	else if (t==typeid(instanceObj)) {
	  instanceObj *x=static_cast<instanceObj*>(o),*y=static_cast<instanceObj*>(n);
	  y->prendiDa(*x);
	  y->doneFatto=x->doneFatto;x->doneFatto=true;
	  x->guscio=k;
	}
	else if (t==typeid(fileObj)) {
	  fileObj *x=static_cast<fileObj*>(o),*y=static_cast<fileObj*>(n);
	  y->f=x->f;x->f=nullptr;
	  y->nome.swap(x->nome);y->modo=x->modo;x->modo=0;
	  y->testo.swap(x->testo);y->pos=x->pos;y->riga=x->riga;
	}
	else if (t==typeid(socketObj)) static_cast<socketObj*>(o)->p.swap(static_cast<socketObj*>(n)->p);
	else if (t==typeid(zipObj)) static_cast<zipObj*>(o)->tenuto.swap(static_cast<zipObj*>(n)->tenuto);
	else if (t==typeid(pipeObj)) static_cast<pipeObj*>(o)->tenuto.swap(static_cast<pipeObj*>(n)->tenuto);
	else if (t==typeid(generatorObj)) {
	  generatorObj *x=static_cast<generatorObj*>(o),*y=static_cast<generatorObj*>(n);
	  y->frame=x->frame;x->frame=nullptr;
	}
  }
  void esegui(const std::function<void(const su&)>& radici){
	auto guarda=[this](obj*& o){visita(o);};
	radici(guarda);
	for (size_t i=0;i<lista.size();i++) figli(lista[i],guarda);
	if (lista.empty()) return;
	struct sblocca {vector<obj*> v;~sblocca(){for (obj* o:v) o->unlock();}} b;
	b.v.reserve(lista.size());
	for (obj* o:lista) {obj* n=crea(o);n->lock();b.v.push_back(n);nuovi[o]=n;}
	// l'elenco delle istanze con Done e' di tutti: il GC non lo deve vedere con i gusci
	std::optional<insieme::esclusivo> e;
	for (obj* o:lista) if (instanceObj* x=dynamic_cast<instanceObj*>(o)) if (x->classe()->posDone>=0) {e.emplace();break;}
	for (size_t i=0;i<lista.size();i++) sposta(lista[i],b.v[i]);
	auto cambia=[this](obj*& o){
	  if (o==nullptr || o->cessione()!=obj::SPOSTATO) return;
	  auto it=nuovi.find(o);
	  if (it!=nuovi.end()) o=it->second;
	};
	for (obj* n:b.v) figli(n,cambia);
	radici(cambia);
	if (e) for (instanceObj*& i:theConDone) {auto it=nuovi.find(i);if (it!=nuovi.end()) i=static_cast<instanceObj*>(it->second);}
  }
};

// --- il valore thread ---

lockgc_ptr<threadType> theThreadType{new threadType(nullptr)};
class threadObj: public obj {
public:
  threadType* tipoT;
  procObj* func;
  filo* f;                                                 // nullptr: finito
  obj* risultato=nullptr;
  erroreObj* errore=nullptr;
  std::atomic<bool> chiesto{false};                        // qualcuno ha avuto l'errore
  std::atomic<uint64_t> ordine{0};                         // di fine; 0: non ancora. Scritto per ultimo
  long tiene=0;                                            // il thread che ha il risultato
  vector<filo*> aspettano;
  const vector<obj*>* gusci=nullptr;                       // sul posto: postoStart::tieni
  // un lavoro di start pool: la testa e' gia' stata eseguita. Restano i valori del suo frame e il punto dove riprendere
  struct lavoro {
	struct casella {int pos;obj* tipo;obj* valore;};
	vector<casella> frame;
	vector<obj*> argomenti;                                // i parametri regolari, per rifare la chiamata
	int pc=0;
	int64_t posti=0;
	bool diretto=false;                                    // argomenti da legare come in una chiamata: niente testa
	std::function<void()> fai;                             // una chiamata ipc (change ipc-multithread)
	// lanciato da un corpo tradotto: la func C++ e i suoi argomenti (change start-max-veloce)
	cpl2_body corpo=nullptr;
	vector<cpl2_value> valori;
	std::deque<string> testi;
	pcodeProgram* da=nullptr;                              // dove sta lo start
	int pcDa=0;
  };
  std::unique_ptr<lavoro> lav;                             // finche' non e' finito
  std::atomic<bool> accodato{false};                                     // sta in theCoda
  threadObj(threadType* t,procObj* p,filo* x):tipoT{t},func{p},f{x}{}
  virtual void trace(Tracer& t) override {
	t(tipoT);
	if (func!=nullptr) t(func);
	if (risultato!=nullptr) t(risultato);
	if (errore!=nullptr) t(errore);
	if (f!=nullptr) for (obj* o:f->tieni) t(o);
	if (gusci!=nullptr) for (obj* o:*gusci) t(o);
	if (lav) {
	  for (auto& c:lav->frame) {t(c.tipo);t(c.valore);}
	  for (obj* o:lav->argomenti) t(o);
	}
  }
  virtual const obj* tipoDi() const override {return tipoT;}
  virtual string print() const override {return "<thread "+func->getName()+">";}
  virtual const char* nomeTipoMetodi() const override {return "thread";}
  virtual obj* load(int intern) override {
	static tabellaMetodi& t=metodiNativi()["thread"];
	return caricaNativo(t,"thread",this,intern);
  }
  virtual void store(int intern,obj*) override {
	static tabellaMetodi& t=metodiNativi()["thread"];
	assegnaNativo(t,"thread",intern);
  }
  bool finito() const {return ordine!=0;}
  // la memoria si riusa: con start max ne nasce uno a ogni chiamata
  static thread_local void* liberi;static thread_local int quantiLiberi;
  static void* operator new(size_t n){
	if (liberi!=nullptr && n==sizeof(threadObj)) {void* p=liberi;liberi=*static_cast<void**>(p);quantiLiberi--;return p;}
	return ::operator new(n);
  }
  static void liberaTutti(){while (liberi!=nullptr) {void* p=liberi;liberi=*static_cast<void**>(p);::operator delete(p);}quantiLiberi=0;}
  static void operator delete(void* p,size_t n){
	if (n==sizeof(threadObj) && quantiLiberi<4096) {*static_cast<void**>(p)=liberi;liberi=p;quantiLiberi++;return;}
	::operator delete(p);
  }
};

// la fine di un thread, aspettata senza fermare nessuno; dopo PAZIENZA si passa alla strada lenta
static std::mutex theLuFiniti;
static segnale theFiniti[32];
static segnale& segnaleDi(const threadObj* t){return theFiniti[((size_t)t>>6)&31];}
static void annunciaFine(const threadObj* t){
  std::lock_guard<std::mutex> l(theLuFiniti);
  segnaleDi(t).avanti(false);
}
static void aspettaVeloce(const threadObj* t){
  if (t->finito() || !veloce()) return;
  segnale& g=segnaleDi(t);
  const auto fine=std::chrono::steady_clock::now()+PAZIENZA;
  while (true) {
	const long visto=g.n;
	if (t->finito() || std::chrono::steady_clock::now()>fine) return;
	aspettaSegnale(theLuFiniti,g,visto);
  }
}
thread_local void* threadObj::liberi=nullptr;
thread_local int threadObj::quantiLiberi=0;
static void subito(threadObj* t);
static void fuoriDaOwn(const char* chi){
  if (!ilMioFilo->possiede.empty()) throw domain_error(string(chi)+": not allowed inside own");
}
// aspetta che uno dei thread di v finisca
static bool ownInCorso(){return !ilMioFilo->possiede.empty();}
static void aspettaUno(const vector<threadObj*>& v,const char* chi){
  for (threadObj* t:v) if (t->f==ilMioFilo) throw domain_error(string(chi)+": a thread cannot wait for itself");
  struct togli {
	const vector<threadObj*>& v;
	~togli(){for (threadObj* t:v) {auto& a=t->aspettano;a.erase(std::remove(a.begin(),a.end(),ilMioFilo),a.end());}}
  } g{v};
  while (std::none_of(v.begin(),v.end(),[](threadObj* t){return t->finito();})) {
	for (threadObj* t:v) if (std::find(t->aspettano.begin(),t->aspettano.end(),ilMioFilo)==t->aspettano.end()) t->aspettano.push_back(ilMioFilo);
	dormiInterno();
  }
}
// risultato ed errore passano a chi li chiede
static void prendiDaThread(threadObj* t){
  if (t->tiene==theFiloId) return;
  cessione c(nuovaCessione("handed over to another thread",*interpCorrente),t->tiene,theFiloId,false);
  c.esegui([t](const cessione::su& f){
	if (t->risultato!=nullptr) f(t->risultato);
	if (t->errore!=nullptr) {obj* e=t->errore;f(e);t->errore=static_cast<erroreObj*>(e);}
  });
  t->tiene=theFiloId;
}
static void rilanciaDaThread(threadObj* t){
  if (t->errore==nullptr) return;
  t->chiesto=true;
  prendiDaThread(t);
  throw eccezioneCpl(t->errore);
}
static vector<threadObj*> threadDi(arrayObj* a,const char* chi){
  vector<threadObj*> v;
  for (obj* o:interoOgg(a)->elementi()) {
	threadObj* t=dynamic_cast<threadObj*>(o);
	if (t==nullptr) throw domain_error(string(chi)+": threads: value "+o->print()+" is not a thread");
	v.push_back(t);
  }
  return v;
}

NATIVE_METHODS(thread)
static const bool bi_puro=false;                           // aspettano, e cedono il risultato

BUILTIN_PROC(Join, ())
  fuoriDaOwn("Join");
  subito(self);
  aspettaVeloce(self);
  if (self->finito() && self->errore==nullptr) return;
  insieme::esclusivo e_;
  aspettaUno({self},"Join");
  rilanciaDaThread(self);
END_BUILTIN(Join)

BUILTIN_FUNC(any, Result, ())
  if (self->tipoT->elem()==nullptr) throw domain_error("Result: the thread runs a proc, it has no result");
  fuoriDaOwn("Result");
  subito(self);
  aspettaVeloce(self);
  // finito e niente da cedere: non serve fermare nessuno
  if (self->finito() && self->errore==nullptr && self->risultato->cessione()==obj::COMUNE) return self->risultato;
  insieme::esclusivo e_;
  aspettaUno({self},"Result");
  rilanciaDaThread(self);
  prendiDaThread(self);
  return self->risultato;
END_BUILTIN(Result)

BUILTIN_FUNC(bool, Finished, ())
  RETURN_BOOL(self->finito());
END_BUILTIN(Finished)
END_NATIVE_METHODS

namespace impuro_thread { static const bool bi_puro=false;

// tutti, anche se qualcuno e' fallito; poi l'errore del primo fallito nell'ordine dell'array
BUILTIN_PROC(Join, (P_NOTARRAY_THREAD(threads)))
  vector<threadObj*> v=threadDi(threads,"Join");
  fuoriDaOwn("Join");
  vector<lockgc_ptr<obj>> tieni_(v.begin(),v.end());       // un lavoro eseguito qui puo' cambiare l'array
  for (threadObj* t:v) {subito(t);aspettaVeloce(t);}
  insieme::esclusivo e_;
  for (threadObj* t:v) aspettaUno({t},"Join");
  for (threadObj* t:v) rilanciaDaThread(t);
END_BUILTIN(Join)

// la posizione di quello finito per primo, senza il suo errore
BUILTIN_FUNC(int, JoinAny, (P_NOTARRAY_THREAD(threads)))
  insieme::esclusivo e_;
  vector<threadObj*> v=threadDi(threads,"JoinAny");
  if (v.empty()) throw domain_error("JoinAny: the array is empty");
  fuoriDaOwn("JoinAny");
  aspettaUno(v,"JoinAny");
  size_t k=v.size();
  for (size_t i=0;i<v.size();i++) if (v[i]->finito() && (k==v.size() || v[i]->ordine<v[k]->ordine)) k=i;
  RETURN_INT((int64_t)k);
END_BUILTIN(JoinAny)
}

void pcodeLoadXResult::exec(interp& in) const {
  obj* o=in.stack[in.sp];
  if (typeid(*o)==typeid(threadObj)) {
	threadObj* t=static_cast<threadObj*>(o);
	if (t->finito() && t->errore==nullptr && t->tipoT->elem()!=nullptr && ilMioFilo->possiede.empty()
	    && (t->tiene==theFiloId || t->risultato->cessione()==obj::COMUNE)) {
	  const pcode& x=(*in.prg)[in.pc+1];
	  if (x.getCode()==P_CALL && x.getIntValue()==0) {in.stack[in.sp]=t->risultato;in.pc++;return;}
	}
  }
  pcodeLoadX::exec(in);
}
void pcodeThreadType::exec(interp& in) const {
  if (value) in.stack[in.sp]=new threadType(in.stack[in.sp]);
  else {in.stack.push_back(theThreadType.get());in.sp++;}
}

// --- start ---

// il pc dell'ultimo pre (o stato, o osservatore) della testa di p; true se p e' un generatore
static bool leggiTestaDavvero(const procObj* p,int& ultimo){
  pcodeProgram& prg=*const_cast<pcodeProgram*>(p->programma());
  int dentro=0;
  ultimo=p->inizioCorpo()-1;                               // -1: vale gia' il primo LINE
  for (int i=ultimo+1;i<prg.size();i++) switch (prg.get(i).getCode()) {
	case P_ENDPROC: case P_ENDFUNC: case P_ABSTRACT: return false;
	case P_BEGIN: dentro++;break;
	case P_ENDBEGIN: dentro--;break;
	case P_GENERATOR: return true;
	case P_PRE: case P_STATE_PRE: if (dentro==0) ultimo=i;break;
	default: break;
  }
  return false;
}

// si ricorda nel layout, che e' della func: dispari = un generatore
static bool leggiTesta(const procObj* p,int& ultimo){
  const layout* l=p->getLayout();
  int v=l==nullptr?0:l->testa.load(std::memory_order_relaxed);
  if (v==0) {
	bool g=leggiTestaDavvero(p,ultimo);
	if (l!=nullptr) l->testa.store((ultimo+2)*2+g,std::memory_order_relaxed);
	return g;
  }
  ultimo=v/2-2;
  return v&1;
}

// le radici del thread nuovo: i frame in uso (dalla base in poi, per una func sul posto), l'oggetto chiamato e i decoratori di un metodo inoltrato
static void radiciDelFilo(vector<obj*>& tieni,const size_t* basi,size_t nudi,interp& in,const cessione::su& f){
  auto inst=[&](obj*& o){
	obj* prima=o;
	f(o);
	if (o!=prima) tieni.push_back(prima);
  };
  auto tutti=[&](auto& pila,size_t i){for (;i<pila.inUso();i++) cessione::contesto(pila.tutti()[i],inst);};
  tutti(*thePilaProcVars,basi[0]);tutti(*thePilaFuncVars,basi[1]);tutti(*thePilaMethVars,basi[2]);tutti(*thePilaMethFuncVars,basi[3]);
  for (size_t i=nudi;i<theFrameNudi.size();i++) cessione::contesto(theFrameNudi[i],inst);
  obj* m=in.stack[0];
  if (typeid(*m)==typeid(funcObj) || typeid(*m)==typeid(procObj)) return;
  if (methObj* x=dynamic_cast<methObj*>(m)) x->rilega(inst);
  else if (methFuncObj* y=dynamic_cast<methFuncObj*>(m)) y->rilega(inst);
  auto decora=[&](vector<strato>& v){for (strato& s:v) {obj* o=s.inst;inst(o);s.inst=static_cast<instanceObj*>(o);}};
  if (methObjInoltro* x=dynamic_cast<methObjInoltro*>(m)) decora(x->strati);
  else if (methFuncObjInoltro* y=dynamic_cast<methFuncObjInoltro*>(m)) decora(y->strati);
}

// i parametri sono legati e i pre passati: gli argomenti diventano del thread e chi ha fatto start riprende
static void fineTesta(filo* me){
  me->testa=false;
  me->chiamato=nullptr;
}
static const size_t DA_ZERO[4]={0,0,0,0};
static int frameDi(const layout* l,const size_t* basi){
  int quanti=0;
  auto conta=[&](auto& pila,size_t i){for (;i<pila.inUso();i++) if (pila.tutti()[i]->layoutInUso()==l) quanti++;};
  conta(*thePilaProcVars,basi[0]);conta(*thePilaFuncVars,basi[1]);conta(*thePilaMethVars,basi[2]);conta(*thePilaMethFuncVars,basi[3]);
  return quanti;
}
static void testaFinita(interp& in){
  filo* me=ilMioFilo;
  if (!me->testa || in.prg!=me->chiamato->programma() || in.pc<=me->dopoTesta) return;
  const layout* l=me->chiamato->getLayout();
  if (frameDi(l,DA_ZERO)!=1 || in.context->layoutInUso()!=l) return;  // un'altra chiamata, dentro un default o un pre
  cessione c(me->cessione,me->padre->id,me->id,false);
  c.esegui([&](const cessione::su& f){radiciDelFilo(me->tieni,DA_ZERO,0,in,f);});
  fineTesta(me);
  {
	chiuso l2(theLucchetto);
	me->prof=0;
	me->libero=true;
	theEsterni++;
	dai(me->padre);
	riparti(me,l2);
  }
  spazzaMio();
  dopoIlTurno(me);
}

static void restituisciTenuti(const void* chi,vector<channelObj*>& t);
static void spedisciTutti(filo* me);
static void canaleFinito(filo* me);
static void canaliMorti();
// i thread del pool che aspettano un lavoro non contano
static int theTenuti=0;
static void contaVivi(){theQuanti=(int64_t)(theFili.size()-theOziosi.size()+theTenuti);}
static void svegliaChiAspetta(threadObj* t){
  for (filo* f:t->aspettano) sveglia(f);
  if (theAspettaTutti!=nullptr) sveglia(theAspettaTutti);
}

static void corpoDelPool(filo* me);
static void filoFinito(filo* me,filo* padre);
static void corpoDelFilo(filo* me){
  ilMioFilo=me;
  threadObj* t=me->t;
  gc::mioHeap=me->heap;
  pilaFrame<procVars> p1;pilaFrame<funcVars> p2;pilaFrame<methVars> p3;pilaFrame<methFuncVars> p4;
  thePilaProcVars=&p1;thePilaFuncVars=&p2;thePilaMethVars=&p3;thePilaMethFuncVars=&p4;
  theSecondario=theGuardaModuli=true;
  theFiloId=me->id;
  tipocheckOpzione=me->checkIniziale;
  me->check=&tipocheckOpzione;
  interpCorrente=me->in.get();                             // nullptr per un thread del pool
  {
	chiuso l(theLucchetto);
	attendiTurno(me,l);
  }
  if (me->delPool) {corpoDelPool(me);filoFinito(me,nullptr);return;}
  std::exception_ptr e;
  try {
	dopoIlTurno(me);
	obj* f=me->in->stack[0];
	if (me->perNome) f->callPerNome(me->n,*me->in);
	else f->call(me->n,*me->in);
	if (me->canale!=nullptr) spedisciTutti(me);
	else t->risultato=me->in->stack[0];
  } catch (const filoFermato&) {
  } catch (...) {
	e=std::current_exception();
  }
  entraEsclusivo();                                        // la fine, fino a quando si lascia il turno
  bool inTesta=me->testa;
  if (e && inTesta) me->erroreTesta=e;
  else if (e) {
	t->errore=erroreDaEccezione(*me->in,e);
  }
  e=nullptr;
  thePosizioneErrore=posizioneErrore{};
  theErroreParametri=nullptr;
  t->tiene=me->id;
  t->ordine=++theOrdineFine;
  annunciaFine(t);
  t->f=nullptr;
  me->tieni.clear();
  me->in.reset();
  interpCorrente=nullptr;
  for (marchioNativo& x:theMarchiNativi) x.tipo=nullptr;
  canaleFinito(me);
  restituisciTenuti(me,me->tenuti);
  svegliaChiAspetta(t);
  if (t->errore==nullptr) t->unlock(); else theFalliti.push_back(t);   // con un errore lo tiene chi scrive quelli non chiesti
  filo* padre=inTesta?me->padre:nullptr;
  if (inTesta) fineTesta(me);
  filoFinito(me,padre);
}
// il thread esce, nel momento esclusivo
static void filoFinito(filo* me,filo* padre){
  thePilaProcVars->liberaTutti();thePilaFuncVars->liberaTutti();thePilaMethVars->liberaTutti();thePilaMethFuncVars->liberaTutti();
  theFili.erase(std::find(theFili.begin(),theFili.end(),me));
  contaVivi();
  theUsciti.push_back(me);
  if (theAspettaTutti!=nullptr) sveglia(theAspettaTutti);
  if (padre==nullptr) cercaAbbandonati();
  stdGC().unisci(gc::mioHeap,stdGC().primo());
  gc::mioHeap=nullptr;
  threadObj::liberaTutti();
  chiuso l(theLucchetto);
  if (padre!=nullptr) dai(padre); else {nessunoVaAvanti();passa();}
}

#ifndef _WIN32
static void* corpoPosix(void* p){corpoDelFilo(static_cast<filo*>(p));return nullptr;}
#endif
static void creaFilo(filo* f){
#ifdef _WIN32
  f->os=std::thread(corpoDelFilo,f);
#else
  pthread_attr_t a;
  pthread_attr_init(&a);
  pthread_attr_setstacksize(&a,(size_t)8<<20);             // come il principale
  sigset_t tutti,prima;
  sigfillset(&tutti);
  pthread_sigmask(SIG_SETMASK,&tutti,&prima);              // i segnali li prende il principale
  int e=pthread_create(&f->os,&a,corpoPosix,f);
  pthread_sigmask(SIG_SETMASK,&prima,nullptr);
  pthread_attr_destroy(&a);
  if (e!=0) throw domain_error(string("start: cannot create a thread: ")+strerror(e));
#endif
}
// i thread del sistema gia' finiti. Non hanno piu' bisogno del turno: al massimo si aspetta un istante
static void raccogliUsciti(){
  for (filo* f:theUsciti) {
#ifdef _WIN32
	f->os.join();
#else
	pthread_join(f->os,nullptr);
#endif
	delete f;
  }
  theUsciti.clear();
}

// un metodo legato nuovo uguale a p: quello di prima puo' stare in una variabile di chi fa start, e dopo la cessione deve
// indicare il guscio
static obj* rilegato(obj* p){
  if (auto* a=dynamic_cast<methObjInoltro*>(p)) return new methObjInoltro(a->legato(),a->originale(),vector<strato>(a->strati));
  if (auto* a=dynamic_cast<methFuncObjInoltro*>(p)) return new methFuncObjInoltro(a->legato(),a->originale(),vector<strato>(a->strati));
  if (auto* a=dynamic_cast<methObjInv*>(p)) return new methObjInv(a->legato(),a->originale(),a->inv,a->er);
  if (auto* a=dynamic_cast<methFuncObjInv*>(p)) return new methFuncObjInv(a->legato(),a->originale(),a->inv,a->er);
  if (auto* a=dynamic_cast<methObjDone*>(p)) return new methObjDone(a->legato(),a->originale());
  if (auto* a=dynamic_cast<methObjEvento*>(p)) return new methObjEvento(a->legato(),a->originale());
  if (auto* a=dynamic_cast<methObj*>(p)) return new methObj(a->legato(),a->originale());
  if (auto* a=dynamic_cast<methFuncObj*>(p)) return new methFuncObj(a->legato(),a->originale());
  return p;
}
// il chiamato di start: una func, una proc o un metodo scritti in cpl2
static bool funcSemplice(const obj* f){return typeid(*f)==typeid(funcObj) || typeid(*f)==typeid(procObj);}
static procObj* daLanciare(obj* f,int n,interp& in,bool perNome){
  if (funcSemplice(f)) return static_cast<procObj*>(f);
  lockgc_ptr<obj> r{f};
  if (instanceObj* i=dynamic_cast<instanceObj*>(f)) r=i->classe()->posCall<0?i->inoltroSpeciale("Call"):i->classe()->legaMetodo(i->classe()->posCall,i);
  else if (inheritedObj* h=dynamic_cast<inheritedObj*>(f)) r=h->metodoDaChiamare(in);
  in.stack[in.sp-n]=r;
  if (templateObj* t=dynamic_cast<templateObj*>(r.get())) {if (t->genere!=templateObj::CLASSE) r=t->istanziaValore(t->inferisci(n,in,perNome));}
  else if (templateLegato* l=dynamic_cast<templateLegato*>(r.get())) r=l->istanzia(l->t->inferisci(n,in,perNome));
  in.stack[in.sp-n]=r;
  procObj* p=dynamic_cast<procObj*>(r.get());
  if (p==nullptr || p->procType()==0) throw domain_error("start: only a func, a proc or a method written in cpl2 can be started, not "+r->print());
  p=static_cast<procObj*>(rilegato(p));
  in.stack[in.sp-n]=p;
  return p;
}

// --- start max: quando i thread bastano, la chiamata si fa sul posto (change start-max) ---
// Le regole sono quelle di un thread: theSecondario acceso, gli argomenti ceduti alla fine della testa, gli errori del corpo
// nel valore. Nessun momento esclusivo, se non c'e' da cedere un'istanza con Done

static void segniDelPosto(const postoStart* q){            // i segni di prima di q
  theSecondario=q->secondario;theGuardaModuli=q->guarda;
}
static postoStart* lasciaPosto(){
  postoStart* q=ilMioFilo->posto;
  if (q==nullptr) return nullptr;
  const postoStart* primo=q;
  while (primo->prima!=nullptr) primo=primo->prima;
  segniDelPosto(primo);
  ilMioFilo->posto=nullptr;
  return q;
}
static void riprendiPosto(postoStart* q){
  if (q==nullptr) return;
  ilMioFilo->posto=q;
  theSecondario=theGuardaModuli=true;
}
// la chiamata di start pool finita la testa. Passa solo per le funzioni C++ della chiamata, mai per un catch di cpl2
struct testaMessaDaParte {};
// un lavoro che riparte: il frame torna com'era. Lo chiama anche chiamaPromesse, che ne legge i parametri prima del corpo
static void frameSalvato(interp& in,const procObj* p){
  postoStart* q=in.posto;
  if (q->riprende==nullptr || p->getLayout()!=q->chiamato->getLayout() || frameDi(p->getLayout(),q->basi)!=1) return;
  for (auto& c:q->riprende->lav->frame) in.context->mettiSlot(c.pos,c.tipo,c.valore);
}
// old, stati e pre, un'istruzione per volta; ultimo: il pc dell'ultimo pre
static void eseguiTesta(interp& in,int ultimo){
  while (true) {
	const pcode& x=(*in.prg)[in.pc];
	const int c=x.getCode();
	if (c==P_ENDFUNC || c==P_ENDPROC || c==P_ABSTRACT || (in.pc>ultimo && (c==P_LINE || c==P_NATIVE))) break;
	x.exec(in);
	in.pc++;
  }
}
// i parametri sono legati: i pre, poi la cessione. Un default puo' chiamare altre func, o la stessa
__attribute__((noinline)) static void testaSulPosto(interp& in,const procObj* p){
  postoStart* q=in.posto;
  if (q->leggero) {                                        // niente da cedere (change start-max-veloce)
	// con i tipi controllati un predicato with puo' chiamare altre func, o la stessa, mentre si legano i parametri
	if (tipocheckOpzione && (p!=q->chiamato || frameDi(p->getLayout(),q->basi)!=1)) return;
	in.posto=nullptr;
	if (q->dopoTesta>=p->inizioCorpo()) eseguiTesta(in,q->dopoTesta);
	q->testa=false;
	return;
  }
  if (p->getLayout()!=q->chiamato->getLayout() || frameDi(p->getLayout(),q->basi)!=1) return;
  if (q->riprende!=nullptr) frameSalvato(in,p);
  in.posto=nullptr;
  if (q->riprende!=nullptr) {in.pc=q->riprende->lav->pc;return;}
  eseguiTesta(in,q->dopoTesta);
  bool serve=false;
  radiciDelFilo(q->tieni,q->basi,q->nudi,in,[&](obj*& o){if (o!=nullptr && o->cessione()!=obj::COMUNE) serve=true;});
  if (serve) {
	// un lavoro del pool non si sa chi lo eseguira': a nessuno, come un elemento di un canale
	struct cessione c(nuovaCessione("handed over to a thread",*q->di),theFiloId,q->accoda!=nullptr?0:theFiloId,false);
	c.esegui([&](const cessione::su& f){radiciDelFilo(q->tieni,q->basi,q->nudi,in,f);});
  }
  q->testa=false;
  if (q->accoda==nullptr) return;
  threadObj::lavoro* l=q->accoda->lav.get();
  contextObj* v=in.context;
  for (int i=0;i<v->dimensione();i++) if (v->dichiarato(i)) l->frame.push_back({i,v->tipoSlot(i),v->slot(i)});
  const int quanti=p->parametriRegolari();
  for (int i=0;i<quanti;i++) l->argomenti.push_back(v->slot(i));
  l->pc=in.pc;
  throw testaMessaDaParte{};
}
static threadType* tipoDelThread(procObj* p){
  if (p->procType()!=2) return theThreadType.get();
  auto& c=static_cast<funcObj*>(p)->tipoT;
  obj* t=c.load(std::memory_order_acquire);
  if (t==nullptr) {
	t=new threadType(static_cast<funcObj*>(p)->tipoRisultato());
	c.store(t,std::memory_order_release);
  }
  return static_cast<threadType*>(t);
}
// p con gli argomenti sulla pila di mio, nel thread corrente ma con le regole di un thread. L'errore, o nullptr
static std::exception_ptr giraQui(interp& mio,postoStart& q,threadObj* t,procObj* p,int n,bool perNome){
  filo* me=ilMioFilo;
  q.basi[0]=thePilaProcVars->inUso();q.basi[1]=thePilaFuncVars->inUso();q.basi[2]=thePilaMethVars->inUso();q.basi[3]=thePilaMethFuncVars->inUso();
  q.nudi=theFrameNudi.size();
  q.chiamato=p;
  q.prima=me->posto;
  q.secondario=theSecondario;q.guarda=theGuardaModuli;
  mio.posto=&q;
  t->gusci=&q.tieni;
  std::exception_ptr e;
  {
	struct rimetti {
	  filo* me;postoStart* q;interp* i;threadObj* t;
	  ~rimetti(){me->posto=q->prima;segniDelPosto(q);interpCorrente=i;t->gusci=nullptr;}
	} r{me,&q,interpCorrente,t};
	me->posto=&q;
	theSecondario=theGuardaModuli=true;
	interpCorrente=&mio;
	try {
	  if (perNome) p->callPerNome(n,mio); else p->call(n,mio);
	  t->risultato=mio.stack[0];
	} catch (const filoFermato&) {throw;
	} catch (const testaMessaDaParte&) {
	} catch (...) {e=std::current_exception();}
	if (e && !q.testa) t->errore=erroreDaEccezione(mio,e);
	else if (e) theErroreParametri=nullptr;
	thePosizioneErrore=posizioneErrore{};                  // un errore della testa vale la riga dello start
  }
  if (!q.tenuti.empty()) {insieme::esclusivo x;restituisciTenuti(&q,q.tenuti);}
  return e;
}
// la strada corta (change start-max-veloce): una func del modulo, chiamata con tutti i suoi parametri, e valori che non si cedono. Gira
// sulla pila di chi lancia; il threadObj nasce solo alla fine
static bool leggera(interp& in,int n,bool perNome,const procObj* p){
  if (perNome || !funcSemplice(p) || n!=p->parametriRegolari() || p->conVariadici()) return false;
  for (int i=in.sp-n+1;i<=in.sp;i++) if (in.stack[i]->cessione()!=obj::COMUNE) return false;
  return true;
}
static void sulPostoLeggera(interp& in,int n,procObj* p,int ultimo){
  const int base=in.sp-n;
  filo* me=ilMioFilo;
  postoStart q;
  q.leggero=true;q.chiamato=p;q.prima=me->posto;
  q.dopoTesta=ultimo;
  if (tipocheckOpzione) {q.basi[0]=thePilaProcVars->inUso();q.basi[1]=thePilaFuncVars->inUso();q.basi[2]=thePilaMethVars->inUso();q.basi[3]=thePilaMethFuncVars->inUso();}
  q.secondario=theSecondario;q.guarda=theGuardaModuli;
  threadType* tt=tipoDelThread(p);
  std::exception_ptr e;
  {
	struct rimetti {
	  filo* me;postoStart* q;interp& in;
	  ~rimetti(){me->posto=q->prima;segniDelPosto(q);in.posto=nullptr;}
	} r_{me,&q,in};
	me->posto=&q;in.posto=&q;
	theSecondario=theGuardaModuli=true;
	try {p->call(n,in);
	} catch (const filoFermato&) {throw;
	} catch (...) {
	  if (q.testa) {theErroreParametri=nullptr;thePosizioneErrore=posizioneErrore{};throw;}
	  e=std::current_exception();
	}
  }
  threadObj* t;
  if (__builtin_expect(e!=nullptr,0)) {
	in.stack.resize(base+1);in.sp=base;in.stack[base]=p;
	lockgc_ptr<threadObj> tt_{new threadObj(tt,p,nullptr)};
	t=tt_.get();
	t->errore=erroreDaEccezione(in,e);
	thePosizioneErrore=posizioneErrore{};
	insieme::esclusivo x;
	t->lock();
	theFalliti.push_back(t);
  } else {
	t=new threadObj(tt,p,nullptr);                         // il risultato e' ancora sulla pila
	t->risultato=in.stack[base];
  }
  if (__builtin_expect(!q.tenuti.empty(),0)) {lockgc_ptr<threadObj> k{t};insieme::esclusivo x;restituisciTenuti(&q,q.tenuti);}
  t->tiene=theFiloId;
  t->ordine.store(1+theOrdineFine.fetch_add(1,std::memory_order_relaxed),std::memory_order_release);
  in.stack[base]=t;
}
static void sulPosto(interp& in,int n,bool perNome,procObj* p,int ultimo){
  const int base=in.sp-n;
  lockgc_ptr<obj> tieni{tipoDelThread(p)};
  lockgc_ptr<threadObj> t{new threadObj(static_cast<threadType*>(tieni.get()),p,nullptr)};
  interp mio(in.prg->modulo,in.prg);
  mio.stack.assign(in.stack.begin()+base,in.stack.begin()+in.sp+1);
  mio.sp=n;mio.pc=in.pc;                                   // un errore dopo il corpo (un invariante) e' alla riga dello start
  postoStart q;
  q.dopoTesta=ultimo;q.di=&in;
  std::exception_ptr e=giraQui(mio,q,t.get(),p,n,perNome);
  t.get()->tiene=theFiloId;
  t.get()->ordine=++theOrdineFine;
  if (t.get()->errore!=nullptr) {                          // lo tiene chi scrive quelli non chiesti
	insieme::esclusivo x;
	t.get()->lock();
	theFalliti.push_back(t.get());
  }
  in.stack.resize(base+1);
  in.sp=base;
  in.stack[base]=t.get();
  if (e && q.testa) std::rethrow_exception(e);
}

// --- start pool: chi lancia prosegue sempre (change start-pool) ---
// La testa la esegue chi lancia; il lavoro poi sta in theCoda finche' c'e' un posto, o finche' qualcuno ne chiede il risultato.
// Riparte rifacendo la chiamata con gli argomenti gia' legati: frameSalvato rimette il frame, e il corpo comincia dopo la testa

static void preparaLavoro(interp& mio,postoStart& q,threadObj* t){
  threadObj::lavoro* l=t->lav.get();
  if (l->diretto) q.leggero=true;
  mio.stack.assign(1,t->func);
  mio.stack.insert(mio.stack.end(),l->argomenti.begin(),l->argomenti.end());
  mio.sp=(int)l->argomenti.size();mio.pc=l->pcDa;
  q.testa=false;q.riprende=t;q.chiamato=t->func;
  mio.posto=&q;
}
// t e' finito, qui
static void lavoroFinito(threadObj* t){
  std::optional<insieme::esclusivo> x;
  if (t->errore!=nullptr || !t->aspettano.empty()) x.emplace();   // aspettano cambia solo nel momento esclusivo
  t->tiene=theFiloId;
  t->f=nullptr;
  t->lav.reset();
  const bool bene=t->errore==nullptr;
  t->ordine=++theOrdineFine;
  annunciaFine(t);
  if (x) svegliaChiAspetta(t);
  if (bene) t->unlock(); else theFalliti.push_back(t);
}
static bool ceUnPosto(){return !theCoda.empty() && !theFine && theOccupati<theCoda.front()->lav->posti;}
static threadObj* togliPrimo(filo* f){                     // con theLuPool: il primo della coda a f
  threadObj* t=theCoda.front();
  theCoda.pop_front();
  t->accodato=false;
  t->f=f;
  f->t=t;
  f->occupa=true;
  theOccupati++;
  return t;
}
// i primi della coda ai thread del pool che non fanno niente. true: ci sono ancora posti, e servono thread nuovi
static bool affida(){
  std::lock_guard<std::mutex> l(theLuPool);
  while (ceUnPosto() && !theOziosi.empty()) {
	filo* f=theOziosi.back();
	theOziosi.pop_back();
	if (f->tenuto) {f->tenuto=false;theTenuti--;}
	togliPrimo(f);
	f->attende->avanti(true);
	contaVivi();
  }
  return ceUnPosto();
}
// un lavoro ancora in coda, chiesto da questo thread, che lo esegue: starebbe comunque fermo ad aspettare lui
static void eseguiQui(threadObj* t);
static void subito(threadObj* t){
  if (!t->accodato) return;                                // cambia una volta sola: se intanto parte si aspetta e basta
  bool altri;
  {
	std::lock_guard<std::mutex> l(theLuPool);
	if (!t->accodato) return;
	theCoda.erase(std::prev(std::find(theCoda.rbegin(),theCoda.rend(),t).base()));   // spesso e' fra gli ultimi
	t->accodato=false;
	t->f=ilMioFilo;                                        // non puo' aspettare se stesso
	altri=ceUnPosto();                                     // il primo della coda puo' essere un altro, con piu' posti
  }
  if (altri) {insieme::esclusivo x;avanza();}
  eseguiQui(t);
}
static void eseguiQui(threadObj* t){
  struct finito {threadObj* t;~finito(){lavoroFinito(t);}} f_{t};
  interp mio(t->lav->da->modulo,t->lav->da);
  postoStart q;
  preparaLavoro(mio,q,t);
  giraQui(mio,q,t,t->func,mio.sp,false);
}
static long nuovoId(){static std::atomic<long> ultimo{1};return ++ultimo;}
// nel momento esclusivo: fa partire i primi della coda, finche' ci sono posti. Un thread che non si puo' creare: resta in
// coda, e lo eseguira' chi lo chiede, o il principale alla fine
static bool creaDelPool(threadObj* dato){
	std::unique_ptr<filo> nuovo(new filo());
	filo* f=nuovo.get();
	f->id=nuovoId();
	f->prof=1;
	f->delPool=true;
	f->checkIniziale=tipocheckOpzione;
	{gc::Heap* mio=gc::mioHeap;f->heap=stdGC().nuovoHeap();gc::mioHeap=mio;}
	dato->f=f;f->t=dato;
	try {creaFilo(f);} catch (...) {dato->f=nullptr;stdGC().unisci(f->heap,stdGC().primo());return false;}
	nuovo.release();
	theFili.push_back(f);
	contaVivi();
	chiuso l(theLucchetto);
	inCoda(f);
	return true;
}
static void avanza(){
  while (affida()) {
	std::unique_ptr<filo> nuovo(new filo());
	filo* f=nuovo.get();
	f->id=nuovoId();
	f->prof=1;
	f->delPool=true;
	f->checkIniziale=tipocheckOpzione;
	{gc::Heap* mio=gc::mioHeap;f->heap=stdGC().nuovoHeap();gc::mioHeap=mio;}
	threadObj* t=togliPrimo(f);
	try {creaFilo(f);} catch (...) {
	  theOccupati--;
	  t->f=nullptr;t->accodato=true;theCoda.push_front(t);
	  stdGC().unisci(f->heap,stdGC().primo());
	  return;
	}
	nuovo.release();
	theFili.push_back(f);
	contaVivi();
	chiuso l(theLucchetto);
	inCoda(f);
  }
}
// il prossimo lavoro per questo thread, che ha finito il suo. Se non ce n'e' aspetta un poco: creare un thread costa di piu'
// un lavoro di start max piu' breve di MINUSCOLO costa piu' a passarlo che a farlo: il suo posto resta chiuso per CHIUSO, cosi'
// una ricorsione senza soglia va quasi come in fila (misure nel design della change start-max-veloce)
static const auto MINUSCOLO=std::chrono::microseconds(100),CHIUSO=std::chrono::microseconds(4000);
static bool prossimoLavoro(filo* me,bool breve){
  segnale s;
  me->t=nullptr;
  {
	std::lock_guard<std::mutex> l(theLuPool);
	if (me->occupa) {me->occupa=false;theOccupati--;}
	if (ceUnPosto()) {togliPrimo(me);return true;}
	if (theFine || theAspettaTutti!=nullptr) return false;
	me->attende=&s;
	theOziosi.push_back(me);
	if (breve) {me->tenuto=true;theTenuti++;}
	contaVivi();
  }
  struct via {                                             // se intanto gli hanno dato un lavoro non c'e' piu'
	filo* me;
	~via(){
	  std::lock_guard<std::mutex> l(theLuPool);
	  theOziosi.erase(std::remove(theOziosi.begin(),theOziosi.end(),me),theOziosi.end());
	  if (me->tenuto) {me->tenuto=false;theTenuti--;}
	  me->attende=nullptr;
	  contaVivi();
	}
  };
  try {
	via v{me};
	if (breve && !aspettaSegnale(theLuPool,s,0,CHIUSO)) {
	  std::lock_guard<std::mutex> l(theLuPool);
	  if (me->tenuto) {me->tenuto=false;theTenuti--;contaVivi();}
	}
	aspettaSegnale(theLuPool,s,0);
  } catch (const filoFermato&) {}
  return me->t!=nullptr;
}
// un thread del pool: un lavoro dopo l'altro finche' ce ne sono, ognuno con la sua identita'. Entra ed esce nel momento esclusivo
static void eseguiCorpo(threadObj* t,const string& modulo);
static void corpoDelPool(filo* me){
  esceEsclusivo();
  do {
	threadObj* t=me->t;
	const bool conta=!me->occupa && !t->lav->fai;             // le chiamate ipc non fanno chiudere posti
	const auto inizio=std::chrono::steady_clock::now();
	me->in.reset(new interp(t->lav->da->modulo,t->lav->da));
	interpCorrente=me->in.get();
	postoStart q;
	if (t->lav->corpo==nullptr && !t->lav->fai) preparaLavoro(*me->in,q,t);
	std::exception_ptr e;
	try {
	  dopoIlTurno(me);
	  if (t->lav->corpo!=nullptr) eseguiCorpo(t,t->lav->da->nome);
	  else if (t->lav->fai) t->lav->fai();
	  else {
		t->func->call(me->in->sp,*me->in);
		t->risultato=me->in->stack[0];
	  }
	} catch (const filoFermato&) {
	} catch (...) {e=std::current_exception();}
	if (e) t->errore=erroreDaEccezione(*me->in,e);
	e=nullptr;
	thePosizioneErrore=posizioneErrore{};
	theErroreParametri=nullptr;
	me->in.reset();
	interpCorrente=nullptr;
	for (marchioNativo& x:theMarchiNativi) x.tipo=nullptr;
	if (!me->tenuti.empty()) {insieme::esclusivo x;restituisciTenuti(me,me->tenuti);}
	lavoroFinito(t);
	if (!prossimoLavoro(me,conta && std::chrono::steady_clock::now()-inizio<MINUSCOLO)) break;
	me->id=theFiloId=nuovoId();
  } while (true);
  entraEsclusivo();
}
// il numero di start max e start pool, tolto da sotto il chiamato
static int64_t massimo(interp& in,int n,bool pool){
  const int qui=in.sp-n-1;
  obj* v=in.stack[qui];
  intObj* m=typeid(*v)==typeid(intObj)?static_cast<intObj*>(v):nullptr;
  if (m==nullptr) throw domain_error(string("start: ")+(pool?"pool":"max")+": value "+v->print()+" is not compatible with type int!");
  const int64_t r=m->value;
  in.stack.erase(in.stack.begin()+qui);
  in.sp--;
  if (pool && r<1) throw domain_error("start: pool: the number of places must be at least 1");
  if (!pool && !ilMioFilo->possiede.empty()) throw domain_error("start: max cannot be used inside own");
  return r;
}

static void primoThread(){
  if (attesa::attiva()) return;
  thePrincipale.id=theFiloId;
  thePrincipale.check=&tipocheckOpzione;
#ifndef _WIN32
  pthread_sigmask(SIG_SETMASK,nullptr,&attesa::maschera);
#endif
  GC::get().setDopoMarcatura2(canaliMorti);
  insieme::entra=entraEsclusivo;insieme::esce=esceEsclusivo;
  attesa::lascia=lasciaTurno;
  theSosta.wait=sostaNativa;theSosta.enter=entraAMano;theSosta.leave=esceAMano;
  attesa::riprendi=riprendiTurno;
  attesa::fermo=dafermare;
  cout.flush();
}
// il momento esclusivo anche per il primo start, quando insieme::entra non c'e' ancora
struct esclusivoStart {esclusivoStart(){entraEsclusivo();}~esclusivoStart(){esceEsclusivo();}};
// la testa subito, poi il lavoro in coda
static threadObj* mettiDaParte(interp& in,int n,bool perNome,procObj* p,int ultimo,int64_t posti){
  filo* me=ilMioFilo;
  const int base=in.sp-n;
  lockgc_ptr<obj> tieni{tipoDelThread(p)};
  lockgc_ptr<threadObj> t{new threadObj(static_cast<threadType*>(tieni.get()),p,nullptr)};
  t.get()->lav.reset(new threadObj::lavoro);
  t.get()->lav->posti=posti;t.get()->lav->da=in.prg;t.get()->lav->pcDa=in.pc;
  interp mio(in.prg->modulo,in.prg);
  mio.stack.assign(in.stack.begin()+base,in.stack.begin()+in.sp+1);
  mio.sp=n;mio.pc=in.pc;                                   // un errore dopo il corpo (un invariante) e' alla riga dello start
  postoStart q;
  q.dopoTesta=ultimo;q.di=&in;q.accoda=t.get();
  std::exception_ptr e;
  {
	struct nascondi {                                      // nel thread di uno start le variabili prese qui non ci sarebbero
	  filo* me;vector<chiaveOwn> k;bool prima;
	  explicit nascondi(filo* f):me{f},prima{f->nascoste}{k.swap(me->possiede);if (!k.empty()) me->nascoste=true;}
	  ~nascondi(){me->possiede.swap(k);me->nascoste=prima;}
	} s{me};
	e=giraQui(mio,q,t.get(),p,n,perNome);
  }
  in.stack.resize(base+1);
  in.sp=base;
  in.stack[base]=t.get();
  if (e) std::rethrow_exception(e);
  t.get()->lock();
  return t.get();
}
// start max quando sembra che ci sia un posto: a un thread che non fa niente, a uno nuovo, o qui se intanto l'ha preso un altro
static bool lancia(threadObj* t,int64_t massimi);
static void avviaMax(interp& in,int n,bool perNome,procObj* p,int ultimo,int64_t massimi){
  threadObj* t;
  if (!tipocheckOpzione && ultimo<p->inizioCorpo() && leggera(in,n,perNome,p)) {
	const int base=in.sp-n;
	t=new threadObj(tipoDelThread(p),p,nullptr);
	t->lock();
	t->lav.reset(new threadObj::lavoro);
	t->lav->diretto=true;t->lav->da=in.prg;t->lav->pcDa=in.pc;
	t->lav->argomenti.assign(in.stack.begin()+base+1,in.stack.begin()+in.sp+1);
	in.stack.resize(base+1);
	in.sp=base;
	in.stack[base]=t;
  } else t=mettiDaParte(in,n,perNome,p,ultimo,0);
  if (lancia(t,massimi)) return;
  t->f=ilMioFilo;
  eseguiQui(t);
}
static bool lancia(threadObj* t,int64_t massimi){
  if (attesa::attiva()) {
	std::lock_guard<std::mutex> l(theLuPool);
	if (theQuanti<massimi && !theFine) for (size_t i=theOziosi.size();i-->0;) {
	  filo* f=theOziosi[i];
	  if (f->tenuto) continue;
	  theOziosi.erase(theOziosi.begin()+i);
	  t->f=f;f->t=t;
	  f->attende->avanti(true);
	  contaVivi();
	  return true;
	}
  }
  if (theQuanti<massimi) {
	esclusivoStart x;
	primoThread();
	raccogliUsciti();
	if (theQuanti<massimi && creaDelPool(t)) return true;
  }
  return false;
}
// --- start max in un corpo tradotto (change start-max-veloce). Senza posto la chiamata la fa il C++ e qui non si arriva; il
// threadObj non lo vede nessun programma cpl2, solo la variabile C++, che ne tiene un lock
static threadObj* threadPerCpp(){
  threadObj* t=new threadObj(theThreadType,nullptr,nullptr);
  t->risultato=theNil;
  t->lock();
  return t;
}
static void* avviaDaCpp(int64_t massimi,cpl2_body corpo,int32_t n,const cpl2_value* a){
  if (theQuanti>=massimi || theFine) return nullptr;
  interp& in=*interpCorrente;
  threadObj* t=threadPerCpp();
  t->lock();                                               // finche' gira
  t->lav.reset(new threadObj::lavoro);
  threadObj::lavoro* l=t->lav.get();
  l->da=in.prg;l->pcDa=in.pc;
  l->corpo=corpo;
  l->valori.assign(a,a+n);
  for (cpl2_value& v:l->valori) if (v.type==CPL2_STR) {l->testi.emplace_back(v.s,(size_t)v.n);nativoTesto(l->testi.back(),&v);}
  bool partito=false;
  try {partito=lancia(t,massimi);} catch (...) {t->lav.reset();t->unlock();t->unlock();throw;}
  if (!partito) {t->lav.reset();t->unlock();t->unlock();return nullptr;}
  return t;
}
// ipc.cpp: una chiamata da fuori. Nessuno aspetta il thread: la risposta la da' fai
static bool lanciaIpc(obj* server,obj* oggetto,std::function<void()> fai){
  threadObj* t=threadPerCpp();                             // bloccato finche' non ha finito
  t->lav.reset(new threadObj::lavoro);
  t->lav->da=interpCorrente->prg;t->lav->pcDa=interpCorrente->pc;
  t->lav->argomenti={server,oggetto};
  t->lav->fai=std::move(fai);
  if (lancia(t,INT64_MAX)) return true;
  t->lav.reset();
  t->unlock();
  return false;
}
// nel thread nuovo, il corpo C++ con i suoi contratti
static void eseguiCorpo(threadObj* t,const string& modulo){
  threadObj::lavoro* l=t->lav.get();
  esitoNativo e;
  cpl2_call2 chiamata{{&e,nativoRisultato,nativoErrore},nativoRaise};
  l->corpo(&chiamata.base,l->valori.data());
  if (dafermare()) throw filoFermato{};
  if (e.errore) {
	if (e.riga>0) erroreTradotto(e,modulo);
	throw domain_error(e.testo);
  }
  if (e.v.type==CPL2_STR) nativoTesto(e.testo,&e.v);
  t->risultato=nuovoValore(&e.v);
}
// una chiamata fatta dal C++ e finita con un errore: diventa un thread finito male, che theFalliti tiene fino alla fine
static void* fallitoDaCpp(int32_t riga,const cpl2_value* v,const char* m,int64_t n){
  lockgc_ptr<obj> valore{v==nullptr?nullptr:nuovoValore(v)};
  lockgc_ptr<erroreObj> e{new erroreObj(valore.get(),string(m,(size_t)n),interpCorrente->prg->nome,riga)};
  threadObj* t=threadPerCpp();
  t->errore=e.get();
  t->tiene=theFiloId;
  t->ordine=++theOrdineFine;
  insieme::esclusivo x;
  t->lock();
  theFalliti.push_back(t);
  return t;
}
static int32_t risultatoPerCpp(void* x,cpl2_value* out,int32_t* riga,cpl2_value* messaggio){
  threadObj* t=static_cast<threadObj*>(x);
  aspettaVeloce(t);
  if (!t->finito()) {insieme::esclusivo e_;aspettaUno({t},"Result");}
  const obj* v=t->risultato;
  int32_t esito=1;
  if (t->errore!=nullptr) {
	t->chiesto=true;
	*riga=t->errore->riga;
	nativoTesto(t->errore->messaggio,messaggio);
	v=t->errore->valore;
	esito=v==nullptr?0:2;
	if (v==nullptr) v=theNil;
  }
  const obj* tipo=v->tipoDi();
  leggiValore(v,tipo==theIntType?CPL2_INT:tipo==theFloatType?CPL2_FLOAT:tipo==theBoolType?CPL2_BOOL:CPL2_STR,out);
  return esito;
}
static void lasciaDaCpp(void* t){static_cast<threadObj*>(t)->unlock();}
static const bool perCpp_=[]{
  theSosta.busy=reinterpret_cast<const int64_t*>(&theQuanti_.n);
  theSosta.start=avviaDaCpp;theSosta.failed=fallitoDaCpp;theSosta.result=risultatoPerCpp;theSosta.drop=lasciaDaCpp;
  return true;}();
static void accoda(interp& in,int n,bool perNome,procObj* p,int ultimo,int64_t posti){
  threadObj* t=mettiDaParte(in,n,perNome,p,ultimo,posti);
  {
	std::lock_guard<std::mutex> l(theLuPool);
	t->accodato=true;
	theCoda.push_back(t);
  }
  if (attesa::attiva() && !affida()) return;
  esclusivoStart x;
  primoThread();
  raccogliUsciti();
  avanza();
}

static obj* nuovoCanaleDi(filo* f,procObj* p);
void pcodeStart::exec(interp& in) const {
  filo* me=ilMioFilo;
  const bool conMax=flag&CALL_MASSIMO,pool=flag&CALL_CODA;
  std::optional<esclusivoStart> esc_;
  if (!conMax && !pool) esc_.emplace();
  if (me->testa || (me->posto!=nullptr && me->posto->testa)) throw domain_error("start: not allowed while the arguments of another start are evaluated");
  const int64_t massimi=conMax || pool?massimo(in,value,pool):0;
  int n=value;
  bool perNome=flag&CALL_NOMI;
  if (flag&CALL_RIBALTA) n=espandi(in,n,perNome);
  const int base=in.sp-n;
  for (int i=1;i<=n;i++) if (typeid(*in.stack[base+i])==typeid(refObj))
	throw domain_error("start: a thread cannot take a variable by reference");
  procObj* p=daLanciare(in.stack[base],n,in,perNome);
  int ultimo=0;
  const bool generatore=leggiTesta(p,ultimo);
  if (pool) {
	if (generatore) throw domain_error("start: pool cannot be used with a generator");
	accoda(in,n,perNome,p,ultimo,massimi);
	return;
  }
  if (conMax) {
	if (generatore) throw domain_error("start: max cannot be used with a generator");
	if (theQuanti.load(std::memory_order_relaxed)<massimi) avviaMax(in,n,perNome,p,ultimo,massimi);
	else if (leggera(in,n,perNome,p)) sulPostoLeggera(in,n,p,ultimo);
	else sulPosto(in,n,perNome,p,ultimo);
	return;
  }
  raccogliUsciti();
  threadType* tt=tipoDelThread(p);
  lockgc_ptr<obj> tieni{tt};
  primoThread();
  std::unique_ptr<filo> nuovo(new filo());
  filo* f=nuovo.get();
  f->id=nuovoId();
  f->testa=true;
  f->prof=1;
  f->heap=nullptr;
  f->padre=me;
  f->chiamato=p;
  f->dopoTesta=ultimo;
  f->cessione=nuovaCessione("handed over to a thread",in);
  f->n=n;
  f->perNome=perNome;
  f->checkIniziale=tipocheckOpzione;
  f->in.reset(new interp(in.prg->modulo,in.prg));
  f->in->stack.assign(in.stack.begin()+base,in.stack.begin()+in.sp+1);
  f->in->sp=n;f->in->pc=in.pc;
  lockgc_ptr<threadObj> t{new threadObj(tt,p,f)};
  f->t=t.get();
  lockgc_ptr<obj> canale{generatore?nuovoCanaleDi(f,p):nullptr};
  {gc::Heap* mio=gc::mioHeap;f->heap=stdGC().nuovoHeap();gc::mioHeap=mio;}
  try {creaFilo(f);} catch (...) {t->f=nullptr;canaleFinito(f);throw;}
  nuovo.release();
  t->lock();                                               // finche' gira, o ha un errore che nessuno ha chiesto
  theFili.push_back(f);
  contaVivi();
  {
	chiuso l(theLucchetto);
	dai(f);
	attendiTurno(me,l);
  }
  dopoIlTurno(me);
  std::exception_ptr e;
  if (t->finito() && f->erroreTesta) {std::swap(e,f->erroreTesta);}
  in.stack.resize(base+1);
  in.sp=base;
  in.stack[base]=generatore?canale.get():t.get();
  if (e) std::rethrow_exception(e);
}

// --- shared e own ---

static std::list<attesaOwn> theAttese;                     // in ordine di arrivo
static vector<pair<chiaveOwn,filo*>> thePossessi;
static std::mutex theLuOwn;                                // le due liste, fuori dai momenti esclusivi
static segnale theLibere[64],theCambiate[64];              // per variabile: si e' liberata, e' cambiata
static int casella(const chiaveOwn& k){return (int)(((size_t)k.first>>5)*31+k.second)&63;}

static filo* padrone(const chiaveOwn& k){
  for (auto& p:thePossessi) if (p.first==k) return p.second;
  return nullptr;
}
static bool tocca(const vector<chiaveOwn>& a,const vector<chiaveOwn>& b){
  for (auto& x:a) if (std::find(b.begin(),b.end(),x)!=b.end()) return true;
  return false;
}
// da' le variabili libere a chi le aspetta, nell'ordine: chi arriva dopo non passa davanti a chi ne aspetta una uguale
static void concedi(){
  vector<chiaveOwn> prenotate;
  for (attesaOwn& a:theAttese) {
	if (a.avuto || !a.daProvare) continue;
	bool libera=!tocca(a.k,prenotate);
	for (auto& x:a.k) if (padrone(x)!=nullptr) libera=false;
	if (!libera) {prenotate.insert(prenotate.end(),a.k.begin(),a.k.end());continue;}
	for (auto& x:a.k) thePossessi.push_back({x,a.f});
	a.f->possiede=a.k;
	a.avuto=true;
	if (a.f!=ilMioFilo) sveglia(a.f);
  }
}
static void lasciaVariabili(filo* f){
  thePossessi.erase(std::remove_if(thePossessi.begin(),thePossessi.end(),[f](auto& p){return p.second==f;}),thePossessi.end());
  f->possiede.clear();
}

pcodeOwn::pcodeOwn(const string& s):op{s}{
  code=P_OWN;
  istringstream i(s);
  int w=0;
  string n;
  i >> fine >> w;
  conWhen=w!=0;
  while (i >> n) nomi.push_back(theStringIntern.add(n));
}
pcodeShared::pcodeShared(const string& s):op{s}{
  code=P_SHARED;
  istringstream i(s);
  string n;
  while (i >> n) nomi.push_back(theStringIntern.add(n));
}

// quello che le variabili raggiungono diventa loro: ogni altro nome che lo indica da' un errore
static void tieniPerSe(const vector<chiaveOwn>& k,interp& in,pcodeProgram* prg,int pc){
  bool niente=true;
  for (auto& x:k) {obj* o=x.first->slot(x.second);if (o!=nullptr && o->cessione()!=obj::COMUNE) niente=false;}
  if (niente) return;
  int pcPrima=in.pc;
  pcodeProgram* prgPrima=in.prg;
  in.pc=pc;in.prg=prg;
  int m=nuovaCessione("kept by a shared variable",in);
  in.pc=pcPrima;in.prg=prgPrima;
  cessione c(m,theFiloId,0,true);
  c.esegui([&](const cessione::su& f){
	for (auto& x:k) {
	  obj *prima=x.first->slot(x.second),*o=prima;
	  f(o);
	  if (o!=prima) x.first->setSlot(x.second,o);
	}
  });
}

void pcodeShared::exec(interp& in) const {
  contextObj* m=in.prg->modulo;
  vector<chiaveOwn> k;
  for (int n:nomi) {
	int p=m->posizioneDi(n);
	if (p<0 || in.context!=m) throw domain_error("shared is allowed only at module level");
	m->marcaCondivisa(p);
	k.push_back({m,p});
  }
  theGuardaModuli=true;
  tieniPerSe(k,in,in.prg,in.pc);
}

// own in tre parti (change own-in-cpp): prende, la condizione, lascia. Le usano l'interprete, che esegue condizione e corpo
// con un ciclo annidato, e i corpi tradotti in C++, un passo alla volta (passoOwn). Un thread ha al massimo un own aperto
static void ownAspetta(interp& in){
  ownAperto& o=ilMioFilo->own;
  in.pc=o.pc;                                              // un errore mentre aspetta e' sulla riga di own
  concedi();
  while (!o.qui->avuto) dormiInterno();
}
// true: prese. false: occupate, e visto e' il segnale di quella da aspettare
static bool prendiVeloce(filo* me,vector<chiaveOwn>& k,interp& in,bool conWhen,int& quale,long& visto){
  std::lock_guard<std::mutex> l(theLuOwn);
  for (auto& x:k) if (padrone(x)!=nullptr) {quale=casella(x);visto=theLibere[quale].n;return false;}
  for (attesaOwn& a:theAttese) if (!a.avuto && a.daProvare && tocca(a.k,k)) {quale=casella(k[0]);visto=theLibere[quale].n;return false;}
  for (auto& x:k) thePossessi.push_back({x,me});
  me->possiede=k;
  me->own.qui=theAttese.insert(theAttese.end(),attesaOwn{me,std::move(k),true,true});
  me->own.aperto=true;
  return true;
}
static void avvisa(const vector<chiaveOwn>& k,bool cambiate){
  for (auto& x:k) {int c=casella(x);theLibere[c].avanti(true);if (cambiate) theCambiate[c].avanti(false);}
}
static bool lasciaVeloce(filo* me){
  std::lock_guard<std::mutex> l(theLuOwn);
  ownAperto& o=me->own;
  for (attesaOwn& a:theAttese) if (!a.avuto && tocca(a.k,o.qui->k)) return false;
  avvisa(o.qui->k,o.cambiate);
  o.aperto=false;
  theAttese.erase(o.qui);
  lasciaVariabili(me);
  return true;
}
static void ownLenta(filo* me,vector<chiaveOwn>&& k,interp& in,bool prova);
static void prendiTutto(filo* me,vector<chiaveOwn>&& k,interp& in){
  int q;long v;
  while (veloce()) {
	if (prendiVeloce(me,k,in,false,q,v)) return;
	if (!aspettaSegnale(theLuOwn,theLibere[q],v)) break;
  }
  ownLenta(me,std::move(k),in,true);
}
static void ownLascia(filo* me){                           // chi le aspettava riprova. Se e' gia' chiuso non fa niente
  ownAperto& o=me->own;
  if (!o.aperto) return;
  if (veloce() && lasciaVeloce(me)) return;
  insieme::esclusivo e_;
  o.aperto=false;
  vector<chiaveOwn> k=std::move(o.qui->k);
  theAttese.erase(o.qui);
  lasciaVariabili(me);
  {std::lock_guard<std::mutex> l(theLuOwn);avvisa(k,o.cambiate);}
  if (o.cambiate) for (attesaOwn& a:theAttese) if (tocca(a.k,k)) a.daProvare=true;
  concedi();
}
static void ownLenta(filo* me,vector<chiaveOwn>&& k,interp& in,bool prova){
  insieme::esclusivo e_;
  me->own.qui=theAttese.insert(theAttese.end(),attesaOwn{me,std::move(k),prova,false});
  me->own.aperto=true;
  try {ownAspetta(in);} catch (...) {ownLascia(me);throw;}
}
void pcodeOwn::prendi(interp& in) const {
  filo* me=ilMioFilo;
  if (me->nascoste) throw domain_error("own: not allowed while the arguments of start are evaluated inside own");
  if (!me->possiede.empty()) throw domain_error("own: this thread already owns "+nomeVisibile(me->possiede[0].first->nomeSlot(me->possiede[0].second))+": own cannot be nested");
  contextObj* m=in.prg->modulo;
  vector<chiaveOwn> k;
  for (int n:nomi) {
	int p=m->posizioneDi(n);
	if (p<0) throw domain_error(theStringIntern.get(n)+" name not found");
	if (!m->condivisaSlot(p)) throw domain_error("own: '"+theStringIntern.get(n)+"' is not shared");
	k.push_back({m,p});
  }
  me->own=ownAperto{false,false,{},in.prg,in.pc};
  prendiTutto(me,std::move(k),in);
  if (!conWhen) me->own.cambiate=true;
}
// la condizione di when e' in cima alla pila. false: era falsa, e le variabili sono di nuovo sue dopo che sono cambiate
static bool ownCondizione(interp& in){
  ownAperto& o=ilMioFilo->own;
  obj* c=in.stack[in.sp];
  in.stack.pop_back();in.sp--;
  if (c==theTrue) {o.cambiate=true;return true;}
  if (c!=theFalse) throw domain_error("when: the condition is not a bool: "+c->print());
  filo* me=ilMioFilo;
  in.pc=o.pc;
  vector<chiaveOwn> k=o.qui->k;
  vector<long> visti;
  {std::lock_guard<std::mutex> l(theLuOwn);for (auto& x:k) visti.push_back(theCambiate[casella(x)].n);}
  ownLascia(me);                                           // non cambiate: sveglia solo chi le vuole
  if (veloce() && k.size()==1 && aspettaSegnale(theLuOwn,theCambiate[casella(k[0])],visti[0])) {prendiTutto(me,std::move(k),in);return false;}
  insieme::esclusivo e_;
  bool prova=false;
  for (size_t i=0;i<k.size();i++) if (theCambiate[casella(k[i])].n!=visti[i]) prova=true;
  ownLenta(me,std::move(k),in,prova);
  return false;
}
// il corpo e' finito con un errore: le variabili si tengono quello che raggiungono, ma l'errore del corpo viene prima
static void ownInterrotto(interp& in){
  ownAperto& o=ilMioFilo->own;
  if (o.aperto && o.cambiate && !(theSecondario && dafermare())) try {tieniPerSe(o.qui->k,in,o.prg,o.pc);} catch (...) {}
  ownLascia(ilMioFilo);
}
// OWN, OWN_WHEN, ENDOWN in un corpo tradotto. pc diverso da prima = la condizione era falsa, si torna al suo inizio
static void passoOwn(interp& in,const pcode& p){
  const int pc=in.pc;
  ownAperto& o=ilMioFilo->own;
  if (p.getCode()==P_OWN) {static_cast<const pcodeOwn&>(p).prendi(in);in.pc=pc;}
  else if (p.getCode()==P_OWN_WHEN) in.pc=ownCondizione(in)?pc:o.pc+1;
  else {
	in.pc=o.pc;
	tieniPerSe(o.qui->k,in,o.prg,o.pc);
	ownLascia(ilMioFilo);
	in.pc=pc;
  }
}

void pcodeOwn::exec(interp& in) const {
  const int pc=in.pc,sp=in.sp;
  pcodeProgram* prg=in.prg;
  contextObj* ctx=in.context;
  prendi(in);
  struct uscita {filo* me;~uscita(){ownLascia(me);}} g{ilMioFilo};     // sempre
  in.pc=pc+1;
  if (conWhen) while (true) {
	in.ciclo();                                            // la condizione, fino a OWN_WHEN
	in.stop=false;
	if (ownCondizione(in)) break;
	in.pc=pc+1;
  }
  try {
	in.ciclo();                                            // il corpo, fino a ENDOWN
  } catch (const filoFermato&) {throw;
  } catch (...) {ownInterrotto(in);throw;}
  in.pc=pc;in.prg=prg;in.context=ctx;
  in.stack.resize(sp+1);in.sp=sp;
  tieniPerSe(g.me->own.qui->k,in,prg,pc);
  in.pc=prg->getLabelPos(fine);
  in.stop=false;
}
void pcodeFineOwn::exec(interp& in) const {in.stop=true;}

// --- i canali (change canali) ---

// Una coda di al massimo n valori fra thread. Il canale e' di tutti; quello che contiene non e' di nessuno: chi spedisce lo
// cede, chi riceve ne diventa il proprietario usandolo. Un Eof falso tiene da parte il primo valore per il thread che l'ha
// chiesto: conta ancora fra quelli in attesa, ma lo puo' prendere solo lui
class channelObj: public obj {
public:
  channelType* tipoC;
  size_t posti;
  std::deque<obj*> coda;
  vector<pair<const void*,obj*>> tenuti;                   // di chi (chiTiene), il valore
  vector<filo*> lettori,scrittori;                         // chi aspetta, in ordine di arrivo
  // il canale di start su un generatore: chi lo riempie, e il suo thread, che ha l'errore del corpo
  filo* generatore=nullptr;
  threadObj* produttore=nullptr;
  // i lucchetti propri: mu protegge coda, tenuti, riservati e chiuso_ fuori dai momenti esclusivi
  std::mutex mu;
  segnale arrivi,spazio;
  size_t riservati=0;                                      // posti presi da chi sta ancora cedendo il valore
  void avvisaArrivi(bool uno){std::lock_guard<std::mutex> l(mu);arrivi.avanti(uno);}
  void avvisaSpazio(bool uno){std::lock_guard<std::mutex> l(mu);spazio.avanti(uno);}
  // un valore, tolto o tenuto da parte. false: il canale e' chiuso
  bool valore(const char* chi,bool togli,lockgc_ptr<obj>& v){
	while (veloce()) {
	  fuoriDaOwn(chi);
	  long visto;
	  bool lenti=false,fine=false,sveglio=false;
	  {
		std::lock_guard<std::mutex> l(mu);
		if (produttore!=nullptr) produttore->chiesto=true;
		auto i=mioTenuto();
		if (i!=tenuti.end() || !coda.empty()) {
		  if (!togli) {tieni();return true;}
		  if (i!=tenuti.end()) {v=i->second;tenuti.erase(i);stacca();}
		  else {v=coda.front();coda.pop_front();}
		  if (quanti()<=posti/2) sveglio=spazio.scatta();
		  if (chiuso_ && quanti()==0) arrivi.avanti(false);
		  lenti=!scrittori.empty() || (chiuso_ && !lettori.empty());
		  visto=-1;
		}
		else {fine=chiuso_ && quanti()==0;visto=arrivi.n;}
	  }
	  if (visto==-1) {
		if (sveglio) spazio.cv.notify_one();
		if (lenti) {insieme::esclusivo e;svegliaUno(scrittori);if (chiuso_ && quanti()==0) svegliaTutti(lettori);}
		return true;
	  }
	  if (fine || !aspettaSegnale(mu,arrivi,visto)) break;
	}
	insieme::esclusivo e;
	if (!aspettaValore(chi)) return false;
	if (togli) v=prendi(); else tieni();
	return true;
  }
  // 1 il posto e' riservato, 0 il canale e' pieno (visto), -1 chiuso
  int riserva(long& visto){
	std::lock_guard<std::mutex> l(mu);
	if (chiuso_) return -1;
	visto=spazio.n;
	if (quanti()>=posti) return 0;
	riservati++;
	return 1;
  }
  void mettiRiservato(obj* v){
	bool lenti,sveglio;
	try {
	  if (v->cessione()!=obj::COMUNE) {
		struct cessione c(nuovaCessione("sent to a channel",*interpCorrente),theFiloId,0,false);
		c.esegui([&](const std::function<void(obj*&)>& f){f(v);});
	  }
	} catch (...) {
	  {std::lock_guard<std::mutex> l(mu);riservati--;spazio.avanti(true);if (chiuso_) arrivi.avanti(false);}
	  {insieme::esclusivo e;svegliaUno(scrittori);svegliaUno(lettori);}
	  throw;
	}
	{
	  std::lock_guard<std::mutex> l(mu);
	  riservati--;
	  coda.push_back(v);
	  sveglio=arrivi.scatta();
	  lenti=!lettori.empty();
	}
	if (sveglio) arrivi.cv.notify_one();
	if (lenti) {insieme::esclusivo e;svegliaUno(lettori);}
  }
  channelObj(channelType* t,size_t n):tipoC{t},posti{n}{}
  virtual void trace(Tracer& t) override {
	t(tipoC);
	if (produttore!=nullptr) t(produttore);
	for (obj* o:coda) t(o);
	for (auto& x:tenuti) t(x.second);
  }
  virtual const obj* tipoDi() const override {return tipoC;}
  virtual string print() const override {return "<"+tipoC->print()+">";}
  virtual const char* nomeTipoMetodi() const override {return "channel";}
  virtual obj* load(int intern) override {
	static tabellaMetodi& t=metodiNativi()["channel"];
	return caricaNativo(t,"channel",this,intern);
  }
  virtual void store(int intern,obj*) override {
	static tabellaMetodi& t=metodiNativi()["channel"];
	assegnaNativo(t,"channel",intern);
  }

  size_t quanti() const {return coda.size()+tenuti.size()+riservati;}
  // chi si sveglia ricontrolla: nel frattempo un altro puo' essere passato avanti
  static void svegliaUno(vector<filo*>& v){
	if (v.empty()) return;
	filo* f=v.front();
	v.erase(v.begin());
	sveglia(f);
  }
  static void svegliaTutti(vector<filo*>& v){while (!v.empty()) svegliaUno(v);}
  // un errore qui (nessuno puo' piu' andare avanti) lascia il posto nella fila, e il risveglio, a chi viene dopo
  void aspetta(vector<filo*>& v){
	filo* me=ilMioFilo;
	v.push_back(me);
	try {dormiInterno();} catch (...) {
	  v.erase(std::remove(v.begin(),v.end(),me),v.end());
	  svegliaUno(v);
	  throw;
	}
	v.erase(std::remove(v.begin(),v.end(),me),v.end());
  }
  // una func di start max sul posto tiene i suoi, come se fosse un thread
  static const void* chiTiene(){return ilMioFilo->posto!=nullptr?(const void*)ilMioFilo->posto:(const void*)ilMioFilo;}
  static vector<channelObj*>& mieiTenuti(){return ilMioFilo->posto!=nullptr?ilMioFilo->posto->tenuti:ilMioFilo->tenuti;}
  void stacca(){auto& t=mieiTenuti();t.erase(std::remove(t.begin(),t.end(),this),t.end());}
  vector<pair<const void*,obj*>>::iterator mioTenuto(){
	return std::find_if(tenuti.begin(),tenuti.end(),[](auto& x){return x.first==chiTiene();});
  }
  // aspetta un valore per questo thread; false: il canale e' chiuso e non ne arriveranno altri
  bool aspettaValore(const char* chi){
	fuoriDaOwn(chi);
	if (produttore!=nullptr) produttore->chiesto=true;     // un errore piu' avanti lo avra' chi ci arriva; se nessuno ci arriva, senza
														   // start non sarebbe mai successo, e non si scrive alla fine
	while (mioTenuto()==tenuti.end() && coda.empty()) {
	  if (chiuso_ && tenuti.empty() && riservati==0) {
		if (produttore!=nullptr) rilanciaDaThread(produttore);   // l'errore del corpo, a ogni lettore
		return false;
	  }
	  aspetta(lettori);
	}
	return true;
  }
  obj* prendi(){                                           // dopo aspettaValore
	obj* v;
	auto i=mioTenuto();
	if (i!=tenuti.end()) {v=i->second;tenuti.erase(i);stacca();}
	else {v=coda.front();coda.pop_front();}
	avvisaSpazio(true);
	svegliaUno(scrittori);
	if (chiuso_ && quanti()==0) avvisaArrivi(false);
	if (chiuso_ && quanti()==0) svegliaTutti(lettori);     // chi aspettava di sapere se quello tenuto tornava
	return v;
  }
  void tieni(){
	if (mioTenuto()!=tenuti.end()) return;
	tenuti.push_back({chiTiene(),coda.front()});
	coda.pop_front();
	mieiTenuti().push_back(this);
  }
  void restituisci(const void* f){
	for (size_t i=0;i<tenuti.size();i++) if (tenuti[i].first==f) {
	  coda.push_front(tenuti[i].second);
	  tenuti.erase(tenuti.begin()+i);
	  avvisaArrivi(true);
	  svegliaUno(lettori);
	  return;
	}
  }
  std::atomic<bool> chiuso_{false};
  void controllaAperto() const {if (chiuso_) throw domain_error("Send: the channel is closed");}
  void spedisci(obj* v){
	fuoriDaOwn("Send");
	controllaAperto();
	lockgc_ptr<obj> o{scriviElemento(tipoC,tipoC->elem(),v)};
	while (veloce()) {
	  long visto=0;
	  int c=riserva(visto);
	  if (c<0) controllaAperto();
	  if (c>0) {mettiRiservato(o.get());return;}
	  if (!aspettaSegnale(mu,spazio,visto)) break;
	}
	insieme::esclusivo e_;
	while (quanti()>=posti) {
	  aspetta(scrittori);
	  controllaAperto();
	}
	metti(o.get());
  }
  void metti(obj* v){                                      // c'e' posto: il valore si cede ed entra
	if (v->cessione()!=obj::COMUNE) try {
	  struct cessione c(nuovaCessione("sent to a channel",*interpCorrente),theFiloId,0,false);
	  c.esegui([&](const std::function<void(obj*&)>& f){f(v);});
	  coda.push_back(v);                                   // prima che il GC possa passare: il valore nuovo e' solo qui
	} catch (...) {svegliaUno(scrittori);throw;}           // il posto resta per un altro
	else coda.push_back(v);
	avvisaArrivi(true);
	svegliaUno(lettori);
  }
  void chiudi(){                                           // Close
	if (produttore!=nullptr) {produttore->chiesto=true;produttore=nullptr;}
	finito();
  }
  void finito(){
	if (chiuso_) return;
	{std::lock_guard<std::mutex> l(mu);chiuso_=true;arrivi.avanti(false);spazio.avanti(false);}
	svegliaTutti(lettori);
	svegliaTutti(scrittori);
  }
};
// --- start su un generatore (change start-sui-generatori)

static obj* nuovoCanaleDi(filo* f,procObj* p){
  obj* e=static_cast<const generatorType*>(static_cast<funcObj*>(p)->tipoRisultato())->elem();
  lockgc_ptr<channelType> t{new channelType(e)};
  channelObj* c=new channelObj(t.get(),100);               // con pochi posti i thread si danno il cambio a ogni valore
  c->generatore=f;c->produttore=f->t;
  f->canale=c;
  return c;
}
static void canaliMorti(){
  auto guarda=[](filo* f){
	if (f->canale!=nullptr && !GC::marcato(f->canale)) {f->canale=nullptr;if (f->sospeso) sveglia(f);}
	auto vivi=[](vector<channelObj*>& t){t.erase(std::remove_if(t.begin(),t.end(),[](channelObj* c){return !GC::marcato(c);}),t.end());};
	vivi(f->tenuti);
	for (postoStart* p=f->posto;p!=nullptr;p=p->prima) vivi(p->tenuti);
  };
  for (filo* f:theFili) guarda(f);
  guarda(&thePrincipale);
}
static bool nessunoLegge(filo* me){return me->canale==nullptr || me->canale->chiuso_;}
// il corpo del thread: ogni yield spedisce. Il canale puo' sparire in ogni attesa: si guarda sempre da me->canale
static void spedisciTutti(filo* me){
  interp& in=*me->in;
  generatorObj* g=static_cast<generatorObj*>(in.stack[0]);
  while (g->prossimo(in,"start")) {
	lockgc_ptr<obj> v{g->prendi()};
	struct riga {                                          // la cessione dice la riga di yield
	  interp& in;pcodeProgram* prg;int pc;
	  riga(interp& i,generatorObj* g):in{i},prg{i.prg},pc{i.pc}{in.prg=g->prg;in.pc=g->pcYield;}
	  ~riga(){in.prg=prg;in.pc=pc;}
	} r{in,g};
	try {
	  bool fatto=false;
	  while (veloce() && !nessunoLegge(me)) {
		lockgc_ptr<channelObj> c{me->canale};               // al massimo per i 20 ms dell'attesa
		long visto=0;
		int p=c->riserva(visto);
		if (p<0) return;
		if (p>0) {c->mettiRiservato(v.get());fatto=true;break;}
		if (!aspettaSegnale(c->mu,c->spazio,visto)) break;
	  }
	  if (!fatto) {
	  insieme::esclusivo e_;
	  while (!nessunoLegge(me) && me->canale->quanti()>=me->canale->posti) {
		me->sospeso=true;
		me->canale->scrittori.push_back(me);
		struct fine {filo* me;~fine(){
		  me->sospeso=false;
		  if (me->canale!=nullptr) {auto& s=me->canale->scrittori;s.erase(std::remove(s.begin(),s.end(),me),s.end());}
		}} f{me};
		try {dormiInterno();} catch (const domain_error&) {return;}     // tutti aspettano, e il programma e' finito
	  }
	  if (nessunoLegge(me)) return;
	  me->canale->metti(v.get());
	  }
	} catch (const filoFermato&) {throw;
	} catch (...) {thePosizioneErrore.registra(in.prg,in.pc);throw;}    // un valore che non si puo' cedere
	if (nessunoLegge(me)) return;
  }
}
static void canaleFinito(filo* me){
  channelObj* c=me->canale;
  if (c==nullptr) return;
  me->canale=nullptr;
  c->generatore=nullptr;
  if (c->chiuso_) me->t->chiesto=true;                     // chi l'ha chiuso non aspetta altro, nemmeno un errore
  c->finito();
}
static void restituisciTenuti(const void* chi,vector<channelObj*>& t){
  vector<channelObj*> v;
  v.swap(t);
  for (channelObj* c:v) c->restituisci(chi);
}

void channelType::call(int cnt,interp& in){
  intObj* n=cnt==1?dynamic_cast<intObj*>(in.stack[in.sp]):nullptr;
  if (n==nullptr) throw domain_error(print()+": the constructor takes one int, the capacity");
  if (n->value<1) throw domain_error(print()+": the capacity must be at least 1");
  obj* c=new channelObj(this,(size_t)n->value);
  in.stack.pop_back();
  in.stack[--in.sp]=c;
}

class canaleIter : public iterObj {
  channelObj* c;
public:
  explicit canaleIter(channelObj* x):c{x}{}
  virtual void trace(Tracer& t) override {t(c);}
  virtual const char* senzaChiave() const override {return ": channels have no key";}
  virtual bool next(obj*& valore,obj*&,interp&) override {
	lockgc_ptr<obj> r_;
	if (!c->valore("for each",true,r_)) return false;
	valore=r_.get();
	return true;
  }
};
static iterObj* nuovoCanaleIter(obj* c){
  channelObj* x=dynamic_cast<channelObj*>(c);
  return x==nullptr?nullptr:new canaleIter(x);
}

NATIVE_METHODS(channel)
static const bool bi_puro=false;                           // aspettano, e cambiano il canale

BUILTIN_PROC(Send, (P_ANY(value)))
  self->spedisci(value);
END_BUILTIN(Send)

BUILTIN_FUNC(any, Next, ())
  lockgc_ptr<obj> r_;
  if (!self->valore("Next",true,r_)) throw domain_error("Next: the channel is closed");
  return r_.get();
END_BUILTIN(Next)

BUILTIN_FUNC(bool, Eof, ())
  lockgc_ptr<obj> r_;
  if (!self->valore("Eof",false,r_)) RETURN_BOOL(true);
  RETURN_BOOL(false);
END_BUILTIN(Eof)

BUILTIN_PROC(Close, ())
  insieme::esclusivo e_;
  self->chiudi();
END_BUILTIN(Close)

BUILTIN_FUNC(int, get_Len, ())
  insieme::esclusivo e_;
  RETURN_INT((int64_t)self->quanti());
END_BUILTIN(get_Len)
END_NATIVE_METHODS

// --- le variabili di modulo ---

// 0 si puo' usare, 1 non e' shared, 2 e' shared ma questo thread non la possiede
static int perIlFilo(const moduleObj* m,int pos){
  if (m->condivisaSlot(pos)) {auto& p=ilMioFilo->possiede;return std::find(p.begin(),p.end(),chiaveOwn{const_cast<moduleObj*>(m),pos})!=p.end()?0:2;}
  if (!theSecondario) return 0;
  // una costante e' congelata; resta fuori un metodo legato a un oggetto che si puo' modificare
  return m->costanteSlot(pos) && m->slot(pos)->cessione()!=obj::RIFIUTATO?0:1;
}
__attribute__((noinline)) void moduleObj::controllaFilo(int pos) const {
  int e=perIlFilo(this,pos);
  if (e==0) return;
  string n=nomeVisibile(nomeSlot(pos));
  if (e==2) throw domain_error("'"+n+"' is shared: use it inside 'own "+n+"'");
  throw domain_error("'"+n+"' is not shared: a thread cannot use it");
}
bool moduleObj::perFilo(int pos,int intern) {
  return slotDichiarato(pos,intern) && perIlFilo(this,pos)==0;
}
__attribute__((noinline)) static void localeDiModulo(obj* o,int intern){
  moduleObj* m=dynamic_cast<moduleObj*>(o);
  if (m!=nullptr && dynamic_cast<nativeModuleObj*>(o)==nullptr) controllaLocale(m,intern);
}
__attribute__((noinline)) static void variabileDiClasse(const classObj* c,int intern){
  int p=c->posizioneDi(intern);
  if (p<0 || c->costanteSlot(p) || c->slot(p)->procType()!=0) return;
  throw domain_error("'"+c->nomeCorto()+"."+nomeVisibile(intern)+"' is not shared: a thread cannot use it");
}

// quello che si puo' fare solo nel principale (D14)
__attribute__((noinline)) static void soloPrincipale(const string& modulo,const string& nome,bool pura){
  if (pura) return;
  for (const char* m:{"term","ipc","timer"}) if (modulo==m)
	throw domain_error(nome+": only the main thread can use "+(m[0]=='t' && m[1]=='i'?"time.Timer":m));
}

// --- la fine del programma ---

// aspetta i thread ancora vivi, o li ferma se il principale si e' fermato per un errore. false: uno e' finito con un
// errore che nessuno ha chiesto
static bool finisciFili(bool errore){
  if (!attesa::attiva() && theFalliti.empty()) return true;   // un errore sul posto, senza thread (change start-max)
  entraEsclusivo();
  bool bene=true;
  if (errore) {
	theFine=true;
	for (filo* f:theFili) sveglia(f);
  }
  restituisciTenuti(&thePrincipale,thePrincipale.tenuti);
  theAspettaTutti=&thePrincipale;
  {std::lock_guard<std::mutex> l(theLuPool);for (filo* f:theOziosi) f->attende->avanti(true);}   // possono uscire
  while (!theFili.empty() || !theCoda.empty()) {
	if (errore) {                                          // questi non partono; uno puo' arrivare anche mentre gli altri si fermano
	  for (threadObj* t:theCoda) {t->accodato=false;t->lav.reset();t->unlock();}
	  theCoda.clear();
	  if (theFili.empty()) break;
	}
	if (!theFili.empty()) {dormiInterno();continue;}
	avanza();
	if (!theFili.empty()) continue;
	threadObj* t=theCoda.front();                          // non si possono creare thread
	esceEsclusivo();
	subito(t);
	entraEsclusivo();
  }
  theAspettaTutti=nullptr;
  raccogliUsciti();
  for (threadObj* t:theFalliti) {
	if (!t->chiesto && !errore) {bene=false;riportaErrore(std::make_exception_ptr(eccezioneCpl(t->errore)));}
	t->unlock();
  }
  theFalliti.clear();
  theFine=false;
  theGuardaModuli=false;
  attesa::lascia=nullptr;insieme::entra=insieme::esce=nullptr;
  thePrincipale.prof=0;thePrincipale.libero=false;
  __atomic_store_n(&theSosta.wanted,0,__ATOMIC_RELAXED);
  theSosta.enter=theSosta.leave=nullptr;
  return bene;
}
