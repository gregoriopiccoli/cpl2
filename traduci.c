// traduci.c: traduce in C++ il corpo delle func e proc "native auto" (change traduzione-cpp). Lo include
// parser.c, dopo emit.c e la tabella theNative.
//
// Si parte dal p-code gia' emesso, non dal sorgente: ha gia' risolto precedenze, blocchi, nomi nascosti,
// contratti e corpi separati. Un'interpretazione astratta percorre il corpo tenendo sulla pila, al posto
// dei valori, il loro tipo e l'espressione C++ che li contiene; la posizione k della pila diventa la
// variabile s<k>_<tipo>, le etichette restano etichette, i salti goto. A ogni etichetta si uniscono i tipi
// della pila e "puo' essere nil" di ogni variabile; si ripete finche' non cambia niente, e l'ultimo giro
// e' il testo buono.
//
// Un costrutto fuori dal sottoinsieme (o un errore di tipo certo) ferma la func con no(): "cannot
// translate: ...". Quello che dipende dai valori (nil, trabocco, contratti) e' un controllo nel C++.
#include <setjmp.h>
#include <limits.h>

typedef struct {int cod;char* op;int pos;} istr;      // una riga di p-code
static istr* theP=NULL;
static int nP=0,capP=0;

static char** theArena=NULL;                          // le stringhe costruite qui, liberate tutte insieme
static int nArena=0,capArena=0;
static char* tieni(char* s){
	if (nArena==capArena) {capArena=capArena?capArena*2:256;theArena=realloc(theArena,capArena*sizeof(char*));}
	return theArena[nArena++]=s;
}
static char* tf(const char* fmt, ...){
	va_list ap;
	va_start(ap,fmt);
	int n=vsnprintf(NULL,0,fmt,ap);
	va_end(ap);
	char* s=malloc(n+1);
	va_start(ap,fmt);
	vsnprintf(s,n+1,fmt,ap);
	va_end(ap);
	return tieni(s);
}

typedef struct {char* t;int n,cap;} testoC;           // un testo che cresce
static void aggiungi(testoC* b,const char* s){
	int l=(int)strlen(s);
	if (b->n+l+1>b->cap) {b->cap=(b->n+l+1)*2;b->t=realloc(b->t,b->cap);}
	memcpy(b->t+b->n,s,l+1);
	b->n+=l;
}

// --- il p-code del modulo -------------------------------------------------------------------------

typedef struct {
	int func,args,nat,fineCorpo,fine;                 // FUNC/PROC, NATIVE_ARGS, NATIVE, LABEL finale (o NATIVE), ENDFUNC/ENDPROC
	int pura;
	int misto,diretta;                                // change oggetti-cpp: vedi misto.c
	const char* contratti;                            // perche' i contratti non si traducono, NULL se si puo'
	int rigaContratti;
	int avvia;                                        // arriva a uno start max, anche attraverso altre (change start-max-veloce)
	int lanciata,conPre;                              // uno start max tradotto la chiama; ha dei pre
} posNativa;
static posNativa* thePos=NULL;

static int natCerca(const char* nome){
	for(int i=0;i<nNative;i++) if (strcmp(theNative[i].nome,nome)==0) return i;
	return -1;
}

static int eTipo(int c){return c==P_INT_TYPE || c==P_FLOAT_TYPE || c==P_BOOL_TYPE || c==P_STR_TYPE;}
static int eLetterale(int c){return c==P_INT_CONST || c==P_FLOAT_CONST || c==P_STR_CONST || c==P_TRUE || c==P_FALSE || c==P_NIL;}

// il buffer di emit.c, prima che vada nel file: serve all'impronta e, con --native, alla traduzione
static void pcodeLeggi(int domande){
	for(int i=0;i<nP;i++) free(theP[i].op);
	for(int i=0;i<nArena;i++) free(theArena[i]);
	nP=nArena=0;
	if (nNative==0 && !domande) return;
	int pos=0,dopo,cod,cap=0;
	char* op=NULL;
	while (pos<emit_len) {
		int l=0;
		while (pos+l<emit_len && emit_buf[pos+l]!='\n') l++;
		if (l+1>cap) {cap=l*2+16;op=realloc(op,cap);}
		dopo=emit_leggi(pos,&cod,op,cap);
		if (cod==P_POSTS || cod==P_CHECK) {pos=dopo;continue;}   // contratti-ereditati, opzioni-check: solo segni
		if (cod==P_QUESTION && !domande) {pos=dopo;continue;}   // change elaborazione: la traduzione non la vede
		if (nP==capP) {capP=capP?capP*2:1024;theP=realloc(theP,capP*sizeof(istr));}
		theP[nP].cod=cod;theP[nP].op=strdup(op);theP[nP].pos=pos;
		nP++;
		pos=dopo;
	}
	free(op);
	thePos=realloc(thePos,nNative*sizeof(posNativa));
	for(int i=0;i<nNative;i++) {memset(&thePos[i],0,sizeof(posNativa));thePos[i].func=-1;}
	for(int i=0;i<nP;i++) {
		if (theP[i].cod!=P_NATIVE) continue;
		const char* f=strchr(theP[i].op,' ');
		if (f==NULL) continue;
		int l=(int)strcspn(f+1," ");
		char* nome=tf("%.*s",l,f+1);
		int k=natCerca(nome);
		if (k<0) continue;
		posNativa* p=&thePos[k];
		p->nat=i;
		int j=i;
		while (j>0 && theP[j].cod!=P_FUNC && theP[j].cod!=P_PROC) {
			if (theP[j].cod==P_NATIVE_ARGS) p->args=j;
			if (theP[j].cod==P_PURE) p->pura=1;
			j--;
		}
		p->func=j;
		p->fineCorpo=i;
		for(j=i;j<nP && theP[j].cod!=P_ENDFUNC && theP[j].cod!=P_ENDPROC;j++)
			if (theP[j].cod==P_LABEL && theP[i].op[0]!='-' && atoi(theP[j].op)==atoi(theP[i].op)) p->fineCorpo=j;
		p->fine=j;
	}
}

// un nome del modulo, dal p-code fuori da funzioni e classi
enum {N_NIENTE,N_VAR,N_COST,N_COSTCALC,N_FUNC,N_CLASSE,N_TIPO,N_IMPORT,N_FROM};
typedef struct {int genere;int pos;int lit;int meno;char tipo;} nomeMod;      // lit: l'istruzione del valore
static nomeMod nomeModulo(const char* nome){
	nomeMod r={N_NIENTE,0,-1,0,0};
	char tipo=0;
	for(int i=0;i<nP;i++) {
		int c=theP[i].cod;
		const char* op=theP[i].op;
		if (c==P_FUNC || c==P_PROC || c==P_EVENT || c==P_CLASS || c==P_GENERIC_CLASS) {
			int l=(int)strcspn(op," "),fine=c==P_CLASS || c==P_GENERIC_CLASS;
			if ((int)strlen(nome)==l && strncmp(op,nome,l)==0) {r.genere=fine?N_CLASSE:N_FUNC;r.pos=i;}
			while (i<nP && (fine?theP[i].cod!=P_ENDCLASS:(theP[i].cod!=P_ENDFUNC && theP[i].cod!=P_ENDPROC && theP[i].cod!=P_ABSTRACT))) i++;
			tipo=0;
			continue;
		}
		if (eTipo(c)) tipo=c==P_INT_TYPE?'i':c==P_FLOAT_TYPE?'f':c==P_BOOL_TYPE?'b':'s';
		else if (c==P_ANY_TYPE) tipo='a';
		else if (c==P_LINE || c==P_OR_TYPE || c==P_WITH_TYPE || c==P_ARRAY_TYPE || c==P_DICT_TYPE || c==P_TUPLE_TYPE) tipo=0;
		if ((c==P_VAR || c==P_VAR_STORE) && strcmp(op,nome)==0) {r.genere=N_VAR;r.pos=i;}
		else if (c==P_TYPEDECL && strcmp(op,nome)==0) {r.genere=N_TIPO;r.pos=i;}
		else if (c==P_ENUM && strncmp(op,nome,strlen(nome))==0 && op[strlen(nome)]==' ') {r.genere=N_TIPO;r.pos=i;}
		else if (c==P_CONST && strcmp(op,nome)==0) {
			r.genere=N_COSTCALC;r.pos=i;
			int k=i-2,meno=0;                             // <valore> VAR_STORE k CONST k
			if (k>1 && theP[k].cod==P_UMINUS) {meno=1;k--;}
			if (k>0 && theP[i-1].cod==P_VAR_STORE && eLetterale(theP[k].cod) && tipo!=0 &&
			    (!meno || theP[k].cod==P_INT_CONST || theP[k].cod==P_FLOAT_CONST)) {
				r.genere=N_COST;r.lit=k;r.meno=meno;r.tipo=tipo;
			}
		} else if (c==P_IMPORT || c==P_FROM) {
			// all'indietro, un nome alla volta: IMPORTID [IMPORTIDX...]. Di import vale il primo componente, e se il nome
			// ha i punti pos e' un IMPORTIDX: non un modulo nativo (change import-con-punti)
			int j=i-1;
			for(int q=atoi(op);q>0 && j>=0;q--,j--) {
				int punti=0;
				while (j>0 && theP[j].cod==P_IMPORTIDX) {j--;punti++;}
				if (theP[j].op==NULL || strcmp(theP[j].op,nome)!=0) continue;
				if (punti && r.genere==N_IMPORT && theP[r.pos].cod==P_IMPORTID) continue;
				r.genere=c==P_IMPORT?N_IMPORT:N_FROM;r.pos=j+(punti?1:0);
			}
		}
	}
	return r;
}

// --- l'impronta (D10) -----------------------------------------------------------------------------

static unsigned theH;
static void hashS(const char* s){
	for(;*s;s++) {theH^=(unsigned char)*s;theH*=16777619u;}
	theH^=10;theH*=16777619u;
}
typedef struct {char** v;int n;} elenco;
static int ordine(elenco* e,const char* s){             // il posto di s fra quelli gia' visti
	for(int i=0;i<e->n;i++) if (strcmp(e->v[i],s)==0) return i;
	e->v=realloc(e->v,(e->n+1)*sizeof(char*));
	e->v[e->n]=tf("%s",s);
	return e->n++;
}
static void hashFunz(int k,elenco* visti,int soloContratti){
	posNativa* p=&thePos[k];
	elenco etichette={NULL,0},nascosti={NULL,0};
	if (p->func<0) return;
	hashS(theNative[k].nome);
	hashS(theNative[k].firma);
	for(int i=p->func;i<=p->fine;i++) {
		int c=theP[i].cod;
		const char* op=theP[i].op;
		if (c==P_LINE || c==P_NATIVE_ARGS || c==P_NATIVE || c==P_PURE_READ) continue;
		if (soloContratti && i>p->nat && i<p->fineCorpo) continue;
		if (c==P_LOAD_MODULE) c=P_LOAD;                   // dichiarata prima o dopo: e' lo stesso nome
		hashS(tf("%d",c));
		if (c==P_LABEL || c==P_GOTO || c==P_IF_FALSE || c==P_IF_OR || c==P_IF_AND || c==P_CASE || c==P_CASE_TYPE || c==P_FOR_TEST || c==P_FOREACH_NEXT) {
			hashS(tf("%d",ordine(&etichette,op)));
			continue;
		}
		if (c==P_CASE_STATE) {                            // change istruzione-state: l'etichetta e lo stato
			hashS(tf("%d%s",ordine(&etichette,tf("%.*s",(int)strcspn(op," "),op)),op+strcspn(op," ")));
			continue;
		}
		if (c==P_OWN) {hashS(op+strcspn(op," "));continue;}   // change own-in-cpp: senza l'etichetta
		if (c==P_STATE && op[0]=='-') {                   // la riga dello switch state non conta
			hashS("-");
			continue;
		}
		if (c==P_STR_CONST || c==P_BEGIN) {hashS(op);continue;}
		char* n=c==P_LOAD || c==P_LOAD_LOCAL || c==P_STORE_LOCAL?tf("%.*s",(int)strcspn(op," "),op):tf("%s",op);
		char* u=strrchr(n,'.');                           // x.<n>: il numero dipende dal resto del sorgente
		if (u && u[1] && strspn(u+1,"0123456789")==strlen(u+1) && c!=P_FLOAT_CONST) {
			int q=ordine(&nascosti,n);
			*u='\0';
			n=tf("%s.%d",n,q);
		}
		hashS(n);
		if (c==P_LOAD) {
			int f=natCerca(n);
			if (f>=0) {ordine(visti,n);continue;}
			nomeMod m=nomeModulo(n);
			if (m.genere==N_COST) hashS(tf("%c%d%d %s",m.tipo,m.meno,theP[m.lit].cod,theP[m.lit].op));
		}
	}
	free(etichette.v);free(nascosti.v);
}

// --- lo stato dell'interpretazione astratta -------------------------------------------------------

// il tipo di un array, di un dict o dei loro elementi (change contenitori-cpp). g: i f b s, a (array),
// d (dict); nei letterali anche z (nessun elemento, o solo nil) e n (int e float insieme). aperto: un
// letterale non ancora marcato (2: forse, dopo due rami)
typedef struct tipoT {char g,nil,aperto;const struct tipoT* el;} tipoT;

// una voce della pila. k: 'v' valore, 'm' metodo di str, array o dict legato al ricevente, 'B' built-in,
// 'F' func native, 'M' il modulo math, 'T' tipo, 'A' nome di un argomento, 'I' il giro di un for each, 'X'
// altro nome del modulo
typedef struct {
	char k,t;                                         // t: i f b s a d, 'N' = nil
	char nil,lit;                                     // puo' essere nil; e' una costante
	const char* e;                                    // l'espressione C++; se nil e' un nv<T>
	int var;                                          // la variabile che e nomina, -1
	const char* nome;
	int n;                                            // B, m: indice in biTab; F: in theNative; T: gli insiemi di valori; I: la variabile
	int n2;                                           // I: la variabile della chiave
	const tipoT* ct;                                  // di un array o un dict (anche per T, m, I)
	// solo nei corpi misti (misto.c). k 'O': un oggetto sulla pila dell'interprete, 'P': un puntatore C++
	const struct tipoH *h,*th,*rh;                    // il tipo del valore; il tipo che il valore e'; quello che da' chiamandolo
	int i0,i1;                                        // le istruzioni che danno questa voce, da rieseguire se serve
	int sito;                                         // O: metodo da chiamare forse direttamente, 0 no
	int nat;                                          //    il suo corpo in theNative
} voce;
#define T_I 1
#define T_F 2
#define T_B 4
#define T_S 8
#define T_NIL 16
typedef struct {const char* nome;const char* c;char t;char declNil,nv,parm,scritta,usata;const tipoT* ct;char frame,dich;const struct tipoH* h;} varT;
#define MAX_PILA_T 400
#define MAX_VART 1000
typedef struct {int l,presente,usata,sp;voce* pila;char* nil;} etic;

static jmp_buf theNo;
static const char* theMotivo;
static int theRigaNo;
static voce st[MAX_PILA_T];
static int sp;                                        // quante voci
static varT vars[MAX_VART];
static char vnil[MAX_VART];                           // in questo punto la variabile puo' essere nil
static int nVars,vResult;
static etic* theLabs=NULL;
static int nLabs=0,capLabs=0;
static int vivo,riga,rigaScritta,cambiato;
static int misto;                                      // si traduce un corpo misto
static void uniscM(int l);
static testoC corpo={NULL,0,0};
static char slotUsato[MAX_PILA_T][4][2];
typedef struct {int k;const char* nome;const char* tipo;} slotC;   // quelli di array, dict e giri
static slotC* theSlotC=NULL;
static int nSlotC=0,capSlotC=0;
static char** theTipi=NULL;                           // i tipi con array e dict nominati nel C++: t0, t1...
static int nTipi=0;
static int usaContenitori=0;
static char** theCost=NULL;                           // le costanti str del file: k0, k1...
static int nCost=0;
static char** theRighe=NULL;                          // il sorgente, per i commenti
static int nRighe=0;

static void no(const char* motivo){
	theMotivo=motivo;theRigaNo=riga;
	longjmp(theNo,1);
}
static const char* nomeT(char t){return t=='i'?"int":t=='f'?"float":t=='b'?"bool":t=='s'?"str":t=='a'?"array":t=='d'?"dict":t=='n'?"int|float":"nil";}
static const char* artT(char t){return t=='i' || t=='a' || t=='n'?"an":"a";}
static const char* cT(char t){return t=='i'?"int64_t":t=='f'?"double":t=='b'?"bool":"std::string";}
static const char* cTn(char t,int nil){return nil?tf("cpl2::rt::nv<%s>",cT(t)):cT(t);}
static int contenitoreT(char g){return g=='a' || g=='d';}
static int conContenitori(nativa* x){
	int c=contenitoreT(x->ris[0]);
	for(int j=0;j<x->n;j++) c|=contenitoreT(x->tipi[j][0]);
	return c;
}
static const tipoT* nuovoT(char g,int nil,int aperto,const tipoT* el){
	tipoT* t=(tipoT*)tieni(malloc(sizeof(tipoT)));
	t->g=g;t->nil=nil;t->aperto=aperto;t->el=el;
	return t;
}
static const tipoT* conNil(const tipoT* t,int nil){return t->nil==nil?t:nuovoT(t->g,nil,t->aperto,t->el);}
// il tipo scritto in una firma, "array[dict[int!]]!"; il ! di fuori non conta (nil=0)
static const tipoT* tipoTestoEl(const char* s,int l){
	int nil=s[l-1]!='!';
	if (!nil) l--;
	if (s[l-1]!=']') return nuovoT(s[0],nil,0,NULL);
	int p=(int)strcspn(s,"[")+1;
	return nuovoT(s[0],nil,0,tipoTestoEl(s+p,l-p-1));
}
static const tipoT* tipoTesto(const char* s){return conNil(tipoTestoEl(s,(int)strlen(s)),0);}
static const char* testoT(const tipoT* t){             // senza il ! di fuori
	if (t->el==NULL) return nomeT(t->g);
	return tf("%s[%s%s]",nomeT(t->g),testoT(t->el),t->el->nil || t->el->g=='z'?"":"!");
}
// la classe C++: dipende solo dalle lettere, i ! sono dell'oggetto
static const char* codiceT(char t,const tipoT* ct){return ct==NULL || ct->el==NULL?tf("%c",t):tf("%c%s",t,codiceT(ct->el->g,ct->el));}
static const char* cTc(char t,const tipoT* ct){
	if (t=='z') return "cpl2::rt::niente";
	if (t=='n') return "cpl2::rt::numero";
	if (!contenitoreT(t)) return cT(t);
	usaContenitori=1;
	return tf("cpl2::rt::%s<%s>",nomeT(t),cTc(ct->el->g,ct->el));
}
static const char* cTnc(char t,const tipoT* ct,int nil){return nil?tf("cpl2::rt::nv<%s>",cTc(t,ct)):cTc(t,ct);}
static int stessaClasse(const tipoT* a,const tipoT* b){return a->g==b->g && (a->el==NULL || stessaClasse(a->el,b->el));}
static int stessoT(const tipoT* a,const tipoT* b){
	if (a==NULL || b==NULL) return a==b;
	return a->g==b->g && a->nil==b->nil && a->aperto==b->aperto && (a->el==NULL || stessoT(a->el,b->el));
}
// ogni valore di a sta in b (la stessa classe)
static int sottoT(const tipoT* a,const tipoT* b){
	if (a->g!=b->g) return 0;
	return a->el==NULL || ((!a->el->nil || b->el->nil) && sottoT(a->el,b->el));
}
// un valore di tipo a puo' arrivare in un posto b: un letterale anche con la promozione
static int arriva(const tipoT* a,const tipoT* b){
	if (stessaClasse(a,b)) return 1;
	if (a->g=='z') return 1;
	if ((a->g=='i' || a->g=='n') && b->g=='f') return 1;
	return a->el!=NULL && a->g==b->g && a->aperto==1 && arriva(a->el,b->el);
}
// il tipo che va bene per tutti e due; NULL se non c'e'. Cambia classe solo un letterale
static const tipoT* unisciT(const tipoT* a,const tipoT* b){
	int nil=a->nil || b->nil;
	if (a->g=='z') return conNil(b,nil);
	if (b->g=='z') return conNil(a,nil);
	if (a->el==NULL && b->el==NULL) {
		if (a->g==b->g) return conNil(a,nil);
		if (strchr("ifn",a->g) && strchr("ifn",b->g)) return nuovoT('n',nil,0,NULL);
		return NULL;
	}
	if (a->g!=b->g) return NULL;
	const tipoT* e=unisciT(a->el,b->el);
	if (e==NULL) return NULL;
	if ((!stessaClasse(e,a->el) && a->aperto!=1) || (!stessaClasse(e,b->el) && b->aperto!=1)) return NULL;
	return nuovoT(a->g,nil,a->aperto==b->aperto?a->aperto:2,e);
}
static const char* costanteTipo(const char* s){
	usaContenitori=1;
	for(int i=0;i<nTipi;i++) if (strcmp(theTipi[i],s)==0) return tf("t%d",i);
	theTipi=realloc(theTipi,(nTipi+1)*sizeof(char*));
	theTipi[nTipi]=tf("%s",s);
	return tf("t%d",nTipi++);
}
static int idxT(char t){return t=='i'?0:t=='f'?1:t=='b'?2:3;}
static int bitT(char t){return t=='N'?T_NIL:1<<idxT(t);}
static const char* visibile(const char* n){            // x.<n> -> x; old.x resta
	const char* u=strrchr(n,'.');
	if (u && u[1] && strspn(u+1,"0123456789")==strlen(u+1)) return tf("%.*s",(int)(u-n),n);
	return n;
}

static void scrivi(const char* s){
	if (riga!=rigaScritta) {
		rigaScritta=riga;
		if (riga>0 && riga<=nRighe) {
			// un commento non deve finire con "\": la riga dopo ne farebbe parte
			const char* t=theRighe[riga-1];
			while (*t==' ' || *t=='\t') t++;
			int l=(int)strlen(t);
			aggiungi(&corpo,tf("  // %d: %s%s\n",riga,t,l>0 && t[l-1]=='\\'?" .":""));
		}
	}
	aggiungi(&corpo,"  ");
	aggiungi(&corpo,s);
	aggiungi(&corpo,"\n");
}

static const char* slotNome(int k,const char* nome,const char* tipo){
	int i;
	for(i=0;i<nSlotC && !(theSlotC[i].k==k && strcmp(theSlotC[i].nome,nome)==0);i++);
	if (i==nSlotC) {
		if (nSlotC==capSlotC) {capSlotC=capSlotC?capSlotC*2:64;theSlotC=realloc(theSlotC,capSlotC*sizeof(slotC));}
		theSlotC[nSlotC].k=k;theSlotC[nSlotC].nome=nome;theSlotC[nSlotC].tipo=tipo;nSlotC++;
	}
	return tf("s%d_%s",k,nome);
}
static const char* slot(int k,char t,const tipoT* ct,int nil){
	if (contenitoreT(t)) return slotNome(k,tf("%s%s",nil?"n":"",codiceT(t,ct)),cTnc(t,ct,nil));
	slotUsato[k][idxT(t)][nil?1:0]=1;
	return tf("s%d_%s%c",k,nil?"n":"",t);
}
static voce* cima(int k){if (sp<=k) no("unbalanced stack");return &st[sp-1-k];}
static voce* spingi(char k){
	if (sp>=MAX_PILA_T) no("an expression too deep");
	voce* v=&st[sp++];
	memset(v,0,sizeof(*v));
	v->k=k;v->var=-1;
	return v;
}
static void spingiLit(char t,const char* e){voce* v=spingi('v');v->t=t;v->e=e;v->lit=t!='N';}
// il risultato di un calcolo: s<k> = e
static void spingiCalcT(char t,const tipoT* ct,int nil,const char* e){
	voce* v=spingi('v');
	v->t=t;v->ct=ct;v->nil=nil;v->e=slot(sp-1,t,ct,nil);
	scrivi(tf("%s = %s;",v->e,e));
}
static void spingiCalc(char t,int nil,const char* e){spingiCalcT(t,NULL,nil,e);}
static voce* valore(int k){                            // la voce deve essere un valore
	voce* v=cima(k);
	if (v->k=='v') return v;
	no(v->k=='X' || v->k=='F' || v->k=='B' || v->k=='M'?tf("'%s' used as a value",v->nome):"a name used as a value");
	return v;
}
static void ferma(const char* msg){scrivi(tf("cpl2::rt::err(%d,\"%s\");",riga,msg));vivo=0;}
// il valore non deve essere nil: altrimenti l'errore msg
static void nonNil(voce* v,const char* msg){
	if (v->t=='N') {ferma(msg);return;}
	if (!v->nil) return;
	scrivi(tf("cpl2::rt::chk(%s,%d,\"%s\");",v->e,riga,msg));
	v->e=tf("%s.v",v->e);
	v->nil=0;
	if (v->var>=0) vnil[v->var]=0;
}
// toglie dalla variabile x le voci della pila che la nominano: sta per cambiare
static void materializza(int k){
	voce* v=&st[k];
	const char* s=slot(k,v->t,v->ct,v->nil);
	if (strcmp(s,v->e)!=0) scrivi(tf("%s = %s;",s,v->e));
	v->e=s;v->var=-1;v->lit=0;
}
static void materializzaDa(int k,const voce* v){        // il valore di v nel posto k
	const char* s=slot(k,v->t,v->ct,v->nil);
	if (strcmp(s,v->e)!=0) scrivi(tf("%s = %s;",s,v->e));
	st[k].e=s;st[k].var=-1;
}
static void libera(int x){for(int k=0;k<sp;k++) if (st[k].var==x) materializza(k);}

// l'espressione di v come valore di tipo t (nil: un nv o un valore pieno); dove: il nome per i messaggi
static const char* convertiT(voce* v,char t,const tipoT* ct,int nil,const char* dove,const char* tipo){
	if ((v->t!='N' && v->t!=t && !((v->t=='i' || v->t=='n') && t=='f')) || (v->t==t && ct && !arriva(v->ct,ct)))
		no(tf("%s %s in '%s', that is %s",artT(v->t),v->ct?testoT(v->ct):nomeT(v->t),dove,tipo));
	if (!nil) {
		nonNil(v,tf("%s: value nil is not compatible with type %s",dove,tipo));
		if (!vivo) return "";
	}
	if (v->t=='N') return tf("%s()",cTnc(t,ct,1));
	if (ct && !(v->ct->aperto==0 && sottoT(v->ct,ct)))     // un letterale si marca; un ! in piu' si controlla
		return tf("cpl2::rt::adatta<%s>(%s,%s,%d,\"%s\")",cTc(t,ct),v->e,costanteTipo(tipo),riga,dove);
	if (v->t==t) return v->e;
	return v->nil?tf("cpl2::rt::fl(%s)",v->e):tf("double(%s)",v->e);
}
static const char* converti(voce* v,char t,int nil,const char* dove,const char* tipo){return convertiT(v,t,NULL,nil,dove,tipo);}

// --- variabili

static int varCerca(const char* op){
	int l=(int)strcspn(op," ");
	for(int i=0;i<nVars;i++) if ((int)strlen(vars[i].nome)==l && strncmp(vars[i].nome,op,l)==0) return i;
	return -1;
}
static int varTrova(const char* op){
	int x=varCerca(op);
	if (x<0) no(tf("'%s' is not declared here",visibile(tf("%.*s",(int)strcspn(op," "),op))));
	return x;
}
// x -> v_x, x.3 -> v3_x, old.x -> old_x, old.x.3 -> old3_x: prefissi diversi, nessun nome doppio
static const char* nomeVarC(const char* n){
	const char* vis=visibile(n);
	const char* num=strlen(vis)<strlen(n)?n+strlen(vis)+1:"";
	if (strncmp(vis,"old.",4)==0) return tf("old%s_%s",num,vis+4);
	return tf("v%s_%s",num,vis);
}
static int varDichiara(const char* nome,char t,const tipoT* ct,int declNil){
	int x=varCerca(nome);
	if (x>=0) {
		if (vars[x].t!=t || !stessoT(vars[x].ct,ct)) no(tf("'%s' is declared twice",visibile(nome)));
		return x;
	}
	if (nVars==MAX_VART) no("too many variables");
	x=nVars++;
	memset(&vars[x],0,sizeof(varT));
	vars[x].nome=nome;vars[x].c=nomeVarC(nome);vars[x].t=t;vars[x].ct=ct;vars[x].declNil=declNil;
	vnil[x]=1;
	return x;
}
static const char* tipoV(int x){return tf("%s%s",vars[x].ct?testoT(vars[x].ct):nomeT(vars[x].t),vars[x].declNil?"":"!");}
static void legge(int x){if (vnil[x] && !vars[x].nv) {vars[x].nv=1;cambiato=1;}}
static int soloPop(int i,int fine){                    // il valore appena messo in cima viene subito tolto
	for(i++;i<fine && theP[i].cod==P_LINE;i++);
	return i<fine && theP[i].cod==P_POP;
}
// change uso-prima-assegnazione: prima di leggere una variabile che esclude nil e puo' non avere ancora un valore
static void primaDiLeggere(int x){
	if (x<0 || vars[x].t=='o' || vars[x].declNil || !vnil[x]) return;
	legge(x);
	scrivi(tf("if (!%s.ok) cpl2::rt::err(%d,\"%s: used before being assigned\");",vars[x].c,riga,visibile(vars[x].nome)));
	vnil[x]=0;
}
static void spingiVar(int x,int i,int fine){
	voce* v=spingi('v');
	v->t=vars[x].t;v->ct=vars[x].ct;
	if (soloPop(i,fine)) {v->e="0";return;}
	legge(x);
	vars[x].usata=1;
	v->nil=vnil[x];v->var=x;
	v->e=vars[x].nv && !vnil[x]?tf("%s.v",vars[x].c):vars[x].c;
}
static void assegnaVar(int x,voce v){
	libera(x);
	if (v.t=='N' && vars[x].declNil) {
		if (vars[x].nv) scrivi(tf("%s.ok = false;",vars[x].c));
		vnil[x]=1;
		return;
	}
	const char* e=convertiT(&v,vars[x].t,vars[x].ct,vars[x].declNil,visibile(vars[x].nome),tipoV(x));
	if (!vivo) return;
	if (v.nil && !vars[x].nv) e=tf("(%s).v",e);          // mai letta quando puo' essere nil
	if ((vars[x].t=='s' || (vars[x].ct && e==v.e)) && v.var<0 && !v.lit && v.t==vars[x].t) e=tf("std::move(%s)",e);
	if (strcmp(e,vars[x].c)!=0) scrivi(tf("%s = %s;",vars[x].c,e));
	vnil[x]=v.nil;
}

// --- etichette

static etic* labDi(int l){
	for(int i=0;i<nLabs;i++) if (theLabs[i].l==l) return &theLabs[i];
	if (nLabs==capLabs) {capLabs=capLabs?capLabs*2:64;theLabs=realloc(theLabs,capLabs*sizeof(etic));}
	memset(&theLabs[nLabs],0,sizeof(etic));
	theLabs[nLabs].l=l;
	return &theLabs[nLabs++];
}
// lo stato di qui arriva anche all'etichetta l: unisce i tipi e copia la pila nelle sue variabili
static void unisci(int l){
	if (misto) {uniscM(l);return;}
	etic* L=labDi(l);
	if (!L->presente) {
		L->presente=1;L->sp=sp;
		L->pila=(voce*)tieni(malloc((sp+1)*sizeof(voce)));
		L->nil=tieni(calloc(MAX_VART,1));
		for(int k=0;k<sp;k++) {L->pila[k]=st[k];L->pila[k].var=-1;}
		memcpy(L->nil,vnil,nVars);
		cambiato=1;
	}
	if (L->sp!=sp) no("unbalanced stack");
	for(int k=0;k<sp;k++) {
		voce* a=&L->pila[k];
		voce* b=&st[k];
		if (a->k=='I' && b->k=='I') {                       // il giro sta gia' nella sua variabile
			if (!stessoT(a->ct,b->ct)) {
				const tipoT* m=unisciT(a->ct,b->ct);
				if (m==NULL) no("two branches give different values");
				if (!stessoT(m,a->ct)) {a->ct=m;a->e=b->e;cambiato=1;}
			}
			if (a->n!=b->n || a->n2!=b->n2) no("two branches give different values");
			continue;
		}
		if (a->k!=b->k || (a->nome && b->nome && strcmp(a->nome,b->nome)!=0)) no("two branches give different values");
		if (a->k!='v' && a->k!='m') continue;
		if (a->lit && !(b->lit && a->t==b->t && strcmp(a->e,b->e)==0)) {a->lit=0;cambiato=1;}
		if (a->t!=b->t) {
			if (a->t!='N' && b->t!='N') no(tf("two branches give %s and %s",nomeT(a->t),nomeT(b->t)));
			if (a->t=='N') {a->t=b->t;a->ct=b->ct;a->nil=1;cambiato=1;}
			else if (!a->nil) {a->nil=1;cambiato=1;}
		}
		if (b->nil && !a->nil) {a->nil=1;cambiato=1;}
		if (a->t=='N' || a->lit) continue;
		const char* da=b->e;
		if (a->ct && b->ct && !stessoT(a->ct,b->ct)) {
			const tipoT* m=unisciT(a->ct,b->ct);
			if (m==NULL) no(tf("two branches give %s and %s",testoT(a->ct),testoT(b->ct)));
			if (!stessoT(m,a->ct)) {a->ct=m;cambiato=1;}
			if (!stessaClasse(m,b->ct)) da=tf("cpl2::rt::cast<%s>(%s)",cTc(m->g,m),da);
		}
		const char* s=slot(k,a->t,a->ct,a->nil);
		if (b->t=='N') scrivi(tf("%s.ok = false;",s));
		else if (strcmp(s,da)!=0) scrivi(tf("%s = %s;",s,da));
	}
	for(int x=0;x<nVars;x++) if (vnil[x] && !L->nil[x]) {L->nil[x]=1;cambiato=1;}
}
static int quiPc=0;                                    // l'istruzione che si sta traducendo
// un salto all'indietro e' un giro di un ciclo: li' ci si ferma, se un altro thread lo chiede (change thread-insieme)
static int indietro(int l){
	for(int i=quiPc-1;i>=0;i--) if (theP[i].cod==P_LABEL && atoi(theP[i].op)==l) return 1;
	return 0;
}
static void vai(int l){
	etic* L=labDi(l);
	if (!L->usata) {L->usata=1;cambiato=1;}
	if (indietro(l)) scrivi("cpl2::rt::giro(cpl2_ferma);");
	scrivi(tf("goto L%d;",l));
}
static void salta(int l){unisci(l);vai(l);vivo=0;}
// salto condizionato: cond e' un'espressione C++
static void saltaSe(const char* cond,int l){
	scrivi(tf("if (%s) {",cond));
	unisci(l);
	vai(l);
	scrivi("}");
}
static void atterra(int l){
	etic* L=labDi(l);
	if (vivo) unisci(l);
	if (!L->presente) return;
	vivo=1;
	sp=L->sp;
	for(int k=0;k<sp;k++) {
		st[k]=L->pila[k];
		if ((st[k].k=='v' || st[k].k=='m') && st[k].t!='N' && !st[k].lit) st[k].e=slot(k,st[k].t,st[k].ct,st[k].nil);
	}
	memcpy(vnil,L->nil,nVars);
	if (L->usata) scrivi(tf("L%d:;",l));
}

// --- costanti

static const char* cStringa(const char* s){            // una stringa come letterale C++
	testoC b={NULL,0,0};
	aggiungi(&b,"\"");
	for(;*s;s++) {
		unsigned char c=(unsigned char)*s;
		char t[8];
		if (c=='"' || c=='\\' || c=='?') sprintf(t,"\\%c",c);
		else if (c<32 || c==127) sprintf(t,"\\%03o",c);
		else sprintf(t,"%c",c);
		aggiungi(&b,t);
	}
	aggiungi(&b,"\"");
	return tieni(b.t);
}
static const char* costanteStr(const char* s){
	for(int i=0;i<nCost;i++) if (strcmp(theCost[i],s)==0) return tf("k%d",i);
	theCost=realloc(theCost,(nCost+1)*sizeof(char*));
	theCost[nCost]=tf("%s",s);
	return tf("k%d",nCost++);
}
static const char* interoC(long long v){return v==LLONG_MIN?"INT64_MIN":tf("INT64_C(%lld)",v);}
static void spingiLetterale(int i,int meno,char tipo){  // tipo: del nome (0 = quello del valore)
	int c=theP[i].cod;
	const char* op=theP[i].op;
	if (c==P_INT_CONST) {
		long long v=strtoll(op,NULL,10);
		if (meno && v==LLONG_MIN) no("a constant out of range");
		if (meno) v=-v;
		if (tipo=='f') spingiLit('f',tf("double(%s)",interoC(v)));
		else spingiLit('i',interoC(v));
	} else if (c==P_FLOAT_CONST) spingiLit('f',tf("%s%s%s",meno?"-":"",op,op[strcspn(op,".eE")]?"":".0"));
	else if (c==P_STR_CONST) spingiLit('s',costanteStr(op));
	else if (c==P_NIL) spingiLit('N',"");
	else spingiLit('b',c==P_TRUE?"true":"false");
	char t=st[sp-1].t;
	if (tipo && tipo!='a' && t!='N' && t!=tipo) no("a constant with a value of another type");
}

// --- funzioni built-in: At, RAt, Asc, Chr, Str, i metodi di str e il modulo math

// tipo di un parametro: i f s come sempre, I = int che puo' mancare, n = int|float!. Risultato n: int se
// tutti gli argomenti n sono int
typedef struct {char dove;const char* nome;const char* c;char ris;int n;struct {const char* nome;char t;const char* def;} p[3];} builtinT;
static const builtinT biTab[]={
	{'l',"At","At",'i',3,{{"find",'s',0},{"source",'s',0},{"occurrence",'i',"INT64_C(1)"}}},
	{'l',"RAt","RAt",'i',3,{{"find",'s',0},{"source",'s',0},{"occurrence",'i',"INT64_C(1)"}}},
	{'l',"Asc","Asc",'i',1,{{"text",'s',0}}},
	{'l',"Chr","Chr",'s',1,{{"code",'i',0}}},
	{'l',"Str","print",'s',1,{{"value",'*',0}}},             // *: ogni valore traducibile, anche nil
	{'s',"Left","Left",'s',1,{{"count",'i',0}}},
	{'s',"Right","Right",'s',1,{{"count",'i',0}}},
	{'s',"Substr","Substr",'s',2,{{"start",'i',0},{"count",'I',0}}},
	{'s',"get_Len","Len",'i',0,{{0}}},
	{'s',"Upper","Upper",'s',0,{{0}}},
	{'s',"Lower","Lower",'s',0,{{0}}},
	{'s',"Trim","Trim",'s',0,{{0}}},
	{'s',"At","At",'i',2,{{"find",'s',0},{"occurrence",'i',"INT64_C(1)"}}},
	{'s',"RAt","RAt",'i',2,{{"find",'s',0},{"occurrence",'i',"INT64_C(1)"}}},
#define F1(f) {'m',f,f,'f',1,{{"x",'f',0}}}
	F1("Exp"),F1("Ln"),F1("Log2"),F1("Sqrt"),F1("Cbrt"),F1("Sin"),F1("Cos"),F1("Tan"),F1("Arcsin"),F1("Arccos"),F1("Arctan"),
	F1("ArcSin"),F1("ArcCos"),F1("ArcTan"),
	F1("Sinh"),F1("Cosh"),F1("Tanh"),
	{'m',"Log","Log",'f',2,{{"x",'f',0},{"base",'f',"10.0"}}},
	{'m',"Pow","Pow",'n',2,{{"base",'n',0},{"exponent",'n',0}}},
	{'m',"Power","Power",'f',2,{{"base",'f',0},{"exponent",'f',0}}},
	{'m',"Root","Root",'f',2,{{"base",'f',0},{"exponent",'f',0}}},
	{'m',"Sqr","Sqr",'n',1,{{"x",'n',0}}},
	{'m',"Hypot","Hypot",'f',2,{{"x",'f',0},{"y",'f',0}}},
	{'m',"Arctan2","Arctan2",'f',2,{{"y",'f',0},{"x",'f',0}}},
	{'m',"Radians","Radians",'f',1,{{"degrees",'f',0}}},
	{'m',"Degrees","Degrees",'f',1,{{"radians",'f',0}}},
	{'m',"Abs","Abs",'n',1,{{"x",'n',0}}},
	{'m',"Sign","Sign",'i',1,{{"x",'n',0}}},
	{'m',"Min","Min",'n',2,{{"a",'n',0},{"b",'n',0}}},
	{'m',"Max","Max",'n',2,{{"a",'n',0},{"b",'n',0}}},
	{'m',"Clamp","Clamp",'n',3,{{"x",'n',0},{"low",'n',0},{"high",'n',0}}},
	{'m',"Gcd","Gcd",'i',2,{{"a",'i',0},{"b",'i',0}}},
	{'m',"Lcm","Lcm",'i',2,{{"a",'i',0},{"b",'i',0}}},
	{'m',"Floor","Floor",'i',1,{{"x",'n',0}}},
	{'m',"Ceil","Ceil",'i',1,{{"x",'n',0}}},
	{'m',"Round","Round",'i',2,{{"x",'n',0},{"digits",'I',0}}},
	{'m',"Trunc","Trunc",'i',1,{{"x",'n',0}}},
	{'m',"IsNan","IsNan",'b',1,{{"x",'f',0}}},
	{'m',"IsInf","IsInf",'b',1,{{"x",'f',0}}},
	{'m',"IsFinite","IsFinite",'b',1,{{"x",'f',0}}},
	{0}
};
static int biCerca(char dove,const char* nome){
	for(int i=0;biTab[i].dove;i++) if (biTab[i].dove==dove && strcmp(biTab[i].nome,nome)==0) return i;
	return -1;
}

// un nome del modulo o un built-in
static void caricaNome(const char* op,int locale,int daFunc){
	const char* n=tf("%.*s",(int)strcspn(op," "),op);
	voce* v;
	nomeMod m=nomeModulo(n);
	if (m.genere==N_FUNC) {
		int f=natCerca(n);
		if (f<0) no(tf("'%s' is not a native func or proc",n));
		v=spingi('F');v->n=f;v->nome=n;
	} else if (m.genere==N_COST) {
		if (!locale && m.pos>daFunc) no(tf("'%s' is declared after the func",n));
		spingiLetterale(m.lit,m.meno,m.tipo);
	} else if (m.genere==N_COSTCALC) no(tf("the value of the constant '%s' is not a literal",n));
	else if (m.genere==N_VAR) no(tf("'%s' is a module variable",n));
	else if (m.genere==N_FROM) no(tf("'%s' comes from another module",n));
	else if (m.genere==N_IMPORT) {
		if (theP[m.pos].cod!=P_IMPORTID || strcmp(theP[m.pos].op,"math")!=0) no(tf("'%s' is another module",n));
		v=spingi('M');v->nome=n;
	} else if (m.genere!=N_NIENTE) {v=spingi('X');v->nome=n;}
	else {
		int b=biCerca('l',n);
		if (b<0) no(tf("'%s'",n));
		v=spingi('B');v->n=b;v->nome=n;
	}
}

// gli argomenti in cima alla pila (n voci, nomi compresi): in quale voce sta ogni parametro, -1 assente
static void abbinaArg(int n,int np,const char** nomi,int* dove,const char* f){
	int prossimo=0;
	for(int j=0;j<np;j++) dove[j]=-1;
	for(int k=sp-n;k<sp;k++) {
		int j;
		if (st[k].k=='A') {
			for(j=0;j<np && strcmp(nomi[j],st[k].nome)!=0;j++);
			if (j==np) no(tf("'%s' has no parameter '%s'",f,st[k].nome));
			k++;
		} else {
			j=prossimo++;
			if (j>=np) no(tf("too many arguments for '%s'",f));
		}
		if (dove[j]>=0) no(tf("parameter '%s' of '%s' is given twice",nomi[j],f));
		dove[j]=k;
	}
}

static voce assente(void){voce v;memset(&v,0,sizeof(v));v.k='v';v.t='N';v.var=-1;return v;}

static void chiamaBuiltin(int n,int b,const char* self){
	const builtinT* f=&biTab[b];
	const char* nomi[3];
	const char* arg[3]={"","",""};
	int dove[3],tuttiInt=1;
	const char* chi=f->dove=='m'?tf("math.%s",f->nome):f->nome;
	for(int j=0;j<f->n;j++) nomi[j]=f->p[j].nome;
	abbinaArg(n,f->n,nomi,dove,chi);
	for(int k=0;k<n;k++) if (st[sp-n+k].k!='A') valore(n-1-k);
	if (f->p[0].t=='*') {                             // Str: la stampa del C++ generato, come per le chiavi e i messaggi
		voce v=dove[0]<0?assente():st[dove[0]];
		sp-=n+1;
		spingiCalc('s',0,v.t=='N'?"std::string(\"nil\")":tf("cpl2::rt::print(%s)",v.e));
		return;
	}
	for(int j=0;j<f->n;j++) if (f->p[j].t=='n' && dove[j]>=0 && st[dove[j]].t!='i') tuttiInt=0;
	if (strcmp(chi,"math.Pow")==0 && tuttiInt && dove[0]>=0 && dove[1]>=0) {
		voce* e=&st[dove[1]];
		if (!e->lit) no("math.Pow of two ints: the result is an int or a float");
		if (strncmp(e->e,"INT64_C(-",9)==0 || strcmp(e->e,"INT64_MIN")==0) tuttiInt=0;
	}
	int decimali=0;                                    // Round con digits: un float (change divisione-float)
	if (strcmp(chi,"math.Round")==0 && dove[1]>=0 && st[dove[1]].t!='N') {
		if (st[dove[1]].nil) no("math.Round with digits that may be nil: the result is an int or a float");
		decimali=1;
	}
	for(int j=0;j<f->n;j++) {
		char t=f->p[j].t;
		if (dove[j]<0 && f->p[j].def) {arg[j]=f->p[j].def;continue;}
		voce v=dove[j]<0?assente():st[dove[j]];
		const char* nome=tf("%s: %s",f->nome,f->p[j].nome);
		if (t=='I') {
			if (v.t=='N') {arg[j]="std::nullopt";continue;}
			arg[j]=converti(&v,'i',1,nome,"int");
			if (v.nil) arg[j]=tf("cpl2::rt::opt(%s)",arg[j]);
		} else if (t=='n') {
			if (v.t!='N' && v.t!='i' && v.t!='f') no(tf("a %s in '%s', that is int|float!",nomeT(v.t),nome));
			arg[j]=converti(&v,tuttiInt?'i':'f',0,nome,"int|float!");
		} else arg[j]=converti(&v,t,0,nome,tf("%s!",nomeT(t)));
		if (!vivo) return;
		if (t=='n' && !tuttiInt && v.t=='i' && dove[j]>=0) arg[j]=tf("double(%s)",v.e);
	}
	const char* a;
	if (f->dove=='l' && f->n==3) a=tf("%s,%s,%s",arg[1],arg[0],arg[2]);      // At, RAt: prima la stringa
	else {
		a=self?self:"";
		for(int j=0;j<f->n;j++) if (j==0 || decimali || strcmp(chi,"math.Round")!=0) a=tf("%s%s%s",a,*a?",":"",arg[j]);
	}
	const char* c=strcmp(chi,"math.Pow")==0 && tuttiInt?"PowInt":decimali?"RoundDec":f->c;
	sp-=n+1;
	spingiCalc(decimali?'f':f->ris=='n'?(tuttiInt?'i':'f'):f->ris,0,
	           tf("cpl2::rt::in(%d,[&]{return cpl2::%s::%s(%s);})",riga,f->dove=='m'?"mate":"testo",c,a));
}

static const char* nomeM(int k);
static char tipoDiFirma(const char* t){return t[0];}
static int nilDiFirma(const char* t){return t[strlen(t)-1]!='!';}

static const char** soloTesto=NULL;                   // start max: gli argomenti, e gli stessi come cpl2_value, senza la chiamata
static void chiamaNativa(int n,int f,int puro){
	nativa* x=&theNative[f];
	posNativa* p=&thePos[f];
	if (p->misto && !(misto && p->diretta)) no(tf("'%s' uses objects",x->nome));
	if (misto && p->avvia) no(tf("'%s' uses 'start max'",x->nome));   // l'interprete guarda se c'e' un own aperto
	if (puro && !p->pura) no(tf("'%s' is not pure",x->nome));
	if (p->contratti) no(tf("the contracts of '%s': %s",x->nome,p->contratti));
	int* dove=(int*)tieni(malloc((x->n+1)*sizeof(int)));
	abbinaArg(n,x->n,(const char**)x->parm,dove,x->nome);
	const char* a="";
	const char* vs="";
	int base=sp;
	for(int j=0;j<x->n;j++) {
		voce v;
		if (dove[j]>=0) {if (st[dove[j]].k!='v') no("a name used as a value");v=st[dove[j]];}
		else {
			v=assente();
			for(int i=p->func;i<p->args;i++) {             // il default, se e' un valore scritto
				if (theP[i].cod!=P_PARM_DEFAULT || strcmp(theP[i].op,x->parm[j])!=0) continue;
				int meno=theP[i+2].cod==P_UMINUS;
				if (!eLetterale(theP[i+1].cod) || theP[i+2+meno].cod!=P_ENDPARM_DEFAULT) no(tf("the default of '%s' is not a literal",x->parm[j]));
				spingiLetterale(i+1,meno,0);
				v=st[--sp];
			}
		}
		char g=tipoDiFirma(x->tipi[j]);
		const char* e=convertiT(&v,g,contenitoreT(g)?tipoTesto(x->tipi[j]):NULL,nilDiFirma(x->tipi[j]),x->parm[j],x->tipi[j]);
		if (!vivo) return;
		a=tf("%s%s%s",a,j?",":"",e);
		vs=tf("%s%scpl2::rt::valore(%s)",vs,j?",":"",e);
	}
	sp=base-n-1;
	if (soloTesto) {soloTesto[0]=a;soloTesto[1]=vs;return;}
	char nc[2010];
	const char* c=tf("cpl2_tr::checked::%s(%s)",nomeCpp(x->nome,nc),a);
	if (p->misto) c=tf("cpl2_tr::checked::%s(m,nullptr%s%s)",nomeM(f),*a?",":"",a);
	if (x->ris[0]) spingiCalcT(tipoDiFirma(x->ris),contenitoreT(x->ris[0])?tipoTesto(x->ris):NULL,nilDiFirma(x->ris),c);
	else {scrivi(tf("%s;",c));spingiLit('N',"");}
}

// --- array e dict (change contenitori-cpp)

static void noTipo(int i,int fine){                    // un tipo che non si traduce: il motivo nomina la variabile
	int j=i+1;
	while (j<fine && theP[j].cod!=P_LINE && theP[j].cod!=P_VAR && theP[j].cod!=P_VAR_STORE && theP[j].cod!=P_BLOCK_VAR && theP[j].cod!=P_BLOCK_VAR_STORE) j++;
	if (j<fine && theP[j].cod!=P_LINE) no(tf("the type of '%s' must be int, float, bool, str, or an array or dict of them",visibile(theP[j].op)));
	no("a type other than int, float, bool, str, and arrays and dicts of them");
}
static char tipoUno(voce* v){                          // la lettera di un tipo che non e' un'unione, 0 altrimenti
	if (v->k!='T' || v->nome!=NULL) return 0;
	if (v->ct) return v->ct->g;
	if (v->n&(v->n-1)&15) return 0;
	return v->n&T_I?'i':v->n&T_F?'f':v->n&T_B?'b':'s';
}
static const tipoT* tipoVoce(voce* v){                 // v come elemento
	if (v->t=='N') return nuovoT('z',1,0,NULL);
	return v->ct?conNil(v->ct,v->nil):nuovoT(v->t,v->nil,0,NULL);
}
static const char* muovi(voce* v){                     // una str o un contenitore calcolato non serve piu'
	return (v->t=='s' || v->ct) && v->var<0 && !v->lit?tf("std::move(%s)",v->e):v->e;
}
static const char* chiaveE(voce* v){return v->t=='N'?"std::string(\"nil\")":tf("cpl2::rt::chiave(%s)",v->e);}
// v come elemento di tipo el di un letterale: cambia solo classe, il letterale resta aperto
static const char* apertoEl(voce* v,const tipoT* el){
	const char* c=cTnc(el->g,el,1);
	if (v->t=='N') return tf("%s()",c);
	const tipoT* t=tipoVoce(v);
	if (stessaClasse(t,el)) return tf("%s(%s)",c,muovi(v));
	return tf("%s(cpl2::rt::cast<%s>(%s))",c,cTc(el->g,el),v->e);
}
// v da scrivere in un contenitore di tipo c: il controllo e la marcatura li fa il C++, che sa il tipo esatto
static const char* valEl(const tipoT* c,voce* v){
	const tipoT* el=c->el;
	if (v->t=='N') return tf("%s()",cTnc(el->g,el,1));
	const tipoT* t=tipoVoce(v);
	if (c->aperto?!stessaClasse(t,el):(!arriva(t,el) || t->g=='n'))
		no(tf("%s %s in %s %s",artT(v->t),v->ct?testoT(v->ct):nomeT(v->t),artT(c->g),testoT(c)));
	if (v->t=='i' && el->g=='f') return v->nil?tf("cpl2::rt::fl(%s)",v->e):tf("double(%s)",v->e);
	return v->e;
}
// r[i]: in o il valore letto, un'espressione da mettere subito in uno slot
static void leggiEl(voce* r,voce* i,voce* o){
	if (r->t!='N' && !r->ct) no(tf("an index on %s %s",artT(r->t),nomeT(r->t)));
	nonNil(r,"slice not implemented");
	if (!vivo) return;
	const tipoT* el=r->ct->el;
	if (el->g=='z') no("an index on an empty literal");
	if (el->g=='n') no("an index on a literal with ints and floats");
	const char* e;
	if (r->t=='a') {
		if (i->t!='i' && i->t!='N') no(tf("an array index that is %s %s",artT(i->t),nomeT(i->t)));
		nonNil(i,"slicing an array with a non integer index");
		if (!vivo) return;
		e=i->e;
	} else e=chiaveE(i);
	*o=assente();
	o->t=el->g;o->ct=el->el?conNil(el,0):NULL;o->nil=el->nil;
	o->e=tf("%s->get(%s,%d)%s",r->e,e,riga,el->nil?"":".v");
}
// gli n indici sopra r: i primi si leggono, in *r resta il contenitore dell'ultimo
static void catenaEl(voce* r,int k,voce* idx,int n){
	for(int j=0;j<n && vivo;j++) {
		voce o;
		leggiEl(r,&idx[j],&o);
		if (!vivo) return;
		const char* s=slot(k,o.t,o.ct,o.nil);
		scrivi(tf("%s = %s;",s,o.e));
		o.e=s;
		*r=o;
	}
}
static void indicizza(int n){
	voce r=*valore(n),o;
	voce* idx=(voce*)tieni(malloc(n*sizeof(voce)));
	for(int j=0;j<n;j++) idx[j]=*valore(n-1-j);
	catenaEl(&r,sp-1-n,idx,n-1);
	if (!vivo) return;
	leggiEl(&r,&idx[n-1],&o);
	if (!vivo) return;
	sp-=n+1;
	spingiCalcT(o.t,o.ct,o.nil,o.e);
}
static void assegnaEl(int n,int scartato){
	voce v=*valore(0),r=*valore(n+1),o;
	voce* idx=(voce*)tieni(malloc(n*sizeof(voce)));
	for(int j=0;j<n;j++) idx[j]=*valore(n-j);
	catenaEl(&r,sp-2-n,idx,n-1);
	if (!vivo) return;
	voce* i=&idx[n-1];
	if (r.t!='N' && !r.ct) no(tf("an index on %s %s",artT(r.t),nomeT(r.t)));
	nonNil(&r,"storeslice not implemented");
	if (!vivo) return;
	const char* x=valEl(r.ct,&v);
	if (r.t=='a') {
		if (i->t!='i' && i->t!='N') no(tf("an array index that is %s %s",artT(i->t),nomeT(i->t)));
		if (i->t=='N' || i->nil) scrivi(tf("%s->scrivibile(%d);",r.e,riga));
		nonNil(i,"storing in an array with a non integer index");
		if (!vivo) return;
		scrivi(tf("%s->set(%s,%s,%d);",r.e,i->e,x,riga));
	} else scrivi(tf("%s->set(%s,%s,%d);",r.e,chiaveE(i),x,riga));
	if (v.ct && !scartato) {                              // l'oggetto scritto: un letterale puo' aver cambiato classe
		leggiEl(&r,i,&o);
		o.nil=v.nil;
		if (r.ct->el->nil && !o.nil) o.e=tf("%s.v",o.e);
		if (!r.ct->el->nil && o.nil) o.nil=0;
		sp-=n+2;
		spingiCalcT(o.t,o.ct,o.nil,o.e);
		return;
	}
	sp-=n+2;
	*spingi('v')=scartato?assente():v;
	if (!scartato && v.t!='N' && !v.lit && v.var<0) materializzaDa(sp-1,&v);
}
static void letterale(char g,int n){
	int m=g=='d'?2*n:n;
	const tipoT* el=nuovoT('z',0,0,NULL);
	for(int k=g=='d'?1:0;k<m;k+=g=='d'?2:1) {
		el=unisciT(el,tipoVoce(valore(m-1-k)));
		if (el==NULL) no(g=='a'?"an array with elements of different types":"a dict with values of different types");
	}
	const tipoT* ct=nuovoT(g,0,1,el);
	int base=sp-m;
	const char* r=slot(base,g,ct,0);
	scrivi(tf("%s = cpl2::rt::nuovo<%s>();",r,cTc(g,ct)));
	for(int k=0;k<m;k++) {
		if (g=='a') scrivi(tf("%s->fondo(%s);",r,apertoEl(&st[base+k],el)));
		else {voce* c=valore(m-1-k);k++;scrivi(tf("%s->metti(%s,%s);",r,chiaveE(c),apertoEl(&st[base+k],el)));}
	}
	sp=base;
	voce* v=spingi('v');
	v->t=g;v->ct=ct;v->e=r;
}
static void costruttore(int n,voce* f){                // array[int](1, 2), dict[int]("a", 1)
	char g=f->ct->g;
	int base=sp-n-1;
	const char* r=slot(base,g,f->ct,0);
	for(int k=0;k<n;k++) valore(k);
	scrivi(tf("%s = cpl2::rt::nuovo<%s>(%s);",r,cTc(g,f->ct),costanteTipo(testoT(f->ct))));
	for(int k=1;k<=n;k++) {
		if (g=='a') scrivi(tf("%s->append(%s,%d);",r,valEl(f->ct,&st[base+k]),riga));
		else {scrivi(tf("%s->set(%s,%s,%d);",r,chiaveE(&st[base+k]),valEl(f->ct,&st[base+k+1]),riga));k++;}
	}
	sp=base;
	voce* v=spingi('v');
	v->t=g;v->ct=f->ct;v->e=r;
}
// il risultato di una comprensione cresce sotto il giro: il tipo degli elementi si scopre qui
static void aggiungiCompr(int dict){
	voce* r=&st[sp-3-dict];
	if (sp<3+dict || r->k!='v' || !r->ct) no("unbalanced stack");
	voce* v=valore(0);
	const tipoT* el=unisciT(r->ct->el,tipoVoce(v));
	if (el==NULL) no(dict?"a dict with values of different types":"an array with elements of different types");
	const tipoT* ct=nuovoT(r->t,0,1,el);
	if (!stessaClasse(ct,r->ct)) {
		const char* s=slot(sp-3-dict,ct->g,ct,0);
		scrivi(tf("%s = cpl2::rt::cast<%s>(%s);",s,cTc(ct->g,ct),r->e));
		r->e=s;
	}
	r->ct=ct;
	if (dict) scrivi(tf("%s->metti(%s,%s);",r->e,chiaveE(valore(1)),apertoEl(v,el)));
	else scrivi(tf("%s->fondo(%s);",r->e,apertoEl(v,el)));
	sp-=1+dict;
}
static void caricaMetodo(voce* v,const char* op){
	static const char* arrayM[]={"Append","Insert","Remove","Clone",NULL};
	static const char* dictM[]={"Has","Get","Remove","Keys","Clear","Clone",NULL};
	const char** m=v->t=='a'?arrayM:dictM;
	if (strcmp(op,"Values")==0 && v->t=='d') no("'.Values': its result is an array[any]");
	int j;
	for(j=0;m[j] && strcmp(m[j],op)!=0;j++);
	if (m[j]==NULL && strcmp(op,"Len")!=0) no(tf("'.%s' on %s %s",op,artT(v->t),nomeT(v->t)));
	nonNil(v,"load not implemented");
	if (!vivo) return;
	if (m[j]==NULL) {
		voce a=*v;
		sp--;
		spingiCalc('i',0,tf("%s->len()",a.e));
		return;
	}
	v->k='m';v->n=-1;v->nome=op;
}
static void chiamaMetodo(int n,voce* f){
	static const char* pValue[]={"value"};
	static const char* pInsert[]={"index","value"};
	static const char* pIndex[]={"index"};
	static const char* pGet[]={"key","fallback"};
	const char* m=f->nome;
	const tipoT* el=f->ct->el;
	int array=f->t=='a',dove[2]={-1,-1},np=0;
	const char** nomi=pValue;
	if (strcmp(m,"Append")==0) np=1;
	else if (strcmp(m,"Insert")==0) {np=2;nomi=pInsert;}
	else if (strcmp(m,"Remove")==0) {np=1;nomi=array?pIndex:pGet;}
	else if (strcmp(m,"Get")==0) {np=2;nomi=pGet;}
	else if (strcmp(m,"Has")==0) {np=1;nomi=pGet;}
	abbinaArg(n,np,nomi,dove,m);
	voce p[2];
	for(int j=0;j<2;j++) {
		p[j]=j<np && dove[j]>=0?st[dove[j]]:assente();
		if (p[j].k!='v') no("a name used as a value");
	}
	const char* e=f->e;
	const char* k=NULL;
	if (np>0 && strcmp(nomi[0],"index")==0) {
		if (p[0].t!='i' && p[0].t!='N') no(tf("%s %s in '%s: index', that is int!",artT(p[0].t),nomeT(p[0].t),m));
		nonNil(&p[0],tf("%s: index: value nil is not compatible with type int!",m));
		if (!vivo) return;
		k=p[0].e;
	} else if (np>0 && nomi==pGet) {
		nonNil(&p[0],tf("%s: key: value nil is not compatible with type any!",m));
		if (!vivo) return;
		k=chiaveE(&p[0]);
	}
	char t='N';
	int nil=0;
	const tipoT* ct=NULL;
	const char* r=NULL;
	if (strcmp(m,"Append")==0) scrivi(tf("%s->append(%s,%d);",e,valEl(f->ct,&p[0]),riga));
	else if (strcmp(m,"Insert")==0) scrivi(tf("%s->insert(%s,%s,%d);",e,k,valEl(f->ct,&p[1]),riga));
	else if (strcmp(m,"Clear")==0) scrivi(tf("%s->clear(%d);",e,riga));
	else if (strcmp(m,"Has")==0) {t='b';r=tf("%s->has(%s)",e,k);}
	else if (strcmp(m,"Keys")==0) {t='a';ct=nuovoT('a',0,0,nuovoT('s',1,0,NULL));r=tf("%s->keys()",e);cTc(t,ct);}
	else if (strcmp(m,"Clone")==0) {t=f->t;ct=nuovoT(t,0,f->ct->aperto?f->ct->aperto:2,f->ct->el);r=tf("cpl2::rt::clone(%s,%d)",e,riga);}
	else {                                                // Remove, Get
		if (el->g=='z' || el->g=='n') no(tf("'.%s' on a literal without a type",m));
		t=el->g;ct=el->el?conNil(el,0):NULL;nil=el->nil;
		if (strcmp(m,"Remove")==0) r=tf("%s->remove(%s,%d)",e,k,riga);
		else {
			voce* a=&p[1];
			const char* altro=tf("%s()",cTnc(el->g,el,1));
			if (a->t=='N') nil=1;
			else {
				const tipoT* u=a->t==t?unisciT(conNil(el,0),conNil(tipoVoce(a),0)):NULL;
				if (u==NULL) no(tf("'.Get': the fallback is %s %s, the values are %s",artT(a->t),a->ct?testoT(a->ct):nomeT(a->t),testoT(el)));
				if (ct) ct=u;
				if (a->nil) nil=1;
				altro=stessaClasse(u,tipoVoce(a))?a->e:tf("cpl2::rt::cast<%s>(%s)",cTc(u->g,u),a->e);
			}
			r=tf("%s->getOr(%s,%s,%d)",e,k,altro,riga);
		}
		if (!nil) r=tf("%s.v",r);
	}
	sp-=n+1;
	if (t=='N') spingiLit('N',"");
	else spingiCalcT(t,ct,nil,r);
}

// --- il p-code da i a fine

static const char* simbolo(int c){
	switch (c) {
		case P_PLUS: return "+"; case P_MINUS: return "-"; case P_MULT: return "*"; case P_FDIV: return "/";
		case P_MOD: return "mod"; case P_IDIV: return "div"; case P_LT: return "<"; case P_LE: return "<=";
		case P_GT: return ">"; case P_GE: return ">="; case P_EQ: return "="; default: return "<>";
	}
}
static int numero(char t){return t=='i' || t=='f';}
// i due operandi, non nil e confrontabili (o sommabili)
static int operandi(voce* a,voce* b,const char* op){
	nonNil(a,tf("the left operand of %s is nil",op));
	if (!vivo) return 0;
	nonNil(b,tf("the right operand of %s is nil",op));
	return vivo;
}
static void coppia(voce* a,voce* b,const char* op,int ok){
	if (a->ct || b->ct || (a->t!='N' && b->t!='N' && !ok)) no(tf("%s %s %s",nomeT(a->t),op,nomeT(b->t)));
	if (a->t=='b' || b->t=='b') no(tf("%s on a bool",op));
}
static const char* minore(voce* a,voce* b,const char* op){       // a op b, NULL se il cammino finisce qui
	coppia(a,b,op,a->t==b->t || (numero(a->t) && numero(b->t)));
	if (!operandi(a,b,op)) return NULL;
	if (a->t!=b->t) return tf("double(%s) %s double(%s)",a->e,op,b->e);
	return tf("%s %s %s",a->e,op,b->e);
}
// il valore v appartiene all'insieme di tipi m (regole di is)
static const char* appartiene(voce* v,int m){
	int nil=(m&T_NIL)!=0;
	if (v->t=='N') return nil?"true":"false";
	int si=(m&bitT(v->t))!=0;
	if (!v->nil) return si?"true":"false";
	if (si) return nil?"true":tf("%s.ok",v->e);
	return nil?tf("!%s.ok",v->e):"false";
}
static const char* perche(int c){
	switch (c) {
		case P_PRINT: return "'?'";
		case P_PRINT_CONT: return "'?\?'";
		case P_TUPLE: return "tuples";
		case P_DATE_CONST: case P_DATETIME_CONST: case P_TIME_CONST: return "dates and times";
		case P_TRY: return "'try'";
		case P_LOADREF: case P_LOAD_REF_LOCAL: case P_STORE_REF_LOCAL: return "parameters by reference";
		case P_THISMODULE: return "'thismodule'";
		case P_BUILTIN_MOD: return "'builtin'";
		case P_STOREX: return "an assignment to a member";
		case P_NOMI: return "'.Dict'";
		case P_RIBALTA: return "spread arguments";
		default: return tf("%s",pcodetxt[c]?pcodetxt[c]:"p-code");
	}
}

// una sola istruzione, che non e' LINE ne' LABEL
static void istruzione(int i,int fine,int daFunc){
		int c=theP[i].cod;
		const char* op=theP[i].op;
		voce a,b,*v;
		const char* e;
		int x;
		switch (c) {
		case P_PURE: case P_PURE_READ: case P_LOCAL: case P_BEGIN: case P_ENDBEGIN: break;
		case P_INT_CONST: case P_FLOAT_CONST: case P_STR_CONST: case P_TRUE: case P_FALSE: case P_NIL: spingiLetterale(i,0,0); break;
		case P_INT_TYPE: case P_FLOAT_TYPE: case P_BOOL_TYPE: case P_STR_TYPE: case P_ANY_TYPE:
			v=spingi('T');
			v->n=c==P_INT_TYPE?T_I|T_NIL:c==P_FLOAT_TYPE?T_F|T_NIL:c==P_BOOL_TYPE?T_B|T_NIL:c==P_STR_TYPE?T_S|T_NIL:T_I|T_F|T_B|T_S|T_NIL;
			v->lit=c==P_ANY_TYPE;                          // any: nil vi appartiene anche per is
			break;
		case P_NOT_TYPE:
			v=cima(0);
			if (v->k=='T') {v->n&=~T_NIL;v->lit=0;}
			break;
		case P_OR_TYPE: {
			int n=atoi(op),m=0,qualcuno=0;
			for(int k=0;k<n;k++) {
				v=cima(k);
				if (v->k!='T') no(tf("a type test on '%s'",v->nome?v->nome:"a value"));
				if (v->ct) noTipo(i,fine);
				m|=v->n;
				if (v->lit) qualcuno=1;
			}
			sp-=n;
			v=spingi('T');v->n=m;v->lit=qualcuno;
			v->nome="|";
			break;
		}
		case P_ARRAY_TYPE: case P_DICT_TYPE: {
			v=cima(0);
			char g=tipoUno(v);
			if (g==0) noTipo(i,fine);
			int nil=(v->n&T_NIL)!=0;
			const tipoT* el=v->ct?conNil(v->ct,nil):nuovoT(g,nil,0,NULL);
			v->ct=nuovoT(c==P_ARRAY_TYPE?'a':'d',0,0,el);v->n=T_NIL;v->lit=0;
			break;
		}
		case P_TUPLE_TYPE: case P_DATE_TYPE: case P_DATETIME_TYPE: case P_TIME_TYPE:
		case P_FUNC_TYPE: case P_PROC_TYPE: case P_WITH_TYPE: noTipo(i,fine); break;
		case P_CONST:
			x=varCerca(op);
			if (x>=0 && vars[x].ct) no(tf("'%s' is a constant %s",visibile(op),nomeT(vars[x].t)));
			break;
		case P_EMPTY: {                                 // var default (change var-default)
			v=cima(0);
			char t=v->k=='T'?tipoUno(v):0;
			if (t==0) no(tf("the type of '%s' must be int, float, bool, str, or an array or dict of them",visibile(op)));
			if (t=='a' || t=='d') letterale(t,0);
			else spingiLit(t,t=='i'?interoC(0):t=='f'?"0.0":t=='b'?"false":costanteStr(""));
			break;
		}
		case P_VAR: case P_BLOCK_VAR: case P_VAR_STORE: case P_BLOCK_VAR_STORE: {
			int store=c==P_VAR_STORE || c==P_BLOCK_VAR_STORE;
			if (store) a=*valore(0);
			v=cima(store);
			char t=0;
			const tipoT* ct=NULL;
			int nil=1;
			if (strncmp(op,"old.",4)==0 && store) {          // il valore salvato all'inizio: il tipo e' il suo
				t=a.t;ct=a.ct;
				if (t=='N') no("'old' of nil");
			} else if (v->k=='T' && (t=tipoUno(v))!=0) {nil=(v->n&T_NIL)!=0;ct=v->ct;}
			if (t==0) no(tf("the type of '%s' must be int, float, bool, str, or an array or dict of them",visibile(op)));
			x=varDichiara(op,t,ct,nil);
			if (store) {sp--;assegnaVar(x,a);}
			else {
				libera(x);
				if (vars[x].nv) scrivi(tf("%s.ok = false;",vars[x].c));
				vnil[x]=1;
			}
			break;
		}
		case P_LOAD_LOCAL: x=varTrova(op);primaDiLeggere(x);spingiVar(x,i,fine); break;
		case P_LOAD_RESULT:
			if (vResult<0) no("'result' in a proc");
			spingiVar(vResult,i,fine);
			break;
		case P_STORE_LOCAL: case P_STORE_RESULT:
			x=c==P_STORE_LOCAL?varTrova(op):vResult;
			if (x<0) no("'result' in a proc");
			a=*valore(0);
			sp--;
			vars[x].scritta=1;
			assegnaVar(x,a);
			if (!vivo) break;
			if (a.t!='i' || vars[x].t!='f') spingiVar(x,i,fine);
			else *spingi('v')=a;                            // il valore di f := 1 resta un int
			break;
		case P_LOAD: case P_LOAD_MODULE: caricaNome(op,c==P_LOAD_MODULE,daFunc); break;
		case P_STORE: case P_STORE_MODULE: no(tf("'%s' is a module variable",tf("%.*s",(int)strcspn(op," "),op))); break;
		case P_POP: cima(0);sp--; break;
		case P_PLUS: case P_MINUS: case P_MULT: case P_FDIV: case P_MOD: case P_IDIV: {
			const char* s=simbolo(c);
			b=*valore(0);a=*valore(1);
			int num=numero(a.t) && numero(b.t);
			coppia(&a,&b,s,num?c!=P_IDIV || (a.t=='i' && b.t=='i'):c==P_PLUS && a.t=='s' && b.t=='s');
			if (!operandi(&a,&b,s)) break;
			sp-=2;
			if (a.t=='s') spingiCalc('s',0,tf("%s + %s",a.e,b.e));
			else if (a.t=='i' && b.t=='i' && c==P_FDIV) spingiCalc('f',0,tf("cpl2::rt::fquo(%s,%s,%d)",a.e,b.e,riga));
			else if (a.t=='i' && b.t=='i')
				spingiCalc('i',0,tf("cpl2::rt::%s(%s,%s,%d)",c==P_PLUS?"add":c==P_MINUS?"sub":c==P_MULT?"mul":c==P_MOD?"rem":"quo",a.e,b.e,riga));
			else if (c==P_MOD) spingiCalc('f',0,tf("cpl2::mate::Mod(double(%s),double(%s))",a.e,b.e));
			else spingiCalc('f',0,tf("double(%s) %s double(%s)",a.e,s,b.e));
			break;
		}
		case P_UMINUS:
			a=*valore(0);
			if (a.t=='b' || a.t=='s' || a.ct) no(tf("unary - on %s %s",artT(a.t),nomeT(a.t)));
			nonNil(&a,"the operand of unary - is nil");
			if (!vivo) break;
			sp--;
			if (a.lit && theP[i-1].cod==P_INT_CONST && strcmp(a.e,"INT64_MIN")!=0) spingiLit('i',interoC(-strtoll(theP[i-1].op,NULL,10)));
			else if (a.t=='i') spingiCalc('i',0,tf("cpl2::rt::sub(0,%s,%d)",a.e,riga));
			else spingiCalc('f',0,tf("-(%s)",a.e));
			break;
		case P_LT: case P_LE: case P_GT: case P_GE:
			b=*valore(0);a=*valore(1);
			e=minore(&a,&b,simbolo(c));
			if (e==NULL) break;
			sp-=2;
			spingiCalc('b',0,e);
			break;
		case P_LT_LT: case P_LE_LT: case P_LT_LE: case P_LE_LE: {
			voce d=*valore(0);
			b=*valore(1);a=*valore(2);
			const char* e1=minore(&a,&b,c==P_LT_LT || c==P_LT_LE?"<":"<=");
			if (e1==NULL) break;
			e=minore(&b,&d,c==P_LT_LT || c==P_LE_LT?"<":"<=");
			if (e==NULL) break;
			sp-=3;
			spingiCalc('b',0,tf("%s && %s",e1,e));
			break;
		}
		case P_EQ: case P_NE:
			b=*valore(0);a=*valore(1);
			if (a.t!='N' && b.t!='N' && ((a.ct && b.ct) || (a.t!=b.t && !(numero(a.t) && numero(b.t))))) no(tf("%s %s %s",nomeT(a.t),simbolo(c),nomeT(b.t)));
			if (a.t=='N' || b.t=='N') {
				voce* y=a.t=='N'?&b:&a;
				e=y->t=='N'?"true":y->nil?tf("!%s.ok",y->e):"false";
			} else if (a.nil || b.nil) e=tf("cpl2::rt::eq(%s,%s)",a.e,b.e);
			else if (a.t!=b.t) e=tf("double(%s) == double(%s)",a.e,b.e);
			else e=tf("%s == %s",a.e,b.e);
			sp-=2;
			spingiCalc('b',0,c==P_EQ?e:tf("!(%s)",e));
			break;
		case P_NOT:
			a=*valore(0);
			if (a.t!='b' && a.t!='N') no(tf("not on %s",nomeT(a.t)));
			nonNil(&a,"not with a non boolean expression");
			if (!vivo) break;
			sp--;
			spingiCalc('b',0,tf("!%s",a.e));
			break;
		case P_IF_AND: case P_IF_OR:
			v=valore(0);
			if (v->t!='b' && v->t!='N') no(tf("%s on %s",c==P_IF_AND?"and":"or",nomeT(v->t)));
			nonNil(v,c==P_IF_AND?"and with a non boolean expression":"or with a non boolean expression");
			if (!vivo) break;
			saltaSe(tf("%s%s",c==P_IF_AND?"!":"",v->e),atoi(op));
			sp--;
			break;
		case P_IF_FALSE:
			a=*valore(0);
			if (a.t!='b' && a.t!='N') no(tf("a condition that is %s %s",artT(a.t),nomeT(a.t)));
			nonNil(&a,"the condition is not a bool: nil");
			if (!vivo) break;
			sp--;
			saltaSe(tf("!%s",a.e),atoi(op));
			break;
		case P_GOTO: salta(atoi(op)); break;
		case P_IS: case P_CASE_TYPE: {
			b=*cima(0);
			if (b.k!='T') no(tf("a type test on '%s'",b.nome?b.nome:"a value"));
			a=*cima(1);
			if (b.ct || (a.k=='v' && a.ct)) {
				char g=a.k=='v' && a.ct?a.t:b.ct->g;
				no(tf("a type test on %s %s",artT(g),nomeT(g)));
			}
			int m=b.n;
			if (!b.lit) m&=~T_NIL;                          // per is nil sta solo in any
			sp--;
			v=valore(0);
			e=appartiene(v,m);
			if (c==P_IS) {sp--;spingiCalc('b',0,e);}
			else if (strcmp(e,"false")!=0) {
				if (strcmp(e,"true")==0) salta(atoi(op)); else saltaSe(e,atoi(op));
			}
			break;
		}
		case P_CASE:
			b=*valore(0);
			sp--;
			v=valore(0);
			if (v->ct) no(tf("a switch on %s %s",artT(v->t),nomeT(v->t)));
			e=NULL;
			if (b.t=='N') e=v->t=='N'?"true":v->nil?tf("!%s.ok",v->e):NULL;
			else if (v->t==b.t) e=v->nil?tf("%s.ok && %s.v == %s",v->e,v->e,b.e):tf("%s == %s",v->e,b.e);
			if (e) saltaSe(e,atoi(op));
			break;
		case P_FOR_TO: case P_FOR_DOWNTO: {
			const char* n=visibile(op);
			voce passo=*valore(0);
			b=*valore(1);a=*valore(2);
			x=varTrova(op);
			if ((a.t!='i' && a.t!='N') || (b.t!='i' && b.t!='N') || (passo.t!='i' && passo.t!='N')) no("a for whose start, end or step is not an int");
			if (vars[x].t!='i') no(tf("the for variable '%s' is not an int",n));
			const char* m=tf("%s: for start, end and step must be int",n);
			nonNil(&a,m);if (vivo) nonNil(&b,m);if (vivo) nonNil(&passo,m);
			if (!vivo) break;
			int neg=strncmp(passo.e,"INT64_C(-",9)==0 || strcmp(passo.e,"INT64_MIN")==0;
			if (!(passo.lit && strcmp(passo.e,"INT64_C(0)")!=0 && neg==(c==P_FOR_DOWNTO)))     // un passo scritto giusto non si controlla
			scrivi(tf("if (%s %s 0) cpl2::rt::err(%d,\"%s: the for step with %s\");",passo.e,c==P_FOR_TO?"<=":">=",riga,n,
			          c==P_FOR_TO?"to must be positive":"downto must be negative"));
			// restano fine e passo, un posto piu' in basso; l'inizio va nella variabile
			// prima la variabile: l'inizio puo' stare nel posto dove va la fine (for i := -n to n). Una fine o un
			// passo che leggono la variabile sono copiati da assegnaVar nei loro posti
			*valore(1)=b;*valore(0)=passo;
			vars[x].scritta=1;
			assegnaVar(x,a);
			b=*valore(1);passo=*valore(0);
			sp-=3;
			voce* q=spingi('v');*q=b;
			if (!b.lit) materializzaDa(sp-1,&b);
			q=spingi('v');*q=passo;
			if (!passo.lit) materializzaDa(sp-1,&passo);
			break;
		}
		case P_FOR_TEST: {
			a=*valore(0);
			if (a.t!='i' && a.t!='N') no("a for variable that is not an int");
			nonNil(&a,"the for variable must be int");
			if (!vivo) break;
			sp--;
			voce* passo=valore(0);
			b=*valore(1);
			if (passo->lit) e=tf("%s %s %s",a.e,strncmp(passo->e,"INT64_C(-",9)==0 || strcmp(passo->e,"INT64_MIN")==0?"<":">",b.e);
			else e=tf("%s > 0 ? %s > %s : %s < %s",passo->e,a.e,b.e,a.e,b.e);
			saltaSe(e,atoi(op));
			break;
		}
		case P_FOR_NEXT: {
			x=varTrova(op);
			b=*valore(0);
			legge(x);
			voce y=assente();
			y.t='i';y.nil=vnil[x];y.var=x;
			y.e=vars[x].nv && !vnil[x]?tf("%s.v",vars[x].c):vars[x].c;
			nonNil(&y,tf("%s: the for variable must be int",visibile(op)));
			scrivi(tf("%s = cpl2::rt::add(%s,%s,%d);",vars[x].c,y.e,b.e,riga));
			break;
		}
		case P_NAMEDPARM: v=spingi('A');v->nome=op; break;
		case P_LOADX:
			v=cima(0);
			if (v->k=='M') {
				sp--;
				if (strcmp(op,"Pi")==0 || strcmp(op,"PI")==0 || strcmp(op,"E")==0 || strcmp(op,"Inf")==0) {spingiLit('f',tf("cpl2::mate::%s",op));break;}
				x=biCerca('m',op);
				if (x<0) no(tf("'math.%s'",op));
				v=spingi('B');v->n=x;v->nome=tf("math.%s",op);
				break;
			}
			v=valore(0);
			if (strcmp(op,"Print")==0) {                  // change metodo-print: il testo, come Str; n=-2 lo dice a P_CALL
				nonNil(v,"load not implemented");
				if (!vivo) break;
				v->k='m';v->n=-2;v->nome=op;v->lit=0;
				break;
			}
			if (v->ct) {caricaMetodo(v,op);break;}
			if (v->t!='s' && v->t!='N') no(tf("'.%s' on %s",op,nomeT(v->t)));
			nonNil(v,"load not implemented");
			if (!vivo) break;
			if (strcmp(op,"Len")==0) {
				a=*v;
				sp--;
				spingiCalc('i',0,tf("cpl2::rt::in(%d,[&]{return cpl2::testo::Len(%s);})",riga,a.e));
				break;
			}
			x=biCerca('s',op);
			if (x<0) no(tf("'.%s'",op));
			v->k='m';v->n=x;v->nome=op;v->lit=0;
			break;
		case P_CALL: {
			int n=atoi(op);
			const char* flag=op+strcspn(op," ");
			if (strchr(flag,'S')) no("spread arguments");
			voce f=*cima(n);
			if (f.k=='F') chiamaNativa(n,f.n,strchr(flag,'P')!=NULL);
			else if (f.k=='B') chiamaBuiltin(n,f.n,NULL);
			else if (f.k=='m' && f.n==-2) {
				abbinaArg(n,0,NULL,NULL,"Print");
				sp-=n+1;
				spingiCalc('s',0,tf("cpl2::rt::print(%s)",f.e));
			}
			else if (f.k=='m' && f.ct) chiamaMetodo(n,&f);
			else if (f.k=='T' && f.ct) costruttore(n,&f);
			else if (f.k=='m') chiamaBuiltin(n,f.n,f.e);
			else no(tf("a call of '%s'",f.nome?f.nome:"a value"));
			break;
		}
		case P_RAISE:
			if (atoi(op)==0) no("'raise' without a value");
			b=*valore(0);
			a=atoi(op)==2?*valore(1):b;
			if (a.ct) no(tf("%s %s in 'raise'",artT(a.t),nomeT(a.t)));
			scrivi(tf("cpl2::rt::lancia(%d,%s,%s);",riga,a.t=='N'?"cpl2_value{}":tf("cpl2::rt::valore(%s)",a.e),
			          b.t=='N'?"\"nil\"":tf("cpl2::rt::print(%s)",b.e)));
			vivo=0;
			break;
		case P_ASSERT: case P_ASSUME: case P_PRE: case P_POST: case P_INVARIANT: {
			const char* n=c==P_PRE?"pre":c==P_POST?"post":c==P_ASSUME?"assume":c==P_INVARIANT?"invariant":"assert";
			int conMsg=atoi(op)==2;
			if (conMsg) b=*valore(0);
			a=*valore(conMsg);
			if (a.t!='b' && a.t!='N') no(tf("a condition of %s that is not a bool",n));
			nonNil(&a,tf("%s: the condition is not a bool%s",n,c==P_INVARIANT?": nil":""));
			if (!vivo) break;
			sp-=1+conMsg;
			if (!conMsg) scrivi(tf("if (!%s) cpl2::rt::err(%d,\"%s failed\");",a.e,riga,n));
			else scrivi(tf("if (!%s) cpl2::rt::err(%d,\"%s: \"+%s);",a.e,riga,n,b.t=='N'?"std::string(\"nil\")":tf("cpl2::rt::print(%s)",b.e)));
			break;
		}
		case P_ARRAY: letterale('a',atoi(op)); break;
		case P_DICT: letterale('d',atoi(op)); break;
		case P_SLICE: case P_MULTISLICE: indicizza(c==P_SLICE?1:atoi(op)); break;
		case P_STORESLICE: case P_MULTISTORESLICE: assegnaEl(c==P_STORESLICE?1:atoi(op),soloPop(i,fine)); break;
		case P_FOREACH_INIT:
			if (atoi(op)==2) no("'for each' on two collections");
			v=valore(0);
			if (v->t!='N' && !v->ct) no(tf("'for each' on %s %s",artT(v->t),nomeT(v->t)));
			nonNil(v,"for each on a non-iterable value: nil");
			if (!vivo) break;
			e=slotNome(sp-1,tf("it_%s",codiceT(v->t,v->ct)),tf("cpl2::rt::giro%c<%s>",v->t=='a'?'A':'D',cTc(v->ct->el->g,v->ct->el)));
			scrivi(tf("%s.inizia(%s);",e,v->e));
			v->k='I';v->e=e;v->var=v->n=v->n2=-1;
			break;
		case P_FOREACH_VAR: case P_FOREACH_KEY:
			x=varTrova(op);
			vars[x].scritta=1;
			if (c==P_FOREACH_VAR) cima(0)->n=x; else cima(0)->n2=x;
			break;
		case P_FOREACH_NEXT: {
			a=*cima(0);
			saltaSe(tf("!%s.avanti(%d)",a.e,riga),atoi(op));
			voce y=assente();
			const tipoT* el=a.ct->el;
			if (el->g!='z') {
				y.t=el->g;y.nil=el->nil;y.ct=el->el?conNil(el,0):NULL;
				y.e=tf(y.nil?"%s.v":"%s.v.v",a.e);
			}
			assegnaVar(a.n,y);
			if (!vivo || a.n2<0) break;
			y=assente();
			y.t=a.t=='a'?'i':'s';y.e=tf("%s.k",a.e);
			assegnaVar(a.n2,y);
			break;
		}
		case P_COMPR_APPEND: aggiungiCompr(atoi(op)==2); break;
		default: no(perche(c));
		}
}
// start max (change start-max-veloce): per una variabile locale thread[T] che serve solo per Result e Join. Il resto lo fa
// l'interprete, in un corpo misto
typedef struct {const char* nome;const char* c;char t;int nil;} filoT;
static filoT theFiliT[100];
static int nFiliT=0;
static int filoCerca(const char* op){
	int l=(int)strcspn(op," ");
	for(int i=0;i<nFiliT;i++) if ((int)strlen(theFiliT[i].nome)==l && strncmp(theFiliT[i].nome,op,l)==0) return i;
	return -1;
}
static void avviaMax(int i,int fine){
	const char* op=theP[i].op;
	int n=atoi(op);
	if (strcmp(op+strcspn(op," ")," M")!=0) no("'start'");
	voce f=*cima(n),m=*cima(n+1);
	if (f.k!='F' || m.k!='v' || m.t!='i') no("'start max' on this func");
	posNativa* p=&thePos[f.n];
	nativa* x=&theNative[f.n];
	for(int j=0;j<x->n;j++) if (contenitoreT(x->tipi[j][0])) no("'start max' with containers");
	if (x->ris[0]==0 || contenitoreT(x->ris[0])) no("'start max' on this func");
	int s=i+1;
	if (theP[s].cod!=P_VAR_STORE && theP[s].cod!=P_BLOCK_VAR_STORE) no("'start max' outside a variable");
	const char* r[2];
	soloTesto=r;
	chiamaNativa(n,f.n,0);
	soloTesto=NULL;
	if (!vivo) return;
	sp--;                                                 // il numero
	if (cima(0)->k!='U') no("'start max' in a variable that is not a thread");
	if (cima(0)->t!=tipoDiFirma(x->ris) || (!cima(0)->nil && nilDiFirma(x->ris))) no("'start max' in a thread of another type");
	p->lanciata=1;
	p->conPre=0;
	for(int j=p->args;j<p->nat;j++) if (theP[j].cod==P_PRE) p->conPre=1;
	int q=filoCerca(theP[s].op);
	if (q<0) {
		if (nFiliT==100) no("too many threads");
		q=nFiliT++;
		theFiliT[q].nome=theP[s].op;theFiliT[q].c=tf("w%s",nomeVarC(theP[s].op));
		theFiliT[q].t=tipoDiFirma(x->ris);theFiliT[q].nil=nilDiFirma(x->ris);
	}
	const char* c=theFiliT[q].c;
	char nc[2010];
	nomeCpp(x->nome,nc);
	if (m.nil) scrivi(tf("cpl2::rt::chk(%s,%d,\"start: max: value nil is not compatible with type int!\");",m.e,riga));
	const char* max=m.nil?tf("%s.v",m.e):m.e;
	const char* pre=p->conPre?tf("cpl2::rt::inTesta(%d,[&]{cpl2_tr::pre::%s(%s);}) || ",riga,nc,r[0]):"";
	const char* sep=*r[0]?",":"";
	scrivi(tf("%s.azzera();",c));
	scrivi(tf("if (cpl2::rt::pieno(cpl2_ferma,%s) || %s!%s.avvia(cpl2_ferma,%s,cpl2_tr::lancio::%s,{%s})) {",max,pre,c,max,nc,r[1]));
	if (p->conPre) scrivi(tf("  try {%s.v = cpl2_tr::testa::%s(%s%s%s.testa);} catch (const cpl2::rt::lancio& l) {if (!%s.testa) cpl2::rt::diTesta(%d,l);%s.errore(cpl2_ferma,l);}",c,nc,r[0],sep,c,c,riga,c));
	else scrivi(tf("  try {%s.v = cpl2_tr::checked::%s(%s);} catch (const cpl2::rt::lancio& l) {%s.errore(cpl2_ferma,l);}",c,nc,r[0],c));
	scrivi("}");
	voce* w=spingi('W');
	w->n=q;
}
static void percorri(int da,int fine,int daFunc){
	for(int i=da;i<fine;i++) {
		int c=theP[i].cod;
		quiPc=i;
		if (c==P_LINE) {riga=atoi(theP[i].op);continue;}
		if (c==P_LABEL) {atterra(atoi(theP[i].op));continue;}
		if (!vivo) continue;
		if (c==P_START && !misto) {avviaMax(i,fine);continue;}
		if (c==P_THREAD_TYPE && !misto) {
			char t=atoi(theP[i].op)==1?tipoUno(cima(0)):0;
			if (t==0 || contenitoreT(t)) no("this thread type");
			cima(0)->nil=(cima(0)->n&T_NIL)!=0;
			cima(0)->k='U';cima(0)->t=t;
			continue;
		}
		if (sp>0 && cima(0)->k=='W' && (c==P_VAR_STORE || c==P_BLOCK_VAR_STORE)) {sp--;continue;}
		if (c==P_LOAD_LOCAL && filoCerca(theP[i].op)>=0) {spingi('W')->n=filoCerca(theP[i].op);continue;}
		if (sp>0 && cima(0)->k=='W' && c==P_LOADX) {
			if (strcmp(theP[i].op,"Result")!=0 && strcmp(theP[i].op,"Join")!=0) no("a method of thread");
			cima(0)->k=theP[i].op[0]=='R'?'R':'J';
			continue;
		}
		if (sp>0 && c==P_CALL && strcmp(theP[i].op,"0")==0 && (cima(0)->k=='R' || cima(0)->k=='J')) {
			filoT* w=&theFiliT[cima(0)->n];
			int j=cima(0)->k=='J';
			sp--;
			if (j) {scrivi(tf("%s.risultato();",w->c));spingiLit('N',"");}
			else spingiCalc(w->t,w->nil,tf("%s.risultato()%s",w->c,w->nil?"":".v"));
			continue;
		}
		istruzione(i,fine,daFunc);
	}
}

// --- una funzione

static const char* tipoParm(const char* t){            // il parametro di body::f e checked::f
	int nil=nilDiFirma(t);
	char c=tipoDiFirma(t);
	if (!nil && c!='s' && !contenitoreT(c)) return cT(c);
	return tf("const %s&",cTnc(c,contenitoreT(c)?tipoTesto(t):NULL,nil));
}
static int variante=0;                                // dei contratti: 0 checked; 1 testa, che dice quando i pre sono passati; 2 solo i pre
static const char* firmaC(nativa* x){
	char n[2010];
	const char* s=tf("%s(",nomeCpp(x->nome,n));
	for(int j=0;j<x->n;j++) s=tf("%s%s%s p_%s",s,j?",":"",tipoParm(x->tipi[j]),x->parm[j]);
	return tf("%s%s)",s,variante==1?x->n?",bool& testa":"bool& testa":"");
}

static void inizio(int k){
	nativa* x=&theNative[k];
	corpo.n=0;
	if (corpo.t) corpo.t[0]='\0';
	memset(slotUsato,0,sizeof(slotUsato));
	nSlotC=0;
	sp=0;vivo=1;rigaScritta=-1;cambiato=0;riga=x->riga;
	for(int j=0;j<x->n;j++) {
		int v=varDichiara(x->parm[j],tipoDiFirma(x->tipi[j]),contenitoreT(x->tipi[j][0])?tipoTesto(x->tipi[j]):NULL,nilDiFirma(x->tipi[j]));
		vars[v].parm=1;
		vnil[v]=vars[v].nv=vars[v].declNil;
	}
	vResult=-1;
	if (x->ris[0]) {vResult=varDichiara("result",tipoDiFirma(x->ris),contenitoreT(x->ris[0])?tipoTesto(x->ris):NULL,nilDiFirma(x->ris));vars[vResult].c="v_result";}
	for(int v=0;v<nVars;v++) if (!vars[v].parm) vnil[v]=1;
}
static void azzera(void){nVars=0;nLabs=0;nFiliT=0;}

// il testo della funzione: firma, dichiarazioni (tutte in testa: i goto non le possono saltare), corpo
static const char* componi(nativa* x,const char* ris){
	testoC b={NULL,0,0};
	aggiungi(&b,tf("static %s %s {\n",ris,firmaC(x)));
	for(int v=0;v<nVars;v++) {
		if (vars[v].parm) {
			int rif=(vars[v].t=='s' || vars[v].ct) && !vars[v].scritta;
			aggiungi(&b,tf("  %s%s%s %s=p_%s;\n",rif?"const ":"",cTnc(vars[v].t,vars[v].ct,vars[v].nv),rif?"&":"",vars[v].c,vars[v].nome));
		} else aggiungi(&b,tf("  %s %s{};\n",cTnc(vars[v].t,vars[v].ct,vars[v].nv),vars[v].c));
	}
	for(int k=0;k<MAX_PILA_T;k++) for(int t=0;t<4;t++) for(int n=0;n<2;n++)
		if (slotUsato[k][t][n]) aggiungi(&b,tf("  %s s%d_%s%c{};\n",cTn("ifbs"[t],n),k,n?"n":"","ifbs"[t]));
	for(int i=0;i<nFiliT;i++) aggiungi(&b,tf("  cpl2::rt::filo<%s> %s;\n",cT(theFiliT[i].t),theFiliT[i].c));
	for(int i=0;i<nSlotC;i++) aggiungi(&b,tf("  %s s%d_%s{};\n",theSlotC[i].tipo,theSlotC[i].k,theSlotC[i].nome));
	if (corpo.t && strstr(corpo.t,"cpl2_tr::checked::")) aggiungi(&b,"  cpl2::rt::giro(cpl2_ferma);\n");   // una ricorsione non ha cicli
	if (corpo.t) aggiungi(&b,corpo.t);
	aggiungi(&b,"}\n");
	return tieni(b.t);
}

// change oggetti-cpp: metodi, generici e altri tipi nella firma vogliono un corpo misto
static void soloSemplici(int k){
	nativa* x=&theNative[k];
	int altro=strchr(x->nome,'.')!=NULL || x->partipo!=NULL || strcmp(x->ris,"any")==0;
	for(int j=0;j<x->n;j++) altro|=strcmp(x->tipi[j],"any")==0;
	if (altro) no("it uses objects");
}

// il corpo cpl2 di una native auto; NULL (e theMotivo, theRigaNo) se non si traduce
static const char* traduciCorpo(int k){
	nativa* x=&theNative[k];
	posNativa* p=&thePos[k];
	const char* volatile ris=NULL;
	if (setjmp(theNo)) return NULL;
	soloSemplici(k);
	azzera();
	do {
		inizio(k);
		percorri(p->nat+1,p->fineCorpo,p->func);
		ris="void";
		if (vResult>=0) {
			if (vivo) {legge(vResult);ris=cTnc(vars[vResult].t,vars[vResult].ct,vnil[vResult]);}
			else ris=cTc(vars[vResult].t,vars[vResult].ct);
			if (vivo) scrivi(tf("return v_result%s;",vars[vResult].nv && !vnil[vResult]?".v":""));
		}
	} while (cambiato);
	// un post legge il valore che il parametro ha alla fine: con la libreria l'interprete non lo conosce
	for(int i=p->fineCorpo;i<p->fine;i++) {
		if (theP[i].cod==P_LINE) riga=atoi(theP[i].op);
		if (theP[i].cod!=P_LOAD_LOCAL) continue;
		int v=varCerca(theP[i].op);
		if (v>=0 && vars[v].parm && vars[v].scritta) no(tf("a post reads '%s', that the body assigns",vars[v].nome));
		if (v>=0 && !vars[v].parm && strncmp(vars[v].nome,"old.",4)!=0) no(tf("a post reads '%s', a variable of the body",vars[v].nome));
	}
	return componi(x,ris);
}

// la funzione per le chiamate dagli altri corpi: pre, corpo, post, come una chiamata in cpl2
static const char* traduciContratti(int k,const char* ns){
	nativa* x=&theNative[k];
	posNativa* p=&thePos[k];
	const char* volatile ris=NULL;
	char n[2010];
	if (setjmp(theNo)) return NULL;
	soloSemplici(k);
	azzera();
	do {
		inizio(k);
		percorri(p->args+1,p->nat,p->func);
		if (variante==2) continue;
		if (vivo && variante==1) scrivi("testa = true;");
		if (vivo) {
			const char* a="";
			for(int j=0;j<x->n;j++) a=tf("%s%sp_%s",a,j?",":"",x->parm[j]);
			if (x->automatica) a=tf("cpl2_tr::body::%s(%s)",nomeCpp(x->nome,n),a);
			else {
				a="";
				for(int j=0;j<x->n;j++) a=tf("%s%scpl2::rt::opt(p_%s)",a,j?",":"",x->parm[j]);
				a=tf("cpl2::rt::in(%d,[&]{cpl2::rt::aMano g(cpl2_ferma,cpl2_native_library());return ::%s::%s(%s);})",riga,ns,nomeCpp(x->nome,n),a);
			}
			if (vResult>=0) {
				if (!vars[vResult].nv) {vars[vResult].nv=1;cambiato=1;}
				vnil[vResult]=1;
				scrivi(tf("v_result = %s;",a));
			} else scrivi(tf("%s;",a));
		}
		// la riga di un result mai assegnato e' quella dell'ultima LINE, che senza post sta nel corpo
		for(int i=p->nat;i<p->fineCorpo;i++) if (theP[i].cod==P_LINE) riga=atoi(theP[i].op);
		percorri(p->fineCorpo+1,p->fine,p->func);
		ris="void";
		if (vResult>=0) {
			ris=cTnc(vars[vResult].t,vars[vResult].ct,vars[vResult].declNil);
			if (vivo && !vars[vResult].declNil && vnil[vResult])
				scrivi(tf("cpl2::rt::chk(v_result,%d,\"result: value nil is not compatible with type %s\");",riga,x->ris));
			if (vivo) scrivi(vars[vResult].declNil?"return v_result;":"return v_result.v;");
		}
	} while (cambiato);
	return componi(x,variante==2?"void":ris);
}

#include "misto.c"

// un corpo si traduce da solo se si puo'; altrimenti e' misto, e chi lo chiama anche (change oggetti-cpp)
// le func che arrivano a uno start max: dentro un own aperto girano in cpl2, che da' l'errore (vedi collegaNative)
static void leggiAvvii(void){
	int cambia=1;
	while (cambia) {
		cambia=0;
		for(int k=0;k<nNative;k++) {
			posNativa* p=&thePos[k];
			if (p->avvia || p->func<0) continue;
			for(int i=p->func;i<=p->fine && !p->avvia;i++) {
				if (theP[i].cod==P_START && strpbrk(theP[i].op,"M")) p->avvia=1;
				else if (theP[i].cod==P_LOAD || theP[i].cod==P_LOAD_MODULE) {
					int f=natCerca(tf("%.*s",(int)strcspn(theP[i].op," "),theP[i].op));
					p->avvia=f>=0 && thePos[f].avvia;
				}
			}
			cambia|=p->avvia;
		}
	}
}
static void contrattiProva(void){
	int cambia=1;
	while (cambia) {
		cambia=0;
		for(int k=0;k<nNative;k++) {
			if (thePos[k].contratti || thePos[k].func<0) continue;
			if (traduciContratti(k,"")==NULL) {thePos[k].contratti=theMotivo;thePos[k].rigaContratti=theRigaNo;cambia=1;}
		}
	}
}
static void scegliModo(void){
	int cambia=1;
	nCost=0;nTipi=0;usaContenitori=0;nRighe=0;theRighe=NULL;
	misto=0;
	leggiAvvii();
	while (cambia) {
		cambia=0;
		contrattiProva();
		for(int k=0;k<nNative;k++) {
			if (!theNative[k].automatica || thePos[k].misto || thePos[k].func<0) continue;
			if (traduciCorpo(k)==NULL) {thePos[k].misto=1;thePos[k].contratti="it uses objects";cambia=1;}
		}
	}
	leggiSchema();
}

// fine del sorgente, prima di scriverlo: mette l'impronta nell'operando di NATIVE, al posto degli zeri
static void improntePcode(void){
	pcodeLeggi(0);
	scegliModo();
	for(int k=0;k<nNative;k++) {
		if (!theNative[k].automatica || thePos[k].func<0) continue;
		elenco visti={NULL,0};
		theH=2166136261u;
		ordine(&visti,theNative[k].nome);
		for(int j=0;j<visti.n;j++) {
			int f=natCerca(visti.v[j]);
			hashFunz(f,&visti,!theNative[f].automatica);
		}
		free(visti.v);
		if (thePos[k].misto) {hashSchema();sprintf(theNative[k].impronta," #m%07x",theH&0xfffffffu);}
		else sprintf(theNative[k].impronta," #%08x",theH);
		istr* x=&theP[thePos[k].nat];
		int l=(int)strlen(x->op);
		if (l>10 && strcmp(x->op+l-10," #00000000")==0) memcpy(emit_buf+x->pos+1+l-10,theNative[k].impronta,10);
	}
}

static void sorgenteLeggi(const char* path){
	FILE* f=fopen(path,"r");
	char buf[2000];
	nRighe=0;
	theRighe=NULL;
	if (f==NULL) return;
	int cap=0;
	while (fgets(buf,sizeof(buf),f)) {
		if (nRighe==cap) {cap=cap?cap*2:256;theRighe=realloc(theRighe,cap*sizeof(char*));}
		for(char* p=buf;*p;p++) if (*p=='\r' || *p=='\n') *p='\0';
		theRighe[nRighe++]=tf("%s",buf);
	}
	fclose(f);
}

// traduce tutte le native auto. Ritorna il numero di quelle che non si traducono (con la diagnostica);
// altrimenti in *out il C++ da mettere nel raccordo
static int traduciTutte(const char* sorgente,const char* ns,const char** out){
	int errori=0,misti=0;
	testoC b={NULL,0,0};
	const char** corpi=(const char**)tieni(calloc(nNative+1,sizeof(char*)));
	const char** contr=(const char**)tieni(calloc(nNative+1,sizeof(char*)));
	const char* (*varianti)[2]=(const char* (*)[2])tieni(calloc(nNative+1,sizeof(*varianti)));
	nCost=0;nTipi=0;usaContenitori=0;
	sorgenteLeggi(sorgente);
	misto=0;
	for(int k=0;k<nNative;k++) thePos[k].lanciata=0;      // lo dicono i corpi tradotti davvero, non le prove
	for(int k=0;k<nNative;k++) if (thePos[k].contratti==NULL) contr[k]=traduciContratti(k,ns);
	for(int k=0;k<nNative;k++) misti|=thePos[k].misto;
	if (misti) errori+=traduciMisti(corpi,contr);
	for(int k=0;k<nNative;k++) {
		if (!theNative[k].automatica || thePos[k].misto) continue;
		corpi[k]=traduciCorpo(k);
		if (corpi[k]==NULL) {
			fprintf(stderr,"%s:%d: native '%s': cannot translate: %s\n",srcFile?srcFile:"",theRigaNo,theNative[k].nome,theMotivo);
			errori++;
		}
	}
	if (errori==0) {
		aggiungi(&b,"namespace cpl2_tr {\n");
		for(int i=0;i<nCost;i++) aggiungi(&b,tf("static const std::string k%d(%s,%d);\n",i,cStringa(theCost[i]),(int)strlen(theCost[i])));
		for(int i=0;i<nTipi;i++) aggiungi(&b,tf("static const cpl2::rt::tipoR* const t%d=cpl2::rt::tipo(\"%s\");\n",i,theTipi[i]));
		aggiungi(&b,"// the call of a func with its contracts\nnamespace checked {\n");
		for(int k=0;k<nNative;k++) if (contr[k]) {
			nativa* x=&theNative[k];
			if (thePos[k].misto) {aggiungi(&b,tf("static %s %s;\n",risM(x,0),firmaM(k)));continue;}
			aggiungi(&b,tf("static %s %s;\n",x->ris[0]?cTnc(tipoDiFirma(x->ris),contenitoreT(x->ris[0])?tipoTesto(x->ris):NULL,nilDiFirma(x->ris)):"void",firmaC(x)));
		}
		aggiungi(&b,"}\n");
		for(int k=0;k<nNative;k++) if (thePos[k].lanciata) {      // change start-max-veloce
			nativa* x=&theNative[k];
			char n[2010];
			const char* a="";
			nomeCpp(x->nome,n);
			for(int j=0;j<x->n;j++) {
				char g=tipoDiFirma(x->tipi[j]);
				a=tf("%s%scpl2::rt::da<%s>::get(a[%d])",a,j?",":"",cTn(g,nilDiFirma(x->tipi[j])),j);
			}
			aggiungi(&b,"// for 'start max'\nnamespace lancio {\n");
			aggiungi(&b,tf("static void %s(const cpl2_call* c,const cpl2_value* a){cpl2::rt::guardia(c,[&]{cpl2::rt::dai(c,cpl2_tr::checked::%s(%s));});}\n}\n",n,n,a));
			if (!thePos[k].conPre) continue;
			for(variante=1;variante<=2;variante++) {
				const char* s=traduciContratti(k,ns);
				if (s) varianti[k][variante-1]=s; else errori++;
				aggiungi(&b,tf("namespace %s {static %s %s;}\n",variante==1?"testa":"pre",variante==2?"void":cTn(tipoDiFirma(x->ris),nilDiFirma(x->ris)),firmaC(x)));
			}
			variante=0;
		}
		aggiungi(&b,"// the translated bodies\nnamespace body {\n");
		for(int k=0;k<nNative;k++) if (corpi[k] && thePos[k].misto && thePos[k].diretta) aggiungi(&b,tf("static %s %s;\n",risM(&theNative[k],1),firmaM(k)));
		for(int k=0;k<nNative;k++) if (corpi[k]) aggiungi(&b,corpi[k]);
		aggiungi(&b,"}\nnamespace checked {\n");
		for(int k=0;k<nNative;k++) if (contr[k]) aggiungi(&b,contr[k]);
		aggiungi(&b,"}\n");
		for(variante=1;variante<=2;variante++) for(int k=0;k<nNative;k++) if (varianti[k][variante-1])
			aggiungi(&b,tf("namespace %s {\n%s}\n",variante==1?"testa":"pre",varianti[k][variante-1]));
		variante=0;
		aggiungi(&b,"}\n");
		*out=tieni(b.t);
	}
	free(theRighe);theRighe=NULL;nRighe=0;
	free(theCost);theCost=NULL;nCost=0;
	free(theTipi);theTipi=NULL;nTipi=0;
	return errori;
}
