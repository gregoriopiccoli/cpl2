#pragma once

class pcode {
protected:
  int code,value;
public:
  pcode():code{0},value{0}{}
  virtual ~pcode(){}
  virtual void exec(interp& interpreter) const {throw domain_error("not an executable pcode");};
  int getCode() const {return code;}
  int getIntValue() const {return value;}
  virtual obj* getObjValue() const {return nullptr;}
  virtual string print() const {return pcodetxt[code];}
};

class ipcode: public pcode {
protected:
  //int value;
public:
  explicit ipcode(int i){value=i;}
  virtual ~ipcode(){}
  //virtual int getIntValue() const override {return value;}
  virtual string print() const override {return string(pcodetxt[code])+" "+to_string(value);}
};

class interningpcode: public pcode {
protected:
  //int value;
public:
  explicit interningpcode(const string& s){value=theStringIntern.add(s);}
  virtual ~interningpcode(){}
  //virtual int getIntValue() const override {return value;}
  virtual string print() const override {return string(pcodetxt[code])+" "+theStringIntern.get(value);}
};

class spcode: public pcode {
protected:
  string value;
public:
  explicit spcode(const string& s):value{s}{}
  virtual ~spcode(){}
  virtual string print() const override {return string(pcodetxt[code])+" "+value;}
};

class pcodePlus: public pcode {
public:
  pcodePlus(){code=P_PLUS;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeMinus: public pcode {
public:
  pcodeMinus(){code=P_MINUS;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeUMinus: public pcode {
public:
  pcodeUMinus(){code=P_UMINUS;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeMult: public pcode {
public:
  pcodeMult(){code=P_MULT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeFDiv: public pcode {
public:
  pcodeFDiv(){code=P_FDIV;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeMod: public pcode {
public:
  pcodeMod(){code=P_MOD;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeIDiv: public pcode {
public:
  pcodeIDiv(){code=P_IDIV;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeEq: public pcode {
public:
  pcodeEq(){code=P_EQ;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLt: public pcode {
public:
  pcodeLt(){code=P_LT;}
  virtual void exec(interp& interpreter) const override;
};

// confronto concatenato a b c (LT_LT, LE_LT, LT_LE, LE_LE): primoMinore/secondoMinore dicono se
// ciascuno dei due confronti e' < (altrimenti <=)
class pcodeCatena: public pcode {
  bool primoMinore,secondoMinore;
public:
  pcodeCatena(int c,bool primo,bool secondo):primoMinore{primo},secondoMinore{secondo}{code=c;}
  virtual void exec(interp& interpreter) const override;
};

// ASSERT n: n=1 solo la condizione, n=2 condizione e messaggio
// assert, pre, post, assume: condizione [e messaggio] sullo stack, cambiano solo i messaggi
class pcodeAssert: public ipcode {
public:
  explicit pcodeAssert(int v,int c=P_ASSERT):ipcode(v){code=c;}
  virtual void exec(interp& interpreter) const override;
};

// --- eccezioni (change eccezioni): vedi pcodeTry::exec
// TRY "Lc Lf": spinge un gestore con le posizioni delle etichette Lc (i catch) e Lf (il finally)
class pcodeTry: public pcode {
  int lc,lf;
public:
  explicit pcodeTry(const string& s){code=P_TRY;lc=atoi(s.c_str());size_t b=s.find(' ');lf=b==string::npos?-1:atoi(s.c_str()+b+1);value=lc;}
  virtual string print() const override {return string(pcodetxt[code])+" "+to_string(lc)+" "+to_string(lf);}
  virtual void exec(interp& interpreter) const override;
};

// ENDTRY Lf / ENDCATCH Lf: uscita normale dal corpo o da un catch verso il finally
class pcodeEndTry: public ipcode {
public:
  explicit pcodeEndTry(int v,int c):ipcode(v){code=c;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeFinally: public pcode {
public:
  pcodeFinally(){code=P_FINALLY;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeEndFinally: public pcode {
public:
  pcodeEndFinally(){code=P_ENDFINALLY;}
  virtual void exec(interp& interpreter) const override;
};

// RAISE n: 0 rilancia l'eccezione del catch in corso, 1 valore, 2 valore e messaggio
class pcodeRaise: public ipcode {
public:
  explicit pcodeRaise(int v):ipcode(v){code=P_RAISE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLoadResult: public pcode {
public:
  pcodeLoadResult(){code=P_LOAD_RESULT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLe: public pcode {
public:
  pcodeLe(){code=P_LE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeGe: public pcode {
public:
  pcodeGe(){code=P_GE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeGt: public pcode {
public:
  pcodeGt(){code=P_GT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeNe: public pcode {
public:
  pcodeNe(){code=P_NE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodePop: public pcode {
public:
  pcodePop(){code=P_POP;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeNil: public pcode {
public:
  pcodeNil(){code=P_NIL;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeTrue: public pcode {
public:
  pcodeTrue(){code=P_TRUE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeFalse: public pcode {
public:
  pcodeFalse(){code=P_FALSE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeIntConst: public ipcode {
  lockgc_ptr<obj> theValue;	
public:
  explicit pcodeIntConst(int64_t v);
  virtual ~pcodeIntConst() override {theValue=nullptr;}
  virtual void exec(interp& interpreter) const override;
  virtual obj* getObjValue() const override {return theValue;}
};

class pcodeStrConst: public spcode {
  lockgc_ptr<obj> theValue;	
public:
  explicit pcodeStrConst(const string& v);
  virtual ~pcodeStrConst() override {theValue=nullptr;}
  virtual void exec(interp& interpreter) const override;
  virtual obj* getObjValue() const override {return theValue;}
};

class pcodeFloatConst: public spcode {
  lockgc_ptr<obj> theValue;	
public:
  explicit pcodeFloatConst(const string& v);
  virtual ~pcodeFloatConst() override {theValue=nullptr;}
  virtual void exec(interp& interpreter) const override;
  virtual obj* getObjValue() const override {return theValue;}
};

class pcodeTimeConst: public spcode {
  lockgc_ptr<obj> theValue;
public:
  explicit pcodeTimeConst(const string& v);
  virtual ~pcodeTimeConst() override {theValue=nullptr;}
  virtual void exec(interp& interpreter) const override;
  virtual obj* getObjValue() const override {return theValue;}
};

class pcodeDateTimeConst: public spcode {
  lockgc_ptr<obj> theValue;
public:
  explicit pcodeDateTimeConst(const string& v);
  virtual ~pcodeDateTimeConst() override {theValue=nullptr;}
  virtual void exec(interp& interpreter) const override;
  virtual obj* getObjValue() const override {return theValue;}
};

class pcodeDateConst: public spcode {
  lockgc_ptr<obj> theValue;
public:
  explicit pcodeDateConst(const string& v);
  virtual ~pcodeDateConst() override {theValue=nullptr;}
  virtual void exec(interp& interpreter) const override;
  virtual obj* getObjValue() const override {return theValue;}
};

class pcodeImportId: public spcode {
public:
  explicit pcodeImportId(const string& v):spcode(v){code=P_IMPORTID;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeImportIdx: public spcode {
public:
  explicit pcodeImportIdx(const string& v):spcode(v){code=P_IMPORTIDX;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeImport: public ipcode {
public:
  explicit pcodeImport(int v):ipcode(v){code=P_IMPORT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeFrom: public ipcode {
public:
  explicit pcodeFrom(int v):ipcode(v){code=P_FROM;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeArray: public ipcode {
public:
  explicit pcodeArray(int v):ipcode(v){code=P_ARRAY;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeTuple: public ipcode {
public:
  explicit pcodeTuple(int v):ipcode(v){code=P_TUPLE;}
  virtual void exec(interp& interpreter) const override;
};
	
class pcodeDict: public ipcode {
public:
  explicit pcodeDict(int v):ipcode(v){code=P_DICT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeVar: public interningpcode {
public:
  explicit pcodeVar(const string& v):interningpcode(v){code=P_VAR;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeVarStore: public interningpcode {
public:
  explicit pcodeVarStore(const string& v):interningpcode(v){code=P_VAR;}
  virtual void exec(interp& interpreter) const override;
};

// le var di un blocco (change scope-di-blocco): il nome e' quello nascosto "x.<n>", dichiarato solo da
// questa istruzione, quindi se c'e' gia' (giro successivo di un ciclo) prende tipo e valore nuovi
class pcodeBlockVar: public interningpcode {
public:
  explicit pcodeBlockVar(const string& v):interningpcode(v){code=P_BLOCK_VAR;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeBlockVarStore: public interningpcode {
public:
  explicit pcodeBlockVarStore(const string& v):interningpcode(v){code=P_BLOCK_VAR_STORE;}
  virtual void exec(interp& interpreter) const override;
};

// var default (change var-default): EMPTY mette il valore vuoto sopra il tipo in cima; DEFAULT segna un
// attributo della classe in costruzione; EMPTY_OF (in campi.init) da' il valore vuoto dell'attributo
class pcodeEmpty: public interningpcode {
public:
  explicit pcodeEmpty(const string& v):interningpcode(v){code=P_EMPTY;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeDefault: public interningpcode {
public:
  explicit pcodeDefault(const string& v):interningpcode(v){code=P_DEFAULT;}
  virtual void exec(interp& interpreter) const override;
};

// change redef-e-liskov
class pcodeRedef: public spcode {
  vector<int> nomi;
public:
  explicit pcodeRedef(const string& s);
  virtual void exec(interp& interpreter) const override;
};

// change eventi. EVENT: come PROC, la proc che fa girare gli osservatori. EMITEVENT "- <evento>" mette sullo stack gli
// osservatori collegati adesso; EMITEVENT <l> chiama il prossimo, o salta a l. OBSERVER "<proc> <variabile> <evento>"
class pcodeEvent: public interningpcode {
public:
  explicit pcodeEvent(const string& v):interningpcode(v){code=P_EVENT;}
  virtual void exec(interp& interpreter) const override;
};
class pcodeEmitEvent: public spcode {
  int label=-1,evento=0;
public:
  explicit pcodeEmitEvent(const string& s);
  virtual void exec(interp& interpreter) const override;
};
class pcodeObserver: public spcode {
  int proc=0,var=0,evento=0;
public:
  explicit pcodeObserver(const string& s);
  virtual void exec(interp& interpreter) const override;
};

// change delega
class pcodeDelegate: public spcode {
  vector<int> nomi;
public:
  explicit pcodeDelegate(const string& s);
  virtual void exec(interp& interpreter) const override;
};

class pcodeLiskov: public spcode {
  int value;
  string motivo;
public:
  explicit pcodeLiskov(const string& s);
  virtual void exec(interp& interpreter) const override;
};

class pcodePromised: public spcode {
  vector<int> nomi;
  string motivo;
public:
  explicit pcodePromised(const string& s);
  virtual void exec(interp& interpreter) const override;
};

class pcodeEmptyOf: public interningpcode {
public:
  explicit pcodeEmptyOf(const string& v):interningpcode(v){code=P_EMPTY_OF;}
  virtual void exec(interp& interpreter) const override;
};

// const (change variabili-const): segna come costante il nome appena dichiarato da VAR_STORE/
// BLOCK_VAR_STORE nel contesto corrente; nessun effetto sulla pila
class pcodeConst: public interningpcode {
public:
  // profondo (change const-profondo, p-code 0.0.3): congela il valore; false per un .pcd 0.0.2,
  // dove const era superficiale (lo traduce loadPcd: run() non vede versioni)
  bool profondo=true;
  explicit pcodeConst(const string& v):interningpcode(v){code=P_CONST;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLoad: public interningpcode {
public:
  explicit pcodeLoad(const string& v):interningpcode(v){code=P_LOAD;}
  virtual void exec(interp& interpreter) const override;
};

// accesso posizionale a un nome locale del frame: l'operando e' "<nome> <pos>".
// Il nome internato sta in value, la posizione in pos. A runtime si usa la posizione
// solo se li' c'e' proprio quel nome, altrimenti si cerca per nome come LOAD/STORE:
// una posizione sbagliata rallenta, non sbaglia.
class localpcode: public pcode {
protected:
  int pos;
public:
  explicit localpcode(const string& s){
	size_t sp=s.find_last_of(' ');
	value=theStringIntern.add(sp==string::npos?s:s.substr(0,sp));
	pos=sp==string::npos?-1:atoi(s.c_str()+sp+1);    // senza posizione: sempre per nome
  }
  int getPos() const {return pos;}
  virtual string print() const override {return string(pcodetxt[code])+" "+theStringIntern.get(value)+" "+to_string(pos);}
};

// nome del modulo letto/assegnato dal corpo di una func/proc: lo slot del modulo si usa solo se
// equivale all'accesso per nome (contextObj::moduloPerPosizione); idVerificato ricorda l'ultimo
// layout di frame verificato senza il nome
// CATCH "e Ln": il nome della variabile in value, l'etichetta del catch seguente in pos.
// Il compilatore emette il nome nascosto della variabile del blocco ("e.<n>", con il punto: change
// scope-di-blocco), e allora nascosto e' 0; nel p-code vecchio il nome e' e, e nascosto e' il nome
// "catch.e", dichiarato accanto a e: lo slot e' di un catch
class pcodeCatch: public localpcode {
public:
  int nascosto;
  explicit pcodeCatch(const string& v):localpcode(v){
	code=P_CATCH;
	string n=theStringIntern.get(value);
	nascosto=n.find('.')!=string::npos?0:theStringIntern.add("catch."+n);
  }
  virtual void exec(interp& interpreter) const override;
};

class pcodeLoadModule: public localpcode {
  mutable long idVerificato=0;
public:
  explicit pcodeLoadModule(const string& v):localpcode(v){code=P_LOAD_MODULE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeStoreModule: public localpcode {
  mutable long idVerificato=0;
public:
  explicit pcodeStoreModule(const string& v):localpcode(v){code=P_STORE_MODULE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLoadLocal: public localpcode {
public:
  explicit pcodeLoadLocal(const string& v):localpcode(v){code=P_LOAD_LOCAL;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeStoreLocal: public localpcode {
public:
  explicit pcodeStoreLocal(const string& v):localpcode(v){code=P_STORE_LOCAL;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLoadX: public interningpcode {
  mutable int cachePos=-1;                               // cache in linea: posizione del nome l'ultima volta (exec e' const)
public:
  explicit pcodeLoadX(const string& v):interningpcode(v){code=P_LOADX;}
  virtual void exec(interp& interpreter) const override;
};

// v.Print (change metodo-print): se v non dichiara Print, il metodo comune value.Print. Lo crea makePCode per
// LOADX Print, cosi' gli altri LOADX non lo sanno
// LOADX Write in un .pcd fino alla 0.0.3 (change write-a-capo): Write di File e Socket non andava a capo e aveva un
// parametro solo. Lo costruisce loadPcd: il codice compilato oggi non ne sa niente
class pcodeLoadXWrite003: public pcodeLoadX {
public:
  explicit pcodeLoadXWrite003(const string& v):pcodeLoadX(v){}
  virtual void exec(interp& interpreter) const override;
};
// t.Result() su un thread finito senza errori: il valore subito, saltando la CALL 0 che segue
class pcodeLoadXResult: public pcodeLoadX {
public:
  explicit pcodeLoadXResult(const string& v):pcodeLoadX(v){}
  virtual void exec(interp& interpreter) const override;
};
class pcodeLoadXPrint: public pcodeLoadX {
public:
  explicit pcodeLoadXPrint(const string& v):pcodeLoadX(v){}
  virtual void exec(interp& interpreter) const override;
};

class pcodeSlice: public pcode {
public:
  explicit pcodeSlice(){code=P_SLICE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeStoreSlice: public pcode {
public:
  explicit pcodeStoreSlice(){code=P_STORESLICE;}
  virtual void exec(interp& interpreter) const override;
};

// MULTISLICE n / MULTISTORESLICE n (change indici-multipli): r[i1..in] e r[i1..in] := v
class pcodeMultiSlice: public ipcode {
public:
  explicit pcodeMultiSlice(int v):ipcode(v){code=P_MULTISLICE;}
  virtual void exec(interp& interpreter) const override;
};
class pcodeMultiStoreSlice: public ipcode {
public:
  explicit pcodeMultiStoreSlice(int v):ipcode(v){code=P_MULTISTORESLICE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeStore: public interningpcode {
public:
  explicit pcodeStore(const string& v):interningpcode(v){code=P_STORE;}
  virtual void exec(interp& interpreter) const override;
};

// STORE_INIT x: in campi.init, l'inizializzatore di un attributo const (change costanti-attributo).
// Come STORE ma solo sull'istanza del metodo e senza il controllo della costante: e' la sola scrittura
class pcodeStoreInit: public interningpcode {
public:
  bool profondo=true;                                    // come pcodeConst::profondo
  explicit pcodeStoreInit(const string& v):interningpcode(v){code=P_STORE_INIT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeStoreX: public interningpcode {
  mutable int cachePos=-1;                               // cache in linea: posizione del nome l'ultima volta (exec e' const)
public:
  explicit pcodeStoreX(const string& v):interningpcode(v){code=P_STOREX;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeGoto: public ipcode {
public:
  explicit pcodeGoto(int v):ipcode(v){code=P_GOTO;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLabel: public ipcode {
public:
  explicit pcodeLabel(int v):ipcode(v){code=P_LABEL;}
  virtual void exec(interp& interpreter) const override {}; // il pcode Label in esecuzione è una NOP
};

// operando di CALL (change formato-call): "<n>" elementi sulla pila dopo il chiamato e, se
// servono, uno spazio e le lettere dei flag, in qualunque ordine e al piu' una volta ciascuna:
// N = parametri per nome o referenze, S = ribaltamento x!, V = chiamata verificata (prevista dal
// formato, per ora eseguita come la stessa CALL senza V), P = chiamata in un contesto puro (change
// funzioni-pure: il chiamato deve essere puro). Si legge una volta, al caricamento
const unsigned CALL_NOMI=1, CALL_RIBALTA=2, CALL_VERIFICATA=4, CALL_PURA=8, CALL_MASSIMO=16, CALL_CODA=32;   // le ultime due solo per START (change start-max, start-pool)
inline bool leggiOperandoCall(const char* s,int& n,unsigned& flag){
  n=0;flag=0;
  if (*s<'0' || *s>'9') return false;
  long long v=0;
  while (*s>='0' && *s<='9') {v=v*10+(*s++-'0');if (v>INT_MAX) return false;}
  n=(int)v;
  if (*s=='\0') return true;
  if (*s++!=' ' || *s=='\0') return false;
  for (;*s;s++) {
    unsigned f=*s=='N'?CALL_NOMI:*s=='S'?CALL_RIBALTA:*s=='V'?CALL_VERIFICATA:*s=='P'?CALL_PURA:*s=='M'?CALL_MASSIMO:*s=='C'?CALL_CODA:0;
    if (!f || (flag&f)) return false;
    flag|=f;
  }
  return true;
}
// l'operando come si scrive nel file, per la traccia e gli errori
inline string operandoCall(int n,unsigned flag){
  string r=to_string(n);
  if (flag) {
    r+=' ';
    if (flag&CALL_NOMI) r+='N';
    if (flag&CALL_RIBALTA) r+='S';
    if (flag&CALL_VERIFICATA) r+='V';
    if (flag&CALL_PURA) r+='P';
    if (flag&CALL_MASSIMO) r+='M';
    if (flag&CALL_CODA) r+='C';
  }
  return r;
}

// value e' il numero di elementi sulla pila dopo il chiamato; flag serve solo alla stampa
class pcodeCall: public ipcode {
  unsigned flag;
public:
  explicit pcodeCall(int v,unsigned f=0):ipcode(v),flag{f}{code=P_CALL;}
  virtual string print() const override {return string(pcodetxt[P_CALL])+" "+operandoCall(value,flag);}
  virtual void exec(interp& interpreter) const override;
};

// parametri per nome (flag N): sullo stack, dopo il chiamato, n elementi tra valori e marcatori
// del nome (NAMEDPARM)
// codice interno, mai emesso dal compilatore e fuori da pcodejump[]: la CALL con parametri per
// nome si riconosce al caricamento, cosi' pcodeCall e il percorso veloce non hanno controlli in piu'
#define P_CALL_NAMED 250

// NAMEDPARM nome: mette sullo stack il marcatore del nome, creato una volta al caricamento
class pcodeNamedParm: public interningpcode {
  lockgc_ptr<obj> theValue;
public:
  explicit pcodeNamedParm(const string& v);
  virtual ~pcodeNamedParm() override {theValue=nullptr;}
  virtual void exec(interp& interpreter) const override;
};

// CALL con parametri per nome: n (e value) gli elementi sullo stack dopo il chiamato, flag per la
// stampa come CALL
class pcodeCallNamed: public ipcode {
  int n;
  unsigned flag;
public:
  explicit pcodeCallNamed(int v,unsigned f):ipcode(v),n{v},flag{f}{code=P_CALL_NAMED;}
  virtual string print() const override {return string(pcodetxt[P_CALL])+" "+operandoCall(n,flag);}
  virtual void exec(interp& interpreter) const override;
};

// ribaltamento (change ribaltamento): CALL con il flag S ha fra gli argomenti
// almeno un marcatore di RIBALTA, espanso prima della chiamata. Codice interno come P_CALL_NAMED:
// le chiamate senza x! non cambiano classe
#define P_CALL_RIBALTA 251
class pcodeCallRibalta: public ipcode {
  int n;
  unsigned flag;
public:
  explicit pcodeCallRibalta(int v,unsigned f):ipcode(v),n{v},flag{f}{code=P_CALL_RIBALTA;}
  virtual string print() const override {return string(pcodetxt[P_CALL])+" "+operandoCall(n,flag);}
  virtual void exec(interp& interpreter) const override;
};

// chiamata in un contesto puro (change funzioni-pure, flag P): controlla che il chiamato sia puro,
// poi esegue la CALL che si avrebbe senza P (normale, per nome o con ribaltamento). Codice interno
// come P_CALL_NAMED: con P_CALL il percorso veloce di run() salterebbe il controllo
#define P_CALL_PURA 252
class pcodeCallPura: public ipcode {
  int n;
  unsigned flag;
  const pcode* interna;
public:
  explicit pcodeCallPura(int v,unsigned f,const pcode* i):ipcode(v),n{v},flag{f},interna{i}{code=P_CALL_PURA;}
  virtual ~pcodeCallPura() override {delete interna;}
  virtual string print() const override {return string(pcodetxt[P_CALL])+" "+operandoCall(n,flag);}
  virtual void exec(interp& interpreter) const override;
};

// PURE: primo pcode del corpo di una funzione pura; lo legge makeProcOrFunc, a runtime non fa nulla
class pcodePure: public pcode {
public:
  pcodePure(){code=P_PURE;}
  virtual void exec(interp&) const override {}
};

// module local (change moduli-locali): solo un segno, lo legge loadPcd
class pcodeModuleLocal: public pcode {
public:
  pcodeModuleLocal(){code=P_MODULE_LOCAL;}
  virtual void exec(interp&) const override {}
};

// reads e modifies (change reads-modifies): le controlla verify, qui non fanno niente
class pcodeEffects: public pcode {
public:
  pcodeEffects(){code=P_EFFECTS;}
  virtual void exec(interp&) const override {}
};

// generatori (change generatori)
// change thread-a-turno: turni.cpp
class pcodeStart: public ipcode {
  unsigned flag;
public:
  explicit pcodeStart(int v,unsigned f):ipcode(v),flag{f}{code=P_START;}
  virtual string print() const override {return string(pcodetxt[P_START])+" "+operandoCall(value,flag);}
  virtual void exec(interp& interpreter) const override;
};
class pcodeOwn: public pcode {                             // "<fine> <1|0> a b"
  string op;
  int fine=0;
  bool conWhen=false;
  vector<int> nomi;
public:
  explicit pcodeOwn(const string& s);
  void prendi(interp& in) const;                           // solo la prima parte: i corpi tradotti (passoOwn)
  virtual string print() const override {return string(pcodetxt[P_OWN])+" "+op;}
  virtual void exec(interp& interpreter) const override;
};
class pcodeFineOwn: public pcode {                         // OWN_WHEN, ENDOWN: fermano il ciclo annidato di OWN
public:
  explicit pcodeFineOwn(int c){code=c;}
  virtual void exec(interp& interpreter) const override;
};
class pcodeShared: public pcode {
  string op;
  vector<int> nomi;
public:
  explicit pcodeShared(const string& s);
  virtual string print() const override {return string(pcodetxt[P_SHARED])+" "+op;}
  virtual void exec(interp& interpreter) const override;
};
class pcodeThreadType: public ipcode {
public:
  explicit pcodeThreadType(int v):ipcode(v){code=P_THREAD_TYPE;}
  virtual void exec(interp& interpreter) const override;
};
class pcodeGeneratorType: public pcode {
public:
  pcodeGeneratorType(){code=P_GENERATOR_TYPE;}
  virtual void exec(interp&) const override;
};
class pcodeGenerator: public pcode {
public:
  pcodeGenerator(){code=P_GENERATOR;}
  virtual void exec(interp&) const override;
};
class pcodeYield: public pcode {
public:
  pcodeYield(){code=P_YIELD;}
  virtual void exec(interp&) const override;
};

// =? "frase" (change elaborazione): una domanda sul codice, senza effetto
class pcodeQuestion: public pcode {
public:
  pcodeQuestion(){code=P_QUESTION;}
  virtual void exec(interp&) const override {}
};

// POSTS (change contratti-ereditati): solo un segno, dove cominciano i post di un metodo
class pcodePosts: public pcode {
public:
  pcodePosts(){code=P_POSTS;}
  virtual void exec(interp&) const override {}
};

// NATIVE_ARGS n (change librerie-native): in testa al corpo di una func/proc native, controlla sempre i
// tipi dei suoi n parametri, come fa un built-in: il C++ si fida
class pcodeNativeArgs: public ipcode {
public:
  explicit pcodeNativeArgs(int v):ipcode(v){code=P_NATIVE_ARGS;}
  virtual void exec(interp& interpreter) const override;
};
// NATIVE "<L|-> f <firma>": chiama f nella libreria e salta a L; senza libreria prosegue con il corpo
// cpl2, che c'e' se c'e' L. funzione la imposta collegaNative() prima di eseguire il modulo
class pcodeNative: public spcode {
public:
  int label=-1;                       // -1: nessun corpo di riserva
  string nome,firma;
  string tipi;                        // un carattere per parametro: i f b s, a (array), d (dict)
  bool contenitori=false;             // un array o un dict nella firma (change contenitori-cpp)
  char ris=0;                         // il risultato, 0 per una proc
  bool risNil=true;                   // il risultato puo' essere nil
  string impronta;                    // " #..." di una func native auto, "" altrimenti (change traduzione-cpp)
  const cpl2_function* funzione=nullptr;
  const cpl2_library* aMano=nullptr;  // la libreria di un corpo scritto a mano: un thread alla volta (change thread-insieme)
  bool misto=false;                   // change oggetti-cpp: " #m...", il corpo usa anche gli oggetti dell'interprete
  bool generatore=false;              // change generatori-in-cpp: il corpo di un generatore, gira a ogni ripresa
  bool avvia=false;                   // arriva a uno start max: con un own aperto gira il corpo cpl2 (change start-max-veloce)
  vector<int> pcs;                    // solo misto: il pc di ogni istruzione del corpo, LINE escluse
  void numeraCorpo(class pcodeProgram& prg);
  explicit pcodeNative(const string& s);
  virtual void exec(interp& interpreter) const override;
private:
  void esegui(interp& interpreter,struct contenitoriNativi* cont) const;
  void eseguiMisto(interp& interpreter) const;
  void argomenti(contextObj* c,int n,struct cpl2_value* a,struct contenitoriNativi* cont) const;
  void risultato(contextObj* c,const struct esitoNativo& e,struct contenitoriNativi* cont) const;
};

// PURE_READ x: in una funzione pura, prima della lettura di x, che il compilatore non sa decidere
// (un nome preso con from e' una copia: costante solo se lo era nel modulo d'origine; un nome non
// ancora dichiarato). Nel modulo del codice x non deve essere una variabile; un nome che il modulo
// non ha (un built-in) passa, la lettura che segue fa il resto
class pcodePureRead: public interningpcode {
public:
  explicit pcodePureRead(const string& v):interningpcode(v){code=P_PURE_READ;}
  virtual void exec(interp& interpreter) const override;
};

// ABSTRACT: chiude una func/proc astratta al posto di ENDFUNC/ENDPROC (makeProcOrFunc lo salta come
// loro); eseguito, cioe' quando la funzione viene chiamata, e' l'errore "abstract function called"
class pcodeAbstract: public pcode {
public:
  pcodeAbstract(){code=P_ABSTRACT;}
  virtual void exec(interp& interpreter) const override;
};

// change leggi-e-test. TEST "<tipo> Lfine": senza --laws (o fuori dal programma principale) salta a
// Lfine; con --laws valuta i pezzi fino a ogni TEST_SEP ed esegue le leggi o l'esempio
class pcodeTest: public pcode {
  char tipo;
  int lf;
public:
  explicit pcodeTest(const string& s){code=P_TEST;tipo=s.empty()?'?':s[0];size_t b=s.find(' ');lf=b==string::npos?-1:atoi(s.c_str()+b+1);value=lf;}
  virtual string print() const override {return string(pcodetxt[code])+" "+tipo+" "+to_string(lf);}
  virtual void exec(interp& interpreter) const override;
};
// TEST_SEP: fine di un pezzo, ferma il ciclo annidato di TEST (il valore resta in cima)
class pcodeTestSep: public pcode {
public:
  pcodeTestSep(){code=P_TEST_SEP;}
  virtual void exec(interp& interpreter) const override;
};
// IMPLEMENTS_FUNC "n nome": dopo ENDFUNC/ENDPROC, le n astratte che la func/proc nome implementa
class pcodeImplementsFunc: public pcode {
public:
  int n,nome;
  explicit pcodeImplementsFunc(const string& s);
  virtual string print() const override;
  virtual void exec(interp& interpreter) const override;
};

// RIBALTA: il valore in cima diventa il marcatore che la CALL espande
class pcodeRibalta: public pcode {
public:
  pcodeRibalta(){code=P_RIBALTA;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeParm: public interningpcode {
public:
  explicit pcodeParm(const string& v):interningpcode(v){code=P_PARM;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeParmVA: public interningpcode {
public:
  explicit pcodeParmVA(const string& v):interningpcode(v){code=P_PARM_VA;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeParmVD: public interningpcode {
public:
  explicit pcodeParmVD(const string& v):interningpcode(v){code=P_PARM_VD;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeParmDefault: public interningpcode {
public:
  explicit pcodeParmDefault(const string& v):interningpcode(v){code=P_PARM_DEFAULT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeParmRef: public interningpcode {
public:
  explicit pcodeParmRef(const string& v):interningpcode(v){code=P_PARM_REF;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeParmRefDefault: public pcodeParmDefault {
public:
  explicit pcodeParmRefDefault(const string& v):pcodeParmDefault(v){code=P_PARM_REF_DEFAULT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLoadRef: public interningpcode {
public:
  explicit pcodeLoadRef(const string& v):interningpcode(v){code=P_LOADREF;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLoadRefLocal: public localpcode {
public:
  explicit pcodeLoadRefLocal(const string& v):localpcode(v){code=P_LOAD_REF_LOCAL;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeStoreRefLocal: public localpcode {
public:
  explicit pcodeStoreRefLocal(const string& v):localpcode(v){code=P_STORE_REF_LOCAL;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeIfFalse: public ipcode {
public:
  explicit pcodeIfFalse(int v):ipcode(v){code=P_IF_FALSE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeCase: public ipcode {
public:
  explicit pcodeCase(int v):ipcode(v){code=P_CASE;}
  virtual void exec(interp& interpreter) const override;
};

// case di switch type: toglie il tipo, salta se il selettore (che resta) gli appartiene
class pcodeCaseType: public ipcode {
public:
  explicit pcodeCaseType(int v):ipcode(v){code=P_CASE_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

// state o.S (change istruzione-state): "<S> <testo di o>"; "- <riga>" toglie il selettore di uno switch state finito senza else
class pcodeState: public pcode {
  int stato;
  bool conMessaggio;                          // "<S>: <testo>": il messaggio sta sopra l'oggetto (change messaggio-di-state)
  string testo,op;
public:
  explicit pcodeState(const string& s);
  virtual string print() const override {return string(pcodetxt[code])+" "+op;}
  virtual void exec(interp& interpreter) const override;
};
class pcodeCaseState: public ipcode {
  int stato;
  string op;
public:
  explicit pcodeCaseState(const string& s);
  virtual string print() const override {return string(pcodetxt[code])+" "+op;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeForTo: public interningpcode {
public:
  explicit pcodeForTo(const string& v):interningpcode(v){code=P_FOR_TO;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeForDownto: public interningpcode {
public:
  explicit pcodeForDownto(const string& v):interningpcode(v){code=P_FOR_DOWNTO;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeForTest: public ipcode {
public:
  explicit pcodeForTest(int v):ipcode(v){code=P_FOR_TEST;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeForNext: public interningpcode {
public:
  explicit pcodeForNext(const string& v):interningpcode(v){code=P_FOR_NEXT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeForeachInit: public ipcode {
public:
  explicit pcodeForeachInit(int v):ipcode(v){code=P_FOREACH_INIT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeForeachVar: public interningpcode {
public:
  explicit pcodeForeachVar(const string& v):interningpcode(v){code=P_FOREACH_VAR;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeForeachKey: public interningpcode {
public:
  explicit pcodeForeachKey(const string& v):interningpcode(v){code=P_FOREACH_KEY;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeForeachNext: public ipcode {
public:
  explicit pcodeForeachNext(int v):ipcode(v){code=P_FOREACH_NEXT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeComprAppend: public ipcode {
public:
  explicit pcodeComprAppend(int v):ipcode(v){code=P_COMPR_APPEND;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeIfAnd: public ipcode {
public:
  explicit pcodeIfAnd(int v):ipcode(v){code=P_IF_AND;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeIfOr: public ipcode {
public:
  explicit pcodeIfOr(int v):ipcode(v){code=P_IF_OR;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeNot: public pcode {
public:
  pcodeNot(){code=P_NOT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodePrint: public ipcode {
public:
  explicit pcodePrint(int v):ipcode(v){code=P_PRINT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodePrintCont: public ipcode {
public:
  explicit pcodePrintCont(int v):ipcode(v){code=P_PRINT_CONT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodePCodeEnd: public ipcode {
public:
  explicit pcodePCodeEnd(int v):ipcode(v){code=P_PCODEEND;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeNotImpl: public spcode {
public:
  explicit pcodeNotImpl(int c,const string& v):spcode(v){code=c;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeAnyType: public pcode {
public:
  explicit pcodeAnyType(){code=P_ANY_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeNotType: public pcode {
public:
  explicit pcodeNotType(){code=P_NOT_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

// tipo con with: consuma il tipo base, cattura l'intervallo del predicato fino a ENDWITH e lo
// salta; ENDWITH chiude il predicato e ne ferma la valutazione.
class pcodeWithType: public pcode {
public:
  explicit pcodeWithType(){code=P_WITH_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

// begin ["etichetta"] ... end: i due segni del blocco non fanno niente a runtime
class pcodeBegin: public spcode {
public:
  explicit pcodeBegin(const string& s):spcode(s){code=P_BEGIN;}
  virtual void exec(interp&) const override {}
};
class pcodeEndBegin: public pcode {
public:
  explicit pcodeEndBegin(){code=P_ENDBEGIN;}
  virtual void exec(interp&) const override {}
};

class pcodeEndWith: public pcode {
public:
  explicit pcodeEndWith(){code=P_ENDWITH;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeIs: public pcode {
public:
  explicit pcodeIs(){code=P_IS;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeIntType: public pcode {
public:
  explicit pcodeIntType(){code=P_INT_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeBoolType: public pcode {
public:
  explicit pcodeBoolType(){code=P_BOOL_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeFloatType: public pcode {
public:
  explicit pcodeFloatType(){code=P_FLOAT_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeDateTimeType: public pcode {
public:
  explicit pcodeDateTimeType(){code=P_DATETIME_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeTimeType: public pcode {
public:
  explicit pcodeTimeType(){code=P_TIME_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeDateType: public pcode {
public:
  explicit pcodeDateType(){code=P_DATE_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeStrType: public pcode {
public:
  explicit pcodeStrType(){code=P_STR_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeArrayType: public pcode {
public:
  explicit pcodeArrayType(){code=P_ARRAY_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeDictType: public pcode {
public:
  explicit pcodeDictType(){code=P_DICT_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeTupleType: public ipcode {
public:
  explicit pcodeTupleType(int v):ipcode(v){code=P_TUPLE_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeOrType: public ipcode {
public:
  explicit pcodeOrType(int v):ipcode(v){code=P_OR_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeProcType: public ipcode {
public:
  explicit pcodeProcType(int v):ipcode(v){code=P_PROC_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeFuncType: public ipcode {
public:
  explicit pcodeFuncType(int v):ipcode(v){code=P_FUNC_TYPE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeParmName: public interningpcode {
public:
  explicit pcodeParmName(const string& v):interningpcode(v){code=P_PARMNAME;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeLine: public ipcode {
public:
  explicit pcodeLine(int v):ipcode(v){code=P_LINE;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeToDo: public spcode {
public:
  explicit pcodeToDo(const string& v):spcode(v){code=P_TODO;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeProc: public interningpcode {
public:
  explicit pcodeProc(const string& v):interningpcode(v){code=P_PROC;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeFunc: public interningpcode {
public:
  explicit pcodeFunc(const string& v):interningpcode(v){code=P_FUNC;}
  virtual void exec(interp& interpreter) const override;
};


class pcodeClass: public interningpcode {
public:
  explicit pcodeClass(const string& v):interningpcode(v){code=P_CLASS;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeInherit: public ipcode {
public:
  explicit pcodeInherit(int v):ipcode(v){code=P_INHERIT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeImplements: public ipcode {
public:
  explicit pcodeImplements(int v):ipcode(v){code=P_IMPLEMENTS;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeEndParm: public pcode {
public:
  pcodeEndParm(){code=P_ENDPARM;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeEndParmDefault: public pcode {
public:
  pcodeEndParmDefault(){code=P_ENDPARM_DEFAULT;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeEndProc: public pcode {
public:
  pcodeEndProc(){code=P_ENDPROC;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeEndFunc: public pcode {
public:
  pcodeEndFunc(){code=P_ENDFUNC;}
  virtual void exec(interp& interpreter) const override;
};

// nomi di modulo usati dai metodi della classe in costruzione (purelexical.cpl 17): li blocca
// nella classe; operando "<nome> <nome> ...", internati una volta al caricamento
class pcodeClassUse: public pcode {
  vector<int> nomi;
public:
  explicit pcodeClassUse(const string& s){
	code=P_CLASSUSE;
	size_t i=0;
	while (i<s.size()) {
	  size_t j=s.find(' ',i);
	  if (j==string::npos) j=s.size();
	  if (j>i) nomi.push_back(theStringIntern.add(s.substr(i,j-i)));
	  i=j+1;
	}
  }
  virtual string print() const override {string r=pcodetxt[code];for(int n:nomi) r+=" "+theStringIntern.get(n);return r;}
  virtual void exec(interp& interpreter) const override;
};

// local (change nomi-locali): i nomi appena dichiarati nel modulo o nella classe in costruzione si
// raggiungono solo come nome nudo; operando "<nome> <nome> ...", internati al caricamento. Senza
// operando (p-code vecchio) resta pcode not implemented
class pcodeLocal: public pcode {
  vector<int> nomi;
public:
  explicit pcodeLocal(const string& s){
	code=P_LOCAL;
	size_t i=0;
	while (i<s.size()) {
	  size_t j=s.find(' ',i);
	  if (j==string::npos) j=s.size();
	  if (j>i) nomi.push_back(theStringIntern.add(s.substr(i,j-i)));
	  i=j+1;
	}
  }
  virtual string print() const override {string r=pcodetxt[code];for(int n:nomi) r+=" "+theStringIntern.get(n);return r;}
  virtual void exec(interp& interpreter) const override;
};

// enum: dichiara nel contesto corrente un'enum con i suoi valori; operando "<nome> <valore> ...",
// internati una volta al caricamento (il primo e' il nome dell'enum)
class pcodeEnum: public pcode {
  vector<int> nomi;
public:
  explicit pcodeEnum(const string& s){
	code=P_ENUM;
	size_t i=0;
	while (i<s.size()) {
	  size_t j=s.find(' ',i);
	  if (j==string::npos) j=s.size();
	  if (j>i) nomi.push_back(theStringIntern.add(s.substr(i,j-i)));
	  i=j+1;
	}
  }
  virtual string print() const override {string r=pcodetxt[code];for(int n:nomi) r+=" "+theStringIntern.get(n);return r;}
  virtual void exec(interp& interpreter) const override;
};

// alias di tipo: il tipo e' in cima allo stack, lo dichiara col nome dell'operando senza tipo
// dichiarato (e' un valore come una classe o un'enum; il nome non si distingue dal tipo)
class pcodeTypeDecl: public interningpcode {
public:
  explicit pcodeTypeDecl(const string& s):interningpcode(s){code=P_TYPEDECL;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeEndClass: public pcode {
public:
  pcodeEndClass(){code=P_ENDCLASS;}
  virtual void exec(interp& interpreter) const override;
};

class pcodeStoreResult: public pcode {
public:
  pcodeStoreResult(){code=P_STORE_RESULT;}
  virtual void exec(interp& interpreter) const override;
};

// thismodule: spinge il modulo del sorgente che sta eseguendo (interpreter.prg->modulo)
class pcodeThisModule: public pcode {
public:
  pcodeThisModule(){code=P_THISMODULE;}
  virtual void exec(interp& interpreter) const override;
};

// v.Dict: sostituisce il valore in cima con l'array[str] dei suoi nomi definiti
class pcodeNomi: public pcode {
public:
  pcodeNomi(){code=P_NOMI;}
  virtual void exec(interp& interpreter) const override;
};

// builtin: spinge il contesto dei built-in
class pcodeBuiltinMod: public pcode {
public:
  pcodeBuiltinMod(){code=P_BUILTIN_MOD;}
  virtual void exec(interp& interpreter) const override;
};

// inherited (change chiamata-ereditata): operando "<classe> <metodo>", la classe e il metodo in cui
// e' scritto; spinge un inheritedObj sull'istanza del frame
class pcodeLoadInherited: public spcode {
public:
  int classe,metodo;                       // interni dei due nomi
  int base=-1;                             // terzo campo: la base indicata (X.m, change chiamata-base-qualificata)
  explicit pcodeLoadInherited(const string& s);
  virtual void exec(interp& interpreter) const override;
};

// classi generiche (change classi-generiche). GENERIC_CLASS "mia T:k U:j": toglie i vincoli (k per T,
// poi j per U), dichiara il template e salta il corpo fino al suo ENDCLASS
class pcodeGenericClass: public spcode {
public:
  int nome;
  vector<int> parametri,nVincoli;
  vector<char> valore;                     // parametro valore ("dim=1", change parametri-valore): nVincoli e' 1, il suo tipo
  explicit pcodeGenericClass(const string& s);
  virtual void exec(interp& interpreter) const override;
};

// GENERIC_FUNC "T:k U:j" (change funzioni-generiche): toglie i vincoli, dichiara il nome del FUNC/PROC
// che segue come template e salta fino al suo ENDFUNC/ENDPROC
class pcodeGenericFunc: public spcode {
public:
  vector<int> parametri,nVincoli;
  vector<char> valore;                     // parametro valore ("n=1", change parametri-valore)
  explicit pcodeGenericFunc(const string& s);
  virtual void exec(interp& interpreter) const override;
};

// GENERIC_INST n: sotto gli n tipi in cima c'e' il template; li sostituisce con la classe istanziata
class pcodeGenericInst: public ipcode {
public:
  explicit pcodeGenericInst(int v):ipcode(v){code=P_GENERIC_INST;}
  virtual void exec(interp& interpreter) const override;
};

// stati delle classi (change stati-classi)
// CLASS_WITH "k padre riga [Nome]": registra lo stato k nella classe in costruzione; con il nome
// dichiara il membro costante Nome, il tipo dello stato
class pcodeClassWith: public spcode {
public:
  int k,padre,riga,nome=-1;
  explicit pcodeClassWith(const string& s);
  virtual void exec(interp& interpreter) const override;
};
// CLASS_INVARIANT "k riga n" (change invarianti): l'invariante k della classe, dichiarato alla riga,
// n=2 se ha il messaggio (la funzione nascosta invariant.<k>.m)
class pcodeClassInvariant: public spcode {
public:
  int k=0,riga=0,n=1;
  explicit pcodeClassInvariant(const string& s);
  virtual void exec(interp& interpreter) const override;
};
// GUARD "k x y": gli attributi x, y si scrivono solo nello stato k
class pcodeGuard: public spcode {
public:
  int k;
  vector<int> nomi;
  explicit pcodeGuard(const string& s);
  virtual void exec(interp& interpreter) const override;
};
// STATE_PRE "Classe k metodo": il pre implicito di un metodo nello stato k della classe
class pcodeStatePre: public spcode {
public:
  int classe,k,metodo;
  bool spento=false;     // a contratti spenti (change opzioni-check): resta, perche' una ridefinizione ne tiene conto
  explicit pcodeStatePre(const string& s);
  virtual void exec(interp& interpreter) const override;
};

// LOAD_PARTIPO "classe T": il parametro di tipo T della classe (generica) in cui e' scritto il metodo
class pcodeLoadPartipo: public spcode {
public:
  int classe,parametro;
  explicit pcodeLoadPartipo(const string& s);
  virtual void exec(interp& interpreter) const override;
};

// this in un metodo: spinge l'istanza del frame del metodo
class pcodeThis: public pcode {
public:
  pcodeThis(){code=P_THIS;}
  virtual void exec(interp& interpreter) const override;
};

// CHECK (change opzioni-check): resta nel programma solo nel corpo di una func native, a contratti spenti, e salta il
// pezzo di contratto che segue; altrimenti lo toglie sistemaControlli
class pcodeCheck: public pcode {
public:
  int fine=-1;
  pcodeCheck(){code=P_CHECK;}
  virtual void exec(interp& interpreter) const override;
};

class contextObj;
	
class pcodeProgram {
protected:	
  vector<pcode*> prg;    // i pcode che costituiscono il programma
  vector<int> labelPos;  // la posizione delle label nel pcode, per effettuare i salti
public:
  string nome;           // il nome del modulo, per i messaggi d'errore (loadPcd: il file; loadModule: il modulo)
  // il contesto del modulo che esegue questo programma (thismodule): non posseduto, il modulo
  // resta bloccato per tutta la vita del processo. Lo impostano sys::loadModule e runPCode;
  // ogni altro punto che esegue un programma come modulo deve impostarlo.
  contextObj* modulo=nullptr;
  bool locale=false;     // module local: lo importano solo i moduli della sua cartella e la facciata
  virtual ~pcodeProgram(){release();}
  void add(pcode* p){
	prg.push_back(p);
	if (p->getCode()==P_LABEL) putLabelPos(p->getIntValue());
  }
  const pcode& get(int i){return *prg[i];}
  void osservata(int nome);  // change eventi: le scritture per posizione di nome passano dal nome
  int getLabelPos(int l){return labelPos[l];}
  int loadPcd(string fn);
  int caricaPcd(std::istream& pcd,const string& fn);
  void sistemaControlli();
  void putLabelPos(int id){
	if ((int)labelPos.size()<=id) labelPos.resize(id+1);
 	labelPos[id]=prg.size()-1;
  }
  const pcode& operator[](int i) const {return *prg[i];}
  int size() const {return (int)prg.size();}
  void release(){
	//cout << "elimina i pcode del programma" << endl; 
	for(auto p:prg) delete p;
	prg.clear();
	labelPos.clear();
  }
};
