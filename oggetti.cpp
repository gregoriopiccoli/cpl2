// oggetti.cpp: gli oggetti dell'interprete visti da un corpo misto, native auto (change oggetti-cpp). Incluso da
// interpreter.cpp prima di pcodeNative::exec.
//
// Il C++ tiene i valori semplici nelle sue variabili; gli oggetti stanno sulla pila dell'interprete o nel frame,
// dove il GC li vede. Le istruzioni che non sa fare le fa eseguire con step. Un'eccezione non attraversa la
// libreria: si conserva in sollevata e si rilancia all'uscita.
//
// Tutto fuori linea (noinline): questo file sta nella stessa unita' di run() e di storeSlot, e altri punti di
// chiamata inlinati cambiano quello che gcc fa dei percorsi caldi.

struct esitoMisto: esitoNativo {
  interp* in;
  const vector<int>* pcs;                                // il pc dell'istruzione k
  contextObj* context;
  pcodeProgram* prg;
  int base;                                              // sp all'inizio del corpo
  exception_ptr sollevata;
  string appoggio;
};

#define FREDDA __attribute__((noinline))
static inline esitoMisto& mistoDi(void* ctx){return *static_cast<esitoMisto*>(static_cast<esitoNativo*>(ctx));}
static inline obj* oggDi(cpl2_object o){return static_cast<obj*>(o);}
static inline void impila(interp& in,obj* o){in.stack.push_back(o);in.sp++;}
static inline void spila(interp& in,int n){in.stack.resize(in.stack.size()-(size_t)n);in.sp-=n;}

// il controllo di tipo di un corpo tradotto e' sempre acceso, ma non per il codice che chiama
struct checkAcceso {
  bool prima=tipocheckOpzione;
  explicit checkAcceso(bool si){if (si) tipocheckOpzione=true;}
  ~checkAcceso(){tipocheckOpzione=prima;}
};
static bool scritturaControllata(const interp& in,const pcode& p){
  switch (p.getCode()) {
	case P_VAR_STORE: case P_BLOCK_VAR_STORE: case P_STORE: case P_STORE_LOCAL: case P_STORE_MODULE: case P_STORE_REF_LOCAL:
	case P_STORE_RESULT: case P_YIELD: case P_FOREACH_NEXT: case P_COMPR_APPEND: case P_FOR_TO: case P_FOR_DOWNTO: case P_FOR_NEXT:
	  return true;
	case P_STOREX: {                                     // set_X e' una chiamata
	  const instanceObj* i=dynamic_cast<const instanceObj*>(in.stack[in.sp-1]);
	  return i==nullptr || i->posizioneNelLayout(p.getIntValue())>=0;
	}
	case P_STORESLICE: return dynamic_cast<const instanceObj*>(in.stack[in.sp-2])==nullptr;
	case P_MULTISTORESLICE: return dynamic_cast<const instanceObj*>(in.stack[in.sp-p.getIntValue()-1])==nullptr;
	default: return false;
  }
}

extern "C" {
FREDDA static int32_t oggStep(void* ctx,int32_t k){
  esitoMisto& e=mistoDi(ctx);
  interp& in=*e.in;
  if (k<0) {ownInterrotto(in);return 0;}                   // un errore dentro own (change own-in-cpp): resta quello in volo
  int pc=(*e.pcs)[(size_t)k];
  in.pc=pc;
  try {
	if (theSecondario && dafermare()) throw filoFermato{};   // anche dopo un catch del C++ (change thread-a-turno)
	const pcode& p=(*in.prg)[pc];
	if (scritturaControllata(in,p)) {checkAcceso c(true);p.exec(in);}
	else if (p.getCode()>=P_OWN && p.getCode()<=P_ENDOWN) passoOwn(in,p);
	else {
	  const int c=p.getCode();
	  obj* sotto=c==P_LOADX?in.stack[in.sp]:nullptr;
	  if (c==P_LOADX && typeid(p)==typeid(pcodeLoadXResult)) static_cast<const pcodeLoadXResult&>(p).pcodeLoadX::exec(in);   // la CALL la fa il C++
	  else p.exec(in);
	  if (in.pc==pc && in.stack[in.sp]==theNil) {            // change uso-prima-assegnazione: come le letture di ciclo()
		if (c==P_LOADX) lettoNil(sotto->contestoPosizionale(),p.getIntValue());
		else if (c==P_LOAD || c==P_LOAD_LOCAL || c==P_LOAD_MODULE || c==P_LOAD_REF_LOCAL) lettoNilNome(in.context,p.getIntValue());
	  }
	}
	return in.pc!=pc;
  } catch (...) {
	e.sollevata=current_exception();
	thePosizioneErrore.registra(in.prg,in.pc);
	return -1;
  }
}
// un errore di una delle altre funzioni: se non ha gia' una posizione prende la riga del C++
FREDDA static void oggFault(void* ctx,int32_t riga){
  esitoMisto& e=mistoDi(ctx);
  if (riga<=0) return;
  try {rethrow_exception(e.sollevata);}
  catch (const eccezioneCpl&) {}
  catch (const exception& x) {
	if (thePosizioneErrore.presa) return;
	thePosizioneErrore=posizioneErrore{};
	e.sollevata=make_exception_ptr(eccezioneCpl(new erroreObj(nullptr,x.what(),e.prg->nome,riga)));
  }
}
static inline obj* nuovoValore(const cpl2_value* v){
  switch (v->type) {
	case CPL2_INT: return nuovoInt(v->i);
	case CPL2_FLOAT: return new floatObj(v->f);
	case CPL2_BOOL: return v->i?theTrue:theFalse;
	case CPL2_STR: return new strObj(string(v->s,(size_t)v->n));
	default: return theNil;
  }
}
static inline void sottoA(interp& in,int n){if (n>0) rotate(in.stack.end()-1-n,in.stack.end()-1,in.stack.end());}
FREDDA static void oggPush(void* ctx,const cpl2_value* v,int32_t n){interp& in=*mistoDi(ctx).in;impila(in,nuovoValore(v));sottoA(in,n);}
FREDDA static void oggPushObject(void* ctx,cpl2_object o,int32_t n){interp& in=*mistoDi(ctx).in;impila(in,oggDi(o));sottoA(in,n);}
FREDDA static void oggDrop(void* ctx,int32_t n){spila(*mistoDi(ctx).in,n);}
FREDDA static void oggSink(void* ctx,int32_t n){sottoA(*mistoDi(ctx).in,n);}
FREDDA static cpl2_object oggAt(void* ctx,int32_t d){interp& in=*mistoDi(ctx).in;return in.stack[in.sp-d];}
FREDDA static int32_t oggSize(void* ctx){esitoMisto& e=mistoDi(ctx);return e.in->sp-e.base;}

// v come valore semplice di tipo type; false se e' di un altro tipo. Un int va bene per un float
static inline bool leggiValore(const obj* v,int32_t type,cpl2_value* out){
  if (v==theNil) {out->type=CPL2_NIL;return true;}
  const obj* t=v->tipoDi();
  switch (type) {
	case CPL2_INT: if (t!=theIntType) return false;out->i=static_cast<const intObj*>(v)->value;break;
	case CPL2_FLOAT:
	  if (t==theIntType) out->f=(double)static_cast<const intObj*>(v)->value;
	  else if (t==theFloatType) out->f=static_cast<const floatObj*>(v)->value;
	  else return false;
	  break;
	case CPL2_BOOL: if (t!=theBoolType) return false;out->i=static_cast<const boolObj*>(v)->value;break;
	case CPL2_STR: if (t!=theStrType) return false;nativoTesto(static_cast<const strObj*>(v)->value,out);break;
	default: return false;
  }
  out->type=type;
  return true;
}
FREDDA static int32_t nonCompatibile(esitoMisto& e,const obj* v,int32_t type,const char* what,const char* text){
  static const char* const nomi[]={"nil","int","float","bool","str"};
  string m=text!=nullptr && *text=='\0'?string(what):string(what)+(*what?": ":"")+"value "+v->print()+" is not compatible with type "+(text?text:nomi[type]);
  e.sollevata=make_exception_ptr(domain_error(m));
  return -1;
}
FREDDA static int32_t oggTake(void* ctx,int32_t d,int32_t type,int32_t modo,const char* what,const char* text,cpl2_value* out){
  esitoMisto& e=mistoDi(ctx);
  interp& in=*e.in;
  const obj* v=in.stack[in.sp-d];
  if (!leggiValore(v,type,out)) return nonCompatibile(e,v,type,what,modo&CPL2_MESSAGE?"":text);
  if (modo&CPL2_DROP) {
	if (d==0) in.stack.pop_back(); else in.stack.erase(in.stack.end()-1-d);
	in.sp--;
	if (out->type==CPL2_STR) {                           // tolta dalla pila puo' non avere altri che la tengono
	  e.appoggio.assign(out->s,(size_t)out->n);
	  out->s=e.appoggio.data();
	}
  }
  return 0;
}
FREDDA static cpl2_object oggSelf(void* ctx){return mistoDi(ctx).context->istanzaThis();}
FREDDA static cpl2_object oggArgument(void* ctx,int32_t j){return mistoDi(ctx).context->slot(j);}

// la variabile del frame nominata dall'istruzione k: con la posizione del compilatore, o per nome
static inline obj* variabileDi(esitoMisto& e,int32_t k){
  const pcode& p=(*e.prg)[(*e.pcs)[(size_t)k]];
  int nome=p.getIntValue();
  contextObj* c=e.context;
  if (p.getCode()==P_LOAD_LOCAL || p.getCode()==P_STORE_LOCAL) {
	int pos=static_cast<const localpcode&>(p).getPos();
	if (c->slotDichiarato(pos,nome)) return c->slot(pos);
  }
  return c->slot(c->posizioneDi(nome));
}
FREDDA static int32_t oggLocal(void* ctx,int32_t k,int32_t type,cpl2_value* out){
  esitoMisto& e=mistoDi(ctx);
  try {
	const obj* v=variabileDi(e,k);
	if (v==theNil) lettoNil(e.context,(*e.prg)[(*e.pcs)[(size_t)k]].getIntValue());
	return leggiValore(v,type,out)?0:nonCompatibile(e,v,type,"",nullptr);
  } catch (...) {e.sollevata=current_exception();return -1;}
}
FREDDA static cpl2_object oggVariable(void* ctx,int32_t k){return variabileDi(mistoDi(ctx),k);}
FREDDA static cpl2_object oggStore(void* ctx,int32_t k,int32_t n){
  if (oggStep(ctx,k)<0) return nullptr;
  esitoMisto& e=mistoDi(ctx);
  if (n>0) spila(*e.in,n);
  return variabileDi(e,k);
}

// --- membri. theEpocaSiti cambia quando si scaricano i moduli: i puntatori ricordati in un sito non valgono piu'
static inline int nomeSito(cpl2_site* s){
  if (s->id==0) {s->id=theStringIntern.add(s->name)+1;s->pos=-1;}
  return s->id-1;
}
// il valore del membro: come LOADX, o come LOAD di un nome nudo che e' dell'istanza
FREDDA static obj* membroLento(obj* o,cpl2_site* s,int nome){
  contextObj* c=o->contestoPosizionale();
  obj* r;
  if (s->bare) {
	r=static_cast<instanceObj*>(o)->loadDirect(nome);
	if (r==nullptr) throw out_of_range(theStringIntern.get(nome)+" name not found");
  } else {
	if (c!=nullptr) controllaLocale(c,nome);
	r=o->load(nome);
  }
  if (c!=nullptr) {int pos=s->pos;aggiornaCache(c,nome,pos);s->pos=pos;}
  if (r==theNil) lettoNil(c,nome);
  return r;
}
static inline obj* membro(obj* o,cpl2_site* s){
  int nome=nomeSito(s);
  contextObj* c=o->contestoPosizionale();
  if (c!=nullptr && c->slotDichiarato(s->pos,nome) && (s->bare || !c->localeSlotHit(s->pos))) {
	obj* v=c->slot(s->pos);
	if (v==theNil && nilEscluso(c->tipoSlot(s->pos))) lettoNil(c,nome);
	return v;
  }
  return membroLento(o,s,nome);
}
// un corpo chiamato direttamente da un altro non ha un frame: per chi guarda il this del chiamante (gli invarianti, gli
// stati) si mette al suo posto un contesto che ha solo quello
struct contestoDiretto: contextObj {
  obj* self;
  contestoDiretto(contextObj* modulo,obj* s):contextObj(modulo),self{s}{}
  virtual obj* istanzaThis() const override {return self;}
  virtual void trace(Tracer& t) override {contextObj::trace(t);if (self!=nullptr) t(self);}
};
struct conThis {
  interp& in;
  contextObj* prima;
  lockgc_ptr<contextObj> nuovo;
  conThis(esitoMisto& e,cpl2_object self):in{*e.in},prima{in.context}{
	if (oggDi(self)!=e.context->istanzaThis()) {nuovo=lockgc_ptr<contextObj>(new contestoDiretto(e.prg->modulo,oggDi(self)));in.context=nuovo.get();}
  }
  ~conThis(){in.context=prima;}
};
FREDDA static int32_t oggGet(void* ctx,cpl2_object o,cpl2_site* s,int32_t type,cpl2_value* out){
  esitoMisto& e=mistoDi(ctx);
  try {
	const obj* v=membro(oggDi(o),s);
	if (!leggiValore(v,type,out)) return nonCompatibile(e,v,type,s->name,nullptr);
	if (out->type==CPL2_STR) {e.appoggio.assign(out->s,(size_t)out->n);out->s=e.appoggio.data();}   // get_X: un valore nuovo
	return 0;
  } catch (...) {e.sollevata=current_exception();return -1;}
}
FREDDA static int32_t oggGetObject(void* ctx,cpl2_object o,cpl2_site* s){
  esitoMisto& e=mistoDi(ctx);
  try {
	obj* v=membro(oggDi(o),s);
	impila(*e.in,v);
	return 0;
  } catch (...) {e.sollevata=current_exception();return -1;}
}
// la strada di sempre: il valore e' in cima e ci resta. Costanti, guardati, invarianti, set_X
FREDDA static void scriviMembro(interp& in,obj* o,cpl2_site* s){
  int nome=nomeSito(s);
  obj* v=in.stack[in.sp];
  contextObj* c=o->contestoPosizionale();
  if (s->bare) {
	checkAcceso k(true);
	if (!static_cast<instanceObj*>(o)->storeDirect(nome,v)) throw out_of_range(theStringIntern.get(nome)+" name not found");
  } else {
	if (c!=nullptr) controllaLocale(c,nome);
	int p=c==nullptr?-1:c->posizioneNelLayout(nome);
	checkAcceso k(c==nullptr || p>=0);
	o->store(nome,v);
  }
  if (c!=nullptr) {
	if (!c->slotDichiarato(s->pos,nome)) {int pos=s->pos;aggiornaCache(c,nome,pos);s->pos=pos;}
	int pos=s->pos;
	// la volta dopo si scrive lo slot direttamente, se ha ancora questo tipo
	if (pos>=0 && c->flagSlot(pos)==0) {
	  const obj* t=c->tipoSlot(pos);
	  if (s->type==t && s->epoch==theEpocaSiti) return;
	  const obj* b=t;
	  if (const notType* n=dynamic_cast<const notType*>(t)) b=n->inter();
	  s->direct=b==theIntType?CPL2_INT:b==theFloatType?CPL2_FLOAT:b==theBoolType?CPL2_BOOL:b==theStrType?CPL2_STR:-1;
	  s->type=t;
	  s->epoch=theEpocaSiti;
	}
  }
}
FREDDA static int32_t oggSet(void* ctx,cpl2_object ox,cpl2_site* s,const cpl2_value* v,cpl2_object self){
  esitoMisto& e=mistoDi(ctx);
  obj* o=oggDi(ox);
  contextObj* c=o->contestoPosizionale();
  if (c!=nullptr && s->epoch==theEpocaSiti && s->direct==v->type && c->slotDichiarato(s->pos,s->id-1) && c->flagSlot(s->pos)==0 && c->tipoSlot(s->pos)==s->type) {
	c->setSlot(s->pos,nuovoValore(v));
	return 0;
  }
  interp& in=*e.in;
  impila(in,nuovoValore(v));
  try {conThis t(e,self);scriviMembro(in,o,s);spila(in,1);return 0;}
  catch (...) {e.sollevata=current_exception();return -1;}
}
FREDDA static int32_t oggSetObject(void* ctx,cpl2_object o,cpl2_site* s,int32_t modo,cpl2_object self){
  esitoMisto& e=mistoDi(ctx);
  try {
	conThis t(e,self);
	scriviMembro(*e.in,oggDi(o),s);
	if (modo==CPL2_DROP) spila(*e.in,1);
	return 0;
  } catch (...) {e.sollevata=current_exception();return -1;}
}
// il corpo del metodo nome della classe c e' la func s->body di questa libreria, senza niente intorno?
FREDDA static bool corpoDiretto(const interp& in,classObj* c,cpl2_site* s,int nome){
  if (!c->invarianti.empty()) return false;
  if (c->ereditate.count(nome)) return false;              // change contratti-ereditati: i post della base
  int pos=c->posizioneNelLayout(nome);
  if (pos>=0 && pos==c->posDone) return false;             // change done-e-call: una volta sola
  if (pos<0 || (!s->bare && c->localeSlot(pos))) return false;
  obj* m=c->slot(pos);
  if (m->procType()!=1 && m->procType()!=2) return false;
  const procObj* p=static_cast<const procObj*>(m);
  if (p->programma()!=in.prg || p->protetto) return false;
  for (int i=p->inizioCorpo();i<in.prg->size();i++) {
	int k=(*in.prg)[i].getCode();
	if (k==P_NATIVE) {
	  const pcodeNative& n=static_cast<const pcodeNative&>((*in.prg)[i]);
	  return n.funzione!=nullptr && n.nome==s->body;
	}
	if (k==P_ENDFUNC || k==P_ENDPROC || k==P_ABSTRACT) return false;
  }
  return false;
}
FREDDA static int32_t oggMethod(void* ctx,cpl2_object ox,cpl2_site* s){
  esitoMisto& e=mistoDi(ctx);
  interp& in=*e.in;
  if (ox!=nullptr) impila(in,oggDi(ox));
  obj* o=in.stack[in.sp];
  int nome=nomeSito(s);
  const obj* t=o->tipoDi();
  if (s->epoch!=theEpocaSiti || s->type!=t) {
	const instanceObj* i=dynamic_cast<const instanceObj*>(o);
	s->direct=i!=nullptr && corpoDiretto(in,i->classe(),s,nome);
	s->type=t;
	s->epoch=theEpocaSiti;
  }
  if (s->direct && static_cast<const instanceObj*>(o)->guscio==0) return 1; // un guscio (change thread-a-turno): l'errore lo da' membro
  try {in.stack[in.sp]=membro(o,s);return 0;}
  catch (...) {e.sollevata=current_exception();return -1;}
}
FREDDA static int32_t oggBind(void* ctx,int32_t d,cpl2_site* s){
  esitoMisto& e=mistoDi(ctx);
  interp& in=*e.in;
  try {obj* m=membro(in.stack[in.sp-d],s);in.stack[in.sp-d]=m;return 0;}
  catch (...) {e.sollevata=current_exception();return -1;}
}
FREDDA static int32_t oggCall(void* ctx,int32_t n,cpl2_object self){
  esitoMisto& e=mistoDi(ctx);
  interp& in=*e.in;
  try {
	if (theSecondario && dafermare()) throw filoFermato{};
	conThis t(e,self);in.stack[in.sp-n]->call(n,in);return 0;
  }
  catch (...) {e.sollevata=current_exception();return -1;}
}
FREDDA static int32_t oggElement(void* ctx,cpl2_object ox,const cpl2_value* k,int32_t type,cpl2_value* out){
  esitoMisto& e=mistoDi(ctx);
  interp& in=*e.in;
  obj* o=oggDi(ox);
  obj* v=nullptr;
  if (k->type==CPL2_INT && typeid(*o)==typeid(arrayObj)) {
	const vector<obj*>& a=static_cast<arrayObj*>(o)->a;
	if (k->i>=0 && k->i<(int64_t)a.size()) v=a[(size_t)k->i];
  }
  try {
	if (v==nullptr) {                                    // un dict, un indice fuori, un'istanza con Slice
	  impila(in,o);
	  impila(in,nuovoValore(k));
	  v=o->slice(in.stack[in.sp]);
	  spila(in,2);
	}
	if (type==0) {impila(in,v);return 0;}
	if (!leggiValore(v,type,out)) return nonCompatibile(e,v,type,"",nullptr);
	if (out->type==CPL2_STR) {e.appoggio.assign(out->s,(size_t)out->n);out->s=e.appoggio.data();}
	return 0;
  } catch (...) {e.sollevata=current_exception();return -1;}
}

// --- try: quello che fa pcodeTry::exec, con il corpo nel C++
FREDDA static void oggCaught(void* ctx,int32_t depth,int32_t again,int32_t riga,const cpl2_value* v,const char* m,int64_t n){
  esitoMisto& e=mistoDi(ctx);
  interp& in=*e.in;
  if (again) in.erroriCatch.pop_back();
  in.context=e.context;
  in.prg=e.prg;
  in.stop=false;
  erroreObj* err;
  if (m==nullptr) {
	exception_ptr x=e.sollevata;
	e.sollevata=nullptr;
	err=erroreDaEccezione(in,x);
  } else {
	lockgc_ptr<obj> val{v==nullptr?theNil.get():nuovoValore(v)};
	err=new erroreObj(v==nullptr?nullptr:val.get(),string(m,(size_t)n),e.prg->nome,riga);
  }
  in.sp=e.base+depth;
  in.stack.resize((size_t)in.sp+1);
  impila(in,err);
  if (!again) in.erroriCatch.push_back(err);
}
FREDDA static void oggCaughtEnd(void* ctx,int32_t preso){
  interp& in=*mistoDi(ctx).in;
  in.erroriCatch.pop_back();
  if (preso) in.stack[in.sp]=theNil;
}
FREDDA static int32_t oggFinish(void* ctx){
  esitoMisto& e=mistoDi(ctx);
  interp& in=*e.in;
  obj* v=in.stack[in.sp];
  if (v==theNil) {spila(in,1);return 0;}
  e.sollevata=make_exception_ptr(eccezioneCpl(static_cast<erroreObj*>(v)));
  spila(in,1);
  return -1;
}
}
static cpl2_objects theOggettiNativi={nullptr,oggStep,oggFault,oggPush,oggPushObject,oggDrop,oggSink,oggAt,oggSize,oggTake,oggSelf,
  oggArgument,oggLocal,oggVariable,oggStore,oggGet,oggGetObject,oggSet,oggSetObject,oggMethod,oggBind,oggCall,oggElement,oggCaught,oggCaughtEnd,oggFinish};
static void nilNativo(){theOggettiNativi.nil=theNil.get();}
