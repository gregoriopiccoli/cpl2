// change elaborazione: l'impronta delle domande =? "frase" [ok|ko|ask #impronta].
// QUESTION "<esito|open> <impronta scritta|-> <impronta calcolata> <frase>" sta in testa al corpo della func,
// proc, metodo o blocco begin a cui si riferisce. L'impronta calcolata e' quella di frase, corpo e contratti,
// costanti, tipi, func e proc del modulo nominati (chi ha una sua domanda conta con firma, contratti e frase).
// Si calcola qui, a fine sorgente, sul p-code: fino ad allora al suo posto c'e' il numero della domanda.
// La domanda di una classe (change domande-classi) sta subito dopo la testata: l'impronta copre la classe, con i
// metodi che hanno una domanda ridotti a firma, contratti e frase, e le classi basi dello stesso modulo.
// Usa theP, nomeModulo e gli hash di traduci.c.

typedef struct {elenco etichette,nascosti;} statoH;
static elenco thePos_d;                                 // le posizioni in theP delle dichiarazioni gia' contate

static void dichiarazioneConta(int pos){ordine(&thePos_d,tf("%d",pos));}

static int eEtichetta(int c){
	switch (c) {
		case P_LABEL: case P_EMITEVENT: case P_GOTO: case P_IF_FALSE: case P_IF_TRUE: case P_IF_OR: case P_IF_AND: case P_CASE: case P_CASE_TYPE:
		case P_FOR_TEST: case P_FOREACH_NEXT: case P_ENDTRY: case P_ENDCATCH: case P_TRY: return 1;
	}
	return 0;
}
// un'istruzione nell'impronta. Non contano righe, numeri di etichette e di variabili nascoste, posizioni e il
// modo di leggere un nome del modulo (dichiarato prima o dopo)
static void hashIstr(statoH* h,int c,const char* op){
	if (op==NULL) op="";
	if (c==P_LINE || c==P_PURE_READ || c==P_NATIVE_ARGS || c==P_EFFECTS || c==P_POSTS || c==P_CHECK) return;
	if (c==P_LISKOV && strcmp(op,"1")==0) return;       // change redef-e-liskov: la regola normale non cambia le impronte
	if (c==P_CLASS_WITH || c==P_CLASS_INVARIANT) {       // il numero di riga non conta
		int k=(int)strcspn(op," ");
		if (c==P_CLASS_WITH) k+=1+(int)strcspn(op+k+1," ");
		const char* p=strchr(op+k+1,' ');
		hashS(tf("%d %.*s%s",c,k,op,p?p:""));
		return;
	}
	if (c==P_LOAD_MODULE) c=P_LOAD;
	if (c==P_STORE_MODULE) c=P_STORE;
	hashS(tf("%d",c));
	if (eEtichetta(c)) {
		for(const char* p=op;*p;) {
			int l=(int)strcspn(p," ");
			hashS(tf("%d",ordine(&h->etichette,tf("%.*s",l,p))));
			p+=l;while (*p==' ') p++;
		}
		return;
	}
	if (c==P_OWN) {                                      // change thread-a-turno: senza l'etichetta
		hashS(op+strcspn(op," "));
		return;
	}
	if (c==P_CASE_STATE) {                               // change istruzione-state: l'etichetta e lo stato
		int l=(int)strcspn(op," ");
		hashS(tf("%d%s",ordine(&h->etichette,tf("%.*s",l,op)),op+l));
		return;
	}
	if (c==P_STATE && op[0]=='-') {hashS("-");return;}   // la riga dello switch state non conta
	if (c==P_STR_CONST || c==P_BEGIN) {hashS(op);return;}
	if (c==P_QUESTION) {                                 // solo la frase
		for(int i=0;i<3;i++) op+=strcspn(op," ")+1;
		hashS(op);return;
	}
	if (c==P_NATIVE) {                                   // firma, senza etichetta e impronta
		const char* p=strchr(op,' ');
		const char* q=strstr(op," #");
		hashS(p==NULL?"":q?tf("%.*s",(int)(q-p),p):p);
		return;
	}
	char* n=tf("%s",op);
	if (c==P_LOAD || c==P_STORE || c==P_LOAD_LOCAL || c==P_STORE_LOCAL || c==P_LOAD_REF_LOCAL || c==P_STORE_REF_LOCAL || c==P_CATCH) {
		int l=(int)strcspn(n," ");
		if (c==P_CATCH && n[l]) hashS(tf("%d",ordine(&h->etichette,n+l+1)));
		n[l]='\0';
	}
	char* u=strrchr(n,'.');
	if (u && u[1] && strspn(u+1,"0123456789")==strlen(u+1) && c!=P_FLOAT_CONST) {
		int q=ordine(&h->nascosti,n);
		*u='\0';
		n=tf("%s.%d",n,q);
	}
	hashS(n);
	if (c==P_LOAD || c==P_LOADREF) {
		nomeMod m=nomeModulo(n);
		if (m.genere==N_FUNC || m.genere==N_COST || m.genere==N_COSTCALC || m.genere==N_TIPO) dichiarazioneConta(m.pos);
	}
}
static void hashTratto(int a,int b){
	statoH h;
	memset(&h,0,sizeof(h));
	for(int i=a;i<b;i++) hashIstr(&h,theP[i].cod,theP[i].op);
	free(h.etichette.v);free(h.nascosti.v);
}
// i contratti di una funzione, copiati da corniceChiudi nel formato del .pcd
static void hashTesto(const char* t){
	statoH h;
	memset(&h,0,sizeof(h));
	while (t && *t) {
		int l=(int)strcspn(t,"\n");
		hashIstr(&h,(unsigned char)t[0]-31,tf("%.*s",l-1,t+1));
		t+=l;if (*t) t++;
	}
	free(h.etichette.v);free(h.nascosti.v);
}
static int rigaPrimaDi(int i){while (i>0 && theP[i-1].cod!=P_LINE) i--;return i;}
static int fineFunz(int i){
	while (i<nP && theP[i].cod!=P_ENDFUNC && theP[i].cod!=P_ENDPROC && theP[i].cod!=P_ABSTRACT) i++;
	return i;
}
static int numeroDomanda(const char* op){               // il segnaposto: "<esito> <scritta> <numero> <frase>"
	const char* p=strchr(op,' ');
	p=p?strchr(p+1,' '):NULL;
	return p?atoi(p+1):0;
}
static int fineClasse(int i){
	while (i<nP && theP[i].cod!=P_ENDCLASS) i++;
	return i;
}
static int domandaClasse(int pos){                      // la classe ha una sua domanda
	for(int i=pos;i<nP;i++) switch (theP[i].cod) {
		case P_QUESTION: return 1;
		case P_VAR: case P_FUNC: case P_PROC: case P_EVENT: case P_ENUM: case P_GENERIC_FUNC: case P_ENDCLASS: return 0;
	}
	return 0;
}
// le basi e le classi <I> del modulo: i nomi letti prima di INHERIT e di IMPLEMENTS
static void contaBasi(int pos){
	int da=pos+1;
	for(int i=da;i<nP;i++) switch (theP[i].cod) {
		case P_LOAD: case P_LOAD_LOCAL: case P_LOADX: case P_GENERIC_INST: case P_NOT_TYPE: case P_OR_TYPE: case P_ARRAY_TYPE: case P_GENERATOR_TYPE: case P_THREAD_TYPE:
		case P_DICT_TYPE: case P_TUPLE_TYPE: case P_UMINUS: case P_DATE_CONST: case P_TIME_CONST: case P_DATETIME_CONST: break;
		case P_INHERIT: case P_IMPLEMENTS:
			for(int j=da;j<i;j++) if (theP[j].cod==P_LOAD || theP[j].cod==P_LOAD_LOCAL) {
				nomeMod m=nomeModulo(tf("%.*s",(int)strcspn(theP[j].op," "),theP[j].op));
				if (m.genere==N_CLASSE) dichiarazioneConta(m.pos);
			}
			da=i+1;break;
		case P_LISKOV: da=i+1;break;                         // change redef-e-liskov
		default: if (!eTipo(theP[i].cod) && !eLetterale(theP[i].cod) && theP[i].cod!=P_ANY_TYPE &&
		             theP[i].cod!=P_DATE_TYPE && theP[i].cod!=P_DATETIME_TYPE && theP[i].cod!=P_TIME_TYPE) return;
	}
}
// una classe. Un metodo con una sua domanda conta con firma, contratti e frase; con senzaCorpi (la classe ha una
// domanda, e si sta calcolando quella di un'altra) ogni metodo conta senza il corpo
static void hashClasse(int pos,int senzaCorpi){
	statoH h;
	memset(&h,0,sizeof(h));
	contaBasi(pos);
	const char* classe=tf("%.*s",(int)strcspn(theP[pos].op," "),theP[pos].op);
	int fine=fineClasse(pos);
	for(int i=rigaPrimaDi(pos);i<fine;i++) {
		int c=theP[i].cod;
		if (c==P_CLASSUSE) continue;                         // dipende da che cosa dichiara il modulo
		if (c==P_FUNC || c==P_PROC || c==P_EVENT) {
			int f=fineFunz(i),d=-1;
			for(int k=i;k<f && d<0 && theP[k].cod!=P_BEGIN;k++) if (theP[k].cod==P_QUESTION) d=k;
			if (d>=0 || (senzaCorpi && strchr(theP[i].op,'.')==NULL)) {
				const char* metodo=tf("%s.%s",classe,theP[i].op);
				for(;i<f && theP[i].cod!=P_ENDPARM;i++) hashIstr(&h,theP[i].cod,theP[i].op);
				for(i++;i<f && (theP[i].cod==P_PURE || theP[i].cod==P_STATE_PRE);i++) hashIstr(&h,theP[i].cod,theP[i].op);
				int n=d>=0?numeroDomanda(theP[d].op):0;
				for(int q=nDomande;q>0 && n==0;q--) if (theDomandeMet[q-1] && strcmp(theDomandeMet[q-1],metodo)==0) n=q;
				i=f;
				if (n>0 && n<=nDomande) hashTesto(theDomande[n-1]);
				if (d>=0) hashIstr(&h,P_QUESTION,theP[d].op);
			}
		}
		if (i<fine) hashIstr(&h,theP[i].cod,theP[i].op);
	}
	free(h.etichette.v);free(h.nascosti.v);
}
// una dichiarazione del modulo nominata dal codice della domanda
static void hashDichiarazione(int pos){
	int c=theP[pos].cod;
	if (c==P_CLASS || c==P_GENERIC_CLASS) {hashClasse(pos,domandaClasse(pos));return;}
	if (c!=P_FUNC && c!=P_PROC && c!=P_EVENT) {hashTratto(rigaPrimaDi(pos),pos+1);return;}
	int fine=fineFunz(pos),d=-1,p=pos;
	for(int i=pos;i<fine && d<0 && theP[i].cod!=P_BEGIN;i++) if (theP[i].cod==P_QUESTION) d=i;
	if (d<0) {hashTratto(rigaPrimaDi(pos),fine);return;}
	while (p<fine && theP[p].cod!=P_ENDPARM) p++;
	hashTratto(rigaPrimaDi(pos),p+1);
	int n=numeroDomanda(theP[d].op);
	if (n>0 && n<=nDomande) hashTesto(theDomande[n-1]);
	hashIstr(NULL,P_QUESTION,theP[d].op);
}

// fine del sorgente: mette le impronte al posto dei numeri. Prima di improntePcode, che rilegge il p-code
static void improntaDomande(void){
	if (nDomande==0) return;
	pcodeLeggi(1);
	unsigned* imp=calloc(nP+1,sizeof(unsigned));
	for(int k=0;k<nP;k++) {
		if (theP[k].cod!=P_QUESTION) continue;
		int a=k,b;
		while (a>0 && theP[a].cod!=P_BEGIN && theP[a].cod!=P_FUNC && theP[a].cod!=P_PROC &&
		       theP[a].cod!=P_CLASS && theP[a].cod!=P_GENERIC_CLASS) a--;   // in testa: e' la sua
		theH=2166136261u;
		thePos_d.v=NULL;thePos_d.n=0;
		int classe=theP[a].cod==P_CLASS || theP[a].cod==P_GENERIC_CLASS;
		if (classe) {
			b=a;
			dichiarazioneConta(a);
		} else if (theP[a].cod==P_BEGIN) {
			int prof=0;
			for(b=a;b<nP;b++) {
				if (theP[b].cod==P_BEGIN) prof++;
				if (theP[b].cod==P_ENDBEGIN && --prof==0) break;
			}
		} else {
			b=fineFunz(a);
			dichiarazioneConta(a);                           // la ricorsione non la conta di nuovo
			a=rigaPrimaDi(a);
		}
		int gia=thePos_d.n;
		if (classe) hashClasse(a,0);
		else hashTratto(a,b);
		for(int i=gia;i<thePos_d.n;i++) hashDichiarazione(atoi(thePos_d.v[i]));
		free(thePos_d.v);
		imp[k]=theH;
	}
	for(int k=0;k<nP;k++) {
		if (theP[k].cod!=P_QUESTION) continue;
		const char* p=strchr(theP[k].op,' ');
		p=strchr(p+1,' ')+1;
		char h[12];
		sprintf(h,"%08x",imp[k]);
		memcpy(emit_buf+theP[k].pos+1+(p-theP[k].op),h,8);
	}
	free(imp);
}
