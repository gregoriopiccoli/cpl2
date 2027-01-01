// Il modulo nativo ipc (change modulo-ipc): un programma offre i metodi dei suoi oggetti (Register, Serve), un altro li
// chiama (Object). Incluso da interpreter.cpp; i byte, le connessioni e l'elenco dei server sono in rete.cpp.
//
// I messaggi, dal cliente: prima "cpl2-ipc 1\n<chiave>", poi "<numero>\n<metodo>\n" e gli argomenti nel formato di Save,
// |[posizionali], {per nome}|. La risposta: "<numero>\nok\n" e il risultato, o "<numero>\nerror\n", il messaggio e, se si
// puo' salvare, il valore di raise.
//
// Le chiamate si servono solo nei punti di attesa: Serve, e l'attesa di una risposta (attendi). Un oggetto non cambia mai
// fra due istruzioni qualunque
//
// Con multithread o threads (change ipc-multithread) una chiamata parte negli stessi punti, ma la esegue un thread: riceve
// il testo della richiesta e lascia quello della risposta in theFatte. Connessioni e server li tocca solo il principale
static const char* const SALUTO="cpl2-ipc 1\n";
static const int MAX_ANNIDATE=100;
erroreObj* erroreDaEccezione(interp& in,std::exception_ptr e);
static bool lanciaIpc(obj* server,obj* oggetto,std::function<void()> fai);       // turni.cpp; false: nessun thread

// mai distrutto: a fine processo il GC libera dei proxy
static rete::nodo& nodoIpc(){static rete::nodo* n=new rete::nodo();return *n;}

struct richiestaIpc {int da;string testo;};
class serverIpc: public obj {
public:
  int64_t posti=0;                                       // quante chiamate insieme nei thread; 0: nel principale
  int64_t occupati=0;
  std::deque<richiestaIpc> coda;                         // quelle che aspettano un posto
  std::atomic<bool> daTogliere{false};                   // Unregister da un thread: lo fa il principale
  const string nome,gruppo;
  instanceObj* oggetto;                                  // nullptr dopo Unregister
  string chiave;
  rete::iscrizione iscrizione;
  serverIpc(const string& n,const string& g,instanceObj* o):nome{n},gruppo{g},oggetto{o}{}
  virtual void trace(Tracer& t) override {if (oggetto) t(oggetto);}
  virtual const obj* tipoDi() const override {return theServerIpcType.get();}
  virtual const char* nomeTipoMetodi() const override {return "Server";}
  virtual string print() const override {return "<ipc.Server "+nome+(daTogliere?" closed>":">");}
  virtual obj* load(int intern) override {
	static tabellaMetodi& t=metodiNativi()["Server"];
	return caricaNativo(t,"Server",this,intern);
  }
  virtual void store(int intern,obj*) override {
	static tabellaMetodi& t=metodiNativi()["Server"];
	assegnaNativo(t,"Server",intern);
  }
};
static vector<lockgc_ptr<serverIpc>> theServerIpc;       // registrati: vivi fino a Unregister
static map<int,serverIpc*> theClienti;                   // connessione di un cliente riconosciuto -> il suo server
static std::deque<richiestaIpc> theRichieste;
static std::multiset<int> theInCorso;                    // le connessioni di chi aspetta una chiamata che si sta eseguendo
static map<pair<int,int64_t>,string> theRisposte;        // (connessione, numero) aspettate; vuota finche' non arriva
static int theServite=0,theAnnidate=0;                   // chiamate servite in tutto, e quelle in corso nel principale
struct lavoroIpc {lockgc_ptr<serverIpc> s;int da;string numero;};
static map<long,lavoroIpc> theLavori;                    // le chiamate in corso nei thread
static long theUltimoLavoro=0;
static std::mutex theLuFatte;
static vector<pair<long,string>> theFatte;               // finite nei thread, da spedire (con theLuFatte)

// i Proxy dimenticati tengono una connessione, e il GC guarda la memoria: se mancano i file si raccoglie e si riprova
static bool liberaPosto(){
  if (!rete::troppi) return false;
  rete::troppi=false;
  stdGC().collect();
  return true;
}
template<class F> static auto conPosto(F f){
  rete::troppi=false;
  auto r=f();
  return liberaPosto()?f():r;
}

static void chiudiServer(serverIpc* s){
  if (s->oggetto==nullptr) return;
  s->oggetto=nullptr;
  s->daTogliere=true;
  s->coda.clear();
  s->iscrizione.togli();
  for (auto it=theClienti.begin();it!=theClienti.end();)
	if (it->second!=s) ++it;
	else {
	  if (theInCorso.count(it->first)==0) nodoIpc().chiudi(it->first,true);    // le altre le chiude rispondi
	  it=theClienti.erase(it);
	}
  for (size_t i=0;i<theServerIpc.size();i++)
	if (theServerIpc[i].get()==s) {theServerIpc.erase(theServerIpc.begin()+i);break;}
}

// quello che e' in uscita, prima di smettere di guardare le connessioni
static void svuotaIpc(int64_t ms){
  int64_t fine=rete::orologio()+ms;
  while (nodoIpc().daSpedire() && rete::orologio()<fine) nodoIpc().gira(fine-rete::orologio());
}

// la risposta a una chiamata in corso
static void rispondi(serverIpc* s,int da,const string& testo){
  theServite++;
  nodoIpc().manda(da,testo);
  theInCorso.erase(theInCorso.find(da));
  if (s->oggetto==nullptr && theInCorso.count(da)==0) nodoIpc().chiudi(da,true);      // il server intanto e' stato tolto
}
// le chiamate finite nei thread
static void rispondiFatte(){
  if (theLavori.empty()) return;
  vector<pair<long,string>> v;
  {std::lock_guard<std::mutex> l(theLuFatte);v.swap(theFatte);}
  for (auto& [k,testo]:v) {
	auto it=theLavori.find(k);
	lavoroIpc x=std::move(it->second);
	theLavori.erase(it);
	x.s->occupati--;
	rispondi(x.s.get(),x.da,x.numero+testo);
  }
}
static string eseguiRichiesta(serverIpc* s,instanceObj* o,const string& metodo,const string& testo);
// "<numero>\n<metodo>\n<argomenti>"
static bool dividiRichiesta(const string& t,string& numero,string& metodo,string& argomenti){
  size_t p=t.find('\n'),q=p==string::npos?p:t.find('\n',p+1);
  if (q==string::npos) return false;
  numero=t.substr(0,p+1);metodo=t.substr(p+1,q-p-1);argomenti=t.substr(q+1);
  return true;
}
// fa partire quelle in coda, finche' ci sono posti
static void avviaCoda(serverIpc* s){
  while (!s->coda.empty() && s->occupati<s->posti) {
	richiestaIpc r=std::move(s->coda.front());
	s->coda.pop_front();
	if (theClienti.find(r.da)==theClienti.end()) continue;   // se n'e' andato
	string numero,metodo,argomenti;
	if (!dividiRichiesta(r.testo,numero,metodo,argomenti)) {nodoIpc().chiudi(r.da);continue;}
	const long k=++theUltimoLavoro;
	instanceObj* o=s->oggetto;
	theLavori[k]={lockgc_ptr<serverIpc>(s),r.da,numero};     // prima di lanciarlo: il server resta vivo
	theInCorso.insert(r.da);
	s->occupati++;
	if (lanciaIpc(s,o,[=]{
	  string e=eseguiRichiesta(s,o,metodo,argomenti);
	  {std::lock_guard<std::mutex> l(theLuFatte);theFatte.push_back({k,std::move(e)});}
	  nodoIpc().sveglia();
	})) continue;
	theLavori.erase(k);
	s->occupati--;
	if (s->occupati==0) {rispondi(s,r.da,numero+"error\n"+codificaStringa("ipc: "+s->nome+": cannot create a thread")+"\n");continue;}
	theInCorso.erase(theInCorso.find(r.da));
	s->coda.push_front(std::move(r));                       // riprova quando ne finisce una
	return;
  }
}
// quello che i thread hanno chiesto al principale. parti: anche le chiamate che aspettavano un posto
static void guardaThread(bool parti){
  rispondiFatte();
  vector<lockgc_ptr<serverIpc>> v=theServerIpc;
  for (auto& s:v) if (s->daTogliere) chiudiServer(s.get()); else if (parti) avviaCoda(s.get());
}
static bool inCodaIpc(){
  for (auto& s:theServerIpc) if (!s->coda.empty()) return true;
  return false;
}

// alla fine del programma, anche dopo un errore
static void terminaIpc(){
  while (!theServerIpc.empty()) {lockgc_ptr<serverIpc> s=theServerIpc.back();chiudiServer(s.get());}
  rispondiFatte();
  svuotaIpc(1000);
  theLavori.clear();                                     // fermati da un errore del principale
  theInCorso.clear();
  theRichieste.clear();
  theRisposte.clear();
  nodoIpc().chiudiTutto();
}

// i messaggi arrivati: chiavi, richieste, risposte
static void smistaIpc(bool parti=true){
  liberaPosto();                                         // una connessione non accettata per questo
  rete::nodo& n=nodoIpc();
  while (!n.arrivati.empty()) {
	rete::nodo::messaggio m=std::move(n.arrivati.front());
	n.arrivati.pop_front();
	auto c=theClienti.find(m.da);
	if (c!=theClienti.end()) {theRichieste.push_back({m.da,std::move(m.testo)});continue;}
	size_t p=m.testo.find('\n');
	if (p==string::npos) {n.chiudi(m.da);continue;}
	if (!m.nota) {                           // deve presentarsi
	  if (m.testo.compare(0,p+1,SALUTO)!=0) {n.chiudi(m.da);continue;}
	  serverIpc* s=nullptr;
	  for (auto& x:theServerIpc) if (m.testo.compare(p+1,string::npos,x->chiave)==0) s=x.get();
	  if (s==nullptr) {n.chiudi(m.da);continue;}
	  theClienti[m.da]=s;
	  n.autentica(m.da);
	  continue;
	}
	auto r=theRisposte.find({m.da,strtoll(m.testo.c_str(),nullptr,10)});
	if (r!=theRisposte.end()) r->second=m.testo.substr(p+1);        // le altre sono di chi non aspetta piu'
  }
  for (auto it=theClienti.begin();it!=theClienti.end();) if (n.viva(it->first)) ++it; else it=theClienti.erase(it);
  guardaThread(parti);
}
// le chiamate partite finiscono e rispondono. tutte: anche quelle in coda
static void aspettaThread(bool tutte){
  while (!theLavori.empty() || (tutte && inCodaIpc())) {
	smistaIpc(tutte);
	scattaTimer();
	if (theLavori.empty()) continue;
	nodoIpc().gira(prossimoTimer());
  }
}

static fileObj* memoriaCon(const string& t){
  fileObj* f=new fileObj(true);
  f->testo=t;
  return f;
}
static string salvaIpc(obj* v,const string& chi,bool argomenti=false){
  serializzatore s;
  s.argomenti=argomenti;
  s.chi=chi;
  s.valore(v,"");
  s.riga(FINE_VALORE);
  return s.out;
}

// una richiesta: in un interprete a parte, cosi' chi sta aspettando non si accorge di niente. Il contesto e' quello dei
// built-in: per l'oggetto e' una chiamata da fuori (invarianti)
static string eseguiRichiesta(serverIpc* s,instanceObj* o,const string& metodo,const string& testo){
  interp in(theBuiltIn,interpCorrente->prg);
  struct guardia {
	interp* prima=interpCorrente;
	guardia(interp* i){interpCorrente=i;if (!theSecondario) theAnnidate++;}
	~guardia(){interpCorrente=prima;if (!theSecondario) theAnnidate--;}
  } g(&in);
  auto metti=[&in](obj* o){in.stack.push_back(o);in.sp++;};
  try {
	if (!theSecondario && theAnnidate>MAX_ANNIDATE) throw domain_error("ipc: too many nested calls");
	metti(s);                                              // l'oggetto resta vivo anche se il metodo fa Unregister
	metti(o);
	classObj* c=o->classe();
	int intern=theStringIntern.add(metodo);
	int pos=c->posizioneDi(intern);
	obj* def=pos<0?nullptr:c->slot(pos);
	if (def==nullptr || c->localeSlot(pos) || pos==c->posInit || pos==c->posDone || metodo.find('.')!=string::npos ||
		(def->procType()==0 && !def->templateDiMetodo()))
	  throw domain_error("ipc: "+s->nome+": method '"+metodo+"' not found");
	fileObj* f=memoriaCon(testo);
	metti(f);
	obj* a=rileggiValore(f,metodo);
	metti(a);
	tupleObj* t=dynamic_cast<tupleObj*>(a);
	arrayObj* pos_=t!=nullptr && t->a.size()==2?dynamic_cast<arrayObj*>(t->a[0]):nullptr;
	dictObj* nomi=pos_!=nullptr?dynamic_cast<dictObj*>(t->a[1]):nullptr;
	if (nomi==nullptr) throw domain_error("ipc: invalid request");
	metti(o->load(intern));
	int n=0;
	for (obj* v:pos_->a) {metti(v);n++;}
	for (auto& [k,v]:nomi->map) {metti(new nomeParmObj(theStringIntern.add(k)));metti(v);n+=2;}
	obj* m=in.stack[in.sp-n];
	if (nomi->map.empty()) m->call(n,in); else m->callPerNome(n,in);
	return "ok\n"+salvaIpc(in.stack[in.sp],metodo);
  } catch (const filoFermato&) {throw;
  } catch (...) {
	lockgc_ptr<erroreObj> e(erroreDaEccezione(in,std::current_exception()));
	string r="error\n"+codificaStringa(e->messaggio)+"\n";
	if (e->valore!=nullptr) try {r+=salvaIpc(e->valore,metodo);} catch (const domain_error&) {}
	return r;
  }
}

// la prossima richiesta in coda; false se non ce n'erano
static bool serviUna(){
  while (!theRichieste.empty()) {
	richiestaIpc r=std::move(theRichieste.front());
	theRichieste.pop_front();
	auto c=theClienti.find(r.da);
	if (c==theClienti.end()) continue;                     // se n'e' andato, o il server non c'e' piu'
	lockgc_ptr<serverIpc> s(c->second);
	if (s->posti>0) {
	  s->coda.push_back(std::move(r));
	  avviaCoda(s.get());
	  return true;
	}
	string numero,metodo,argomenti;
	if (!dividiRichiesta(r.testo,numero,metodo,argomenti)) {nodoIpc().chiudi(r.da);continue;}
	theInCorso.insert(r.da);
	string e=eseguiRichiesta(s.get(),s->oggetto,metodo,argomenti);
	rispondi(s.get(),r.da,numero+e);
	return true;
  }
  return false;
}

class proxyIpc: public obj {
public:
  const string nome;
  const int64_t limite;
  int c;                                                 // la connessione
  int64_t numero=0;
  proxyIpc(const string& n,int64_t l,int conn):nome{n},limite{l},c{conn}{}
  virtual ~proxyIpc(){nodoIpc().chiudi(c);}
  virtual const obj* tipoDi() const override {return theProxyIpcType.get();}
  virtual string print() const override {return "<ipc.Proxy "+nome+">";}
  virtual obj* load(int intern) override;
  virtual void store(int,obj*) override {throw domain_error("Proxy: attributes cannot be assigned");}
  string chiedi(const string& metodo,const string& argomenti);
};

// spedisce e aspetta, servendo intanto le chiamate che arrivano a questo programma
string proxyIpc::chiedi(const string& metodo,const string& argomenti){
  if (theSecondario) soloPrincipale("ipc",metodo,false);
  rete::nodo& n=nodoIpc();
  const auto chiusa=[&]{return domain_error("ipc: "+nome+": the server is closed");};
  int64_t fine=limite>0?rete::orologio()+limite:-1;
  const pair<int,int64_t> k{c,++numero};
  struct attesa {
	pair<int,int64_t> k;
	explicit attesa(const pair<int,int64_t>& x):k{x}{theRisposte[k]="";}
	~attesa(){theRisposte.erase(k);}
  } a(k);
  n.gira(0);                                             // cosi' si vede se intanto il server ha chiuso
  smistaIpc();
  if (!n.viva(c)) throw chiusa();
  n.manda(c,to_string(k.second)+"\n"+metodo+"\n"+argomenti);
  while (true) {
	smistaIpc();
	string& r=theRisposte[k];
	if (!r.empty()) return std::move(r);
	if (!n.viva(c)) throw chiusa();
	int64_t resta=fine<0?-1:fine-rete::orologio();
	if (fine>=0 && resta<=0) throw domain_error("ipc: "+nome+"."+metodo+": timed out");
	if (serviUna()) {n.gira(0);continue;}
	n.gira(resta);
  }
}

// c.m, prima della chiamata
class metodoRemoto: public obj {
  proxyIpc* p;
  const int metodo;
public:
  metodoRemoto(proxyIpc* x,int m):p{x},metodo{m}{}
  virtual void trace(Tracer& t) override {t(p);}
  virtual string print() const override {return "<ipc.Proxy "+p->nome+"."+theStringIntern.get(metodo)+">";}
  virtual string nomeChiamata() const override {return theStringIntern.get(metodo);}
  virtual void call(int n,interp& in) override {chiama(n,in);}
  virtual void callPerNome(int n,interp& in) override {chiama(n,in);}
private:
  void chiama(int n,interp& in){
	const string m=theStringIntern.get(metodo);
	const int base=in.sp-n;
	string testo;
	{
	  // gli argomenti in un valore solo: uno stesso oggetto passato due volte resta uno
	  lockgc_ptr<arrayObj> pos(new arrayObj());
	  lockgc_ptr<dictObj> nomi(new dictObj());
	  lockgc_ptr<tupleObj> t(new tupleObj(0));
	  t->a.push_back(pos.get());
	  t->a.push_back(nomi.get());
	  for (int i=1;i<=n;i++) {
		obj* o=in.stack[base+i];
		nomeParmObj* nome=dynamic_cast<nomeParmObj*>(o);
		if (nome!=nullptr) o=in.stack[base+ ++i];
		if (dynamic_cast<refObj*>(o)!=nullptr) throw domain_error(m+": a remote method cannot take a reference");
		if (nome==nullptr) {pos->a.push_back(o);continue;}
		const string& k=theStringIntern.get(nome->nome);
		if (nomi->map.count(k)) throw domain_error("parameter '"+k+"' given twice calling "+m);
		nomi->map[k]=o;
	  }
	  testo=salvaIpc(t.get(),m,true);
	}
	string r=p->chiedi(m,testo);
	size_t q=r.find('\n');
	bool ok=r.compare(0,q,"ok")==0;
	lockgc_ptr<fileObj> f(memoriaCon(r.substr(q+1)));
	if (!ok) {
	  string msg;
	  f->leggiRiga(msg);
	  strObj* s=dynamic_cast<strObj*>(lettore(f.get(),in).valore(msg));
	  msg=s!=nullptr?s->value:"";
	  lockgc_ptr<obj> v;
	  if (!f->fine()) try {v=lockgc_ptr<obj>(rileggiValore(f.get(),m));} catch (const std::exception&) {thePosizioneErrore=posizioneErrore{};}
	  posizioneErrore qui;
	  qui.prg=in.prg;qui.pc=in.pc;
	  throw eccezioneCpl(new erroreObj(v.get(),msg,in.prg->nome,qui.riga()));
	}
	obj* v=rileggiValore(f.get(),m);
	in.stack[base]=v;
	in.stack.resize(base+1);
	in.sp=base;
  }
};
obj* proxyIpc::load(int intern){return new metodoRemoto(this,intern);}

class tipoIpc: public baseType {
  const char* come;
public:
  tipoIpc(const char* n,const char* c):baseType(n),come{c}{}
  virtual void call(int,interp&) override {throw domain_error("ipc."+print()+": use "+come);}
};
lockgc_ptr<obj> theServerIpcType{new tipoIpc("Server","ipc.Register")};
lockgc_ptr<obj> theProxyIpcType{new tipoIpc("Proxy","ipc.Object")};

NATIVE_METHODS(Server)
static const bool bi_puro=false;        // change funzioni-pure: comunicano con altri programmi

// da un thread lo chiede al principale, che lo fa al prossimo punto di attesa
BUILTIN_PROC(Unregister, ())
  if (!theSecondario) chiudiServer(self);
  else if (!self->daTogliere.exchange(true)) nodoIpc().sveglia();
END_BUILTIN(Unregister)

BUILTIN_FUNC(str, get_Name, ())
  RETURN_STR(self->nome);
END_BUILTIN(get_Name)

BUILTIN_FUNC(str, get_Group, ())
  RETURN_STR(self->gruppo);
END_BUILTIN(get_Group)

END_NATIVE_METHODS

// un server dell'elenco: "porta\nchiave\ngruppo"
struct voceIpc {string nome,chiave,gruppo;int porta=0;};
static vector<voceIpc> elencoIpc(const char* chi){
  vector<pair<string,string>> v;
  string errore;
  if (!conPosto([&]{v.clear();return rete::iscritti(v,errore);})) throw domain_error(string(chi)+": "+errore);
  vector<voceIpc> r;
  for (auto& [n,t]:v) {
	size_t p=t.find('\n'),q=p==string::npos?p:t.find('\n',p+1);
	if (q==string::npos) continue;
	voceIpc x;
	x.nome=n;x.porta=atoi(t.c_str());x.chiave=t.substr(p+1,q-p-1);x.gruppo=t.substr(q+1);
	r.push_back(x);
  }
  sort(r.begin(),r.end(),[](const voceIpc& a,const voceIpc& b){return a.nome<b.nome;});
  return r;
}
static void soloQui(const std::optional<string>& server,const char* chi){
  if (server && *server!="localhost" && *server!="127.0.0.1") throw domain_error(string(chi)+": only this machine is supported");
}

NATIVE_MODULE(ipc)

BUILTIN_FUNC(Server, Register, (P_NOTSTR(name), P_NOTANY(obj), P_NOTSTR_DEF(group, ""), P_BOOL(multithread), P_INT(threads)))
  instanceObj* o=dynamic_cast<instanceObj*>(obj);
  if (o==nullptr) throw domain_error("Register: "+obj->print()+" is not an instance of a class");
  if (name.empty()) throw domain_error("Register: the name is empty");
  if (name.size()>60) throw domain_error("Register: the name is too long");
  // verify ripete queste condizioni (condizioniBI)
  if (threads && *threads<1) throw domain_error("Register: threads must be at least 1");
  if (threads && multithread && !*multithread) throw domain_error("Register: threads needs multithread");
  const bool neiThread=threads || (multithread && *multithread);
  if (neiThread && o->cessione()!=obj::COMUNE) throw domain_error("Register: with multithread the object must be const");
  rete::nodo& n=nodoIpc();
  if (!conPosto([&]{return n.ascolta();})) throw domain_error("Register: "+n.errore);
  lockgc_ptr<serverIpc> s(new serverIpc(name,group,o));
  s->chiave=rete::chiaveCasuale();
  if (neiThread) s->posti=threads?*threads:INT64_MAX;
  string errore;
  int r=conPosto([&]{return s->iscrizione.crea(name,to_string(n.porta)+"\n"+s->chiave+"\n"+group,errore);});
  if (r<0) throw domain_error("Register: "+errore);
  if (r==0) RETURN_NIL;
  theServerIpc.push_back(s);
  return s.get();
END_BUILTIN(Register)

BUILTIN_FUNC(Proxy, Object, (P_NOTSTR(name), P_STR(server), P_NOTINT_DEF(timeout, 0)))
  soloQui(server,"Object");
  if (timeout<0) throw domain_error("Object: timeout is negative");
  for (voceIpc& v:elencoIpc("Object")) if (v.nome==name) {
	int c=conPosto([&]{return nodoIpc().collega(v.porta,timeout>0?timeout:10000);});
	if (c<0) RETURN_NIL;
	nodoIpc().manda(c,SALUTO+v.chiave);
	return new proxyIpc(name,timeout,c);
  }
  RETURN_NIL;
END_BUILTIN(Object)

BUILTIN_FUNC(array_str, Servers, (P_STR(server), P_STR(group)))
  soloQui(server,"Servers");
  arrayObj* a=new arrayObj();
  lockgc_ptr<arrayObj> tieni(a);
  for (voceIpc& v:elencoIpc("Servers")) if (!group || *group==v.gruppo) a->a.push_back(new strObj(v.nome));
  return a;
END_BUILTIN(Servers)

BUILTIN_FUNC(int, Serve, (P_INT(milliseconds)))
  if (milliseconds && *milliseconds<0) throw domain_error("Serve: milliseconds is negative");
  if (theAnnidate>0) throw domain_error("Serve: already serving");
  rete::nodo& n=nodoIpc();
  const int prima=theServite;
  const int64_t ora=rete::orologio();
  const int64_t fine=!milliseconds?-1:*milliseconds>INT64_MAX-ora?-1:ora+*milliseconds;
  // Serve(0): quello gia' arrivato (una connessione nuova porta la chiave, poi la richiesta), non quello che arriva intanto
  while (n.gira(0)) smistaIpc();
  smistaIpc();
  for (size_t k=theRichieste.size();k>0 && !theServerIpc.empty();k--) {serviUna();n.gira(0);}
  while (!theServerIpc.empty() && (fine<0 || rete::orologio()<fine)) {
	smistaIpc();
	scattaTimer();                                         // change modulo-time: fra una chiamata e l'altra
	if (theServerIpc.empty()) break;
	if (serviUna()) {n.gira(0);continue;}
	int64_t manca=fine<0?-1:max((int64_t)0,fine-rete::orologio()), p=prossimoTimer();
	n.gira(p<0?manca:manca<0?p:min(manca,p));
  }
  aspettaThread(milliseconds && *milliseconds==0);
  scattaTimer();
  if (theServerIpc.empty()) svuotaIpc(5000);             // l'ultima risposta
  RETURN_INT(theServite-prima);
END_BUILTIN(Serve)

static const int theServerRegistrato=(moduliNativi()["ipc"].push_back({"Server",[]()->obj*{return theServerIpcType.get();}}),1);
static const int theProxyRegistrato=(moduliNativi()["ipc"].push_back({"Proxy",[]()->obj*{return theProxyIpcType.get();}}),1);

END_NATIVE_MODULE
