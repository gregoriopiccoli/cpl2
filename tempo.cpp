// I timer del modulo time (change modulo-time), incluso da interpreter.cpp. La classe Timer e' scritta in cpl2, in
// timer.cpl; qui c'e' l'elenco di quelli accesi, che li tiene in vita, e il momento in cui scattano: solo dentro
// time.Sleep, term.Key e ipc.Serve (scattaTimer). Chi non accende timer paga solo il controllo dell'elenco vuoto.
#include <thread>
#include "timer.h"                 // generato: il p-code di timer.cpl

struct voceTimer {
  lockgc_ptr<instanceObj> t;
  int64_t intervallo=0;            // 0: scatta una volta sola, a oraDi
  int64_t scade=0;                 // sull'orologio di rete::orologio
  bool aOra=false;                 // il primo scatto e' a oraDi, un'ora locale in millisecondi dal 1970
  int64_t oraDi=0;
  uint64_t ordine=0;               // di accensione
  std::atomic<bool> acceso{false};
  bool inCorso=false;
  explicit voceTimer(instanceObj* o):t(o){}
  int64_t scadenza(int64_t adesso,int64_t ora) const {return aOra?adesso-(ora-oraDi):scade;}
};
static vector<shared_ptr<voceTimer>> theTimer;            // lo cambia solo il principale, ma ogni cessione lo guarda
static std::mutex theLuTimer;                             // per chi lo cambia, e per gli altri thread che lo leggono
static std::atomic<int> theQuantiTimer{0};
static uint64_t theOrdineTimer=0;

static bool timerAccesi(){return !theTimer.empty();}
static shared_ptr<voceTimer> voceDi(const obj* o){
  for (auto& v:theTimer) if (v->t.get()==o) return v;
  return nullptr;
}
// da qualunque thread: o e' un Timer acceso?
static bool timerAcceso(const obj* o){
  if (theQuantiTimer.load(std::memory_order_relaxed)==0) return false;
  std::lock_guard<std::mutex> l(theLuTimer);
  shared_ptr<voceTimer> v=voceDi(o);
  return v && v->acceso;
}
// una voce spenta resta finche' il suo osservatore lavora: riaccesa li' dentro, non deve rientrare
static void togliSpenti(){
  std::lock_guard<std::mutex> l(theLuTimer);
  for (size_t i=0;i<theTimer.size();) if (!theTimer[i]->acceso && !theTimer[i]->inCorso) theTimer.erase(theTimer.begin()+i); else i++;
  theQuantiTimer=(int)theTimer.size();
}
static int64_t somma(int64_t a,int64_t b){return b>INT64_MAX/2-a?INT64_MAX/2:a+b;}

// un errore qui e' di chi ha scritto time.Timer(...) o t.interval := ...: vale la sua riga, non quella di timer.cpl
[[noreturn]] static void erroreTimer(const string& m){
  thePosizioneErrore.delChiamante=true;
  throw domain_error("Timer: "+m);
}

namespace nativo_timer { static const char* const bi_modulo="timer"; static const bool bi_puro=false;

BUILTIN_PROC(timerStart, (P_ANY(timer), P_ANY(interval), P_ANY(at)))
  instanceObj* o=static_cast<instanceObj*>(timer);
  intObj* n=dynamic_cast<intObj*>(interval);
  if (n==nullptr) erroreTimer("interval: value "+interval->print()+" is not compatible with type int!");
  if (n->value<0) erroreTimer("interval is negative");
  clocktimeObj* c=dynamic_cast<clocktimeObj*>(at);
  datetimeObj* d=dynamic_cast<datetimeObj*>(at);
  if (at!=theNil && c==nullptr && d==nullptr) erroreTimer("at: value "+at->print()+" is not compatible with type clocktime|datetime");
  shared_ptr<voceTimer> v=voceDi(o);
  if (n->value==0 && at==theNil) {
	if (v) {v->acceso=false;togliSpenti();}
	return;
  }
  if (!v) {v=make_shared<voceTimer>(o);std::lock_guard<std::mutex> l(theLuTimer);theTimer.push_back(v);theQuantiTimer=(int)theTimer.size();}
  v->intervallo=n->value;
  v->scade=somma(rete::orologio(),n->value);
  v->aOra=at!=theNil;
  if (d) v->oraDi=d->ms;
  if (c) {
	int64_t ora=istanteOra(false);
	v->oraDi=ora-((ora%MS_GIORNO)+MS_GIORNO)%MS_GIORNO+c->ms;
	if (v->oraDi<=ora) v->oraDi+=MS_GIORNO;               // gia' passata: domani
  }
  v->ordine=++theOrdineTimer;
  v->acceso=true;
END_BUILTIN(timerStart)

BUILTIN_FUNC(int, timerInterval, (P_ANY(timer)))
  shared_ptr<voceTimer> v=voceDi(timer);
  RETURN_INT(v && v->acceso?v->intervallo:0);
END_BUILTIN(timerInterval)

BUILTIN_FUNC(bool, timerActive, (P_ANY(timer)))
  shared_ptr<voceTimer> v=voceDi(timer);
  RETURN_BOOL(v && v->acceso);
END_BUILTIN(timerActive)

}

// quanti millisecondi mancano al prossimo scatto, -1 se non ce ne sono. L'ora del computer puo' cambiare: la si riguarda
// almeno ogni secondo
static int64_t prossimoTimer(){
  int64_t adesso=rete::orologio(), ora=istanteOra(false), r=-1;
  for (auto& v:theTimer) if (v->acceso && !v->inCorso) {
	int64_t m=max((int64_t)0,v->scadenza(adesso,ora)-adesso);
	if (v->aOra) m=min(m,(int64_t)1000);
	if (r<0 || m<r) r=m;
  }
  return r;
}

// l'evento elapsed di o, in un interprete a parte come una richiesta ipc: per l'oggetto e' una chiamata da fuori
static void emettiElapsed(instanceObj* o){
  static const int fire=theStringIntern.add("Fire");
  interp in(theBuiltIn,interpCorrente->prg);
  struct guardia {
	interp* prima=interpCorrente;
	guardia(interp* i){interpCorrente=i;}
	~guardia(){interpCorrente=prima;}
  } g(&in);
  in.stack.push_back(o);in.sp++;
  obj* m=o->load(fire);
  in.stack.push_back(m);in.sp++;
  m->call(0,in);
}

// fa scattare i timer scaduti fino a questo momento, ognuno una volta; true se ce n'e' stato almeno uno. Un errore di un
// osservatore arriva a chi aspetta: la prossima scadenza e' gia' fissata
static bool scattaTimer(){
  if (theTimer.empty()) return false;
  const int64_t adesso=rete::orologio(), ora=istanteOra(false);
  const uint64_t fino=theOrdineTimer;                      // quelli accesi intanto aspettano la prossima volta
  bool fatto=false;
  set<voceTimer*> visti;
  while (true) {
	shared_ptr<voceTimer> v;
	for (auto& x:theTimer)
	  if (x->acceso && !x->inCorso && x->ordine<=fino && !visti.count(x.get()) && x->scadenza(adesso,ora)<=adesso &&
		  (!v || make_pair(x->scadenza(adesso,ora),x->ordine)<make_pair(v->scadenza(adesso,ora),v->ordine))) v=x;
	if (!v) return fatto;
	visti.insert(v.get());
	static const int once=theStringIntern.add("once");
	if (v->intervallo==0 || v->t->load(once)==theTrue) v->acceso=false;
	else {                                                 // gli scatti persi diventano uno solo, in passo con il primo
	  int64_t s=v->scadenza(adesso,ora);
	  v->scade=somma(s+(adesso-s)/v->intervallo*v->intervallo,v->intervallo);
	  v->aOra=false;
	}
	v->inCorso=true;
	fatto=true;
	struct fine {voceTimer* v;~fine(){v->inCorso=false;togliSpenti();}} f{v.get()};
	emettiElapsed(v->t.get());
  }
}

static void dormi(int64_t ms){
  const int64_t fine=somma(rete::orologio(),ms);
  while (true) {
	if (!theSecondario) scattaTimer();                     // i timer sono del principale (change thread-a-turno)
	int64_t manca=fine-rete::orologio();
	if (manca<=0) return;
	int64_t p=theSecondario?-1:prossimoTimer();
	manca=min(manca,(int64_t)3600000);                     // sleep_for con numeri enormi trabocca
	attesa::dormi(p>=0?min(manca,p):manca);
  }
}

static void terminaTimer(){
  for (auto& v:theTimer) v->acceso=false;
  togliSpenti();
}

// la classe Timer nel contesto del modulo time, al suo import. Il suo modulo ha un contesto a parte, con le func timer...
// le func timer...: tolte dal registro, dove le mettono le macro, perche' nessuno le possa importare
static const vector<pair<string,fabbricaBuiltin>> theFabbricheTimer=[](){
  auto v=moduliNativi()["timer"];
  moduliNativi().erase("timer");
  return v;
}();
static moduleObj* theModuloTimer=nullptr;
static void caricaTimer(moduleObj* time){
  static const int nome=theStringIntern.add("Timer");
  if (theModuloTimer==nullptr) {
	pcodeProgram* p=new pcodeProgram();
	p->nome="time";
	istringstream testo(string((const char*)thePcodeTimer,sizeof(thePcodeTimer)-1));
	if (!p->caricaPcd(testo,"time")) throw domain_error("time: the built-in p-code is not valid");
	theModuloTimer=new moduleObj("time",p);
	theModuloTimer->lock();
	p->modulo=theModuloTimer;
	GC::get().pause();
	for (auto& [n,fabbrica]:theFabbricheTimer) theModuloTimer->add(theStringIntern.add(n),theNil,fabbrica());
	GC::get().resume();
	eseguiProgramma(theModuloTimer,p);
  }
  int k=theModuloTimer->posizioneDi(nome);
  time->add(nome,theNil,theModuloTimer->slot(k));
}
static void rilasciaTimer(){
  terminaTimer();
  if (theModuloTimer!=nullptr) {theModuloTimer->release();theModuloTimer=nullptr;}
}
