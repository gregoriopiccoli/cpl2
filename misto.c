// misto.c: i corpi misti delle native auto (change oggetti-cpp). Lo include traduci.c, di cui usa lo stato
// (st, vars, le etichette) e la traduzione delle istruzioni sui valori semplici.
//
// Un corpo misto tiene int, float, bool e str in variabili C++ e lascia gli oggetti all'interprete: sulla sua pila
// (voce 'O') o nel frame, dove il GC li vede. Quello che il C++ non sa fare lo fa m.passo(k): l'interprete
// esegue l'istruzione k del corpo. La pila dell'interprete ha solo le voci 'O', nello stesso ordine.
// 'P' e' un puntatore C++ a un oggetto che sta anche nel frame: this, un parametro, una variabile.

// un tipo dichiarato, per quel che serve qui. t: i f b s, a (array), d (dict), c (istanza di cls); NULL se non si sa
typedef struct tipoH {char t;const char* cls;const struct tipoH* el;} tipoH;
static const tipoH theHi={'i',NULL,NULL},theHf={'f',NULL,NULL},theHb={'b',NULL,NULL},theHs={'s',NULL,NULL};
static const tipoH* hDi(char t){return t=='i'?&theHi:t=='f'?&theHf:t=='b'?&theHb:t=='s'?&theHs:NULL;}
static const tipoH* nuovoH(char t,const char* cls,const tipoH* el){
	tipoH* h=(tipoH*)tieni(calloc(1,sizeof(tipoH)));
	h->t=t;h->cls=cls;h->el=el;
	return h;
}
static int ugualiH(const tipoH* a,const tipoH* b){
	if (a==b) return 1;
	if (a==NULL || b==NULL || a->t!=b->t) return 0;
	if (a->cls && strcmp(a->cls,b->cls)!=0) return 0;
	return ugualiH(a->el,b->el);
}
static int sempliceH(const tipoH* h){return h!=NULL && strchr("ifbs",h->t)!=NULL;}
static const char* testoH(const tipoH* h){
	if (h==NULL) return "?";
	if (h->t=='c') return h->cls;
	return h->el || h->t=='a' || h->t=='d'?tf("%s[%s]",nomeT(h->t),testoH(h->el)):nomeT(h->t);
}

// --- lo schema del modulo: classi, attributi, metodi, variabili, risultati

typedef struct {const char* nome;const tipoH* h;int genere;int nat;} membroM;   // genere: N_VAR attributo o variabile, N_FUNC, N_CLASSE, N_TIPO (h: che tipo e')
typedef struct {const char* nome;int func,fine;const char** basi;int nBasi;membroM* m;int n,cap;} classeM;
static classeM* theClassi=NULL;                       // la 0 e' il modulo
static int nClassi=0;

// quanti valori un'istruzione toglie dalla pila, quanti ne mette, e quanti ne guarda sotto a quelli
static int effettoP(int i,int* pop,int* push,int* guarda){
	int c=theP[i].cod,n=atoi(theP[i].op);
	*pop=*push=*guarda=0;
	switch (c) {
	case P_CONST: case P_LOCAL: case P_PURE: case P_PURE_READ: case P_BEGIN: case P_ENDBEGIN: case P_GOTO: return 1;
	case P_DEFAULT: return 1;
	case P_EMPTY: *guarda=1;*push=1; return 1;          // guarda il tipo
	case P_EMPTY_OF: *push=1; return 1;
	case P_FOR_NEXT: *guarda=2; return 1;
	case P_FOREACH_VAR: case P_FOREACH_KEY: case P_FOREACH_NEXT: *guarda=1; return 1;
	case P_PLUS: case P_MINUS: case P_MULT: case P_FDIV: case P_MOD: case P_IDIV: case P_LT: case P_LE: case P_EQ:
	case P_GE: case P_GT: case P_NE: case P_IS: case P_SLICE: case P_STOREX: *pop=2;*push=1; return 1;
	case P_UMINUS: case P_NOT: case P_LOADX: case P_NOMI: case P_RIBALTA: case P_PARMNAME: case P_STORE: case P_STORE_LOCAL:
	case P_STORE_MODULE: case P_STORE_RESULT: case P_STORE_REF_LOCAL: case P_VAR: case P_BLOCK_VAR: case P_NOT_TYPE:
	case P_ARRAY_TYPE: case P_DICT_TYPE: case P_GENERATOR_TYPE: case P_WITH_TYPE: *pop=1;*push=1; return 1;
	case P_LT_LT: case P_LE_LT: case P_LT_LE: case P_LE_LE: case P_STORESLICE: *pop=3;*push=1; return 1;
	case P_NIL: case P_TRUE: case P_FALSE: case P_INT_CONST: case P_STR_CONST: case P_FLOAT_CONST: case P_DATE_CONST:
	case P_DATETIME_CONST: case P_TIME_CONST: case P_LOAD: case P_LOAD_LOCAL: case P_LOAD_MODULE: case P_LOAD_RESULT:
	case P_LOAD_REF_LOCAL: case P_LOADREF: case P_THIS: case P_LOAD_INHERITED: case P_LOAD_PARTIPO: case P_THISMODULE:
	case P_BUILTIN_MOD: case P_NAMEDPARM: case P_INT_TYPE: case P_STR_TYPE: case P_BOOL_TYPE: case P_FLOAT_TYPE:
	case P_DATE_TYPE: case P_DATETIME_TYPE: case P_TIME_TYPE: case P_ANY_TYPE: *push=1; return 1;
	case P_ARRAY: case P_TUPLE: case P_TUPLE_TYPE: case P_OR_TYPE: case P_PROC_TYPE: *pop=n;*push=1; return 1;
	case P_DICT: *pop=2*n;*push=1; return 1;
	case P_THREAD_TYPE: *pop=n;*push=1; return 1;                  // change thread-a-turno
	case P_OWN: case P_ENDOWN: return 1;
	case P_YIELD: *pop=1; return 1;                                 // change generatori-in-cpp
	case P_OWN_WHEN: *pop=1; return 1;
	case P_START: *pop=n+1+(strpbrk(theP[i].op,"MC")!=NULL);*push=1; return 1;   // start max, start pool
	case P_CALL: case P_FUNC_TYPE: case P_GENERIC_INST: case P_MULTISLICE: *pop=n+1;*push=1; return 1;
	case P_MULTISTORESLICE: *pop=n+2;*push=1; return 1;
	case P_VAR_STORE: case P_BLOCK_VAR_STORE: *pop=2;*push=1; return 1;
	case P_POP: case P_IF_FALSE: case P_IF_AND: case P_IF_OR: *pop=1; return 1;
	case P_STATE: *pop=1+(theP[i].op[0]!=' ' && theP[i].op[strcspn(theP[i].op," ")-1]==':'); return 1;   // con il messaggio (change messaggio-di-state)
	case P_CASE_STATE: *guarda=1; return 1;
	case P_PRINT: case P_PRINT_CONT: case P_ASSERT: case P_PRE: case P_POST: case P_ASSUME: case P_INVARIANT: case P_RAISE: *pop=n; return 1;
	case P_CASE: case P_CASE_TYPE: case P_CATCH: *pop=1;*guarda=1; return 1;
	case P_FOR_TO: case P_FOR_DOWNTO: *pop=3;*push=2; return 1;
	case P_FOR_TEST: *pop=1;*guarda=2; return 1;
	case P_FOREACH_INIT: *pop=n==2?2:1;*push=1; return 1;
	case P_COMPR_APPEND: *pop=n==2?2:1;*guarda=2; return 1;
	}
	return 0;
}
static int fineWith(int i){                            // l'ENDWITH di WITH_TYPE
	int k=1;
	while (k>0 && ++i<nP) k+=theP[i].cod==P_WITH_TYPE?1:theP[i].cod==P_ENDWITH?-1:0;
	return i;
}

static classeM* classeDi(const char* nome){
	for(int i=1;nome && i<nClassi;i++) if (strcmp(theClassi[i].nome,nome)==0) return &theClassi[i];
	return NULL;
}
static membroM* membroDi(classeM* c,const char* nome){  // della classe stessa; l'ultimo: un nome si dichiara una volta
	for(int i=c->n-1;i>=0;i--) if (strcmp(c->m[i].nome,nome)==0) return &c->m[i];
	return NULL;
}
static membroM* cercaMembro(const char* cls,const char* nome,int prof){     // anche nelle basi del modulo
	classeM* c=classeDi(cls);
	if (c==NULL || prof>20) return NULL;
	membroM* m=membroDi(c,nome);
	for(int i=0;m==NULL && i<c->nBasi;i++) m=cercaMembro(c->basi[i],nome,prof+1);
	return m;
}
static membroM* aggiungiMembro(classeM* c,const char* nome,int l,int genere,const tipoH* h){
	if (c->n==c->cap) {c->cap=c->cap?c->cap*2:32;c->m=(membroM*)realloc(c->m,c->cap*sizeof(membroM));}
	membroM* m=&c->m[c->n++];
	m->nome=tf("%.*s",l,nome);m->genere=genere;m->h=h;m->nat=-1;
	return m;
}
// il risultato di un metodo, se tutte le ridefinizioni del modulo danno lo stesso tipo
static const tipoH* risultatoMetodo(const char* nome,const tipoH* h){
	for(int i=1;i<nClassi;i++) for(int j=0;j<theClassi[i].n;j++) {
		membroM* m=&theClassi[i].m[j];
		if (m->genere==N_FUNC && strcmp(m->nome,nome)==0 && !ugualiH(m->h,h)) return NULL;
	}
	return h;
}

// la pila dei tipi mentre si legge il p-code del modulo: di ogni voce il tipo che e', o NULL
typedef struct {const tipoH* v[200];int n,perso;} pilaH;
static void mettiH(pilaH* p,const tipoH* h){if (p->n<200) p->v[p->n++]=h;else p->perso=1;}
static const tipoH* tipoNome(const char* op){
	membroM* m=membroDi(&theClassi[0],tf("%.*s",(int)strcspn(op," "),op));
	return m && (m->genere==N_CLASSE || m->genere==N_TIPO)?m->h:NULL;
}
static int leggiTipo(pilaH* p,int i){                  // un'istruzione; ritorna l'ultima letta
	int c=theP[i].cod,pop,push,guarda;
	const tipoH* h=NULL;
	if (p->perso) return i;
	if (!effettoP(i,&pop,&push,&guarda) || c==P_IF_FALSE || c==P_IF_AND || c==P_IF_OR || c==P_GOTO || pop>p->n) {
		p->perso=1;
		if (p->n>1) p->n=1;
		return i;
	}
	const tipoH* primo=pop>0?p->v[p->n-pop]:NULL;
	if (c==P_WITH_TYPE) i=fineWith(i);                    // un with non e' il suo tipo base: non si sa
	else if (c==P_INT_TYPE) h=&theHi;
	else if (c==P_FLOAT_TYPE) h=&theHf;
	else if (c==P_BOOL_TYPE) h=&theHb;
	else if (c==P_STR_TYPE) h=&theHs;
	else if (c==P_ARRAY_TYPE) h=nuovoH('a',NULL,primo);
	else if (c==P_DICT_TYPE) h=nuovoH('d',NULL,primo);
	else if (c==P_NOT_TYPE || c==P_VAR || c==P_VAR_STORE || c==P_BLOCK_VAR || c==P_BLOCK_VAR_STORE) h=primo;
	else if (c==P_GENERIC_INST || c==P_MULTISLICE || c==P_SLICE) h=primo && primo->t=='c'?primo:NULL;
	else if (c==P_LOAD || c==P_LOAD_LOCAL || c==P_LOAD_MODULE) h=tipoNome(theP[i].op);
	p->n-=pop;
	for(int k=0;k<push;k++) mettiH(p,h);
	return i;
}
static int fineFunzione(int i){
	while (i<nP && theP[i].cod!=P_ENDFUNC && theP[i].cod!=P_ENDPROC && theP[i].cod!=P_ABSTRACT) i++;
	return i;
}
static void leggiSchema(void){
	for(int i=0;i<nClassi;i++) free(theClassi[i].m);
	nClassi=1;
	theClassi=(classeM*)realloc(theClassi,sizeof(classeM));
	memset(&theClassi[0],0,sizeof(classeM));
	theClassi[0].nome="";
	int qui=0;
	pilaH p;
	p.n=p.perso=0;
	for(int i=0;i<nP;i++) {
		int c=theP[i].cod,l;
		const char* op=theP[i].op;
		if (c==P_LINE) {if (p.perso || p.n==0) p.n=p.perso=0;continue;}
		classeM* C=&theClassi[qui];
		if (c==P_CLASS || c==P_GENERIC_CLASS) {
			l=(int)strcspn(op," ");
			const char* n=tf("%.*s",l,op);
			aggiungiMembro(&theClassi[0],op,l,N_CLASSE,nuovoH('c',n,NULL));
			qui=nClassi++;
			theClassi=(classeM*)realloc(theClassi,nClassi*sizeof(classeM));
			memset(&theClassi[qui],0,sizeof(classeM));
			theClassi[qui].nome=n;theClassi[qui].func=i;
			p.n=p.perso=0;
		} else if (c==P_ENDCLASS) {C->fine=i;qui=0;p.n=p.perso=0;}
		else if (c==P_INHERIT) {
			int n=atoi(op);
			C->basi=(const char**)tieni(malloc((n+1)*sizeof(char*)));
			for(int k=p.n-n;k<p.n;k++) if (k>=0 && p.v[k] && p.v[k]->t=='c') C->basi[C->nBasi++]=p.v[k]->cls;
			p.n=p.n>n?p.n-n:0;
		} else if (c==P_FUNC || c==P_PROC || c==P_EVENT) {
			if (strchr(op,'.')==NULL) {
				membroM* m=aggiungiMembro(C,op,(int)strlen(op),N_FUNC,c==P_FUNC && p.n>0?p.v[p.n-1]:NULL);
				m->nat=natCerca(qui?tf("%s.%s",C->nome,op):op);
			}
			i=fineFunzione(i);
			p.n=p.perso=0;
		} else if (c==P_TYPEDECL) {
			if (!p.perso && p.n>0) aggiungiMembro(C,op,(int)strlen(op),N_TIPO,p.v[p.n-1]);
			p.n=0;
		} else {
			if (c==P_VAR || c==P_VAR_STORE) {
				int k=p.perso?0:p.n-1-(c==P_VAR_STORE);
				aggiungiMembro(C,op,(int)strlen(op),N_VAR,k>=0 && k<p.n?p.v[k]:NULL);
			}
			i=leggiTipo(&p,i);
		}
	}
	for(int k=0;k<nNative;k++) thePos[k].diretta=0;
}
// quello che il C++ di un corpo misto sa del modulo: se cambia, la libreria non va piu' bene
static void hashSchema(void){
	for(int i=0;i<nClassi;i++) {
		classeM* c=&theClassi[i];
		hashS(tf("class %s",c->nome));
		for(int j=0;j<c->nBasi;j++) hashS(c->basi[j]);
		for(int j=0;j<c->n;j++) hashS(tf("%d %s %s",c->m[j].genere,c->m[j].nome,testoH(c->m[j].h)));
	}
	// change redef-e-liskov: gli attributi ristretti e le classi aperte (LISKOV 1 no: le librerie di prima restano buone)
	int aperta=0;
	for(int i=0;i<nP;i++) {
		if (theP[i].cod==P_LISKOV && theP[i].op[0]=='0') hashS("not liskov");   // il motivo non conta
		if (theP[i].cod==P_LISKOV) aperta=theP[i].op[0]=='0';
		if (theP[i].cod==P_PROMISED && aperta) hashS(tf("liskov %.*s",(int)strcspn(theP[i].op,":"),theP[i].op));
		if (theP[i].cod!=P_REDEF) continue;
		int da=i;
		while (da>0 && theP[da-1].cod!=P_LINE) da--;
		for(;da<=i;da++) hashS(tf("%d %s",theP[da].cod,theP[da].op));
	}
}

// --- il corpo che si traduce

static int thisNat;                                   // in theNative
static const char* thisClasse;                        // NULL fuori dai metodi
static int usaFrame;                                  // ha usato il frame: non si chiama direttamente
static int contrattiM;                                // si traducono i contratti di una func diretta
static int nIstr,nPassi;                              // per la nota
static int nSiti=0;                                   // i siti della funzione, z1...
static testoC siti={NULL,0,0};
static int maxDiretto;
static const char** theFrame=NULL;                    // variabili semplici che stanno nel frame (@x, lette da un post)
static int nFrame=0;
static const char** theDich=NULL;                     // variabili C++ che il frame deve avere (di un for each)
static int nDich=0;
typedef struct {int lc,lf,sp,altezza;voce* st;char* nil;} provaM;
static provaM theProve[100];
static int nProve;
static int* theK=NULL;                                // numero di ogni istruzione del corpo

static const char* nomeM(int k){                      // il nome C++; per un corpo di oggi quello di sempre
	char n[2010];
	const char* s=theNative[k].nome;
	const char* p=strchr(s,'.');
	if (p==NULL) return tf("%s",nomeCpp(s,n));
	return tf("%.*s_%s_m%d",(int)(p-s),s,p+1,k);
}
static int inElenco(const char** v,int n,const char* s){
	int l=(int)strcspn(s," ");
	for(int i=0;i<n;i++) if ((int)strlen(v[i])==l && strncmp(v[i],s,l)==0) return 1;
	return 0;
}
static void inElencoMetti(const char*** v,int* n,const char* s){
	if (inElenco(*v,*n,s)) return;
	*v=(const char**)realloc((void*)*v,(*n+1)*sizeof(char*));
	(*v)[(*n)++]=tf("%.*s",(int)strcspn(s," "),s);
}
static int sitoNuovo(const char* nome,const char* corpoM,int nudo){
	nSiti++;
	aggiungi(&siti,tf("static thread_local cpl2_site z%d={\"%s\",\"%s\",%d,0,0,0,nullptr,0};\n",nSiti,nome,corpoM,nudo));
	return nSiti;
}
static int sopraO(int k){                             // quante voci dell'interprete ci sono da k in su
	int n=0;
	for(;k<sp;k++) n+=st[k].k=='O';
	return n;
}
static int pigra(char k){return k=='T' || k=='X' || k=='F' || k=='B' || k=='M' || k=='A';}
static void passoC(int i){
	usaFrame=1;
	scrivi(tf("m.passo(%d);",theK[i]));
}
static voce* spingiO(const tipoH* h,int nil){
	voce* v=spingi('O');
	v->h=h;v->nil=nil;
	return v;
}
static const tipoH* tipoDiT(voce* v){                 // che tipo e' una voce 'T'
	char t=tipoUno(v);
	if (t==0) return NULL;
	if (v->ct==NULL) return hDi(t);
	const tipoH* h=NULL;
	const tipoT* e[50];
	int n=0;
	for(const tipoT* x=v->ct;x && n<50;x=x->el) e[n++]=x;
	while (n-->0) h=contenitoreT(e[n]->g)?nuovoH(e[n]->g,NULL,h):hDi(e[n]->g);
	return h;
}
// la voce k va sulla pila dell'interprete, sotto a quelle che ci sono gia' e che le stanno sopra
static void inPila(int k){
	voce* v=&st[k];
	int sotto=sopraO(k+1);
	if (v->k=='O') {
		if (v->sito) scrivi(tf("if (d%d) m.lega(%d,z%d,%d);",v->sito,sotto,v->sito,riga));
		v->sito=0;
		return;
	}
	const tipoH *h=NULL,*th=NULL,*rh=NULL;
	int nil=1;
	if (v->k=='v') {
		if (v->t=='N') scrivi(tf("m.oggetto(m.o->nil,%d);",sotto));
		else scrivi(tf("m.metti(%s,%d);",v->e,sotto));
		h=hDi(v->t);nil=v->nil;
	} else if (v->k=='P') {
		scrivi(tf("m.oggetto(%s,%d);",v->e,sotto));
		h=v->h;
	} else if (v->k=='m') {
		scrivi(tf("m.metti(%s,0);",v->e));
		passoC(v->i1);
		scrivi(tf("m.giu(%d);",sotto));
	} else {
		if (v->k=='T') th=tipoDiT(v);
		if (v->k=='F') rh=hDi(tipoDiFirma(theNative[v->n].ris));
		for(int i=v->i0;i<=v->i1;i++) if (theP[i].cod!=P_LINE) passoC(i);
		if (sotto>0) scrivi(tf("m.giu(%d);",sotto));
	}
	memset(v,0,sizeof(*v));
	v->k='O';v->var=-1;v->h=h;v->th=th;v->rh=rh;v->nil=nil;
}
// la voce k, dell'interprete, diventa un valore C++ di tipo t. chi, tipo: per il messaggio
static void prendi(int k,char t,int modo,const char* chi,const char* tipo){
	voce* v=&st[k];
	int nil=v->nil;
	inPila(k);
	const char* s=slot(k,t,NULL,1);
	scrivi(tf("m.prendi(%d,%d,%d,\"%s\",%s,%s);",sopraO(k+1),modo|1,riga,chi,tipo?tf("\"%s\"",tipo):"nullptr",s));
	memset(v,0,sizeof(*v));
	v->k='v';v->t=t;v->var=-1;v->nil=nil;v->e=nil?s:tf("%s.v",s);
}
static int prendibile(voce* v){return v->k=='O' && v->sito==0 && sempliceH(v->h);}

// --- le etichette: due rami con voci diverse si uniscono sulla pila dell'interprete

static void uniscM(int l){
	etic* L=labDi(l);
	voce* mia=(voce*)tieni(malloc((sp+1)*sizeof(voce)));
	char* nilMio=tieni(malloc(MAX_VART));
	memcpy(mia,st,sp*sizeof(voce));
	memcpy(nilMio,vnil,MAX_VART);
	if (!L->presente) {
		L->presente=1;L->sp=sp;
		L->pila=(voce*)tieni(malloc((sp+1)*sizeof(voce)));
		L->nil=tieni(calloc(MAX_VART,1));
		for(int k=0;k<sp;k++) {L->pila[k]=st[k];if (st[k].k!='P') L->pila[k].var=-1;}
		memcpy(L->nil,vnil,nVars);
		cambiato=1;
	}
	if (L->sp!=sp) no("unbalanced stack");
	for(int k=0;k<sp;k++) {
		voce* a=&L->pila[k];
		voce* b=&st[k];
		int giu=0;                                          // tutti e due sulla pila dell'interprete
		if (a->k=='O' || b->k=='O') giu=a->k!='O' || b->k!='O' || a->sito!=b->sito;
		else if (a->k!=b->k) giu=1;
		else if (a->k=='P') giu=strcmp(a->e,b->e)!=0;
		else if (pigra(a->k)) giu=a->i0!=b->i0 || a->i1!=b->i1;
		else if (a->k=='m') giu=a->i0!=b->i0;
		else if (a->t!=b->t && a->t!='N' && b->t!='N') giu=1;
		if (a->k=='O' && b->k=='O') {
			if (!ugualiH(a->h,b->h)) {if (a->h) cambiato=1;a->h=NULL;}
			if (!ugualiH(a->th,b->th)) {if (a->th) cambiato=1;a->th=NULL;}
			if (!ugualiH(a->rh,b->rh)) {if (a->rh) cambiato=1;a->rh=NULL;}
			if (b->nil && !a->nil) {a->nil=1;cambiato=1;}
		}
		if (giu) {
			if (a->k!='O' || a->sito) {
				const tipoH* h=a->k=='O'?a->h:a->k=='v'?hDi(a->t=='N'?b->t:a->t):a->k=='P'?a->h:NULL;
				const tipoH* hb=b->k=='v'?hDi(b->t=='N'?a->t:b->t):b->h;
				memset(a,0,sizeof(*a));
				a->k='O';a->var=-1;a->nil=1;
				if (ugualiH(h,hb)) a->h=h;
				cambiato=1;
			} else {
				const tipoH* hb=b->k=='v'?(b->t=='N'?a->h:hDi(b->t)):b->h;
				if (a->h && !ugualiH(a->h,hb)) {a->h=NULL;cambiato=1;}
				if (a->th || a->rh) {a->th=a->rh=NULL;cambiato=1;}
				if (!a->nil) {a->nil=1;cambiato=1;}
			}
			continue;
		}
		if (a->k!='v' && a->k!='m') continue;
		if (a->lit && !(b->lit && a->t==b->t && strcmp(a->e,b->e)==0)) {a->lit=0;cambiato=1;}
		if (a->t!=b->t) {
			if (a->t=='N') {a->t=b->t;a->nil=1;cambiato=1;}
			else if (!a->nil) {a->nil=1;cambiato=1;}
		}
		if (b->nil && !a->nil) {a->nil=1;cambiato=1;}
	}
	for(int k=0;k<sp;k++) if (L->pila[k].k=='O' && (st[k].k!='O' || (st[k].sito && !L->pila[k].sito))) inPila(k);
	for(int k=0;k<sp;k++) {
		voce* a=&L->pila[k];
		if ((a->k!='v' && a->k!='m') || a->t=='N' || a->lit) continue;
		const char* s=slot(k,a->t,a->ct,a->nil);
		if (st[k].t=='N') scrivi(tf("%s.ok = false;",s));
		else if (strcmp(s,st[k].e)!=0) scrivi(tf("%s = %s;",s,st[k].e));
	}
	for(int x=0;x<nVars;x++) if (vnil[x] && !L->nil[x]) {L->nil[x]=1;cambiato=1;}
	memcpy(st,mia,sp*sizeof(voce));
	memcpy(vnil,nilMio,MAX_VART);
}

// --- un'istruzione sui valori semplici, con la traduzione di sempre; 0 se non si puo'

static int semplice(int i,int fine,int daFunc){
	int pop,push,guarda;
	effettoP(i,&pop,&push,&guarda);
	int da=sp-pop-guarda;
	if (da<0) no("unbalanced stack");
	for(int k=da;k<sp;k++) if ((st[k].k=='O' && !prendibile(&st[k])) || st[k].k=='P') return 0;
	voce* mia=(voce*)tieni(malloc((sp+1)*sizeof(voce)));
	char* nilMio=tieni(malloc(MAX_VART));
	int* s=(int*)tieni(malloc(5*sizeof(int)));
	jmp_buf* prima=(jmp_buf*)tieni(malloc(sizeof(jmp_buf)));
	memcpy(mia,st,sp*sizeof(voce));
	memcpy(nilMio,vnil,MAX_VART);
	memcpy(prima,&theNo,sizeof(jmp_buf));
	s[0]=sp;s[1]=corpo.n;s[2]=rigaScritta;s[3]=vivo;s[4]=da;
	if (setjmp(theNo)) {
		memcpy(&theNo,prima,sizeof(jmp_buf));
		sp=s[0];corpo.n=s[1];rigaScritta=s[2];vivo=s[3];
		if (corpo.t) corpo.t[corpo.n]='\0';
		memcpy(st,mia,sp*sizeof(voce));
		memcpy(vnil,nilMio,MAX_VART);
		return 0;
	}
	int primo=i;
	for(int k=s[4];k<sp;k++) {
		if (st[k].k=='O') prendi(k,st[k].h->t,0,"",NULL);
		if (pigra(st[k].k) && st[k].i0<primo && k>=sp-pop) primo=st[k].i0;
	}
	istruzione(i,fine,daFunc);
	if (vivo && push>0 && sp>0) {
		voce* v=&st[sp-1];
		if (pigra(v->k)) {v->i0=primo;v->i1=i;}
		else if (v->k=='m') v->i0=v->i1=i;
		else if (v->ct) no("a container");
	}
	memcpy(&theNo,prima,sizeof(jmp_buf));
	return 1;
}

// l'interprete esegue l'istruzione i
static void generale(int i){
	int pop,push,guarda;
	if (!effettoP(i,&pop,&push,&guarda)) no(tf("%s",pcodetxt[theP[i].cod]?pcodetxt[theP[i].cod]:"p-code"));
	if (sp<pop+guarda) no("unbalanced stack");
	for(int k=sp-pop-guarda;k<sp;k++) inPila(k);
	passoC(i);
	nPassi++;
	sp-=pop;
	for(int k=0;k<push;k++) spingiO(NULL,1);
}
// lo stesso, per un'istruzione che puo' saltare all'etichetta l
static void generaleSalta(int i,int l){
	int pop,push,guarda;
	effettoP(i,&pop,&push,&guarda);
	if (sp<pop+guarda) no("unbalanced stack");
	for(int k=sp-pop-guarda;k<sp;k++) inPila(k);
	usaFrame=1;nPassi++;
	sp-=pop;
	for(int k=0;k<push;k++) spingiO(NULL,1);
	saltaSe(tf("m.salta(%d)",theK[i]),l);
}
static int popDopo(int i,int fine){return soloPop(i,fine);}
// dopo una scrittura fatta dall'interprete il valore e' in cima: se quello di prima era un valore C++ si tiene quello
static void dopoScrittura(voce prima){
	if (prima.k!='v') {st[sp-1].h=prima.h;return;}
	scrivi("m.togli(1);");
	sp--;
	*spingi('v')=prima;
}
static voce copiaV(voce v,int k){                      // un valore che sta in uno slot resta buono nel posto k
	if (v.k=='v' && v.t!='N' && !v.lit && v.var<0) {
		const char* s=slot(k,v.t,NULL,v.nil);
		if (strcmp(s,v.e)!=0) {scrivi(tf("%s = %s;",s,v.e));v.e=s;}
	}
	return v;
}

// --- variabili

// la variabile op, se in questo punto e' gia' dichiarata (for e for each la cercano per nome)
static int varQui(int i,const char* op){
	int x=varCerca(op);
	if (x<0 || vars[x].parm) return x;
	for(int j=thePos[thisNat].nat;j<i;j++) {
		int c=theP[j].cod;
		if ((c==P_VAR || c==P_VAR_STORE || c==P_BLOCK_VAR || c==P_BLOCK_VAR_STORE) && strcmp(theP[j].op,op)==0) return x;
	}
	return -1;
}
static int varOggetto(const char* nome,const tipoH* h){
	int x=varCerca(nome);
	if (x<0) x=varDichiara(tf("%.*s",(int)strcspn(nome," "),nome),'o',NULL,1);
	if (vars[x].t!='o') no("a variable declared twice");
	vars[x].h=h;
	vars[x].frame=inElenco(theFrame,nFrame,nome);
	return x;
}
static void liberaP(int x){for(int k=0;k<sp;k++) if (st[k].k=='P' && st[k].var==x) inPila(k);}
static void spingiP(const char* e,const tipoH* h,int x){voce* v=spingi('P');v->e=e;v->h=h;v->var=x;v->nil=1;}

// il valore in cima (qualunque voce) va nella variabile C++ x; resta: il valore serve ancora
static void versoVar(int i,int x,int resta){
	voce* v=&st[sp-1];
	jmp_buf* prima=(jmp_buf*)tieni(malloc(sizeof(jmp_buf)));
	int* s=(int*)tieni(malloc(3*sizeof(int)));
	voce* mia=(voce*)tieni(malloc((sp+1)*sizeof(voce)));
	char* nilMio=tieni(malloc(MAX_VART));
	(void)i;
	vars[x].scritta=1;
	if (v->k=='v') {
		memcpy(prima,&theNo,sizeof(jmp_buf));
		memcpy(mia,st,sp*sizeof(voce));
		memcpy(nilMio,vnil,MAX_VART);
		s[0]=sp;s[1]=corpo.n;s[2]=rigaScritta;
		if (setjmp(theNo)==0) {
			voce a=*v;
			sp--;
			assegnaVar(x,a);
			if (vivo && resta) {
				if (a.t!='i' || vars[x].t!='f') {
					voce* n=spingi('v');
					legge(x);
					n->t=vars[x].t;n->nil=vnil[x];n->var=x;
					n->e=vars[x].nv && !vnil[x]?tf("%s.v",vars[x].c):vars[x].c;
				} else {*spingi('v')=copiaV(a,sp);}
			} else if (vivo) spingiLit('N',"");
			memcpy(&theNo,prima,sizeof(jmp_buf));
			return;
		}
		memcpy(&theNo,prima,sizeof(jmp_buf));              // un tipo sbagliato: il messaggio lo da' prendi
		sp=s[0];corpo.n=s[1];rigaScritta=s[2];vivo=1;
		if (corpo.t) corpo.t[corpo.n]='\0';
		memcpy(st,mia,sp*sizeof(voce));
		memcpy(vnil,nilMio,MAX_VART);
		v=&st[sp-1];
	}
	inPila(sp-1);
	voce originale=st[sp-1];
	if (resta) {                                          // una copia: l'originale resta sulla pila
		scrivi("m.oggetto(m.cima(0),0);");
		*spingi('O')=originale;
	}
	st[sp-1].nil=1;
	prendi(sp-1,vars[x].t,0,visibile(vars[x].nome),tipoV(x));
	voce a=st[--sp];
	assegnaVar(x,a);
	if (vivo && !resta) spingiLit('N',"");
}

static void dichiaraM(int i,int fine){
	int c=theP[i].cod;
	const char* op=theP[i].op;
	int store=c==P_VAR_STORE || c==P_BLOCK_VAR_STORE;
	voce* te=cima(store);
	char t=te->k=='T' && te->ct==NULL?tipoUno(te):0;
	if (strncmp(op,"old.",4)==0) {
		t=0;
		if (contrattiM) {if (!semplice(i,fine,0)) no("an 'old' that is an object");return;}
	}
	if (t && !inElenco(theFrame,nFrame,op)) {
		int x=varDichiara(op,t,NULL,(te->n&T_NIL)!=0);
		if (inElenco(theDich,nDich,op)) {                   // serve anche nel frame, per il for each
			inPila(sp-1-store);
			if (store) scrivi("m.oggetto(m.o->nil,0);");
			passoC(i);
			vars[x].dich=1;
		}
		if (store) {versoVar(i,x,0);if (vivo) sp--;}
		else {
			libera(x);
			if (vars[x].nv) scrivi(tf("%s.ok = false;",vars[x].c));
			vnil[x]=1;
		}
		return;
	}
	const tipoH* h=te->k=='T'?tipoDiT(te):te->k=='O'?te->th:NULL;
	inPila(sp-1-store);
	if (store) inPila(sp-1);
	int x=varOggetto(op,h);
	liberaP(x);
	vars[x].scritta=1;
	usaFrame=1;nPassi++;
	if (vars[x].frame) scrivi(tf("m.passo(%d);",theK[i]));
	else scrivi(tf("%s = m.scrivi(%d,0);",vars[x].c,theK[i]));
	if (store) sp--;
	st[sp-1].th=h;
}

static int senzaValore(int x){
	for(int j=thePos[thisNat].nat;j<thePos[thisNat].fineCorpo;j++)
		if ((theP[j].cod==P_VAR || theP[j].cod==P_BLOCK_VAR) && strcmp(theP[j].op,vars[x].nome)==0) return 1;
	return 0;
}
static void caricaLocale(int i,int fine){
	int x=varCerca(theP[i].op);
	if (x<0) {generale(i);return;}                        // la variabile di un catch
	primaDiLeggere(x);
	if (vars[x].t!='o') {
		if (popDopo(i,fine)) {spingiLit('N',"");return;}
		spingiVar(x,i,fine);
		return;
	}
	if (vars[x].frame) {
		if (sempliceH(vars[x].h)) {
			usaFrame=1;
			const char* s=slot(sp,vars[x].h->t,NULL,1);
			scrivi(tf("m.locale(%d,%d,%s);",theK[i],riga,s));
			voce* v=spingi('v');
			v->t=vars[x].h->t;v->nil=1;v->e=s;
		} else {generale(i);st[sp-1].h=vars[x].h;}
		return;
	}
	vars[x].usata=1;
	if (vars[x].parm) usaFrame=1;
	// change uso-prima-assegnazione: dichiarata senza valore e ancora nil: se il suo tipo lo ammette lo sa l'interprete
	else if (senzaValore(x)) {
		usaFrame=1;
		scrivi(tf("if (%s==m.o->nil) {m.passo(%d);m.togli(1);}",vars[x].c,theK[i]));
	}
	spingiP(vars[x].c,vars[x].h,x);
}
static void scriviLocale(int i,int fine){
	int x=varCerca(theP[i].op);
	if (x>=0 && vars[x].t!='o') {versoVar(i,x,!popDopo(i,fine));return;}
	voce v=st[sp-1];
	if (x<0 || vars[x].frame) {
		generale(i);
		dopoScrittura(v);
		return;
	}
	liberaP(x);
	inPila(sp-1);
	vars[x].scritta=vars[x].usata=1;
	usaFrame=1;nPassi++;
	if (popDopo(i,fine)) {
		scrivi(tf("%s = m.scrivi(%d,1);",vars[x].c,theK[i]));
		sp--;
		spingiP(vars[x].c,vars[x].h,x);
	} else scrivi(tf("%s = m.scrivi(%d,0);",vars[x].c,theK[i]));
}

// --- membri

static const char* ioC(void){return thisClasse?"self":"nullptr";}
// il membro nome dell'oggetto in cima (st[sp-1], 'O' o 'P'; nudo: this, che non e' sulla pila)
static void leggiMembro(const char* nome,int nudo,int puro){
	voce* b=nudo?NULL:&st[sp-1];
	const char* cls=nudo?thisClasse:b->h && b->h->t=='c'?b->h->cls:NULL;
	const char* p=nudo?"self":b->k=='P'?b->e:NULL;         // NULL: sulla pila
	membroM* m=cercaMembro(cls,nome,0);
	const tipoH* ct=b && b->h && (b->h->t=='a' || b->h->t=='d')?b->h:NULL;
	(void)puro;
	if (b && b->k=='O') inPila(sp-1);
	if (m && m->genere==N_VAR && sempliceH(m->h)) {
		int k=nudo?sp:sp-1,z=sitoNuovo(nome,"",nudo);
		const char* s=slot(k,m->h->t,NULL,1);
		scrivi(tf("m.leggi(%s,z%d,%d,%s);",p?p:"m.cima(0)",z,riga,s));
		if (p==NULL) scrivi("m.togli(1);");
		if (!nudo) sp--;
		voce* v=spingi('v');
		v->t=m->h->t;v->nil=1;v->e=s;
		return;
	}
	const tipoH* h=m && m->genere==N_VAR?m->h:NULL;
	const tipoH* rh=m && m->genere==N_FUNC?risultatoMetodo(nome,m->h):ct && strcmp(nome,"Clone")==0?ct:NULL;
	if (ct && strcmp(nome,"Len")==0) h=&theHi;
	int nat=m && m->genere==N_FUNC && m->nat>=0 && thePos[m->nat].diretta?m->nat:-1;
	int z=sitoNuovo(nome,nat>=0?theNative[nat].nome:"",nudo);
	if (nat>=0) {
		if (z>maxDiretto) maxDiretto=z;
		scrivi(tf("d%d = m.metodo(%s,z%d,%d);",z,p?p:"nullptr",z,riga));
	} else if (p) scrivi(tf("m.leggiOgg(%s,z%d,%d);",p,z,riga));
	else scrivi(tf("m.metodo(nullptr,z%d,%d);",z,riga));
	if (!nudo) sp--;
	voce* v=spingiO(h,1);
	v->rh=rh;
	if (nat>=0) {v->sito=z;v->nat=nat;}
}
// il valore in cima nel membro nome di p; il valore resta
static void scriviMembroM(const char* p,const char* cls,const char* nome,int nudo,int i,int fine){
	voce* v=&st[sp-1];
	membroM* m=cercaMembro(cls,nome,0);
	int z=sitoNuovo(nome,"",nudo),togli=popDopo(i,fine);
	if (m && m->genere==N_VAR && sempliceH(m->h)) {
		char t=m->h->t;
		if (prendibile(v) && (v->h->t==t || (v->h->t=='i' && t=='f'))) prendi(sp-1,v->h->t,0,"",NULL);
		if (v->k=='v' && (v->t==t || (v->t=='i' && t=='f'))) {
			scrivi(tf("m.assegna(%s,z%d,%s,%d,%s);",p,z,v->t==t?v->e:v->nil?tf("cpl2::rt::fl(%s)",v->e):tf("double(%s)",v->e),riga,ioC()));
			return;
		}
	}
	voce prima=*v;
	inPila(sp-1);
	if (prima.k=='P' || prima.k=='v') togli=1;
	scrivi(tf("m.assegnaOgg(%s,z%d,%d,%d,%s);",p,z,togli,riga,ioC()));
	if (!togli) return;
	sp--;
	if (prima.k=='P' || prima.k=='v') *spingi('v')=prima;
	else spingiLit('N',"");
}
static void scriviX(int i,int fine){
	const char* op=theP[i].op;
	voce* b=&st[sp-2];
	if (b->k=='O' && b->sito) inPila(sp-2);
	if (b->k=='P') {
		scriviMembroM(b->e,b->h && b->h->t=='c'?b->h->cls:NULL,op,0,i,fine);
	} else {
		membroM* m=b->k=='O' && b->h && b->h->t=='c'?cercaMembro(b->h->cls,op,0):NULL;
		voce* v=&st[sp-1];
		if (m && m->genere==N_VAR && sempliceH(m->h) && prendibile(v) && v->h->t==m->h->t) prendi(sp-1,v->h->t,0,"",NULL);
		if (m && m->genere==N_VAR && sempliceH(m->h) && v->k=='v' && v->t==m->h->t) {
			scrivi(tf("m.assegna(m.cima(0),z%d,%s,%d,%s);",sitoNuovo(op,"",0),v->e,riga,ioC()));
			scrivi("m.togli(1);");
		} else {
			voce prima=*v;
			if (prima.k=='P') {inPila(sp-2);inPila(sp-1);}
			generale(i);
			dopoScrittura(prima);
			if (st[sp-1].k=='v') st[sp-1]=copiaV(st[sp-1],sp-1);
			return;
		}
	}
	if (!vivo) return;
	voce v=st[sp-1];                                      // l'oggetto sotto non serve piu'
	sp-=2;
	*spingi('v')=v;
	if (v.k=='v' && v.var<0) st[sp-1]=copiaV(v,sp-1);
}

// --- nomi

static void caricaM(int i,int fine,int daFunc){
	const char* op=theP[i].op;
	const char* n=tf("%.*s",(int)strcspn(op," "),op);
	nativa* x=&theNative[thisNat];
	if (thisClasse && theP[i].cod==P_LOAD) {
		if (cercaMembro(thisClasse,n,0)) {leggiMembro(n,1,0);return;}
	}
	if (x->partipo) {
		if (strstr(x->partipo,tf(" %s ",n))!=NULL || strcmp(x->nome,n)==0) {generale(i);return;}
	}
	nomeMod m=nomeModulo(n);
	membroM* M=membroDi(&theClassi[0],n);
	if (m.genere==N_FUNC) {
		int f=natCerca(n);
		if (f>=0 && theNative[f].partipo==NULL && (thePos[f].contratti==NULL || thePos[f].diretta) && !conContenitori(&theNative[f])) {
			voce* v=spingi('F');
			v->n=f;v->nome=n;v->i0=v->i1=i;
			return;
		}
	} else if (m.genere==N_COST || (m.genere==N_IMPORT && theP[m.pos].cod==P_IMPORTID && strcmp(theP[m.pos].op,"math")==0) || (m.genere==N_NIENTE && !thisClasse)) {
		if (semplice(i,fine,daFunc)) return;
	}
	generale(i);
	voce* v=&st[sp-1];
	if (M==NULL) return;
	if (M->genere==N_VAR) v->h=M->h;
	else if (M->genere==N_FUNC) v->rh=M->h;
	else v->th=M->h;
}

// --- chiamate

static int direttoSiPuo(voce* f,int n,const char* flag){  // la chiamata del metodo legato f con gli n argomenti in cima
	nativa* x=&theNative[f->nat];
	if (strchr(flag,'S') || strchr(flag,'N') || n!=x->n) return 0;
	if (strchr(flag,'P') && !thePos[f->nat].pura) return 0;
	for(int j=0;j<n;j++) {
		voce* v=&st[sp-n+j];
		char t=v->k=='v'?v->t:prendibile(v)?v->h->t:0;
		char p=tipoDiFirma(x->tipi[j]);
		if (t==0 || (t!='N' && t!=p && !(t=='i' && p=='f'))) return 0;
	}
	return 1;
}
static void chiamaDiretto(int n){
	int base=sp-n-1;
	for(int k=base+1;k<sp;k++) if (st[k].k=='O') prendi(k,st[k].h->t,0,"",NULL);
	voce f=st[base];
	nativa* x=&theNative[f.nat];
	voce* mia=(voce*)tieni(malloc((sp+1)*sizeof(voce)));
	char* nilMio=tieni(malloc(MAX_VART));
	memcpy(mia,st,sp*sizeof(voce));
	memcpy(nilMio,vnil,MAX_VART);
	char rt=x->ris[0]?tipoDiFirma(x->ris):0;
	const char* s=rt?slotNome(base,tf("r%c",rt),cTn(rt,1)):NULL;
	scrivi(tf("if (d%d) {",f.sito));
	const char* a="";
	for(int j=0;j<n && vivo;j++) {
		voce v=st[base+1+j];
		a=tf("%s,%s",a,converti(&v,tipoDiFirma(x->tipi[j]),nilDiFirma(x->tipi[j]),x->parm[j],x->tipi[j]));
	}
	if (vivo) {
		const char* c=tf("cpl2_tr::checked::%s(m,m.cima(0)%s)",nomeM(f.nat),a);
		if (s) scrivi(tf("%s = %s;",s,c)); else scrivi(tf("%s;",c));
		scrivi("m.togli(1);");
	}
	vivo=1;
	memcpy(vnil,nilMio,MAX_VART);
	memcpy(st,mia,sp*sizeof(voce));
	scrivi("} else {");
	st[base].sito=0;
	for(int k=base+1;k<sp;k++) inPila(k);
	scrivi(tf("m.chiama(%d,%d,%s);",n,riga,ioC()));
	if (s) scrivi(tf("m.prendi(0,1,%d,\"%s\",nullptr,%s);",riga,strchr(x->nome,'.')+1,s));
	else scrivi("m.togli(1);");
	scrivi("}");
	sp=base;
	if (s==NULL) {spingiLit('N',"");return;}
	voce* v=spingi('v');
	v->t=rt;v->nil=1;v->e=s;
}
static void chiamaM(int i,int fine,int daFunc){
	const char* op=theP[i].op;
	int n=atoi(op);
	const char* flag=op+strcspn(op," ");
	if (sp<n+1) no("unbalanced stack");
	voce* f=&st[sp-1-n];
	if (f->k=='O' && f->sito) {
		// il risultato di una proc, se serve, e' quello che da' l'interprete
		if ((theNative[f->nat].ris[0] || popDopo(i,fine)) && f->rh==hDi(tipoDiFirma(theNative[f->nat].ris)) && direttoSiPuo(f,n,flag)) {chiamaDiretto(n);return;}
	} else if ((f->k=='F' || f->k=='B' || f->k=='m') && semplice(i,fine,daFunc)) return;
	const tipoH* h=f->k=='F'?hDi(tipoDiFirma(theNative[f->n].ris)):f->k=='T'?tipoDiT(f):f->k=='O'?(f->th?f->th:f->rh):NULL;
	int nudo=*flag=='\0';
	for(int k=sp-n-1;k<sp;k++) inPila(k);
	if (nudo) scrivi(tf("m.chiama(%d,%d,%s);",n,riga,ioC()));
	else {passoC(i);nPassi++;}
	sp-=n+1;
	spingiO(h,1);
}

// --- try

static int fineTry(int i){                             // l'ENDFINALLY del TRY i
	int k=1;
	while (k>0 && ++i<nP) k+=theP[i].cod==P_TRY?1:theP[i].cod==P_ENDFINALLY?-1:0;
	return i;
}
static void dopoErrore(provaM* t){                     // come si riprende dopo un errore: la pila del try e l'error
	memcpy(st,t->st,t->sp*sizeof(voce));
	sp=t->sp;
	memcpy(vnil,t->nil,MAX_VART);
	spingiO(NULL,1);
	vivo=1;
}
static void apriTry(int i){
	if (nProve==100) no("too many nested 'try'");
	for(int k=0;k<sp;k++) {
		if (st[k].k=='P') inPila(k);
		if (st[k].k=='v' && st[k].var>=0) materializza(k);
	}
	provaM* t=&theProve[nProve++];
	sscanf(theP[i].op,"%d %d",&t->lc,&t->lf);
	t->sp=sp;t->altezza=sopraO(0);
	t->st=(voce*)tieni(malloc((sp+1)*sizeof(voce)));
	memcpy(t->st,st,sp*sizeof(voce));
	t->nil=tieni(malloc(MAX_VART));
	memcpy(t->nil,vnil,MAX_VART);
	for(int j=i+1;j<fineTry(i);j++) {                      // quello che si scrive dentro puo' essere nil quando arriva l'errore
		int c=theP[j].cod,x=-1;
		if (c==P_STORE_RESULT) x=vResult;
		else if (c==P_STORE_LOCAL || c==P_VAR || c==P_VAR_STORE || c==P_BLOCK_VAR || c==P_BLOCK_VAR_STORE || c==P_FOR_TO || c==P_FOR_DOWNTO ||
		         c==P_FOREACH_VAR || c==P_FOREACH_KEY) x=varCerca(theP[j].op);
		if (x>=0 && vars[x].declNil) t->nil[x]=1;
	}
	scrivi("try {");
}
static void verso(int l){unisci(l);vai(l);vivo=0;}

// --- generatori (change generatori-in-cpp). La funzione C++ gira da una ripresa al prossimo yield: li' mette via le sue
// variabili in uno stato (struct g<k>, dell'oggetto generatore) ed esce; alla ripresa le riprende e salta dopo lo yield.
// Uno yield non sta mai dentro un try ne' un own, quindi il salto non entra in un blocco. Gli oggetti sono al loro posto:
// nel frame del generatore e sulla pila, che l'interprete rimette com'era

static int eGeneratore(int k){                         // GENERATOR sta subito prima di NATIVE
	int i=thePos[k].nat-1;
	while (i>0 && theP[i].cod==P_LINE) i--;
	return i>0 && theP[i].cod==P_GENERATOR;
}
static int nYield,pilaYield;                           // quelli gia' tradotti, e quanti valori restano al piu' sotto a uno di loro
static void yieldM(int i){
	for(int k=0;k<sp;k++) if (k==sp-1 || (st[k].k!='v' && st[k].k!='O' && st[k].k!='P')) inPila(k);
	usaFrame=1;nPassi++;
	scrivi(tf("m.passo(%d);",theK[i]));
	sp--;
	if (sp>pilaYield) pilaYield=sp;
	nYield++;
	scrivi(tf("g_r = %d; goto fuori;",nYield));
	scrivi(tf("Y%d:;",nYield));
}
// una variabile C++ del corpo: nello stato, e come si riprende e si mette via
static void statoM(testoC* campi,testoC* dentro,testoC* fuori,const char* tipo,const char* nome){
	aggiungi(campi,tf(" %s %s{};",tipo,nome));
	aggiungi(dentro,tf(" %s=std::move(g->%s);",nome,nome));
	aggiungi(fuori,tf(" g.%s=std::move(%s);",nome,nome));
}

// --- own (change own-in-cpp): prende le variabili fuori da un try, che dentro ha la condizione e il corpo

static int fineOwn(int i){                             // l'ENDOWN di OWN i: un own non ne contiene altri
	while (++i<nP && theP[i].cod!=P_ENDOWN);
	return i;
}
static int inizioWhen(int i){return 1000000+atoi(theP[i].op);}      // un'etichetta che nel p-code non c'e': la condizione si riprova
static int theOwn=-1;                                  // quello aperto
static void apriOwn(int i){
	usaFrame=1;nPassi++;
	scrivi(tf("m.passo(%d);",theK[i]));
	scrivi("try {");
	theOwn=i;
	if (atoi(strchr(theP[i].op,' '))) atterra(inizioWhen(i));
}
static void chiudiOwn(int i){                          // anche se non ci si arriva
	if (vivo) {nIstr++;nPassi++;scrivi(tf("m.passo(%d);",theK[i]));}
	scrivi("} catch (...) { m.interrotto(); throw; }");
	theOwn=-1;
}

// --- il giro sulle istruzioni

static void leggiGiro(voce* it){                        // dopo un FOREACH_NEXT: le variabili C++ dal frame
	int ks[2]={it->n,it->n2};
	for(int j=0;j<2;j++) {
		if (ks[j]<0) continue;
		int x=varQui(ks[j],theP[ks[j]].op);
		if (x<0) continue;
		if (vars[x].t!='o') {
			const char* s=slot(sp,vars[x].t,NULL,1);
			scrivi(tf("m.locale(%d,%d,%s);",theK[ks[j]],riga,s));
			voce* v=spingi('v');
			v->t=vars[x].t;v->nil=vars[x].declNil;v->e=vars[x].declNil?s:tf("%s.v",s);
			voce a=st[--sp];
			vars[x].scritta=1;
			assegnaVar(x,a);
		} else if (!vars[x].frame) {
			liberaP(x);
			scrivi(tf("%s = m.variabile(%d);",vars[x].c,theK[ks[j]]));
			vars[x].scritta=1;
		}
	}
}
// = e <> con nil a destra o a sinistra
static int confrontaNil(int c){
	voce *a=&st[sp-2],*b=&st[sp-1];
	voce* y=b->k=='v' && b->t=='N'?a:a->k=='v' && a->t=='N'?b:NULL;
	if (y==NULL || (y->k!='O' && y->k!='P')) return 0;
	if (y->k=='O') inPila((int)(y-st));
	int o=y->k=='O';
	const char* e=tf("%s %s m.o->nil",o?"m.cima(0)":y->e,c==P_EQ?"==":"!=");
	sp-=2;
	spingiCalc('b',0,e);
	if (o) scrivi("m.togli(1);");
	return 1;
}
static void indiceM(int i){                             // a[e] con e in C++
	voce *a=&st[sp-2],*b=&st[sp-1];
	const tipoH* h=(a->k=='P' || a->k=='O') && a->h && (a->h->t=='a' || a->h->t=='d')?a->h:NULL;
	const tipoH* th=a->k=='O'?a->th:NULL;
	if (prendibile(b)) prendi(sp-1,b->h->t,0,"",NULL);
	if (b->k=='v' && b->t!='N' && (a->k=='P' || (h && sempliceH(h->el))) && !a->sito) {
		const char* p=a->k=='P'?a->e:"m.cima(0)";
		int o=a->k=='O';
		if (h && sempliceH(h->el)) {
			const char* s=slotNome(sp-2,tf("r%c",h->el->t),cTn(h->el->t,1));
			scrivi(tf("m.elemento(%s,%s,%d,%s);",p,b->e,riga,s));
			if (o) scrivi("m.togli(1);");
			sp-=2;
			voce* v=spingi('v');
			v->t=h->el->t;v->nil=1;v->e=s;
		} else {
			scrivi(tf("m.elementoOgg(%s,%s,%d);",p,b->e,riga));
			sp-=2;
			spingiO(h?h->el:NULL,1);
		}
		return;
	}
	generale(i);
	st[sp-1].h=h?h->el:NULL;
	if (th && th->t=='c') st[sp-1].th=th;                 // pila[int]
}

static void istruzioneM(int i,int fine,int daFunc){
	int c=theP[i].cod,x;
	const char* op=theP[i].op;
	voce v;
	int pop,push,guarda;
	if (effettoP(i,&pop,&push,&guarda) && sp<pop+guarda) no("unbalanced stack");
	switch (c) {
	case P_PURE: case P_LOCAL: case P_BEGIN: case P_ENDBEGIN: case P_FINALLY: return;
	case P_GOTO: salta(atoi(op)); return;
	case P_POP:
		if (st[sp-1].k=='O') scrivi("m.togli(1);");
		sp--;
		return;
	case P_THIS:
		if (thisClasse) spingiP("self",nuovoH('c',thisClasse,NULL),-1); else generale(i);
		return;
	case P_CONST:
		x=varCerca(op);
		if (x<0 || vars[x].t=='o') generale(i);
		return;
	case P_EMPTY: {                                       // var default: uno scalare in C++, il resto lo fa l'interprete
		voce* te=&st[sp-1];
		if (te->k=='T' && te->ct==NULL && tipoUno(te) && semplice(i,fine,daFunc)) return;
		const tipoH* h=te->k=='T'?tipoDiT(te):te->k=='O'?te->th:NULL;
		generale(i);
		st[sp-2].th=h;
		return;
	}
	case P_VAR: case P_BLOCK_VAR: case P_VAR_STORE: case P_BLOCK_VAR_STORE: dichiaraM(i,fine); return;
	case P_LOAD_LOCAL: caricaLocale(i,fine); return;
	case P_STORE_LOCAL: scriviLocale(i,fine); return;
	case P_LOAD_RESULT:
		if (vResult>=0) semplice(i,fine,daFunc); else generale(i);
		return;
	case P_STORE_RESULT:
		if (vResult>=0) {versoVar(i,vResult,!popDopo(i,fine));return;}
		v=st[sp-1];generale(i);dopoScrittura(v);
		return;
	case P_LOAD: case P_LOAD_MODULE: caricaM(i,fine,daFunc); return;
	case P_STORE:
		if (thisClasse && cercaMembro(thisClasse,op,0)) {scriviMembroM("self",thisClasse,op,1,i,fine);return;}
		// fallthrough
	case P_STORE_MODULE: case P_STORE_REF_LOCAL: case P_STORESLICE: case P_MULTISTORESLICE:
		v=st[sp-1];
		if (v.k=='v' && v.var<0 && c!=P_STORE && c!=P_STORE_MODULE && c!=P_STORE_REF_LOCAL && !popDopo(i,fine)) v.k='O';   // il suo slot non sopravvive
		generale(i);
		if (v.k=='v') dopoScrittura(v); else st[sp-1].h=v.k=='P'?v.h:NULL;
		return;
	case P_LOADX:
		v=st[sp-1];
		if (v.k=='O' && v.sito) {inPila(sp-1);v=st[sp-1];}
		if ((v.k=='v' || v.k=='M' || prendibile(&v)) && semplice(i,fine,daFunc)) return;
		if (v.k!='P' && v.k!='O') {generale(i);return;}
		// change metodo-print: il Print comune a ogni valore lo trova solo LOADX, non i siti del C++
		if (strcmp(op,"Print")==0 && !(v.h && v.h->t=='c' && cercaMembro(v.h->cls,op,0))) {generale(i);return;}
		// change canali: chi cede un valore scrive la propria riga nel messaggio, e la prende da pc: i siti del C++ non lo muovono
		if ((strcmp(op,"Send")==0 || strcmp(op,"Result")==0) && !(v.h && v.h->t=='c' && cercaMembro(v.h->cls,op,0))) {generale(i);return;}
		leggiMembro(op,0,0);
		return;
	case P_STOREX: scriviX(i,fine); return;
	case P_CALL: chiamaM(i,fine,daFunc); return;
	case P_SLICE: indiceM(i); return;
	case P_EQ: case P_NE:
		if (confrontaNil(c)) return;
		break;
	case P_IF_AND: case P_IF_OR:
		if (st[sp-1].k!='v' && !prendibile(&st[sp-1])) prendi(sp-1,'b',2,c==P_IF_AND?"and with a non boolean expression":"or with a non boolean expression",NULL);
		break;
	case P_FOR_TO: case P_FOR_DOWNTO:
		x=varQui(i,op);
		if (x>=0 && vars[x].t=='i') {
			const char* m=tf("%s: for start, end and step must be int",visibile(op));
			for(int k=sp-3;k<sp;k++) if (st[k].k!='v' || (st[k].t!='i' && st[k].t!='N')) prendi(k,'i',2,m,NULL);
		}
		if (x<0 || vars[x].t!='i' || !semplice(i,fine,daFunc)) {
			generale(i);
			if (x>=0 && vars[x].t=='o' && !vars[x].frame) {liberaP(x);vars[x].scritta=1;scrivi(tf("%s = m.variabile(%d);",vars[x].c,theK[i]));}
		}
		return;
	case P_FOR_TEST:
		if (st[sp-2].k=='v' && semplice(i,fine,daFunc)) return;
		generaleSalta(i,atoi(op));
		return;
	case P_FOR_NEXT:
		x=varQui(i,op);
		if (x>=0 && vars[x].t=='i') {if (!semplice(i,fine,daFunc)) no("a for loop");return;}
		generale(i);
		if (x>=0 && vars[x].t=='o' && !vars[x].frame) {liberaP(x);vars[x].scritta=1;scrivi(tf("%s = m.variabile(%d);",vars[x].c,theK[i]));}
		return;
	case P_FOREACH_INIT:
		generale(i);
		st[sp-1].n=st[sp-1].n2=-1;
		return;
	case P_FOREACH_VAR: case P_FOREACH_KEY:
		inPila(sp-1);
		usaFrame=1;nPassi++;
		scrivi(tf("m.passo(%d);",theK[i]));
		if (c==P_FOREACH_VAR) st[sp-1].n=i; else st[sp-1].n2=i;
		return;
	case P_FOREACH_NEXT: {
		usaFrame=1;nPassi++;
		saltaSe(tf("m.salta(%d)",theK[i]),atoi(op));
		voce it=st[sp-1];
		leggiGiro(&it);
		return;
	}
	case P_COMPR_APPEND: case P_ARRAY: case P_DICT: case P_TUPLE: case P_PRINT: case P_PRINT_CONT: case P_MULTISLICE: case P_GENERIC_INST: {
		const tipoH* th=NULL;
		if ((c==P_MULTISLICE || c==P_GENERIC_INST) && st[sp-pop].k=='O') th=st[sp-pop].th;
		if (c==P_COMPR_APPEND) {
			voce it=st[sp-1-pop];                             // il giro tiene le sue variabili
			generale(i);
			st[sp-1].n=it.n;st[sp-1].n2=it.n2;
		} else generale(i);
		if (push && th && th->t=='c') st[sp-1].th=th;
		return;
	}
	case P_WITH_TYPE: case P_DATE_CONST: case P_DATETIME_CONST: case P_TIME_CONST: case P_DATE_TYPE: case P_DATETIME_TYPE:
	case P_TIME_TYPE: case P_TUPLE_TYPE: case P_FUNC_TYPE: case P_PROC_TYPE: case P_PARMNAME: case P_LOADREF: case P_THISMODULE:
	case P_BUILTIN_MOD: case P_NOMI: case P_RIBALTA: case P_LOAD_INHERITED: case P_LOAD_PARTIPO: case P_PURE_READ:
		generale(i);
		return;
	case P_LOAD_REF_LOCAL: generale(i); return;
	case P_NOT_TYPE: case P_ARRAY_TYPE: case P_DICT_TYPE:
		if (st[sp-1].k=='T' && semplice(i,fine,daFunc)) return;
		v=st[sp-1];
		if (v.k=='T') v.th=tipoDiT(&v);
		generale(i);
		st[sp-1].th=c==P_NOT_TYPE?v.th:nuovoH(c==P_ARRAY_TYPE?'a':'d',NULL,v.th);
		return;
	case P_RAISE:
		if (atoi(op)>0 && semplice(i,fine,daFunc)) return;
		generale(i);
		scrivi("m.mai();");
		vivo=0;
		return;
	case P_TRY: apriTry(i); return;
	case P_YIELD: yieldM(i); return;
	case P_OWN: apriOwn(i); return;
	case P_OWN_WHEN:
		inPila(sp-1);
		sp--;
		usaFrame=1;nPassi++;
		saltaSe(tf("m.salta(%d)",theK[i]),inizioWhen(theOwn));
		return;
	case P_ENDCATCH:
		scrivi("m.fineCatch(1);");
		st[sp-1].h=NULL;
		verso(atoi(op));
		return;
	case P_ENDFINALLY:
		inPila(sp-1);
		scrivi("m.fineFinally();");
		sp--;
		return;
	case P_CATCH: generaleSalta(i,atoi(strrchr(op,' ')+1)); return;
	}
	if (semplice(i,fine,daFunc)) return;
	switch (c) {
	case P_IF_FALSE: case P_CASE: case P_CASE_TYPE: case P_CASE_STATE: generaleSalta(i,atoi(op)); return;
	default: generale(i);
	}
	if (c==P_LT || c==P_LE || c==P_GT || c==P_GE || c==P_EQ || c==P_NE || c==P_IS || c==P_NOT || c==P_LT_LT || c==P_LE_LT || c==P_LT_LE || c==P_LE_LE) {
		st[sp-1].h=&theHb;st[sp-1].nil=0;
	}
}
static int provaPila=-1;                               // CPL2_STACK_CHECK: ogni istruzione controlla l'altezza della pila
static void percorriM(int da,int fine,int daFunc){
	if (provaPila<0) provaPila=getenv("CPL2_STACK_CHECK")!=NULL;
	for(int i=da;i<fine;i++) {
		int c=theP[i].cod;
		const char* op=theP[i].op;
		quiPc=i;
		if (c==P_LINE) {riga=atoi(op);continue;}
		if (c==P_LABEL) {
			int l=atoi(op);
			if (nProve>0 && theProve[nProve-1].lf==l) {         // fine dei catch
				provaM* t=&theProve[nProve-1];
				if (vivo) {scrivi("m.fineCatch(0);");verso(l);}
				scrivi(tf("} catch (...) { m.preso(%d,1); }",t->altezza));
				nProve--;
				dopoErrore(t);
			}
			atterra(l);
			continue;
		}
		if (c==P_ENDTRY) {                                    // fine del corpo del try, anche se non ci si arriva
			provaM* t=&theProve[nProve-1];
			if (vivo) {
				scrivi("m.oggetto(m.o->nil,0);");
				spingiO(NULL,1);
				verso(atoi(op));
			}
			scrivi(tf("} catch (...) { m.preso(%d,0); }",t->altezza));
			scrivi("try {");
			dopoErrore(t);
			continue;
		}
		if (c==P_ENDOWN) {chiudiOwn(i);continue;}
		if (vivo) {
			if (c!=P_POP) nIstr++;
			istruzioneM(i,fine,daFunc);
			if (provaPila && vivo && !thePos[thisNat].diretta && !contrattiM) scrivi(tf("m.altezza(%d,%d);",sopraO(0),riga));
		} else if (c==P_TRY) i=fineTry(i);
		else if (c==P_OWN) i=fineOwn(i);
		if (c==P_WITH_TYPE) i=fineWith(i);
	}
}

// --- una funzione

static int semplicePar(nativa* x,int j){return strcmp(x->tipi[j],"any")!=0 && !contenitoreT(x->tipi[j][0]);}
static int risSemplice(nativa* x){return x->ris[0] && strcmp(x->ris,"any")!=0 && !contenitoreT(x->ris[0]);}
static const char* risM(nativa* x,int corpoSolo){
	if (!risSemplice(x)) return "void";
	return cTn(tipoDiFirma(x->ris),corpoSolo || nilDiFirma(x->ris));
}
static const char* firmaM(int k){
	nativa* x=&theNative[k];
	const char* s=tf("%s(cpl2::rt::M& m,cpl2_object self",nomeM(k));
	for(int j=0;j<x->n;j++) if (semplicePar(x,j)) s=tf("%s,%s p_%s",s,tipoParm(x->tipi[j]),x->parm[j]);
	return tf("%s)",s);
}
// i tipi dei parametri che non sono semplici, e della variabile result
static const tipoH* tipoParametro(int k,const char* nome){
	posNativa* p=&thePos[k];
	pilaH q;
	q.n=q.perso=0;
	for(int i=p->func+1;i<p->args;i++) {
		int c=theP[i].cod;
		if (c==P_PARM || c==P_PARM_DEFAULT) {
			if (strcmp(theP[i].op,nome)==0) return q.n>0?q.v[q.n-1]:NULL;
			q.n=q.perso=0;
		} else if (c==P_ENDPARM) break;
		else if (c==P_ENDPARM_DEFAULT || c==P_PARM_REF || c==P_PARM_VA || c==P_PARM_VD || c==P_PARM_REF_DEFAULT) q.n=q.perso=0;
		else if (c!=P_LINE) i=leggiTipo(&q,i);
	}
	return NULL;
}
static int perRif(int k,const char* nome){
	for(int i=thePos[k].func+1;i<thePos[k].args;i++)
		if ((theP[i].cod==P_PARM_REF || theP[i].cod==P_PARM_REF_DEFAULT) && strcmp(theP[i].op,nome)==0) return 1;
	return 0;
}
static void inizioM(int k){
	nativa* x=&theNative[k];
	corpo.n=0;
	if (corpo.t) corpo.t[0]='\0';
	siti.n=0;
	if (siti.t) siti.t[0]='\0';
	nSiti=0;maxDiretto=0;
	memset(slotUsato,0,sizeof(slotUsato));
	nSlotC=0;
	sp=0;vivo=1;rigaScritta=-1;cambiato=0;riga=x->riga;
	nProve=0;nIstr=nPassi=0;usaFrame=0;nYield=pilaYield=0;
	for(int j=0;j<x->n;j++) {
		if (semplicePar(x,j) && !inElenco(theFrame,nFrame,x->parm[j])) {
			int v=varDichiara(x->parm[j],tipoDiFirma(x->tipi[j]),NULL,nilDiFirma(x->tipi[j]));
			vars[v].parm=1;
			vnil[v]=vars[v].nv=vars[v].declNil;
		} else {
			const tipoH* h=semplicePar(x,j)?hDi(tipoDiFirma(x->tipi[j])):tipoParametro(k,x->parm[j]);
			int v=varOggetto(x->parm[j],h);
			vars[v].parm=1;
			if (perRif(k,x->parm[j])) vars[v].frame=1;           // lo slot ha il riferimento
		}
	}
	vResult=-1;
	if (risSemplice(x)) {vResult=varDichiara("result",tipoDiFirma(x->ris),NULL,nilDiFirma(x->ris));vars[vResult].c="v_result";}
	for(int v=0;v<nVars;v++) if (!vars[v].parm) vnil[v]=1;
}
static void preparaM(int k){
	posNativa* p=&thePos[k];
	misto=1;
	thisNat=k;
	const char* d=strchr(theNative[k].nome,'.');
	thisClasse=d?tf("%.*s",(int)(d-theNative[k].nome),theNative[k].nome):NULL;
	theK=(int*)realloc(theK,(nP+1)*sizeof(int));
	int n=0;
	for(int i=p->nat+1;i<nP && i<p->fine;i++) {theK[i]=n;if (theP[i].cod!=P_LINE) n++;}
	nFrame=nDich=0;
	for(int i=p->nat+1;i<p->fineCorpo;i++) {
		if (theP[i].cod==P_LOADREF) inElencoMetti(&theFrame,&nFrame,theP[i].op);
		if (theP[i].cod==P_FOREACH_VAR || theP[i].cod==P_FOREACH_KEY) inElencoMetti(&theDich,&nDich,theP[i].op);
	}
	// un post lo esegue l'interprete: le variabili che legge devono stare nel frame, se il corpo le scrive
	for(int i=p->fineCorpo;i<p->fine;i++) {
		int c=theP[i].cod;
		if (c!=P_LOAD_LOCAL && c!=P_LOAD && c!=P_LOADREF) continue;
		for(int j=p->nat+1;j<p->fineCorpo;j++) {
			int w=theP[j].cod;
			if ((w==P_STORE_LOCAL || w==P_VAR || w==P_VAR_STORE || w==P_FOR_TO || w==P_FOR_DOWNTO || w==P_FOREACH_VAR || w==P_FOREACH_KEY) &&
			    strncmp(theP[j].op,theP[i].op,strcspn(theP[i].op," "))==0 && strcspn(theP[j].op," ")==strcspn(theP[i].op," "))
				{inElencoMetti(&theFrame,&nFrame,theP[i].op);break;}
		}
	}
}
static const char* componiM(int k,const char* ris){
	nativa* x=&theNative[k];
	testoC b={NULL,0,0},campi={NULL,0,0},dentro={NULL,0,0},fuori={NULL,0,0};
	aggiungi(&b,tf("static %s %s {\n",ris,firmaM(k)));
	int posto=0;
	for(int v=0;v<nVars;v++) {
		if (vars[v].t=='o') {
			int j=-1;
			for(int q=0;vars[v].parm && q<x->n;q++) if (strcmp(x->parm[q],vars[v].nome)==0) j=q;
			if (vars[v].frame) continue;
			if (vars[v].parm) {if (vars[v].usata || vars[v].scritta) aggiungi(&b,tf("  cpl2_object %s=m.o->argument(m.x,%d);\n",vars[v].c,j));}   // dal frame: anche a ogni ripresa
			else {
				aggiungi(&b,tf("  cpl2_object %s=m.o->nil;\n",vars[v].c));
				statoM(&campi,&dentro,&fuori,"cpl2_object",vars[v].c);
			}
		} else if (vars[v].parm) {
			int rif=vars[v].t=='s' && !vars[v].scritta;
			aggiungi(&b,tf("  %s%s%s %s=p_%s;\n",rif?"const ":"",cTn(vars[v].t,vars[v].nv),rif?"&":"",vars[v].c,vars[v].nome));
			if (vars[v].scritta) statoM(&campi,&dentro,&fuori,cTn(vars[v].t,vars[v].nv),vars[v].c);
		} else {
			aggiungi(&b,tf("  %s %s{};\n",cTn(vars[v].t,vars[v].nv),vars[v].c));
			statoM(&campi,&dentro,&fuori,cTn(vars[v].t,vars[v].nv),vars[v].c);
		}
	}
	for(int q=0;q<MAX_PILA_T;q++) for(int t=0;t<4;t++) for(int n=0;n<2;n++)
		if (slotUsato[q][t][n]) {
			const char* s=tf("s%d_%s%c",q,n?"n":"","ifbs"[t]);
			aggiungi(&b,tf("  %s %s{};\n",cTn("ifbs"[t],n),s));
			if (q<pilaYield) statoM(&campi,&dentro,&fuori,cTn("ifbs"[t],n),s);     // piu' in su, a uno yield non c'e' niente
		}
	for(int i=0;i<nSlotC;i++) {
		const char* s=tf("s%d_%s",theSlotC[i].k,theSlotC[i].nome);
		if (theSlotC[i].k<pilaYield) statoM(&campi,&dentro,&fuori,theSlotC[i].tipo,s);
	}
	for(int i=0;i<nSlotC;i++) aggiungi(&b,tf("  %s s%d_%s{};\n",theSlotC[i].tipo,theSlotC[i].k,theSlotC[i].nome));
	for(int d=1;d<=maxDiretto;d++) if (strstr(corpo.t?corpo.t:"",tf("d%d = m.metodo",d))) {aggiungi(&b,tf("%s d%d=0",posto?",":"  int",d));posto=1;}
	if (posto) aggiungi(&b,";\n");
	if (siti.t) aggiungi(&b,siti.t);
	if (corpo.t && strstr(corpo.t,"cpl2_tr::checked::")) aggiungi(&b,"  cpl2::rt::giro(cpl2_ferma);\n");
	if (nYield>0) {
		const char* s=tf("  int g_r=0;\n  struct stato { int r=0;%s };\n  if (stato* g=m.ripresa<stato>()) {\n   %s\n    switch (g->r) {",campi.t?campi.t:"",dentro.t?dentro.t:"");
		aggiungi(&b,s);
		for(int y=1;y<=nYield;y++) aggiungi(&b,tf(" case %d: goto Y%d;",y,y));
		aggiungi(&b," }\n  }\n");
	}
	if (corpo.t) aggiungi(&b,corpo.t);
	if (nYield>0) aggiungi(&b,tf("fuori: {\n    stato& g=m.sospendi<stato>();\n    g.r=g_r;%s\n  }\n",fuori.t?fuori.t:""));
	aggiungi(&b,"}\n");
	free(campi.t);free(dentro.t);free(fuori.t);
	return tieni(b.t);
}
static const char* traduciCorpoM(int k){
	nativa* x=&theNative[k];
	posNativa* p=&thePos[k];
	if (setjmp(theNo)) return NULL;
	preparaM(k);
	contrattiM=0;
	azzera();
	do {
		inizioM(k);
		percorriM(p->nat+1,p->fineCorpo,p->func);
		if (vivo && vResult>=0) {legge(vResult);scrivi(tf("return v_result%s;",vars[vResult].nv && !vnil[vResult]?".v":""));}
		else if (vivo) scrivi("return;");
	} while (cambiato);
	return componiM(k,risM(x,1));
}
static const char* traduciContrattiM(int k){
	nativa* x=&theNative[k];
	posNativa* p=&thePos[k];
	if (setjmp(theNo)) return NULL;
	preparaM(k);
	contrattiM=1;nFrame=nDich=0;
	azzera();
	do {
		inizioM(k);
		percorriM(p->args+1,p->nat,p->func);
		if (vivo) {
			const char* a=tf("cpl2_tr::body::%s(m,self",nomeM(k));
			for(int j=0;j<x->n;j++) a=tf("%s,p_%s",a,x->parm[j]);
			if (vResult>=0) {
				if (!vars[vResult].nv) {vars[vResult].nv=1;cambiato=1;}
				vnil[vResult]=1;
				scrivi(tf("v_result = %s);",a));
			} else scrivi(tf("%s);",a));
		}
		for(int i=p->nat;i<p->fineCorpo;i++) if (theP[i].cod==P_LINE) riga=atoi(theP[i].op);
		percorriM(p->fineCorpo+1,p->fine,p->func);
		if (vResult>=0) {
			if (vivo && !vars[vResult].declNil && vnil[vResult])
				scrivi(tf("cpl2::rt::chk(v_result,%d,\"result: value nil is not compatible with type %s\");",riga,x->ris));
			if (vivo) scrivi(vars[vResult].declNil?"return v_result;":"return v_result.v;");
		}
	} while (cambiato);
	return componiM(k,risM(x,0));
}
// si puo' chiamare senza frame? Solo valori semplici, niente parametri che il corpo e i post leggono dopo averli scritti
static int candidata(int k){
	nativa* x=&theNative[k];
	posNativa* p=&thePos[k];
	if (!p->misto || x->partipo || (x->ris[0] && !risSemplice(x))) return 0;
	for(int j=0;j<x->n;j++) if (!semplicePar(x,j)) return 0;
	for(int i=p->func;i<p->nat;i++) if (theP[i].cod==P_STATE_PRE) return 0;
	return 1;
}
// traduce i corpi misti; ritorna quanti non si traducono (non dovrebbe succedere)
static int traduciMisti(const char** corpi,const char** contr){
	int errori=0,cambia=1;
	int* nota=(int*)tieni(calloc(2*nNative+2,sizeof(int)));
	for(int k=0;k<nNative;k++) thePos[k].diretta=candidata(k);
	while (cambia) {
		cambia=0;
		errori=0;
		for(int k=0;k<nNative;k++) {
			if (!thePos[k].misto) continue;
			corpi[k]=traduciCorpoM(k);
			if (corpi[k]==NULL) {
				fprintf(stderr,"%s:%d: native '%s': cannot translate: %s\n",srcFile?srcFile:"",theRigaNo,theNative[k].nome,theMotivo);
				return 1;
			}
			nota[2*k]=nIstr;nota[2*k+1]=nPassi;
			contr[k]=NULL;
			if (!thePos[k].diretta) continue;
			int ok=!usaFrame;
			if (ok) {contr[k]=traduciContrattiM(k);ok=contr[k]!=NULL && !usaFrame;}
			if (!ok) {thePos[k].diretta=0;contr[k]=NULL;cambia=1;}
		}
	}
	for(int k=0;k<nNative;k++) if (thePos[k].misto && nota[2*k+1]*2>nota[2*k])
		fprintf(stderr,"%s:%d: note: native '%s': %d of %d instructions run in the interpreter\n",srcFile?srcFile:"",theNative[k].riga,theNative[k].nome,nota[2*k+1],nota[2*k]);
	misto=0;
	return errori;
}
