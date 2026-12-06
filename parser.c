#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>

#include "cpl2.h"
#include "pcodes.h"

const char* separators="+-*/%()[]{}!|<>= \t\r\n.:;,@?";
const char* blankchars=" \t\r\n";
const char* numberchars="0123456789";

// percorso del sorgente in compilazione, NULL in modalita' standard input
const char* srcFile=NULL;

// diagnostica su stderr, con il percorso del sorgente come prefisso quando e' noto.
// Tutte le diagnostiche del compilatore passano da qui: scanner, errore di sintassi
// della grammatica e gestione dei file indicati in command line.
void diag(const char* fmt, ...){
	va_list args;
	if (srcFile!=NULL)
		fprintf(stderr,"%s: ",srcFile);
	va_start(args,fmt);
	vfprintf(stderr,fmt,args);
	va_end(args);
}

int getTokenCodeFromString(const char* token){
	switch(token[0]){
		case '>': return(TOK_GT);
		case '<': return(TOK_LT);
		case '(': return(TOK_LPAR);
		case ')': return(TOK_RPAR);
		case '[': return(TOK_LSQ);
		case ']': return(TOK_RSQ);
		case '{': return(TOK_LBR);
		case '}': return(TOK_RBR);
		case '+': return(TOK_PLUS);
		case '-': return(TOK_MINUS);
		case '*': return(TOK_MULT);
		case '/': return(TOK_DIV);
		case '%': return(TOK_MOD);
		case '=': return(TOK_EQ);
		case '?': return(TOK_QUESTIONMARK);
		case '!': return(TOK_NOT);
		case '.': return(TOK_DOT);
		case ',': return(TOK_COMMA);
		case ':': return(TOK_COLON);
		case '|': return(TOK_VBAR);
		case ';': return(TOK_EOL);
		case '@': return(TOK_AT);
		case 'a':
		  if (strcmp(token,"and")==0) return TOK_AND;
		  if (strcmp(token,"array")==0) return TOK_ARRAY;
		  if (strcmp(token,"any")==0) return TOK_ANY;	
		  if (strcmp(token,"abstract")==0) return TOK_ABSTRACT;	  
		  if (strcmp(token,"assert")==0) return TOK_ASSERT;	  
		  if (strcmp(token,"assume")==0) return TOK_ASSUME;	  
		  break;
		case 'b':
		  if (strcmp(token,"bool")==0) return TOK_BOOL;
		  break;  
		case 'c':
		  if (strcmp(token,"class")==0) return TOK_CLASS;
		  if (strcmp(token,"case")==0) return TOK_CASE;
		  if (strcmp(token,"catch")==0) return TOK_CATCH;
		  if (strcmp(token,"const")==0) return TOK_CONST;
		  if (strcmp(token,"clocktime")==0) return TOK_TIME;
		  break;  
		case 'd':
		  if (strcmp(token,"dict")==0) return TOK_DICT;
		  if (strcmp(token,"date")==0) return TOK_DATE;
		  if (strcmp(token,"datetime")==0) return TOK_DATETIME;
		  if (strcmp(token,"downto")==0) return TOK_DOWNTO;
		  if (strcmp(token,"div")==0) return TOK_IDIV;
  		  break;  
		case 'e':
		  if (strcmp(token,"end")==0) return TOK_END;
		  if (strcmp(token,"else")==0) return TOK_ELSE;
		  if (strcmp(token,"each")==0) return TOK_EACH;
		  if (strcmp(token,"enum")==0) return TOK_ENUM;
		  if (strcmp(token,"elseif")==0) return TOK_ELSEIF;
		  if (strcmp(token,"event")==0) return TOK_EVENT;
		  if (strcmp(token,"ensure")==0) return TOK_ENSURE;
		 break;  
		case 'f':
		  if (strcmp(token,"func")==0) return TOK_FUNC;
		  if (strcmp(token,"for")==0) return TOK_FOR;
		  if (strcmp(token,"false")==0) return TOK_FALSE;
		  if (strcmp(token,"from")==0) return TOK_FROM;
		  if (strcmp(token,"float")==0) return TOK_FLOAT;
		  if (strcmp(token,"finally")==0) return TOK_FINALLY;
		  break;  
		case 'i':
		  if (strcmp(token,"int")==0) return TOK_INT;  
		  if (strcmp(token,"if")==0) return TOK_IF;  
		  if (strcmp(token,"iif")==0) return TOK_IIF;  
		  if (strcmp(token,"import")==0) return TOK_IMPORT;  
		  if (strcmp(token,"in")==0) return TOK_IN;  
		  if (strcmp(token,"is")==0) return TOK_IS;  
		  if (strcmp(token,"inherited")==0) return TOK_INHERITED;  
		  if (strcmp(token,"invariant")==0) return TOK_INVARIANT;  
		  if (strcmp(token,"implies")==0) return TOK_IMPLIES;  
		  break;
		case 'l':
		  if (strcmp(token,"local")==0) return TOK_LOCAL;  
		  break;
		case 'm':
		  if (strcmp(token,"mod")==0) return TOK_MOD;  
		  break;
		case 'n':
		  if (strcmp(token,"nil")==0) return TOK_NIL;  
		  if (strcmp(token,"not")==0) return TOK_NOT;  
		  break;
		case 'o':
		  if (strcmp(token,"or")==0) return TOK_OR;
		  if (strcmp(token,"observer")==0) return TOK_OBSERVER;
		  if (strcmp(token,"old")==0) return TOK_OLD;
		  break;
		case 'p':
		  if (strcmp(token,"proc")==0) return TOK_PROC;
		  if (strcmp(token,"pre")==0) return TOK_PRE;
		  if (strcmp(token,"post")==0) return TOK_POST;
		  break;
		case 'r':
		  if (strcmp(token,"repeat")==0) return TOK_REPEAT;
		  if (strcmp(token,"result")==0) return TOK_RESULT;
		  if (strcmp(token,"require")==0) return TOK_REQUIRE;
		  break;
		case 's':
		  if (strcmp(token,"str")==0) return TOK_STR;
		  if (strcmp(token,"switch")==0) return TOK_SWITCH;
		  if (strcmp(token,"step")==0) return TOK_STEP;
		  break;
		case 't':
		  if (strcmp(token,"tuple")==0) return TOK_TUPLE;
		  if (strcmp(token,"to")==0) return TOK_TO;
		  if (strcmp(token,"true")==0) return TOK_TRUE;
		  if (strcmp(token,"type")==0) return TOK_TYPE;
		  if (strcmp(token,"try")==0) return TOK_TRY;
		  if (strcmp(token,"thismodule")==0) return TOK_THISMODULE;
		  if (strcmp(token,"this")==0) return TOK_THIS;
		  break;
		case 'u':
		  if (strcmp(token,"until")==0) return TOK_UNTIL;
		  break;		  
		case 'v':
		  if (strcmp(token,"var")==0) return TOK_VAR;
		  break;		  
		case 'w':
		  if (strcmp(token,"while")==0) return TOK_WHILE;
		  if (strcmp(token,"with")==0) return TOK_WITH;
		  break;		  
		case 'F':
		  if (strcmp(token,"False")==0) return TOK_FALSE;
		  if (strcmp(token,"FALSE")==0) return TOK_FALSE;
		  break;		  
		case 'T':
		  if (strcmp(token,"True")==0) return TOK_TRUE;
		  if (strcmp(token,"TRUE")==0) return TOK_TRUE;
		  break;		  		  
  }
  return TOK_ID;
}

typedef struct scannerStatus{
	const char* line;
	int i,l;
	char nextch;
	char token[2000];
	int tokenCode;	
	// questi due valori devono essere gestiti al di fuori dell'inizializzazione della singola linea
	int longComment; 
	int lineNo;   
	int nPar;
} scannerStatus;

void initScanner(scannerStatus* s){
    s->longComment=0;
    s->lineNo=0;
    s->nPar=0;
}
	
void initScannerLine(scannerStatus* s, const char* line){
	s->line=line;
	s->i=0;
	s->l=strlen(line);
	s->nextch=line[0];
	s->token[0]='\0';
	s->tokenCode=0;
	// longComment, lineNo e nPar non si devono inzializzare, altrimenti si perdono al cambio linea!
}
	
void tokenize(scannerStatus* s){
	int i,l,tokl;
	int tokenCode;
	char nextch,token[2000];
	const char* line;
	line=s->line;
	i=s->i;
	l=s->l;
	nextch=s->nextch;
	token[0]='\0';
    tokl=0;
    tokenCode=0;
    if (s->longComment==1) { 
		// lo scanner è nello stato "commento lungo"
		const char* p=strstr(line,"*/");
		if (p!=NULL){
			// il commento lungo è terminato
			s->longComment=0;
			initScannerLine(s,p+2);
			tokenize(s);
			return;
		} else {
			// il commento lungo continua, si procede alla prossima linea
			s->token[0]='\0';
			s->tokenCode=-1;
			return;			
		}
	}
	// in nextch c'è il prossimo carattere da analizzare, elimina i caratteri blank 
	while(i<l && strchr(blankchars,nextch)!=NULL) nextch=line[++i];
	if (i>=l) { // ha letto tutta la stringa
		s->i=i;
		s->token[0]='\0';
		s->tokenCode=-1;
		return;
	} 
	// potrebbe esserci un commento lungo 
	if (nextch=='/' && line[i+1]=='*') {
		const char* p=strstr(line+i,"*/");
		if (p!=NULL) {
			// il commento lungo finisce nella stessa linea, si riparte come se fosse una nuova stringa
			initScannerLine(s,p+2);
			tokenize(s);
			return;
		} else {
			// il commento lungo continua nelle prossime linee
			s->longComment=1;
			s->token[0]='\0';
			s->tokenCode=-1;
			return;
		}
	}
	// in nextch c'è il prossimo carattere da analizzare non blank
	if (strchr(separators,nextch)!=NULL) { // è un separatore
		token[0]=nextch;
		token[1]='\0';
		//tokl=1; // segnalato da cppcheck
		if ((nextch=='>' || nextch=='<' || nextch==':') && line[i+1]=='=') {
			// caso dei token >=,<=,:=
			token[1]='=';
			token[2]='\0';
			tokenCode=(nextch==':'?TOK_ASSIGN:(nextch=='>'?TOK_GE:TOK_LE));
			i++;
			//tokl=2;
		} else if (nextch=='<' && line[i+1]=='>') {
			// caso del token <>
			token[1]='>';
			token[2]='\0';
			i++;
			//tokl=2; // segnalato da cppcheck
			tokenCode=TOK_NE;
		} else if (nextch=='-' && line[i+1]=='-') {
			// commento in linea --
  		    strcpy(s->token,line+i);
		    s->tokenCode=-1;
		    return;				    
		} else if (nextch=='/' && line[i+1]=='/') {
			// commento in linea --
  		    strcpy(s->token,line+i);
		    s->tokenCode=-1;
		    return;				    
		} else {
			tokenCode=getTokenCodeFromString(token);
			if (nextch=='(' || nextch=='[' || nextch=='{') s->nPar++;
			if (nextch==')' || nextch==']' || nextch=='}') s->nPar--;
		}
		nextch=line[++i];
	} else if (nextch=='"' || nextch=='\'') { // è una stringa
		char stringterm=nextch;
		i++;
		while (i<l && line[i]!=stringterm){  // la cattura fino al corrispondete terminatore
			token[tokl++]=line[i++];
		}
		token[tokl]='\0';
		if (i<l) { // non ha sforato, la stringa è stata chiusa correttamente
			nextch=line[++i];
		} else {
			// ERR: stringa non terminata correttamente sulla stessa linea
			diag("stringa non terminata\n");
		}
		tokenCode=TOK_STR_CONST;
	} else if (nextch=='#') { // costante data: #...#, il token e' il letterale intero
		token[tokl++]=nextch;   // '#'
		nextch=line[++i];
		while (i<l && nextch!='\n' && nextch!='\r'){
			token[tokl++]=nextch;
			if (nextch=='#'){   // '#' di chiusura: lo consuma e si ferma
				nextch=line[++i];
				break;
			}
			nextch=line[++i];
		}
		token[tokl]='\0';
		tokenCode=TOK_DATE_CONST;
		// dopo il letterale serve un separatore; la fine della riga e' valida
		if (nextch!='\0' && nextch!='\n' && nextch!='\r' && strchr(separators,nextch)==NULL)
			diag("costante data terminata male\n");
	} else if (strchr(numberchars,nextch)!=NULL) { // è un numero			
		while (strchr(numberchars,nextch)!=NULL || nextch=='_'){ // legge tutte le cifre che seguono, si possono usare i _ per separare le cifre
			if (nextch!='_') token[tokl++]=nextch; // se non è un _ lo mette nel testo del numero
			nextch=line[++i];
		}
		tokenCode=TOK_INT_CONST;
		// finito il numero, può essere un float
		if (nextch=='.') {
			nextch=line[++i];
			token[tokl++]='.';
			while (strchr(numberchars,nextch)!=NULL || nextch=='_'){ // legge le cifre dopo il punto decimale
				if (nextch!='_') token[tokl++]=nextch;
				nextch=line[++i];
			}
   			tokenCode=TOK_FLOAT_CONST;
		}
		// qui bisogna controllare che nextchar sia un separatore
		// ERR: il numero non è terminato in un separatore
		if (strchr(separators,nextch)==NULL)
			diag("numero terminato male\n");
			//  
		token[tokl]='\0';
	} else {
		while (strchr(separators,nextch)==NULL){ // non + un separatore
			token[tokl++]=nextch; // aggiunge il carattere al token
			i++;                  // sposta in avanti il punto di analisi della stringa
			nextch=line[i];       // mette il prossimo carattere da analizzare in nextch
		}
		// in token c'è quanto ha trovato, in nexttoken c'è il prossimo carattere da analizzare
		token[tokl]='\0'; // termina il token
		tokenCode=getTokenCodeFromString(token);
	}
	//printf("%s %d\n",token,tokenCode);
	s->i=i;
	s->nextch=nextch;
	strcpy(s->token,token);
	s->tokenCode=tokenCode;
}

int GetNextToken(scannerStatus* s,int* tokenCode,char** token){
	tokenize(s);
	*tokenCode=s->tokenCode;
	*token=s->token;
	return s->tokenCode!=-1;
}

#include <stdlib.h>

void dispose(char** value){
	free(*value);
	*value=0;
}

// uno scope del compilatore: i nomi che il contesto ricevera' a runtime, nell'ordine del testo.
// Corpo di func/proc/metodo: parametri e var (il frame). Livello del modulo, in fondo alla pila:
// var, func/proc, class, simboli di import (il contesto del modulo). La posizione di un nome e'
// il suo indice: e' quella che LOAD_LOCAL/STORE_LOCAL e LOAD_MODULE/STORE_MODULE portano
// insieme al nome. Il corpo di una classe e' uno scope "non funzione": li' non si emettono
// accessi posizionali e i nomi non si contano (i campi non stanno nel frame).
#define SCOPE_CLASSE   0
#define SCOPE_FUNZIONE 1
#define SCOPE_MODULO   2
typedef struct scope {
	int funzione;       // SCOPE_FUNZIONE = corpo di func/proc/metodo, SCOPE_MODULO = livello del modulo, SCOPE_CLASSE = corpo di classe
	int n,cap;
	char** nomi;        // nomi del frame, in ordine di posizione (copie, liberate alla chiusura); per una classe i membri
	int nu,capu;
	char** usati;       // solo classe: nomi non locali usati nei metodi, in ordine di primo uso (candidati al blocco)
} scope;

// una classe chiusa in attesa di CLASSUSE: i nomi non locali usati nei suoi metodi che non sono
// suoi membri; a fine sorgente si tengono quelli dichiarati dal modulo e si inserisce
// CLASSUSE alla posizione pos del buffer (subito prima del suo ENDCLASS)
typedef struct classeSospesa {
	int pos;
	int n;
	char** nomi;
} classeSospesa;

typedef struct parserState {
	int labelCnt;
	int errors;
	int lineNo;
	scope* scopi;       // la pila degli scope aperti; in fondo quello del modulo, aperto da parse()
	int nScopi,capScopi;
	classeSospesa* classi; // le classi chiuse, nell'ordine del sorgente (posizioni crescenti)
	int nClassi,capClassi;
	int inWithTipo;     // >0 dentro il predicato with di un tipo: li' this e' il valore controllato
} parserState;

void initParserState(parserState* s){
	s->labelCnt=0;
	s->errors=0;
	s->lineNo=0;
	s->scopi=NULL;
	s->nScopi=0;
	s->capScopi=0;
	s->classi=NULL;
	s->nClassi=0;
	s->capClassi=0;
	s->inWithTipo=0;
}

// aggiunge una copia del nome in coda a un elenco di nomi, se non c'e' gia'
void elencoAggiungi(char*** v,int* n,int* cap,const char* nome){
	for(int i=0;i<*n;i++) if (strcmp((*v)[i],nome)==0) return;
	if (*n==*cap){
		*cap=*cap?*cap*2:8;
		*v=realloc(*v,*cap*sizeof(char*));
	}
	(*v)[*n]=malloc(strlen(nome)+1);
	strcpy((*v)[*n],nome);
	(*n)++;
}

// apre uno scope: SCOPE_FUNZIONE, SCOPE_MODULO o SCOPE_CLASSE
void scopeApri(parserState* s,int funzione){
	if (s->nScopi==s->capScopi){
		s->capScopi=s->capScopi?s->capScopi*2:8;
		s->scopi=realloc(s->scopi,s->capScopi*sizeof(scope));
	}
	scope* sc=&s->scopi[s->nScopi++];
	sc->funzione=funzione;
	sc->n=0;sc->cap=0;sc->nomi=NULL;
	sc->nu=0;sc->capu=0;sc->usati=NULL;
}

// chiude lo scope in cima; senza scope aperti (dopo un errore di sintassi) non fa nulla
void scopeChiudi(parserState* s){
	if (s->nScopi==0) return;
	scope* sc=&s->scopi[--s->nScopi];
	for(int i=0;i<sc->n;i++) free(sc->nomi[i]);
	free(sc->nomi);
	for(int i=0;i<sc->nu;i++) free(sc->usati[i]);
	free(sc->usati);
}

// chiude tutti gli scope rimasti aperti (fine sorgente, anche dopo errori) e libera la pila
void scopeLibera(parserState* s){
	while (s->nScopi>0) scopeChiudi(s);
	free(s->scopi);
	s->scopi=NULL;
	s->capScopi=0;
	for(int c=0;c<s->nClassi;c++){
		for(int i=0;i<s->classi[c].n;i++) free(s->classi[c].nomi[i]);
		free(s->classi[c].nomi);
	}
	free(s->classi);
	s->classi=NULL;
	s->nClassi=0;
	s->capClassi=0;
}

// la posizione del nome in uno scope, -1 se non c'e'
int scopeCerca(scope* sc,const char* nome){
	for(int i=0;i<sc->n;i++) if (strcmp(sc->nomi[i],nome)==0) return i;
	return -1;
}

// la posizione del nome nello scope in cima se e' di funzione o del modulo, altrimenti -1:
// conta solo il corpo corrente, i locali di un corpo esterno restano accessi per nome
int scopePosizione(parserState* s,const char* nome){
	if (s->nScopi==0) return -1;
	scope* sc=&s->scopi[s->nScopi-1];
	if (sc->funzione==SCOPE_CLASSE) return -1;
	return scopeCerca(sc,nome);
}

// la posizione del nome nel modulo, se il codice e' nel corpo di una func/proc del modulo
// (pila esattamente [modulo, funzione]: non un metodo, il cui scope sta sopra quello della
// classe); -1 altrimenti o se il modulo non ha (ancora) dichiarato il nome
int scopePosizioneModulo(parserState* s,const char* nome){
	if (s->nScopi!=2) return -1;
	if (s->scopi[0].funzione!=SCOPE_MODULO || s->scopi[1].funzione!=SCOPE_FUNZIONE) return -1;
	return scopeCerca(&s->scopi[0],nome);
}

// il corpo corrente aggiunge il nome al suo frame: in coda, se non c'e' gia'
// (a runtime una seconda dichiarazione e' un errore, un import ripetuto non aggiunge nulla)
// Nello scope di una classe registra i membri (servono a escluderli dai nomi bloccati), ma senza
// posizioni: scopePosizione continua a dare -1 per la classe.
void scopeDichiara(parserState* s,const char* nome){
	if (s->nScopi==0) return;
	scope* sc=&s->scopi[s->nScopi-1];
	elencoAggiungi(&sc->nomi,&sc->n,&sc->cap,nome);
}

// il codice e' nel corpo di un metodo: in cima uno scope di funzione con sotto quello di una classe
int scopeInMetodo(parserState* s){
	return s->nScopi>=2 && s->scopi[s->nScopi-1].funzione==SCOPE_FUNZIONE && s->scopi[s->nScopi-2].funzione==SCOPE_CLASSE;
}

typedef struct ifelseif {
	int start;
	int last;
} ifelseif;

typedef struct forloop {
	int start;          // label del test
	int last;           // label di uscita
	char* name;         // variabile di ciclo, liberata alla fine del for
} forloop;

typedef struct foreachloop {
	int start;          // label del test
	int last;           // label di uscita
	char* name;         // variabile del valore
	char* key;          // variabile della chiave, NULL se assente
	int mark;           // comprehension: posizione nel buffer della fine dell'espressione
	int n;              // numero di collezioni: 1, o 2 per la visita parallela (dict comprehension)
} foreachloop;
		
#include "cli.c"
#include "pcodes.c"
#include "emit.c"

// fine del corpo di una classe (lo scope della classe e' in cima): mette tra le classi in sospeso i
// nomi usati nei metodi che non sono membri della classe (anche se dichiarati dopo il metodo),
// con la posizione del buffer dove andra' CLASSUSE, poi emette ENDCLASS e chiude lo scope
void scopeChiudiClasse(parserState* s){
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE){
		scope* sc=&s->scopi[s->nScopi-1];
		if (s->nClassi==s->capClassi){
			s->capClassi=s->capClassi?s->capClassi*2:8;
			s->classi=realloc(s->classi,s->capClassi*sizeof(classeSospesa));
		}
		classeSospesa* c=&s->classi[s->nClassi++];
		c->pos=emit_pos();
		c->n=0;
		c->nomi=NULL;
		int cap=0;
		for(int i=0;i<sc->nu;i++)
			if (scopeCerca(sc,sc->usati[i])<0) elencoAggiungi(&c->nomi,&c->n,&cap,sc->usati[i]);
	}
	emit(P_ENDCLASS);
	scopeChiudi(s);
}

// fine sorgente, scope del modulo ancora aperto e completo: per ogni classe in sospeso tiene i nomi
// dichiarati dal modulo (anche dopo la classe) e, se ne resta qualcuno, inserisce
// "CLASSUSE nome nome ..." alla sua posizione. Dall'ultima alla prima: un inserimento sposta solo
// quello che segue, quindi le posizioni delle classi precedenti restano valide.
void inserisciClassUse(parserState* s){
	if (s->nScopi==0 || s->scopi[0].funzione!=SCOPE_MODULO) return;
	scope* modulo=&s->scopi[0];
	for(int c=s->nClassi-1;c>=0;c--){
		classeSospesa* cl=&s->classi[c];
		int len=0;
		for(int i=0;i<cl->n;i++) len+=strlen(cl->nomi[i])+1;
		char* op=malloc(len+1);
		op[0]='\0';
		for(int i=0;i<cl->n;i++){
			if (scopeCerca(modulo,cl->nomi[i])<0) continue;
			if (op[0]) strcat(op," ");
			strcat(op,cl->nomi[i]);
		}
		if (op[0]){
			int fine=emit_pos();
			emit_s(P_CLASSUSE,op);
			emit_rotate(cl->pos,fine);       // [pos,fine) va dopo la nuova riga
		}
		free(op);
	}
}

// testa del ciclo for each, comune allo statement e alle comprehension: la collezione (o le
// due della visita parallela, n==2) e' gia' sullo stack, la trasforma in iteratore, registra le variabili (liberandone i nomi),
// assegna le due label e apre il ciclo
void foreachTesta(foreachloop* n,parserState* sState){
	if (n->n==2) emit_i(P_FOREACH_INIT,2); else emit(P_FOREACH_INIT);
	emit_s(P_FOREACH_VAR,n->name);
	if (n->key) emit_s(P_FOREACH_KEY,n->key);
	dispose(&n->name);
	if (n->key) dispose(&n->key);
	n->start=sState->labelCnt++;
	n->last=sState->labelCnt++;
	emit_i(P_LABEL,n->start);
	emit_i(P_FOREACH_NEXT,n->last);
}

// lettura/assegnamento di un nome nudo: LOAD_LOCAL/STORE_LOCAL "<nome> <pos>" se e' gia'
// dichiarato nel corpo corrente (o nel modulo, al livello del modulo), LOAD_MODULE/STORE_MODULE
// se il codice e' in una func/proc del modulo e il modulo lo ha gia' dichiarato, altrimenti
// LOAD/STORE per nome
void emitAccessoNome(parserState* s,int pcodeNome,int pcodeLocale,int pcodeModulo,const char* nome){
	int pcode=pcodeLocale;
	int pos=scopePosizione(s,nome);
	if (pos<0 && scopeInMetodo(s)){        // non locale in un metodo: candidato al blocco nella classe
		scope* cl=&s->scopi[s->nScopi-2];
		elencoAggiungi(&cl->usati,&cl->nu,&cl->capu,nome);
	}
	if (pos<0) {pcode=pcodeModulo;pos=scopePosizioneModulo(s,nome);}
	if (pos<0) {emit_s(pcodeNome,nome);return;}
	char* op=malloc(strlen(nome)+16);       // nome, spazio, posizione
	sprintf(op,"%s %d",nome,pos);
	emit_s(pcode,op);
	free(op);
}
void emitLoadNome(parserState* s,const char* nome){emitAccessoNome(s,P_LOAD,P_LOAD_LOCAL,P_LOAD_MODULE,nome);}
void emitStoreNome(parserState* s,const char* nome){emitAccessoNome(s,P_STORE,P_STORE_LOCAL,P_STORE_MODULE,nome);}

// enum: i nomi dei valori si accumulano in una stringa "a1 a2 a3" (allocata, liberata da
// emitEnum); il pcode ENUM ha operando "<nome> <valori>" e il nome entra nello scope corrente
// (posizione nel modulo, membro nella classe)
char* enumAggiungi(char* lista,const char* nome){
	size_t n=lista?strlen(lista):0;
	char* r=realloc(lista,n+strlen(nome)+2);
	if (n>0) r[n++]=' ';
	strcpy(r+n,nome);
	return r;
}
void emitEnum(parserState* s,const char* nome,char* valori){
	char* op=malloc(strlen(nome)+strlen(valori)+2);
	sprintf(op,"%s %s",nome,valori);
	emit_s(P_ENUM,op);
	free(op);
	free(valori);
	scopeDichiara(s,nome);
}

// alias di tipo: il tipo e' gia' sullo stack (il nonterminale type l'ha emesso prima del nome),
// il pcode TYPEDECL lo dichiara col nome; il nome entra nello scope corrente come gli altri
// nomi del modulo (posizione, per LOAD_LOCAL/LOAD_MODULE degli usi successivi)
void emitTipoAlias(parserState* s,const char* nome){
	emit_s(P_TYPEDECL,nome);
	scopeDichiara(s,nome);
}

// this: nel predicato with di un tipo e' il valore controllato (lettura del nome, come prima);
// in un metodo e' l'istanza (THIS); nel corpo di una classe fuori dai metodi e' un errore;
// altrove (modulo, func/proc del modulo) e' il modulo, come thismodule
void emitThis(parserState* s){
	if (s->inWithTipo>0) {emitLoadNome(s,"this");return;}
	if (scopeInMetodo(s)) {emit(P_THIS);return;}
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE){
		diag("this fuori da un metodo nel corpo di una classe at line %d!\n",s->lineNo);
		s->errors++;
		emit(P_THIS);                          // la pila del p-code resta bilanciata; il .pcd non arriva a PCODEEND
		return;
	}
	emit(P_THISMODULE);
}

// validazione calendario gregoriana di una data YYYYMMDD (otto cifre, senza #)
static int dateValida(const char* v){
	if (strlen(v)!=8) return 0;
	for(int i=0;i<8;i++) if (v[i]<'0' || v[i]>'9') return 0;
	int y=(v[0]-'0')*1000+(v[1]-'0')*100+(v[2]-'0')*10+(v[3]-'0');
	int m=(v[4]-'0')*10+(v[5]-'0');
	int d=(v[6]-'0')*10+(v[7]-'0');
	if (m<1 || m>12) return 0;
	int mdays;
	if (m==2){
		int leap=(y%4==0 && (y%100!=0 || y%400==0));
		mdays=leap?29:28;
	} else if (m==4 || m==6 || m==9 || m==11) mdays=30;
	else mdays=31;
	return d>=1 && d<=mdays;
}

// riconosce la parte data di un letterale (body, lunghezza bn, senza #) in una delle quattro
// forme (YYYYMMDD, YYYY-MM-DD, YYYY/MM/DD, YYYY.MM.DD) e ne copia le otto cifre canoniche in
// canon (9 byte). Il separatore deve essere uniforme (vedi D1 del design di date).
static int dataParte(const char* body,size_t bn,char* canon){
	int pos[8];
	if (bn==8){
		for(int i=0;i<8;i++) pos[i]=i;
	} else if (bn==10){
		char sep=body[4];
		if ((sep!='-' && sep!='/' && sep!='.') || body[7]!=sep) return 0;
		int p[8]={0,1,2,3,5,6,8,9};
		for(int i=0;i<8;i++) pos[i]=p[i];
	} else return 0;
	for(int i=0;i<8;i++){
		char c=body[pos[i]];
		if (c<'0' || c>'9') return 0;
		canon[i]=c;
	}
	canon[8]='\0';
	return 1;
}

// riconosce la parte ora (body, lunghezza bn) in una delle sei forme HHMM, HH:MM, HHMMSS,
// HH:MM:SS, HHMMSS.mmm, HH:MM:SS.mmm e ne copia le nove cifre canoniche HHMMSSmmm in canon
// (10 byte), con secondi e millisecondi mancanti a zero. Le lunghezze non coincidono con quelle
// di una data se non per 8 e 10 caratteri, e li' i ':' e il '.' le distinguono.
static int oraParte(const char* body,size_t bn,char* canon){
	// per ogni forma: le posizioni delle cifre (-1 = cifra mancante, vale 0) e i separatori
	static const struct {size_t n; int pos[9]; const char* sep;} forme[]={
		{4, {0,1,2,3,-1,-1,-1,-1,-1}, "    "},
		{5, {0,1,3,4,-1,-1,-1,-1,-1}, "  :  "},
		{6, {0,1,2,3,4,5,-1,-1,-1}, "      "},
		{8, {0,1,3,4,6,7,-1,-1,-1}, "  :  :  "},
		{10,{0,1,2,3,4,5,7,8,9}, "      .   "},
		{12,{0,1,3,4,6,7,9,10,11}, "  :  :  .   "},
	};
	for(size_t f=0;f<sizeof(forme)/sizeof(forme[0]);f++){
		if (forme[f].n!=bn) continue;
		for(size_t i=0;i<bn;i++)                         // i separatori devono essere al loro posto
			if (forme[f].sep[i]!=' ' && body[i]!=forme[f].sep[i]) return 0;
		for(int i=0;i<9;i++){
			int p=forme[f].pos[i];
			char c=p<0?'0':body[p];
			if (c<'0' || c>'9') return 0;
			canon[i]=c;
		}
		canon[9]='\0';
		return 1;
	}
	return 0;
}

// validazione dell'ora canonica HHMMSSmmm: ore 00-23, minuti e secondi 00-59 (niente 24:00 ne'
// secondo intercalare)
static int oraValida(const char* v){
	int h=(v[0]-'0')*10+(v[1]-'0');
	int m=(v[2]-'0')*10+(v[3]-'0');
	int s=(v[4]-'0')*10+(v[5]-'0');
	return h<=23 && m<=59 && s<=59;
}

// emette la costante di un letterale #...#: una data (DATE_CONST YYYYMMDD), un'ora
// (TIME_CONST HHMMSSmmm) o una data e ora separate da uno spazio o da T (DATETIME_CONST
// YYYYMMDDHHMMSSmmm). Un letterale non valido e' segnalato e contato, ma il p-code si emette
// comunque, per tenere bilanciata la pila del parser (vedi D1 del design di date): in forma
// canonica se la forma e' riconosciuta, altrimenti con il testo grezzo.
static void emitDateConst(parserState* s,const char* value){
	size_t n=strlen(value);
	const char* body=value+1;
	size_t bn=n>=2?n-2:0;
	int chiuso=n>=2 && value[0]=='#' && value[n-1]=='#';
	char data[9],ora[10];
	// data e ora: la data compatta (8) o con separatori (10), poi lo spazio o la T
	size_t lungData=0;
	if (chiuso && bn>8 && (body[8]==' ' || body[8]=='T') && dataParte(body,8,data)) lungData=8;
	else if (chiuso && bn>10 && (body[10]==' ' || body[10]=='T') && dataParte(body,10,data)) lungData=10;
	if (lungData){
		char canon[18];
		int forma=oraParte(body+lungData+1,bn-lungData-1,ora);
		if (forma) {strcpy(canon,data);strcat(canon,ora);}
		if (!forma || !dateValida(data) || !oraValida(ora)){
			diag("data e ora non valida: %s\n",value);
			s->errors++;
			emit_s(P_DATETIME_CONST,forma?canon:value);
			return;
		}
		emit_s(P_DATETIME_CONST,canon);
		return;
	}
	if (chiuso && dataParte(body,bn,data)){
		if (!dateValida(data)){
			diag("data non valida: %s\n",value);
			s->errors++;
		}
		emit_s(P_DATE_CONST,data);
		return;
	}
	if (chiuso && oraParte(body,bn,ora)){
		if (!oraValida(ora)){
			diag("ora non valida: %s\n",value);
			s->errors++;
		}
		emit_s(P_TIME_CONST,ora);
		return;
	}
	// forma non riconosciuta: con un ':' e' un'ora scritta male, altrimenti una data
	int ora_=strchr(value,':')!=NULL;
	diag(ora_?"ora non valida: %s\n":"data non valida: %s\n",value);
	s->errors++;
	emit_s(ora_?P_TIME_CONST:P_DATE_CONST,value);
}

#include "cpl2.c"

int stackLevel(yyParser* p){
    yyStackEntry* t=p->yytos;            
    const yyStackEntry* s=p->yystack; 
    //printf("yytos: %d %d\n",t->stateno,t->major);      
    //printf("yyend: %d %d\n",s->stateno,s->major);      
    int n=0;while(t>s) {t--;n++;}     
    //printf("stk: %d \n",n);
	return n;
}

int parse(FILE* f){
	// parte mia
	initpcodetxt();
	emit_asm=0;
	emit_ver("0.0.1");
    char line[2000];
    // se il file e' vuoto la prima fgets fallisce: senza questo controllo line
    // resterebbe non inizializzata e verrebbe trattata come una stringa
    if (fgets(line,2000,f)==NULL) line[0]='\0';
    scannerStatus s;
    initScanner(&s);
    initScannerLine(&s,line);
    //int stkl;
    // parte lemon
    char* sToken=0;
    int hTokenId;
    yyParser *pParser;
    parserState sState;
    pParser = ParseAlloc(malloc);
    initParserState(&sState);
    scopeApri(&sState,SCOPE_MODULO);       // il livello del modulo: i suoi nomi hanno posizioni come un frame
    //ParseTrace(stdout,"TRACE:");
    while (!feof(f) && strcmp(line,"eof\n")!=0 && strcmp(line,"EOF\n")!=0) {
	  // setta il numero di riga per riportare la posizione degli errori
	  s.lineNo++;
	  sState.lineNo++;
	  emit_line(s.lineNo,line);
	  // inizializza la linea
      initScannerLine(&s,line);		
      while (GetNextToken(&s, &hTokenId, &sToken)){
        //printf("token = %s\n",sToken);
		// i token che devono essere stampati sul p-code vanno salvati in memoria, possono essere processati dopo il prossimo token
        if (hTokenId==TOK_INT_CONST || hTokenId==TOK_STR_CONST || hTokenId==TOK_FLOAT_CONST || hTokenId==TOK_DATE_CONST || hTokenId==TOK_ID) {
		  char* sss=malloc(strlen(sToken)+1);strcpy(sss,sToken);sToken=sss;
	    }
	    Parse(pParser, hTokenId, sToken, &sState);
      }
      //terminata la linea, deve passare alla prossima
      if (s.nPar==0) // il fine linea è sospeso quando le parentesi sono sbilanciate
        Parse(pParser,TOK_EOL,"",&sState);
      //stkl=stackLevel(pParser);
      //if (stkl>3) printf("> ");
      fgets(line,2000,f);
    }
    Parse(pParser, 0, sToken, &sState);
    //stkl=stackLevel(pParser);
    ParseFree(pParser, free );
    inserisciClassUse(&sState);             // CLASSUSE delle classi, ora che i nomi del modulo sono tutti noti
    scopeLibera(&sState);                   // gli scope lasciati aperti da un errore non passano al sorgente dopo
    // il p-code e' stato accumulato in memoria (vedi emit.c): ora va su emit_out
    emit_flush();
    return sState.errors;
}

// restituisce l'ultimo '.' presente nel solo nome di base del percorso, NULL se
// il nome di base non ne contiene: la directory non viene considerata, quindi
// "dir.d/x" non ha estensione. Usata sia da pcodePath() sia dalla risoluzione del
// sorgente in command line, cosi' la regola sta in un posto solo.
const char* baseDot(const char* path){
	const char* slash=strrchr(path,'/');
	const char* base=slash!=NULL?slash+1:path;  // nome di base
	return strrchr(base,'.');
}

// ricava il percorso del file p-code da quello del sorgente: si toglie
// l'eventuale estensione dal solo nome di base e si accoda ".pcd", quindi la
// directory del sorgente resta conservata (vedi D2 e la specifica sulla derivazione).
// fib.cpl -> fib.pcd, test/a.cpl -> test/a.pcd, dir.d/x -> dir.d/x.pcd
void pcodePath(const char* src, char* out){
	const char* dot=baseDot(src);             // ultima estensione, solo nel nome di base
	size_t stem=dot!=NULL?(size_t)(dot-src):strlen(src);
	memcpy(out,src,stem);
	strcpy(out+stem,".pcd");
}

// apre il sorgente indicato in command line. Se il percorso digitato non si
// apre perche' non esiste e il nome di base non ha estensione, si prova anche
// accodando ".cpl". *resolved riceve il percorso effettivamente aperto, che
// resta valido almeno fino alla chiamata successiva: in modalita' file e' la
// sorgente di srcFile e di pcodePath(). Il percorso digitato ha la precedenza:
// se si apre, il ripiego non viene neppure provato, e se non si apre per un
// motivo diverso dall'assenza (permessi) il ripiego non viene provato affatto,
// perche' tradurre un file diverso da quello nominato e' peggio che fallire.
FILE* openSource(const char* arg, const char** resolved){
	FILE* fIn=fopen(arg,"r");
	if (fIn!=NULL) {
		*resolved=arg;   // il percorso digitato vince
		return fIn;
	}
	int firstErrno=errno;   // salvato prima del secondo tentativo, altrimenti
	                        // strerror(errno) riporterebbe l'errore sbagliato
	// il ripiego vale solo per un nome senza estensione, e il punto si cerca
	// solo nel nome di base: "dir.d/x.cpl" e' il candidato di "dir.d/x"
	if (firstErrno!=ENOENT || baseDot(arg)!=NULL) {
		errno=firstErrno;
		return NULL;
	}
	// il buffer e' statico perche' *resolved viene usato dopo la ritornata,
	// come srcFile e come argomento di pcodePath(): sta in pila morirebbe qui
	static char cand[2000];   // stessa dimensione di pcdPath e line
	snprintf(cand,sizeof(cand),"%s.cpl",arg);
	fIn=fopen(cand,"r");
	if (fIn!=NULL) {
		*resolved=cand;   // aperto il ripiego con ".cpl"
		return fIn;
	}
	errno=firstErrno;   // se anche il ripiego e' irraggiungibile il motivo che
	                    // l'utente capisce e' che il nome digitato non esiste
	return NULL;
}

// D6: la tabella delle opzioni del compilatore parte vuota, e non e' una difesa.
// Il ciclo condiviso gira lo stesso e quindi un argomento che comincia con "-" e
// non e' il solo "-" non arriva piu' fra i sorgenti. La riga inerte serve solo a
// dare al ciclo una tabella su cui camminare: quando arrivera' il primo flag, il
// posto in cui scriverlo e' gia' qui.
static const cliOpzione tabOpzioni[1]={{NULL,0,NULL,NULL,CLI_OPZIONE,NULL}};

// la diagnostica dell'errore di scansione dice quale opzione e' stata rifiutata e
// perche': senza questo la tabella vuota renderebbe "-x" e "--out" indistinguibili
// fra loro.
static void diagOpzione(cliScansione* sc){
	switch (sc->errore) {
		case CLI_ERRORE_VALORE:
			diag("l'opzione %s richiede un valore\n",sc->erroreNome);
			break;
		case CLI_ERRORE_NONVALORE:
			diag("l'opzione %s non accetta un valore: %s\n",sc->erroreNome,sc->erroreValore);
			break;
		default:
			diag("opzione sconosciuta: %s\n",sc->erroreNome);
			break;
	}
}

int main(int argc, char** argv){
	// con i file in command line ogni sorgente produce il proprio .pcd e su
	// stdout non viene scritto nulla; gli errori si sommano su tutti i file (D7)
	int errors=0;
	// la scansione separa le opzioni dai sorgenti: i sorgenti sono cioe' quello
	// che resta e vengono tradotti nell'ordine in cui sono stati indicati. Il
	// modulo non alloca, quindi il vettore dei sorgenti e' qui
	int maxArg=argc>1?argc:1;   // argc<2 non ha argomenti: una cella basta lo stesso
	const char** sorgenti=(const char**)malloc((size_t)maxArg*sizeof(char*));
	cliScansione sc;
	int nSorgenti=0;
	int i;
	if (sorgenti==NULL) {
		fprintf(stderr,"memoria insufficiente per gli argomenti\n");
		return 1;
	}
	cliInizia(&sc,argc,argv);
	nSorgenti=cliScansiona(&sc,tabOpzioni,1,sorgenti,maxArg);
	if (sc.errore!=CLI_ERRORE_NESSUNO) {
		// un'opzione sconosciuta riguarda tutta l'invocazione, quindi nessun
		// sorgente viene tradotto: e' diverso da un sorgente che non si puo'
		// aprire, che non ferma gli altri. srcFile e' ancora NULL, quindi la
		// diagnostica esce senza prefisso come nella modalita' standard input
		diagOpzione(&sc);
		free(sorgenti);
		return 1;
	}
	if (nSorgenti==0) {
		// nessun sorgente in command line: percorso di sempre, il p-code va su
		// stdout e le diagnostiche escono senza prefisso (vedi D5)
		srcFile=NULL;
		emit_out=stdout;
		errors=parse(stdin);
		free(sorgenti);
		return errors;
	}
	for (i=0;i<nSorgenti;i++) {
		const char* arg=sorgenti[i];
		const char* resolved=NULL;
		FILE* fIn;
		FILE* fOut;
		char pcdPath[2000];
		// "-" e' il modo consueto di dire "leggere dallo standard input": si
		// riusa lo stesso ramo di quando i sorgenti non sono indicati (D5)
		if (strcmp(arg,"-")==0) {
			srcFile=NULL;
			emit_out=stdout;
			errors+=parse(stdin);
			emit_out=stdout;
			continue;
		}
		// srcFile non deve mai essere quello del file precedente: nel ramo di
		// errore non esiste un percorso risolto e il prefisso delle diagnostiche
		// resta quello digitato, come prima della risoluzione
		srcFile=arg;
		fIn=openSource(arg,&resolved);
		if (fIn==NULL) {
			// openSource tenta anche il ripiego solo se errno e' ENOENT e il nome
			// di base non ha estensione, quindi la stessa condizione dice se i
			// percorsi tentati sono due o uno solo: nel ramo dei permessi
			// fib.cpl non e' mai stato provato e non va citato
			if (errno==ENOENT && baseDot(arg)==NULL)
				diag("impossibile aprire il sorgente: %s, %s.cpl: %s\n",arg,arg,strerror(errno));
			else
				diag("impossibile aprire il sorgente: %s: %s\n",arg,strerror(errno));
			errors++;
			continue;
		}
		// dal percorso risolto derivano diagnostiche e nome del .pcd: per "fib"
		// risolto in "fib.cpl" il prefisso e' fib.cpl e il p-code resta fib.pcd
		srcFile=resolved;
		pcodePath(resolved,pcdPath);
		fOut=fopen(pcdPath,"w");
		if (fOut==NULL) {
			diag("impossibile aprire il p-code: %s\n",strerror(errno));
			fclose(fIn);
			errors++;
			continue;
		}
		emit_out=fOut;
		errors+=parse(fIn);
		emit_out=stdout;
		fclose(fIn);
		fclose(fOut);
	}
	free(sorgenti);
	return errors;
}
