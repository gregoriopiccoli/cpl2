#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

#include "cpl2.h"
#include "pcodes.h"

const char* separators="+-*/%()[]{}!|<>= \t\r\n.:;,@?\\";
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

// colonna (da 1) del byte b di una riga: si contano i caratteri UTF-8, cioe' i byte che non sono
// di continuazione (10xxxxxx)
int colonnaDi(const char* testo,int b){
	int c=1;
	for(int i=0;i<b && testo[i];i++) if ((testo[i]&0xC0)!=0x80) c++;
	return c;
}

// diagnostica che riguarda un punto del sorgente: "<sorgente>:<riga>:<colonna>: <messaggio>",
// senza "<sorgente>:" in modalita' standard input (vedi D1)
void diagPos(int riga,int colonna,const char* fmt, ...){
	va_list args;
	if (srcFile!=NULL)
		fprintf(stderr,"%s:",srcFile);
	fprintf(stderr,"%d:%d: ",riga,colonna);
	va_start(args,fmt);
	vfprintf(stderr,fmt,args);
	va_end(args);
}

// la riga del sorgente preceduta da "<numero> | " e, sotto, il segno ^ al byte b. Del prefisso si
// ricopiano le tabulazioni e ogni altro carattere UTF-8 diventa uno spazio, cosi' il segno resta
// allineato a quello che il terminale mostra
void mostraRiga(int riga,const char* testo,int b){
	int n=(int)strlen(testo);
	while (n>0 && (testo[n-1]=='\n' || testo[n-1]=='\r')) n--;
	if (b>n) b=n;
	int w=fprintf(stderr,"%d",riga);
	fprintf(stderr," | %.*s\n",n,testo);
	fprintf(stderr,"%*s | ",w,"");
	for(int i=0;i<b;i++){
		if (testo[i]=='\t') fputc('\t',stderr);
		else if ((testo[i]&0xC0)!=0x80) fputc(' ',stderr);
	}
	fputs("^\n",stderr);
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
		  if (strcmp(token,"all")==0) return TOK_ALL;
		  if (strcmp(token,"array")==0) return TOK_ARRAY;
		  if (strcmp(token,"any")==0) return TOK_ANY;	
		  if (strcmp(token,"abstract")==0) return TOK_ABSTRACT;	  
		  if (strcmp(token,"assert")==0) return TOK_ASSERT;	  
		  if (strcmp(token,"assume")==0) return TOK_ASSUME;	  
		  break;
		case 'b':
		  if (strcmp(token,"bool")==0) return TOK_BOOL;
		  if (strcmp(token,"builtin")==0) return TOK_BUILTIN;
		  if (strcmp(token,"begin")==0) return TOK_BEGIN;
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
		case 'D':
		  if (strcmp(token,"Dict")==0) return TOK_DICTNOMI;   // l'accessore dei nomi definiti
		  break;
		case 'e':
		  if (strcmp(token,"end")==0) return TOK_END;
		  if (strcmp(token,"else")==0) return TOK_ELSE;
		  if (strcmp(token,"each")==0) return TOK_EACH;
		  if (strcmp(token,"exists")==0) return TOK_EXISTS;
		  if (strcmp(token,"enum")==0) return TOK_ENUM;
		  if (strcmp(token,"elseif")==0) return TOK_ELSEIF;
		  if (strcmp(token,"event")==0) return TOK_EVENT;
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
		  if (strcmp(token,"law")==0) return TOK_LAW;  
		  break;
		case 'm':
		  if (strcmp(token,"modifies")==0) return TOK_MODIFIES;
		  if (strcmp(token,"mod")==0) return TOK_MOD;  
		  if (strcmp(token,"module")==0) return TOK_MODULE;
		  break;
		case 'n':
		  if (strcmp(token,"nil")==0) return TOK_NIL;  
		  if (strcmp(token,"native")==0) return TOK_NATIVE;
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
		  if (strcmp(token,"pure")==0) return TOK_PURE;
		  break;
		case 'r':
		  if (strcmp(token,"reads")==0) return TOK_READS;
		  if (strcmp(token,"repeat")==0) return TOK_REPEAT;
		  if (strcmp(token,"result")==0) return TOK_RESULT;
		  if (strcmp(token,"raise")==0) return TOK_RAISE;
		  break;
		case 's':
		  if (strcmp(token,"str")==0) return TOK_STR;
		  if (strcmp(token,"switch")==0) return TOK_SWITCH;
		  if (strcmp(token,"step")==0) return TOK_STEP;
		  break;
		case 't':
		  if (strcmp(token,"thread")==0) return TOK_THREAD;
		  if (strcmp(token,"tuple")==0) return TOK_TUPLE;
		  if (strcmp(token,"to")==0) return TOK_TO;
		  if (strcmp(token,"true")==0) return TOK_TRUE;
		  if (strcmp(token,"type")==0) return TOK_TYPE;
		  if (strcmp(token,"try")==0) return TOK_TRY;
		  if (strcmp(token,"thismodule")==0) return TOK_THISMODULE;
		  if (strcmp(token,"this")==0) return TOK_THIS;
		  if (strcmp(token,"test")==0) return TOK_TEST;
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
		case 'g':
		  if (strcmp(token,"generator")==0) return TOK_GENERATOR;
		  break;
		case 'y':
		  if (strcmp(token,"yield")==0) return TOK_YIELD;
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

// una struttura aperta: una parentesi ("(" chiusa da ")") o un blocco ("if" chiuso da "end"), con la
// posizione dell'apertura. La colonna si calcola subito: quando serve la riga e' spesso un'altra.
typedef struct apertura {
	const char* testo;
	const char* chiusura;
	int riga,colonna;
} apertura;

// profondita' registrata delle pile di parentesi e blocchi; oltre si conta soltanto
#define MAX_APERTE 256

typedef struct scannerStatus{
	const char* line;
	int i,l;
	char nextch;
	char token[2000];
	int tokenCode;
	const char* base;    // inizio della riga vera: line si sposta dopo un commento /* */ chiuso nella riga
	int inizio;          // byte d'inizio dell'ultimo token, contato da base
	int fine;            // byte dopo l'ultimo token, contato da base (change freccia-contratti)
	// questi valori devono essere gestiti al di fuori dell'inizializzazione della singola linea
	int longComment;
	int lineNo;
	int errori;          // errori dello scanner: stringa non terminata, numero o data terminati male
	// pila delle parentesi aperte (vedi D5): il fine riga e' sospeso finche' non e' vuota.
	// nPar e' la profondita', le prime MAX_APERTE sono registrate in par
	apertura par[MAX_APERTE];
	int nPar;
	int chiusaMale;      // l'ultima chiusura ha tolto una parentesi di un altro tipo: aperta, chiusaDa
	apertura aperta;
	char chiusaDa;
	// pila dei blocchi aperti, solo per la nota di fine file (vedi D6)
	apertura blocchi[MAX_APERTE];
	int nBlocchi;
	int inizioIstr;      // il prossimo token e' il primo di un'istruzione
	int puntiniIstr;     // l'istruzione corrente comincia con "...": func o proc dopo apre un blocco
	int bloccoIstr;      // l'istruzione corrente ha aperto un blocco (che "abstract" richiude)
	int domandaIstr;     // l'istruzione corrente comincia con =? (change elaborazione): # e' un'impronta
	int nativeIstr;      // il token precedente e' "native" (change traduzione-cpp)
	// change leggi-e-test: una legge apre un blocco solo nella forma con corpo, cioe' se la riga
	// finisce subito dopo la ')' dei parametri. leggeFase 1: parametri non ancora chiusi (leggePar
	// parentesi aperte), 2: appena chiusi, il prossimo token decide
	int leggeFase,leggePar,leggeRiga,leggeColonna;
	int continua;        // la riga finisce con '\': l'istruzione continua nella prossima (change continuazione-riga)
} scannerStatus;

void initScanner(scannerStatus* s){
    s->longComment=0;
    s->lineNo=0;
    s->errori=0;
    s->nPar=0;
    s->chiusaMale=0;
    s->nBlocchi=0;
    s->inizioIstr=1;
    s->bloccoIstr=0;
    s->nativeIstr=0;
    s->domandaIstr=0;
    s->puntiniIstr=0;
    s->leggeFase=s->leggePar=0;
    s->continua=0;
    s->base=NULL;
    s->inizio=0;
}

void initScannerLine(scannerStatus* s, const char* line){
	s->line=line;
	s->i=0;
	s->l=strlen(line);
	s->nextch=line[0];
	s->token[0]='\0';
	s->tokenCode=0;
	// longComment, lineNo, le pile e base non si devono inzializzare, altrimenti si perdono al
	// cambio linea (base la imposta parse(): qui si passa anche per il resto di una riga)
}

// errore dello scanner sul token che inizia al byte s->inizio: posizione, riga con il segno, conteggio
static void diagScanner(scannerStatus* s,const char* messaggio){
	diagPos(s->lineNo,colonnaDi(s->base,s->inizio),"%s\n",messaggio);
	mostraRiga(s->lineNo,s->base,s->inizio);
	s->errori++;
}

// mette in cima a una pila di aperture
static void apri(apertura* pila,int* n,const char* testo,const char* chiusura,int riga,int colonna){
	if (*n<MAX_APERTE){
		pila[*n].testo=testo;
		pila[*n].chiusura=chiusura;
		pila[*n].riga=riga;
		pila[*n].colonna=colonna;
	}
	(*n)++;
}

// una parentesi di chiusura: senza aperture non cambia niente (e il fine riga non resta sospeso),
// altrimenti toglie la cima; se la cima e' di un altro tipo la ricorda per la nota
static void chiudiParentesi(scannerStatus* s,char c){
	if (s->nPar==0) return;
	s->nPar--;
	if (s->nPar>=MAX_APERTE) return;
	apertura* a=&s->par[s->nPar];
	if (a->chiusura[0]!=c){
		s->chiusaMale=1;
		s->aperta=*a;
		s->chiusaDa=c;
	}
}

// il resto di una riga dopo '\': solo blank e commenti che finiscono con la riga
static int restoVuoto(const char* p){
	for(;;){
		while (*p && strchr(blankchars,*p)!=NULL) p++;
		if (*p=='\0' || (p[0]=='-' && p[1]=='-') || (p[0]=='/' && p[1]=='/')) return 1;
		if (p[0]!='/' || p[1]!='*' || (p=strstr(p+2,"*/"))==NULL) return 0;
		p+=2;
	}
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
	s->inizio=(int)(line+i-s->base);   // posizione del token (vedi D2)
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
	// change continuazione-riga: '\' in fondo alla riga toglie il suo fine riga (vedi parse); altrove e'
	// un errore, e si prosegue come se non ci fosse
	if (nextch=='\\') {
		if (restoVuoto(line+i+1)) {
			s->continua=1;
			s->token[0]='\0';
			s->tokenCode=-1;
			return;
		}
		diagScanner(s,"'\\' must be at the end of the line");
		initScannerLine(s,line+i+1);
		tokenize(s);
		return;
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
		} else if (nextch=='>' && line[i+1]=='>') {
			// caso del token >> (change freccia-contratti: la freccia dei contratti nelle testate)
			token[1]='>';
			token[2]='\0';
			i++;
			tokenCode=TOK_FRECCIA;
		} else if (nextch=='.' && line[i+1]=='.' && line[i+2]=='.') {
			// caso del token ... (variadici, e change corpi-separati)
			strcpy(token,"...");
			i+=2;
			tokenCode=TOK_PUNTINI;
		} else if (nextch=='=' && line[i+1]=='?' && s->inizioIstr) {
			// =? a inizio istruzione (change elaborazione): altrove restano '=' e '?'
			strcpy(token,"=?");
			i++;
			tokenCode=TOK_DOMANDA;
			s->domandaIstr=1;
		} else if (nextch=='?' && line[i+1]=='?' && s->inizioIstr) {
			// ?? a inizio istruzione (change stampa-senza-a-capo): altrove restano due '?'
			strcpy(token,"??");
			i++;
			tokenCode=TOK_STAMPACONT;
		} else if (nextch=='<' && line[i+1]=='>') {
			// caso del token <>
			token[1]='>';
			token[2]='\0';
			i++;
			//tokl=2; // segnalato da cppcheck
			tokenCode=TOK_NE;			
		} else if (nextch=='-' && line[i+1]=='>') {
			// implies può essere '->'
  		    token[1]='>';
  		    token[2]='\0';
		    i++;
		    tokenCode=TOK_IMPLIES;	    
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
			if (nextch=='(') apri(s->par,&s->nPar,"(",")",s->lineNo,colonnaDi(s->base,s->inizio));
			if (nextch=='[') apri(s->par,&s->nPar,"[","]",s->lineNo,colonnaDi(s->base,s->inizio));
			if (nextch=='{') apri(s->par,&s->nPar,"{","}",s->lineNo,colonnaDi(s->base,s->inizio));
			if (nextch==')' || nextch==']' || nextch=='}') chiudiParentesi(s,nextch);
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
			diagScanner(s,"unterminated string");
		}
		tokenCode=TOK_STR_CONST;
	} else if (nextch=='#' && s->domandaIstr) { // l'impronta di un esito, #3f2a91c0: senza '#' in fondo
		nextch=line[++i];
		while (i<l && strchr(separators,nextch)==NULL) {token[tokl++]=nextch;nextch=line[++i];}
		token[tokl]='\0';
		if (tokl!=8 || strspn(token,"0123456789abcdef")!=8) diagScanner(s,"malformed fingerprint");
		tokenCode=TOK_IMPRONTA;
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
			diagScanner(s,"malformed date literal");
	} else if (strchr(numberchars,nextch)!=NULL) { // è un numero			
		while (strchr(numberchars,nextch)!=NULL || nextch=='_'){ // legge tutte le cifre che seguono, si possono usare i _ per separare le cifre
			if (nextch!='_') token[tokl++]=nextch; // se non è un _ lo mette nel testo del numero
			nextch=line[++i];
		}
		tokenCode=TOK_INT_CONST;
		// finito il numero, può essere un float
		if (nextch=='.' && !(line[i+1]=='.' && line[i+2]=='.')) {   // "0..." e' 0 e poi il token ...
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
			diagScanner(s,"malformed number");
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
	s->fine=(int)(line+i-s->base);     // il byte dopo il token (change freccia-contratti)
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
	int nr,capr;
	char** rif;         // solo funzione: i parametri per referenza (letti e scritti con *_REF_LOCAL)
	// scope di blocco (change scope-di-blocco): i blocchi aperti di un corpo o del modulo (rami di
	// if e switch, corpi dei cicli, di try, catch e finally). Le loro var hanno nel frame un nome
	// nascosto "x.<n>" (gia' in nomi, con la sua posizione); qui la corrispondenza dal nome scritto
	int nb,capb;
	int* blocchi;       // per ogni blocco aperto, dal piu' esterno, l'indice in vis/nas della sua prima var
	int nv,capv,capn;
	char** vis;         // le var dei blocchi aperti, nell'ordine del testo: il nome scritto ...
	char** nas;         // ... e il nome nascosto
	// costanti (change variabili-const): i nomi dichiarati con const (per una var di blocco il nome
	// nascosto); solo modulo: i nomi presi con from, che potrebbero essere costanti nel modulo
	// d'origine e quindi si assegnano sempre per nome (STORE), dove l'interprete li controlla
	int nc,capc;
	char** cost;
	int ne,cape;
	char** est;
	// inherited (change chiamata-ereditata): classe -> il suo nome e se ha basi; funzione -> il nome
	// del metodo e se e' l'inizializzatore di un attributo (campi.init, non un metodo per chi scrive)
	char* nome;
	int haBasi;
	int inizializzatore;
	// solo classe (change chiamata-base-qualificata): le basi come sono scritte, in ordine
	int nbasi,capbasi;
	char** basi;
	// solo classe (change classi-generiche): i parametri di tipo; nei metodi si leggono con LOAD_PARTIPO
	int npt,cappt;
	char** partipo;
	// i parametri valore fra quelli di partipo (change parametri-valore): solo per il messaggio
	int npv,cappv;
	char** partipov;
	// modulo e classe (change nomi-locali): i nomi dichiarati local, raggiungibili solo come nome
	// nudo; this.x / thismodule.x su uno di questi e' un errore di compilazione
	int nl,capl;
	char** locali;
	// solo classe (change stati-classi): i blocchi with aperti (il loro numero k, dal piu' esterno)
	// e quanti with ha gia' la classe; k numera le funzioni nascoste with.<k>
	int nw,capw;
	int* withPila;
	int withConta;
	int invConta;       // solo classe (change invarianti): quanti invariant ha gia' la classe (invariant.<k>)
	// solo funzione (change funzioni-pure): pura = dichiarata pure (controlli sui nomi, PURE in testa,
	// chiamate marcate P); chiamatePure = la condizione di un with di classe (solo chiamate marcate)
	int pura,chiamatePure;
	// solo funzione (change reads-modifies): le clausole come operando di EFFECTS (" reads=a,b modifies=?"),
	// bit 1 reads, bit 2 modifies
	char* effetti;
	char* osserva;             // change eventi: "<variabile> <evento>" di una proc observer
	int effClausole;
	int generatore;     // solo funzione (change generatori): func T f() generator
	int conOwn;         // solo funzione (change thread-a-turno): il corpo ha un own, quindi resta all'interprete
	int segnoAuto;      // solo classe (change oggetti-cpp): class C native auto
	// solo classe (change domande-classi): ha una =? in testa; istruzioni del corpo; -? (2: gia' segnalato)
	int domanda,nMembri,daScrivere,daScrivereRiga,daScrivereColonna;
	// solo classe (change redef-e-liskov): gli attributi con redef; quelli dell'istruzione corrente da redefDa
	int nrd,caprd,redefDa;
	char** redef;
	int aperta;         // solo classe (change liskov-sui-membri): not liskov
	int promesso;       // solo funzione: dichiarata liskov, con il suo motivo
	char* motivo;
} scope;

// una classe chiusa in attesa di CLASSUSE: i nomi non locali usati nei suoi metodi che non sono
// suoi membri; a fine sorgente si tengono quelli dichiarati dal modulo e si inserisce
// CLASSUSE alla posizione pos del buffer (subito prima del suo ENDCLASS)
// Lo scope della classe si tiene fino a fine sorgente (change corpi-separati): i corpi separati dei
// suoi metodi lo riaprono e possono aggiungere nomi usati
typedef struct classeSospesa {
	int pos;
	scope sc;           // azzerato mentre e' riaperto sulla pila
} classeSospesa;

// una func/proc/metodo dichiarata con "..." (change corpi-separati): quello che serve a compilarne il
// corpo quando lo si riprende, e il corpo compilato in attesa di andare al suo posto
typedef struct corpoSospeso {
	char* nome;         // f, o Classe.metodo
	int genere;         // TOK_FUNC o TOK_PROC
	int riga,colonna;   // il nome nella dichiarazione
	int dest;           // posizione nel buffer dove va il corpo (subito prima di ENDFUNC/ENDPROC)
	int classe;         // indice in classi, -1 per una func/proc del modulo
	int ripreso;
	scope f;            // lo scope della funzione, azzerato mentre e' riaperto
	char* testo;        // prima della ripresa i contratti della freccia (con gli old), poi tutto il corpo
	int len;
	int* intervalli;    // gli intervalli della cornice, con le posizioni relative a testo
	int nInt;
	char** oldNomi;
	int nOld;
	char* nativo;       // native ...: "f firma" per NATIVE (change librerie-native), NULL altrimenti
} corpoSospeso;

// profondita' massima della copia della pila del parser (lemon ne usa al piu' YYSTACKDEPTH)
#define MAX_PILA 256

typedef struct parserState {
	int labelCnt;
	int eventoTesta,eventoUscita;  // change eventi: le label del giro degli osservatori
	int errors;
	int lineNo;
	scope* scopi;       // la pila degli scope aperti; in fondo quello del modulo, aperto da parse()
	int nScopi,capScopi;
	classeSospesa* classi; // le classi chiuse, nell'ordine del sorgente (posizioni crescenti)
	int nClassi,capClassi;
	corpoSospeso* corpi;   // change corpi-separati: le dichiarazioni con "...", nell'ordine del sorgente
	int nCorpi,capCorpi;
	int firmaPos;       // posizione nel buffer subito dopo FUNC/PROC (change librerie-native)
	int firmaRiga,firmaColonna; // il nome della func/proc di cui si leggono i parametri
	int ripresa;        // il corpo ripreso che si sta leggendo: indice in corpi, -1 nessuno, -2 da scartare
	int ripresaInizio,ripresaScopi; // inizio nel buffer e scope aperti prima della ripresa
	int inWithTipo;     // >0 dentro il predicato with di un tipo: li' this e' il valore controllato
	// posizioni per le diagnostiche (vedi D2), copiate da parse() prima di ogni Parse()
	scannerStatus* sc;  // lo scanner: pile delle parentesi e dei blocchi per le note
	char rigaTesto[2002]; // il testo della riga corrente (lineNo)
	int tokRiga,tokByte; // il token che il parser sta per ricevere
	int prec1,prec2;    // i codici dei due token precedenti (prec1 l'ultimo), 0 se non ci sono
	char precTesto[64]; // il testo del token precedente
	int dataRiga,dataColonna,dataByte; // l'ultimo DATE_CONST: le sue diagnostiche arrivano alla riduzione
	int thisRiga,thisColonna,thisByte; // l'ultimo THIS, idem
	int inhRiga,inhColonna,inhByte;    // l'ultimo INHERITED, idem
	// change chiamata-base-qualificata: il testo dell'ultimo dottedid (a.b.c), per le basi di una
	// classe, e la catena di nomi dell'ultimo ref (X, m.A) con l'intervallo emesso
	char catena[256];
	char refTesto[256];
	int refInizio,refFine;             // refFine -1: nessuna catena (o interrotta)
	int refLocale;                     // il primo nome e' locale nel metodo
	int refNu;                         // nomi usati della classe prima della catena
	int constRiga,constColonna,constByte; // l'ultimo CONST
	int inConst;        // si sta leggendo la lista di una dichiarazione const
	int inDefault;      // la lista e' di var default (change var-default)
	int fineThismodule; // posizione del buffer subito dopo l'ultimo THISMODULE emesso per un ref (-1: nessuno)
	int fineThis;       // idem per l'ultimo THIS emesso in un metodo (change nomi-locali)
	int localRiga,localColonna,localByte; // l'ultimo LOCAL
	char** nomiDecl;    // i nomi scritti della lista di var/const che si sta leggendo (per LOCAL)
	int nNomiDecl,capNomiDecl;
	// const in coda (change const-in-coda): con una lista var aperta (listaVar) le azioni di var_list
	// registrano ogni nome (declVar), le scritture che controllaAssegnabile confronterebbe con i nomi
	// costanti (scrLista) e gli errori del with di classe (withRinv); varChiudi li usa se la lista
	// finisce con const, per dare lo stesso p-code e gli stessi errori di const davanti
	int listaVar;       // 1 da var_apri/const_apri a varChiudi
	int initBase;       // nInitInt all'apertura della lista: gli intervalli della lista vengono dopo
	struct declVar {
		char* nome;     // il nome da marcare (quello nascosto x.<n> per una var di blocco)
		int scopo;      // indice dello scope in cui e' dichiarato
		int valore;     // ha un inizializzatore
		int riga,colonna,byte; // il nome nel sorgente
		int ins;        // dove andrebbe CONST <nome>
		int store;      // in una classe: la riga STORE <nome> dell'intervallo (-1 fuori)
	}* declVar;
	int nDeclVar,capDeclVar;
	struct scrLista {
		char* nome;     // il nome risolto
		int scopo,perRif,riga,colonna,byte;
		int nDich;      // i nomi della lista gia' dichiarati quando si e' compilata la scrittura
	}* scrLista;
	int nScrLista,capScrLista;
	struct posRinv {int riga,colonna,byte;}* withRinv;
	int nWithRinv,capWithRinv;
	int nToken;         // token passati a lemon finora (passaToken)
	int intRiga,intColonna,intByte; // l'ultimo INT_CONST letto
	// il letterale 9223372036854775808 e' ammesso solo dopo il meno unario (interi-senza-trabocco):
	// resta in sospeso dall'azione di fact ::= INT_CONST finche' MINUS fact non lo riscrive
	int intMinPendente,intMinToken,intMinInizio,intMinFine,intMinRiga,intMinColonna,intMinByte;
	int idRiga,idColonna,idByte; // l'ultimo ID: il nome di un parametro, diagnosticato alla riduzione
	int idPrecRiga,idPrecColonna,idPrecByte; // l'ID prima di quello (vedi ultimoId)
	int varRiga,varColonna,varByte; // il nome di una var con inizializzazione (vedi varInitApri)
	int nNascosti;      // i nomi nascosti "x.<n>" delle var di blocco gia' dati nel sorgente
	char parVA[64],parVD[64]; // i variadici '...' e '*' gia' visti nella lista di parametri corrente ("" = nessuno)
	// contratti (vedi la change contratti): testa del corpo e post da spostare in fondo
	int primaIstr;      // la prossima istruzione e' la prima di un corpo o di un begin (change elaborazione)
	int domandaMale,domRiga,domColonna,domByte;   // l'ultimo =?
	int domandaClasse;  // l'ultimo =? e' in testa al corpo di una classe (change domande-classi)
	int menoRiga,menoColonna,menoByte;            // l'ultima istruzione che comincia con '-'
	int nSwitchState,rigaSwitchState[100];   // gli switch state aperti e la loro riga (change istruzione-state)
	int inizioTok;      // il prossimo token e' il primo di un'istruzione
	// change liskov-sui-membri: 1 fra func/proc e la fine dei parametri (firmaPar le parentesi aperte), 2 fra i
	// modificatori, dove liskov e' una parola, 0 altrove; firmaImpl fra '<' e '>' di <f>
	int zonaFirma,firmaPar,firmaImpl;
	int liskRiga,liskColonna,liskByte;
	char* motivoVar;    // il motivo di liskov dopo la lista di un var
	int primoIstr;      // il primo token dell'istruzione corrente (0 = riga vuota finora)
	int moduloAuto;     // module native auto (change oggetti-cpp)
	int autoInizio,autoRiga,autoColonna;   // la firma di un native auto con il corpo sotto (change traduzione-cpp)
	int abstractIstr;   // l'istruzione corrente contiene abstract (func/proc senza corpo)
	// moduli descrittivi (change moduli-descrittivi)
	int descrittivo;    // il sorgente comincia con "builtin module"
	int nPieni;         // token letti, fine riga esclusi (contano solo i primi due)
	int testataOk;      // l'istruzione corrente e' la prima del sorgente
	int nativeIstr;     // l'istruzione corrente contiene native
	int istrSaltata;    // l'istruzione corrente sta dentro un corpo gia' segnalato, o e' gia' segnalata
	int istrErrori;     // errori all'inizio dell'istruzione corrente
	int istrRiga,istrColonna,istrByte;          // il primo token dell'istruzione corrente
	int nativeRiga,nativeColonna,nativeByte;    // l'ultimo native
	int classeRiga,classeColonna,classeByte;    // il token dopo l'ultimo class
	int moduloRiga,moduloColonna,moduloByte;    // il token dopo l'ultimo module
	int testa;          // siamo nella testa di un corpo: pre e post sono ammessi
	// invarianti (change invarianti): la testa del corpo di un ciclo (dopo la riga di while, for, for
	// each, repeat, finche' arriva un'istruzione che non e' un invariant), la posizione dell'ultimo
	// INVARIANT a inizio istruzione e se era in una testa di ciclo
	int testaCiclo;
	int invRiga,invColonna,invByte,invCiclo;
	// l'invariant in corso: tipo 0 fuori posto (errore), 1 di ciclo, 2 di classe, 3 di classe dentro un
	// with (errore); inizio nel buffer (con la sua LINE), k della classe, riga della dichiarazione
	int invTipo,invInizio,invK,invRigaDecl;
	// la pila dei cicli aperti: dove vanno gli invarianti (dest, subito dopo la LABEL del test; fine =
	// dopo quelli gia' spostati) e per repeat (dest -1) l'intervallo [a,b) da spostare prima di until
	struct cicloInv {int dest,fine,a,b;}* cicli;
	int nCicli,capCicli;
	// la coda di un corpo (change post-in-coda): dopo un post a testa chiusa sono ammessi solo altri
	// post e l'end del blocco; codaProf = profondita' della pila dei blocchi dello scanner, codaRiga...
	// = il primo post della coda (l'errore se lo segue un'istruzione)
	int coda,codaProf,codaRiga,codaColonna,codaByte;
	int contrRiga,contrColonna,contrByte; // l'ultimo PRE/POST, per la riga del post spostato
	// change freccia-contratti: la posizione di >>, la fine dell'ultimo token passato (fuori i
	// commenti) e l'inizio della condizione in corso, per il testo del messaggio
	int frecciaRiga,frecciaByte;
	int ultimaRiga,ultimaFine;
	int condRiga,condByte;
	int (*stati)[2];    // le voci dello state in corso: il loro inizio nel buffer e la posizione di STATE
	int nStati,capStati,statoMsg;   // statoMsg: dove comincia il p-code del messaggio (change messaggio-di-state)
	int oldRiga,oldColonna,oldByte; // l'ultimo OLD: la diagnostica arriva alla riduzione
	// la pila delle cornici dei contratti (change blocco-begin): il corpo di una func/proc/metodo e
	// i blocchi begin, che si annidano. Ognuna ha l'inizio del corpo (dove vanno i salvataggi di
	// old), i propri intervalli e old dall'indice base in poi, e per un blocco un numero proprio
	// che rende unici i suoi old (old.x.<n>)
	struct cornice {int inizio,baseInt,baseOld,blocco,id,finePre,domanda;}* cornici;
	int nCornici,capCornici;
	int inPost;         // si sta leggendo l'espressione di un post
	int inizioPost;     // posizione del buffer all'inizio del post corrente
	int inizioContratto;                       // dove contrattoApri ha emesso CHECK
	int* intervalli;    // coppie [inizio,fine) dei post (tipo 0) e dei salvataggi di old (tipo 1): terne
	int nInt,capInt;
	char** oldNomi;     // i nomi nascosti "old.x" gia' salvati nel corpo corrente
	int nOld,capOld;
	// eccezioni: la pila dei try aperti (etichette, catch, posizione del try per la diagnostica)
	struct bloccoTry {int lc,lf,ln,nCatch,finally,riga,colonna,byte;}* tries;
	int nTry,capTry;
	int inCatch;        // profondita' dei catch che si stanno leggendo (raise senza valore)
	int tryRiga,tryColonna,tryByte;     // l'ultimo TRY
	int raiseRiga,raiseColonna,raiseByte; // l'ultimo RAISE
	// inizializzatori degli attributi di una classe (vedi la change inizializzatori-attributi)
	int initAttivo;     // si sta leggendo l'espressione di un inizializzatore in un corpo di classe
	int initInizio;     // posizione del buffer all'inizio del suo intervallo
	int* initInt;       // coppie [inizio,fine) degli intervalli della classe corrente, nell'ordine del testo
	int nInitInt,capInitInt;
	// stati delle classi (change stati-classi): la condizione del with che si sta leggendo
	int withInizio,withRiga;
	// funzioni pure (change funzioni-pure): profondita' delle espressioni di pre/post/assert/assume
	// (le chiamate vi si marcano P), posizioni degli ultimi PURE, ? a inizio istruzione e
	// THISMODULE, e i nomi letti da una funzione pura non ancora dichiarati, controllati a fine sorgente
	int inContratto;
	int funzProc;       // l'ultimo FUNC, PROC o EVENT letto: i messaggi dicono func o proc
	int pureRiga,pureColonna,pureByte;
	int genRiga,genColonna,genByte;     // l'ultimo generator, yield o result (change generatori)
	int stampaRiga,stampaColonna,stampaByte;
	int tmRiga,tmColonna,tmByte;
	// change reads-modifies: i nomi delle clausole, controllati a fine sorgente, e i moduli importati
	struct nomeEffetto {char* nome;int riga,colonna;}* effNomi;
	int nEffNomi,capEffNomi;
	// change attributi-negli-effetti: i this.x delle firme della classe aperta, e la posizione dell'ultimo this
	struct nomeEffetto* effAttr;
	int nEffAttr,capEffAttr;
	int effThisRiga,effThisColonna,effThisByte;
	char** effModuli;
	char** radiciImport;                      // i primi componenti degli import (change import-con-punti)
	int nRadiciImport,capRadiciImport;
	int nEffModuli,capEffModuli;
	int clRiga,clColonna,clByte;                // l'ultimo token with, while o until
	int effRiga,effColonna,effByte;             // l'ultimo token reads o modifies
	struct nomePuro {char* nome;int riga,colonna;}* puriDiff;
	// change thread-a-turno
	int startRiga,startColonna,startByte,ownRiga,ownColonna,ownByte;
	int ownTesta;       // fra own e il fine riga: when e' una parola
	int inOwn;          // 1 nel corpo di un own, 2 nella sua condizione
	int ownFine;        // l'etichetta della fine
	char** ownNomi;     // i nomi elencati
	int nOwnNomi,capOwnNomi;
	char** condivise;   // le variabili shared del modulo
	int nCondivise,capCondivise;
	// i nomi usati prima della dichiarazione, da guardare a fine sorgente: 0 fuori da own, 1 elencato da own (deve essere
	// shared), 2 nella condizione di when (deve essere costante)
	struct nomeCondiviso {char* nome;int come,riga,colonna;}* condDiff;
	int nCondDiff,capCondDiff;
	int nPuriDiff,capPuriDiff;
	// gli stati della pila del parser prima del token, per calcolare i token attesi (vedi D3)
	int pila[MAX_PILA];
	int nPila;
	// i parametri di tipo appena letti ("T:k", k vincoli), per classeApri (change classi-generiche)
	char** parTipo;
	int nParTipo,capParTipo;
	int parTipoFunz;                       // parTipo e' di una func/proc generica in attesa di funcname/procname
	char** catSalv;     // catene salvate da catenaSalva
	int nCatSalv,capCatSalv;
	// leggi e test (change leggi-e-test): le leggi del sorgente (controllate a fine sorgente), le
	// func/proc/classi del modulo (i soggetti possibili), la legge che si sta leggendo, il <f> di una
	// func/proc (i tipi emessi in [implInizio,implFine) vanno dopo ENDFUNC/ENDPROC) e il test aperto
	struct legge {char* soggetto;char* nome;int riga,colonna,nTipi;}* leggi;
	int nLeggi,capLeggi;
	char** soggetti;
	int nSoggetti,capSoggetti;
	int* sogTipi;       // per soggetto: i parametri di tipo di una func/proc generica, -1 per una classe (sort-e-compare)
	int inLegge;        // 1 dentro una legge (parametri e corpo)
	int implFunz,implInizio,implFine,implN,implRiga;
	int testInizio,testFine;
} parserState;

void initParserState(parserState* s){
	s->withInizio=0;s->withRiga=0;
	s->moduloAuto=0;
	s->descrittivo=s->nPieni=s->testataOk=s->nativeIstr=s->istrSaltata=s->istrErrori=0;
	s->istrRiga=s->istrColonna=s->istrByte=0;
	s->nativeRiga=s->nativeColonna=s->nativeByte=0;
	s->classeRiga=s->classeColonna=s->classeByte=0;
	s->moduloRiga=s->moduloColonna=s->moduloByte=0;
	s->inContratto=0;s->funzProc=0;
	s->frecciaRiga=s->frecciaByte=s->ultimaRiga=s->ultimaFine=s->condRiga=s->condByte=0;
	s->pureRiga=s->pureColonna=s->pureByte=0;
	s->genRiga=s->genColonna=s->genByte=0;
	s->stampaRiga=s->stampaColonna=s->stampaByte=0;
	s->tmRiga=s->tmColonna=s->tmByte=0;
	s->puriDiff=NULL;s->nPuriDiff=0;s->capPuriDiff=0;
	s->ownTesta=s->inOwn=0;s->ownFine=0;
	s->ownNomi=NULL;s->nOwnNomi=s->capOwnNomi=0;
	s->condivise=NULL;s->nCondivise=s->capCondivise=0;
	s->condDiff=NULL;s->nCondDiff=s->capCondDiff=0;
	s->startRiga=s->startColonna=s->startByte=s->ownRiga=s->ownColonna=s->ownByte=0;
	s->effNomi=NULL;s->nEffNomi=s->capEffNomi=0;s->effModuli=NULL;s->nEffModuli=s->capEffModuli=0;
	s->radiciImport=NULL;s->nRadiciImport=s->capRadiciImport=0;
	s->leggi=NULL;s->nLeggi=s->capLeggi=0;
	s->soggetti=NULL;s->nSoggetti=s->capSoggetti=0;
	s->inLegge=0;
	s->implFunz=s->implInizio=s->implFine=s->implN=s->implRiga=0;
	s->testInizio=s->testFine=0;
	s->testaCiclo=0;s->invRiga=s->invColonna=s->invByte=s->invCiclo=0;
	s->invTipo=s->invInizio=s->invK=s->invRigaDecl=0;
	s->cicli=NULL;s->nCicli=s->capCicli=0;
	s->labelCnt=0;
	s->errors=0;
	s->lineNo=0;
	s->scopi=NULL;
	s->nScopi=0;
	s->capScopi=0;
	s->classi=NULL;
	s->nClassi=0;
	s->capClassi=0;
	s->corpi=NULL;s->nCorpi=s->capCorpi=0;
	s->firmaRiga=s->firmaColonna=s->firmaPos=0;
	s->ripresa=-1;s->ripresaInizio=s->ripresaScopi=0;
	s->inWithTipo=0;
	s->initAttivo=0;
	s->initInizio=0;
	s->initInt=NULL;
	s->nInitInt=0;
	s->capInitInt=0;
	s->sc=NULL;
	s->rigaTesto[0]='\0';
	s->tokRiga=0;
	s->tokByte=0;
	s->prec1=0;
	s->prec2=0;
	s->precTesto[0]='\0';
	s->dataRiga=s->dataColonna=s->dataByte=0;
	s->thisRiga=s->thisColonna=s->thisByte=0;
	s->inhRiga=s->inhColonna=s->inhByte=0;
	s->catena[0]=0;s->refTesto[0]=0;s->refInizio=0;s->refFine=-1;s->refLocale=0;s->refNu=0;
	s->constRiga=s->constColonna=s->constByte=0;
	s->inConst=0;
	s->nToken=0;
	s->intRiga=s->intColonna=s->intByte=0;
	s->intMinPendente=0;
	s->fineThismodule=-1;
	s->fineThis=-1;
	s->localRiga=s->localColonna=s->localByte=0;
	s->nomiDecl=NULL;s->nNomiDecl=0;s->capNomiDecl=0;
	s->listaVar=0;s->initBase=0;
	s->declVar=NULL;s->nDeclVar=s->capDeclVar=0;
	s->scrLista=NULL;s->nScrLista=s->capScrLista=0;
	s->withRinv=NULL;s->nWithRinv=s->capWithRinv=0;
	s->idRiga=s->idColonna=s->idByte=0;
	s->idPrecRiga=s->idPrecColonna=s->idPrecByte=0;
	s->varRiga=s->varColonna=s->varByte=0;
	s->nNascosti=0;
	s->parVA[0]=s->parVD[0]='\0';
	s->nSwitchState=0;
	s->zonaFirma=0;s->motivoVar=NULL;
	s->inizioTok=1;s->primoIstr=0;s->abstractIstr=0;s->testa=0;s->coda=0;
	s->contrRiga=s->contrColonna=s->contrByte=0;
	s->oldRiga=s->oldColonna=s->oldByte=0;
	s->primaIstr=0;s->domandaMale=0;s->domandaClasse=0;s->menoRiga=s->menoColonna=s->menoByte=0;
	s->cornici=NULL;s->nCornici=0;s->capCornici=0;s->inPost=0;s->inizioPost=0;
	s->intervalli=NULL;s->nInt=0;s->capInt=0;
	s->oldNomi=NULL;s->nOld=0;s->capOld=0;
	s->tries=NULL;s->nTry=0;s->capTry=0;s->inCatch=0;
	s->tryRiga=s->tryColonna=s->tryByte=0;
	s->raiseRiga=s->raiseColonna=s->raiseByte=0;
	s->nPila=0;
	s->parTipo=NULL;s->nParTipo=0;s->capParTipo=0;
	s->catSalv=NULL;s->nCatSalv=0;s->capCatSalv=0;
}

// riga con il segno per una diagnostica emessa alla riduzione: solo se il punto e' sulla riga corrente
static void mostraSeCorrente(parserState* s,int riga,int byte){
	if (riga==s->lineNo) mostraRiga(riga,s->rigaTesto,byte);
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
static scope* scopeNuovo(parserState* s){
	if (s->nScopi==s->capScopi){
		s->capScopi=s->capScopi?s->capScopi*2:8;
		s->scopi=realloc(s->scopi,s->capScopi*sizeof(scope));
	}
	return &s->scopi[s->nScopi++];
}
void scopeApri(parserState* s,int funzione){
	if (s->nScopi<=1) s->inOwn=0;             // dopo un errore: un own non resta aperto oltre la sua funzione
	scope* sc=scopeNuovo(s);
	sc->funzione=funzione;
	sc->n=0;sc->cap=0;sc->nomi=NULL;
	sc->nu=0;sc->capu=0;sc->usati=NULL;
	sc->nr=0;sc->capr=0;sc->rif=NULL;
	sc->nb=0;sc->capb=0;sc->blocchi=NULL;
	sc->nv=0;sc->capv=0;sc->capn=0;sc->vis=NULL;sc->nas=NULL;
	sc->nc=0;sc->capc=0;sc->cost=NULL;
	sc->nome=NULL;sc->effetti=NULL;sc->osserva=NULL;sc->effClausole=0;sc->haBasi=0;sc->inizializzatore=0;
	sc->nbasi=0;sc->capbasi=0;sc->basi=NULL;
	sc->npt=0;sc->cappt=0;sc->partipo=NULL;
	sc->npv=0;sc->cappv=0;sc->partipov=NULL;
	sc->ne=0;sc->cape=0;sc->est=NULL;
	sc->nl=0;sc->capl=0;sc->locali=NULL;
	sc->nw=0;sc->capw=0;sc->withPila=NULL;sc->withConta=0;sc->invConta=0;
	sc->pura=0;sc->generatore=0;sc->conOwn=0;sc->chiamatePure=0;sc->segnoAuto=0;
	sc->domanda=0;sc->nMembri=0;sc->daScrivere=0;
	sc->nrd=0;sc->caprd=0;sc->redefDa=0;sc->redef=NULL;
	sc->aperta=0;sc->promesso=0;sc->motivo=NULL;
}

// chiude lo scope in cima; senza scope aperti (dopo un errore di sintassi) non fa nulla
static void scopeSvuota(scope* sc);
void scopeChiudi(parserState* s){
	if (s->nScopi==0) return;
	scopeSvuota(&s->scopi[--s->nScopi]);
}

// change corpi-separati: toglie lo scope in cima dalla pila senza liberarlo, e ce lo rimette
static void scopeSospendi(parserState* s,scope* dove){*dove=s->scopi[--s->nScopi];}
static void scopeRiapri(parserState* s,scope* da){
	*scopeNuovo(s)=*da;
	memset(da,0,sizeof(scope));
}

// libera quello che lo scope possiede (anche uno azzerato)
static void scopeSvuota(scope* sc){
	for(int i=0;i<sc->n;i++) free(sc->nomi[i]);
	free(sc->nomi);
	free(sc->motivo);
	for(int i=0;i<sc->nu;i++) free(sc->usati[i]);
	free(sc->usati);
	for(int i=0;i<sc->nr;i++) free(sc->rif[i]);
	free(sc->rif);
	for(int i=0;i<sc->nv;i++) {free(sc->vis[i]);free(sc->nas[i]);}
	free(sc->vis);
	free(sc->nas);
	free(sc->blocchi);
	for(int i=0;i<sc->nc;i++) free(sc->cost[i]);
	free(sc->cost);
	for(int i=0;i<sc->ne;i++) free(sc->est[i]);
	free(sc->est);
	for(int i=0;i<sc->nrd;i++) free(sc->redef[i]);
	free(sc->redef);
	free(sc->nome);
	free(sc->effetti);
	free(sc->osserva);
	for(int i=0;i<sc->nbasi;i++) free(sc->basi[i]);
	free(sc->basi);
	for(int i=0;i<sc->npt;i++) free(sc->partipo[i]);
	free(sc->partipo);
	for(int i=0;i<sc->npv;i++) free(sc->partipov[i]);
	free(sc->partipov);
	for(int i=0;i<sc->nl;i++) free(sc->locali[i]);
	free(sc->locali);
	free(sc->withPila);
}

// il nome della classe o del metodo dello scope corrente (per inherited)
void scopeNome(parserState* s,const char* nome){
	if (s->nScopi==0) return;
	scope* sc=&s->scopi[s->nScopi-1];
	free(sc->nome);
	sc->nome=strdup(nome);
}

// classinherit: la classe corrente ha n basi
void scopeBasi(parserState* s,int n){
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE) s->scopi[s->nScopi-1].haBasi=n>0;
}

// chiude tutti gli scope rimasti aperti (fine sorgente, anche dopo errori) e libera la pila
void parTipoSvuota(parserState* s);
static void listaVarSvuota(parserState* s);
void scopeLibera(parserState* s){
	while (s->nScopi>0) scopeChiudi(s);
	free(s->scopi);
	s->scopi=NULL;
	s->capScopi=0;
	for(int c=0;c<s->nClassi;c++) scopeSvuota(&s->classi[c].sc);
	for(int i=0;i<s->nCorpi;i++){
		corpoSospeso* c=&s->corpi[i];
		free(c->nome);free(c->testo);free(c->intervalli);
		for(int k=0;k<c->nOld;k++) free(c->oldNomi[k]);
		free(c->oldNomi);
		scopeSvuota(&c->f);
	}
	free(s->corpi);
	s->corpi=NULL;s->nCorpi=s->capCorpi=0;
	free(s->classi);
	s->classi=NULL;
	for(int i=0;i<s->nNomiDecl;i++) free(s->nomiDecl[i]);
	free(s->nomiDecl);
	s->nomiDecl=NULL;s->nNomiDecl=0;s->capNomiDecl=0;
	listaVarSvuota(s);
	free(s->declVar);s->declVar=NULL;s->capDeclVar=0;
	free(s->scrLista);s->scrLista=NULL;s->capScrLista=0;
	free(s->withRinv);s->withRinv=NULL;s->capWithRinv=0;
	parTipoSvuota(s);
	s->parTipoFunz=0;
	free(s->parTipo);
	s->parTipo=NULL;
	s->capParTipo=0;
	while (s->nCatSalv>0) free(s->catSalv[--s->nCatSalv]);
	free(s->catSalv);
	s->catSalv=NULL;
	s->capCatSalv=0;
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
static void controllaNonParTipo(parserState* s,const char* nome);
static void ultimoId(parserState* s,int* riga,int* colonna,int* byte);
// change attributi-per-nome: i metodi che ogni istanza ha e nessuna classe ridefinisce, anche come accessori
static void controllaNomeIstanza(parserState* s,const char* nome){
	static const char* riservati[]={"LoadAttr","StoreAttr","AttrType",NULL};
	const char* x=strncmp(nome,"get_",4)==0 || strncmp(nome,"set_",4)==0?nome+4:nome;
	for(int i=0;riservati[i];i++) if (strcmp(x,riservati[i])==0) {
		int riga,colonna,byte;
		ultimoId(s,&riga,&colonna,&byte);
		diagPos(riga,colonna,"'%s' is a method of every instance and cannot be declared in a class\n",x);
		mostraSeCorrente(s,riga,byte);
		s->errors++;
	}
}
void scopeDichiara(parserState* s,const char* nome){
	if (s->nScopi==0) return;
	controllaNonParTipo(s,nome);
	scope* sc=&s->scopi[s->nScopi-1];
	if (sc->funzione==SCOPE_CLASSE && !s->descrittivo) controllaNomeIstanza(s,nome);
	elencoAggiungi(&sc->nomi,&sc->n,&sc->cap,nome);
}

// un parametro per referenza (T@ x): dichiarato come gli altri e ricordato, perche' le letture e
// le scritture di x passino dalla referenza (LOAD_REF_LOCAL/STORE_REF_LOCAL)
void scopeDichiaraRif(parserState* s,const char* nome){
	if (s->nScopi==0) return;
	scope* sc=&s->scopi[s->nScopi-1];
	elencoAggiungi(&sc->nomi,&sc->n,&sc->cap,nome);
	elencoAggiungi(&sc->rif,&sc->nr,&sc->capr,nome);
}

// il nome e' un parametro per referenza del corpo in cima
static int scopeERif(parserState* s,const char* nome){
	if (s->nScopi==0) return 0;
	scope* sc=&s->scopi[s->nScopi-1];
	for(int i=0;i<sc->nr;i++) if (strcmp(sc->rif[i],nome)==0) return 1;
	return 0;
}

// --- scope di blocco (change scope-di-blocco)
//
// Un blocco esiste solo qui: una var dichiarata in un blocco riceve il nome nascosto "x.<n>" (il
// punto: il sorgente non lo puo' scrivere), che entra nel frame (o nel modulo) come le altre var, con
// la sua posizione; finche' il blocco e' aperto ogni uso di x si compila con quel nome. Chiuso il
// blocco, x torna libero. A runtime nessun costo: gli accessi sono gli stessi LOAD_LOCAL/STORE_LOCAL.

// lo scope dei blocchi: il corpo o il modulo in cima (un corpo di classe non ha blocchi)
static scope* scopeBlocchi(parserState* s){
	if (s->nScopi==0) return NULL;
	scope* sc=&s->scopi[s->nScopi-1];
	return sc->funzione==SCOPE_CLASSE?NULL:sc;
}

// apre un blocco: nell'azione della testa (if_expr, while_expr, for_head, ...)
void bloccoApri(parserState* s){
	scope* sc=scopeBlocchi(s);
	if (!sc) return;
	if (sc->nb==sc->capb){
		sc->capb=sc->capb?sc->capb*2:8;
		sc->blocchi=realloc(sc->blocchi,sc->capb*sizeof(int));
	}
	sc->blocchi[sc->nb++]=sc->nv;
}

// chiude il blocco piu' interno: le sue var non si risolvono piu' (restano nel frame con il nome
// nascosto); senza blocchi aperti (dopo un errore di sintassi) non fa nulla
void bloccoChiudi(parserState* s){
	scope* sc=scopeBlocchi(s);
	if (!sc || sc->nb==0) return;
	int da=sc->blocchi[--sc->nb];
	for(int i=da;i<sc->nv;i++) {free(sc->vis[i]);free(sc->nas[i]);}
	sc->nv=da;
}

// il nome con cui si compila un nome scritto: quello nascosto se e' una var di un blocco aperto
// (dal piu' interno), altrimenti lo stesso
const char* nomeRisolto(parserState* s,const char* nome){
	scope* sc=scopeBlocchi(s);
	if (!sc) return nome;
	for(int i=sc->nv-1;i>=0;i--) if (strcmp(sc->vis[i],nome)==0) return sc->nas[i];
	return nome;
}

// come nomeRisolto per un nome allocato che viaggia in un nonterminale (variabile di un for):
// se cambia, lo libera e ne ritorna una copia del nome nascosto
char* nomeRisoltoCopia(parserState* s,char* nome){
	const char* r=nomeRisolto(s,nome);
	if (r==nome) return nome;
	char* c=malloc(strlen(r)+1);
	strcpy(c,r);
	free(nome);
	return c;
}

// la posizione del nome appena letto: se il token che il parser sta per ricevere (con cui arriva la
// riduzione) e' a sua volta un ID, il nome e' quello prima
static void ultimoId(parserState* s,int* riga,int* colonna,int* byte){
	if (s->idRiga==s->tokRiga && s->idByte==s->tokByte) {*riga=s->idPrecRiga;*colonna=s->idPrecColonna;*byte=s->idPrecByte;}
	else {*riga=s->idRiga;*colonna=s->idColonna;*byte=s->idByte;}
}

// riserva una variabile del blocco aperto piu' interno: controlla che il nome non sia gia'
// dichiarato nel blocco o fuori (blocchi esterni, corpo, parametri, modulo: niente shadowing), crea
// il nome nascosto e lo dichiara nello scope (ne fissa la posizione), ma non lo rende visibile:
// lo fa bloccoAttiva. Ritorna il nome nascosto, da liberare; NULL se non c'e' un blocco aperto
static char* variabileRiserva(parserState* s,const char* nome,int riga,int colonna,int byte){
	scope* sc=scopeBlocchi(s);
	if (!sc || sc->nb==0) return NULL;
	int inizio=sc->blocchi[sc->nb-1];
	const char* dove=NULL;
	for(int i=sc->nv-1;i>=0 && !dove;i--)
		if (strcmp(sc->vis[i],nome)==0) dove=i>=inizio?"in this block":"outside this block";
	if (!dove && scopeCerca(sc,nome)>=0) dove="outside this block";
	if (!dove) controllaNonParTipo(s,nome);
	if (dove) {
		diagPos(riga,colonna,"name '%s' is already declared %s\n",nome,dove);
		mostraSeCorrente(s,riga,byte);
		s->errors++;
	}
	char* nascosto=malloc(strlen(nome)+16);
	sprintf(nascosto,"%s.%d",nome,++s->nNascosti);
	scopeDichiara(s,nascosto);
	return nascosto;
}

// rende visibile nel blocco aperto piu' interno la variabile nome, gia' riservata come nascosto
static void bloccoAttiva(parserState* s,const char* nome,const char* nascosto){
	scope* sc=scopeBlocchi(s);
	if (!sc || sc->nb==0) return;
	if (sc->nv==sc->capv){
		sc->capv=sc->capv?sc->capv*2:8;
		sc->vis=realloc(sc->vis,sc->capv*sizeof(char*));
		sc->nas=realloc(sc->nas,sc->capv*sizeof(char*));
	}
	sc->vis[sc->nv]=malloc(strlen(nome)+1);
	strcpy(sc->vis[sc->nv],nome);
	sc->nas[sc->nv]=malloc(strlen(nascosto)+1);
	strcpy(sc->nas[sc->nv],nascosto);
	sc->nv++;
}

// una var (o la variabile di un catch) in un blocco aperto: riservata e subito visibile; ritorna il
// nome nascosto, da liberare; NULL se non c'e' un blocco aperto
static char* variabileDiBlocco(parserState* s,const char* nome,int riga,int colonna,int byte){
	char* nascosto=variabileRiserva(s,nome,riga,colonna,byte);
	if (nascosto) bloccoAttiva(s,nome,nascosto);
	return nascosto;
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
	int testa;          // la variabile e' dichiarata nella testa: c'e' un blocco di testa da chiudere
} forloop;

// una variabile nella testa di un ciclo (change variabile-nella-testa): il nome scritto e, se e'
// dichiarata con il tipo, il nome nascosto riservato (NULL senza tipo); la posizione del nome
typedef struct varTesta {
	char* vis;
	char* nas;
	int riga,colonna,byte;
} varTesta;

// l'inizio di una comprehension (lsq/lbr): posizione nel buffer e, in un metodo, quanti nomi usati
// aveva la classe (-1 fuori dai metodi), per togliere quelli della variabile dichiarata nella testa
typedef struct marcaCompr {
	int pos;
	int nu;
} marcaCompr;

typedef struct foreachloop {
	int start;          // label del test
	int last;           // label di uscita
	char* name;         // variabile del valore
	char* key;          // variabile della chiave, NULL se assente
	int mark;           // comprehension: posizione nel buffer della fine dell'espressione
	int n;              // numero di collezioni: 1, o 2 per la visita parallela (dict comprehension)
	int testa;          // almeno una variabile e' dichiarata nella testa
	int testaPos;       // posizione nel buffer subito dopo la LABEL del test (gli invarianti del ciclo)
	char* vis[2];       // variabili dichiarate: nome scritto e nome nascosto (NULL se senza tipo),
	char* nas[2];       // liberati da foreachFine
	int clausole;       // quali CL_* ci sono gia' (change chiusura-for-each)
	int withPos;        // posizione nel buffer del with, che va dopo il while
	char* fino;         // il p-code di until, staccato dalla testa fino alla fine del corpo
	int finoLen,finoRiga;
} foreachloop;

// una clausola della testa di un for each o di una comprehension
#define CL_WITH  1
#define CL_WHILE 2
#define CL_UNTIL 4
typedef struct clausola {
	int quale,pos,riga;             // CL_*, inizio del suo p-code, riga del sorgente per gli errori a runtime
	int dRiga,dColonna,dByte;       // la sua parola, per la diagnostica
} clausola;

// un quantificatore all/exists (change quantificatori): su una collezione usa il ciclo del for each
// (f), su un intervallo quello del for (nome, lt, lfine)
typedef struct quantif {
	int esiste;         // 1 exists, 0 all
	int intervallo;     // 1 intervallo di interi, 0 collezione
	foreachloop f;
	char* nome;         // intervallo: la variabile (nome nascosto), liberata alla fine
	int lt,lfine;       // intervallo: label del test e di fine
} quantif;

// la testa di un quantificatore su un intervallo, prima degli estremi
typedef struct quantDa {
	int esiste;
	varTesta v;
} quantDa;
		
#include "cli.c"
#include "pcodes.c"
#include "emit.c"

// --- costanti (change variabili-const)
//
// const T x := e emette VAR_STORE x (o BLOCK_VAR_STORE x.<n>) seguito da CONST x, e ricorda x come
// costante nello scope. Ogni assegnazione che si compilerebbe per posizione (STORE_LOCAL,
// STORE_MODULE, STORE_REF_LOCAL) a una costante e' un errore qui: cosi' a runtime le scritture per
// posizione non toccano mai una costante e non devono controllarla. Il resto (accessi qualificati,
// nomi per nome) lo controlla l'interprete.

static int elencoHa(char** v,int n,const char* nome){
	for(int i=0;i<n;i++) if (strcmp(v[i],nome)==0) return 1;
	return 0;
}

// CONST: la lista che segue e' costante. In un corpo di classe e' un attributo costante (change
// costanti-attributo): l'inizializzatore va in campi.init come per var, con STORE_INIT, e CONST
// marca il nome nel layout della classe
void varApri(parserState* s);
void constApri(parserState* s){
	varApri(s);
	s->inConst=1;
}
void constChiudi(parserState* s){s->inConst=0;}

// --- const in coda (change const-in-coda)
//
// "var T a := 1, b := 2 const" e' "const T a := 1, b := 2", con lo stesso p-code. Quando lemon vede
// il const in coda le azioni di var_list hanno gia' emesso il p-code di una var: con la lista
// aperta (var_apri) registrano dove const davanti avrebbe emesso qualcosa di diverso, e varChiudi
// lo completa: CONST <nome> inserito dopo ogni VAR_STORE (in una classe dopo VAR, davanti
// all'intervallo dell'inizializzatore), STORE -> STORE_INIT nell'intervallo, i nomi nel cost, e gli
// errori che con const davanti si danno durante la lista (valore mancante, assegnazione a un nome
// gia' dichiarato della lista, attributo con inizializzatore in un with).

void varLocaleChiudi(parserState* s,int locale);
static void errorePuro(parserState* s,int riga,int colonna,int byte,const char* msg,const char* nome);
static void listaVarSvuota(parserState* s){
	for(int i=0;i<s->nDeclVar;i++) free(s->declVar[i].nome);
	for(int i=0;i<s->nScrLista;i++) free(s->scrLista[i].nome);
	s->nDeclVar=s->nScrLista=s->nWithRinv=0;
	s->listaVar=0;
	s->inDefault=0;
}

void varApri(parserState* s){
	listaVarSvuota(s);
	s->listaVar=1;
	s->initBase=s->nInitInt;
}

// un nome della lista, appena dichiarato (ins/store: vedi struct declVar)
static void declVarRegistraIn(parserState* s,const char* nome,int valore,int riga,int colonna,int byte,int ins,int store){
	if (!s->listaVar || s->inConst || s->nScopi==0) return;
	if (s->nDeclVar==s->capDeclVar){
		s->capDeclVar=s->capDeclVar?s->capDeclVar*2:8;
		s->declVar=realloc(s->declVar,s->capDeclVar*sizeof(*s->declVar));
	}
	struct declVar* d=&s->declVar[s->nDeclVar++];
	d->nome=strdup(nome);
	d->scopo=s->nScopi-1;
	d->valore=valore;
	d->riga=riga;d->colonna=colonna;d->byte=byte;
	d->ins=ins;
	d->store=store;
}
// fuori dalle classi CONST va subito dopo la riga appena emessa
static void declVarRegistra(parserState* s,const char* nome,int valore,int riga,int colonna,int byte,int store){
	declVarRegistraIn(s,nome,valore,riga,colonna,byte,emit_pos(),store);
}

// controllaAssegnabile con la lista aperta: una scrittura del nome risolto r nello scope di indice
// scopo, da confrontare alla fine con i nomi della lista gia' dichiarati
static void scritturaInLista(parserState* s,int scopo,const char* r,int perRif,int riga,int colonna,int byte){
	if (s->nScrLista==s->capScrLista){
		s->capScrLista=s->capScrLista?s->capScrLista*2:4;
		s->scrLista=realloc(s->scrLista,s->capScrLista*sizeof(*s->scrLista));
	}
	struct scrLista* w=&s->scrLista[s->nScrLista++];
	w->nome=strdup(r);
	w->scopo=scopo;w->perRif=perRif;
	w->riga=riga;w->colonna=colonna;w->byte=byte;
	w->nDich=s->nDeclVar;
}

// modificatori in coda a var/const: bit 1 local, bit 2 const, ciascuno al piu' una volta (anche un
// const in coda a una lista aperta da const)
int modificatoreVar(parserState* s,int m,int bit){
	int ripetuto=(m&bit) || (bit==2 && s->inConst);
	if (ripetuto) {
		if (bit==1) errorePuro(s,s->localRiga,s->localColonna,s->localByte,"'%s' is repeated\n","local");
		else errorePuro(s,s->constRiga,s->constColonna,s->constByte,"'%s' is repeated\n","const");
		return m;
	}
	return m|bit;
}

// var T f delegate (bit 4, change delega): l'attributo a cui la classe inoltra i membri di <I> che non ha
int modificatoreDelega(parserState* s,int m,const char* parola){
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	if (strcmp(parola,"shared")==0) {             // bit 16, change thread-a-turno
		if (m&16) {errorePuro(s,riga,colonna,byte,"'%s' is repeated\n","shared");return m;}
		scope* q=s->nScopi>0?&s->scopi[s->nScopi-1]:NULL;
		if (q==NULL || q->funzione!=SCOPE_MODULO || q->nb>0) {errorePuro(s,riga,colonna,byte,"'%s' is allowed only at module level\n","shared");return m;}
		return m|16;
	}
	if (strcmp(parola,"delegate")!=0) {
		errorePuro(s,riga,colonna,byte,"syntax error: unexpected name '%s', expected ',', 'local', 'const', 'shared', 'delegate', 'liskov' or end of line\n",parola);
		return m;
	}
	if (m&4) {errorePuro(s,riga,colonna,byte,"'%s' is repeated\n","delegate");return m;}
	scope* c=s->nScopi>0?&s->scopi[s->nScopi-1]:NULL;
	if (c==NULL || c->funzione!=SCOPE_CLASSE) {errorePuro(s,riga,colonna,byte,"'%s' is allowed only in a class body\n","delegate");return m;}
	if (c->nw>0) {errorePuro(s,riga,colonna,byte,"'%s' cannot be inside a with\n","delegate");return m;}
	return m|4;
}

// var T x, y liskov [: "motivo"] (bit 8, change liskov-sui-membri): nessuna derivata restringe questi attributi
int modificatoreNome(parserState* s,int m,const char* parola,const char* motivo){
	int riga,colonna,byte;
	if (strcmp(parola,"liskov")!=0) {
		if (motivo) {
			ultimoId(s,&riga,&colonna,&byte);
			errorePuro(s,riga,colonna,byte,"'%s' cannot have a reason\n",parola);
		}
		return modificatoreDelega(s,m,parola);
	}
	ultimoId(s,&riga,&colonna,&byte);
	if (m&8) {errorePuro(s,riga,colonna,byte,"'%s' is repeated\n","liskov");return m;}
	if (s->nScopi==0 || s->scopi[s->nScopi-1].funzione!=SCOPE_CLASSE) {
		errorePuro(s,riga,colonna,byte,"'%s' is allowed only on a member of a class\n","liskov");
		return m;
	}
	free(s->motivoVar);
	s->motivoVar=motivo?strdup(motivo):NULL;
	return m|8;
}
// fra i modificatori di un metodo (il token LISKOV)
void modificatoreLiskov(parserState* s,const char* motivo){
	if (s->nScopi==0 || s->scopi[s->nScopi-1].funzione!=SCOPE_FUNZIONE) return;      // dopo un errore
	scope* f=&s->scopi[s->nScopi-1];
	if (f->promesso) errorePuro(s,s->liskRiga,s->liskColonna,s->liskByte,"'%s' is repeated\n","liskov");
	else if (s->nScopi<2 || f[-1].funzione!=SCOPE_CLASSE) errorePuro(s,s->liskRiga,s->liskColonna,s->liskByte,"'%s' is allowed only on a member of a class\n","liskov");
	else if (f->nome && strcmp(f->nome,"Init")==0) errorePuro(s,s->liskRiga,s->liskColonna,s->liskByte,"%s cannot be 'liskov'\n","Init");
	else {
		f->promesso=1;
		f->motivo=motivo?strdup(motivo):NULL;
	}
}
// PROMISED "a b[: motivo]" dopo la dichiarazione. In una classe normale, senza motivo, non serve: lo stesso p-code
static void promessiEmetti(int aperta,char** nomi,int n,const char* motivo){
	if (n==0 || (!aperta && motivo==NULL)) return;
	size_t len=motivo?strlen(motivo)+3:1;
	for(int i=0;i<n;i++) len+=strlen(nomi[i])+1;
	char* op=malloc(len);
	op[0]='\0';
	for(int i=0;i<n;i++) {if (i>0) strcat(op," ");strcat(op,nomi[i]);}
	if (motivo) {strcat(op,": ");strcat(op,motivo);}
	emit_s(P_PROMISED,op);
	free(op);
}

// fine di una dichiarazione var/const (L: i modificatori in coda)
void varChiudi(parserState* s,int L){
	int coda=(L&2) && !s->inConst;
	if (coda && s->inDefault) {
		diagPos(s->constRiga,s->constColonna,"'default' and 'const' cannot be used together\n");
		mostraSeCorrente(s,s->constRiga,s->constByte);
		s->errors++;
		coda=0;
	}
	for(int i=0;i<s->nWithRinv;i++){           // gli errori del with rimandati da varInitApri
		struct posRinv* p=&s->withRinv[i];
		diagPos(p->riga,p->colonna,coda?"a constant attribute cannot be inside a with\n":"an attribute inside a with cannot have an initializer\n");
		mostraSeCorrente(s,p->riga,p->byte);
		s->errors++;
	}
	if (coda) {
		for(int i=0;i<s->nDeclVar;i++){
			struct declVar* d=&s->declVar[i];
			if (d->valore) continue;
			const char* vis=d->nome;           // il nome scritto, senza il .<n> di una var di blocco
			char buf[256];
			const char* pt=strrchr(vis,'.');
			if (pt && pt>vis && (size_t)(pt-vis)<sizeof buf) {memcpy(buf,vis,pt-vis);buf[pt-vis]=0;vis=buf;}
			diagPos(d->riga,d->colonna,"constant '%s' needs a value\n",vis);
			mostraSeCorrente(s,d->riga,d->byte);
			s->errors++;
		}
		for(int k=0;k<s->nScrLista;k++){       // assegnazioni a un nome della lista gia' dichiarato
			struct scrLista* w=&s->scrLista[k];
			for(int i=0;i<w->nDich;i++){
				struct declVar* d=&s->declVar[i];
				if (!d->valore || d->scopo!=w->scopo || strcmp(d->nome,w->nome)!=0) continue;
				const char* vis=w->nome;
				char buf[256];
				const char* pt=strrchr(vis,'.');
				if (pt && pt>vis && (size_t)(pt-vis)<sizeof buf) {memcpy(buf,vis,pt-vis);buf[pt-vis]=0;vis=buf;}
				if (w->perRif) diagPos(w->riga,w->colonna,"'%s' is a constant and cannot be passed by reference\n",vis);
				else diagPos(w->riga,w->colonna,"'%s' is a constant and cannot be assigned\n",vis);
				mostraSeCorrente(s,w->riga,w->byte);
				s->errors++;
				break;
			}
		}
		// il p-code di const davanti. Alla riduzione di vardecl le sole posizioni del buffer ancora vive
		// che possono seguire un punto di inserimento sono gli intervalli degli inizializzatori di
		// questa lista (initInt da initBase) ed emit_ultimaLinea (aggiornata da emit_inserisci): gli
		// intervalli dei contratti, le cornici, le classi sospese, le marche delle comprehension, le
		// catene di ref, fineThis/fineThismodule e intMin* sono prima della lista o gia' chiusi
		for(int i=0;i<s->nDeclVar;i++)
			if (s->declVar[i].valore && s->declVar[i].store>=0) emit_cambiaPcode(s->declVar[i].store,P_STORE_INIT);
		for(int i=s->nDeclVar-1;i>=0;i--){
			struct declVar* d=&s->declVar[i];
			if (!d->valore) continue;          // come con const davanti: niente CONST senza valore
			int n=emit_inserisci(d->ins,P_CONST,d->nome);
			for(int j=s->initBase;j<s->nInitInt;j++) if (s->initInt[j]>=d->ins) s->initInt[j]+=n;
			scope* sc=&s->scopi[d->scopo];
			elencoAggiungi(&sc->cost,&sc->nc,&sc->capc,d->nome);
		}
	}
	if ((L&16) && ((L&2) || s->inConst)) {
		int riga,colonna,byte;
		ultimoId(s,&riga,&colonna,&byte);
		errorePuro(s,riga,colonna,byte,"'shared' and '%s' cannot be used together\n","const");
		L&=~16;
	}
	listaVarSvuota(s);
	constChiudi(s);
	if ((L&4) && s->nNomiDecl>0) {
		size_t len=1;
		for(int i=0;i<s->nNomiDecl;i++) len+=strlen(s->nomiDecl[i])+1;
		char* op=malloc(len);
		op[0]='\0';
		for(int i=0;i<s->nNomiDecl;i++) {if (i>0) strcat(op," ");strcat(op,s->nomiDecl[i]);}
		emit_s(P_DELEGATE,op);
		free(op);
	}
	if (L&8) promessiEmetti(s->scopi[s->nScopi-1].aperta,s->nomiDecl,s->nNomiDecl,s->motivoVar);
	free(s->motivoVar);
	s->motivoVar=NULL;
	char* cond=NULL;
	if ((L&16) && s->nNomiDecl>0) {
		size_t len=1;
		for(int i=0;i<s->nNomiDecl;i++) len+=strlen(s->nomiDecl[i])+1;
		cond=calloc(1,len);
		for(int i=0;i<s->nNomiDecl;i++) {
			if (i>0) strcat(cond," ");
			strcat(cond,s->nomiDecl[i]);
			elencoAggiungi(&s->condivise,&s->nCondivise,&s->capCondivise,s->nomiDecl[i]);
		}
	}
	varLocaleChiudi(s,(L&1) || (L&16));       // una variabile shared e' anche local
	if (cond) {emit_s(P_SHARED,cond);free(cond);}
}

// il nome (gia' dichiarato nello scope in cima, eventualmente nascosto) e' una costante
static void costanteDichiara(parserState* s,const char* nome){
	if (s->nScopi==0) return;
	scope* sc=&s->scopi[s->nScopi-1];
	elencoAggiungi(&sc->cost,&sc->nc,&sc->capc,nome);
	emit_s(P_CONST,nome);
}

// un nome preso con from (nello scope del modulo)
void scopeDichiaraEsterno(parserState* s,const char* nome){
	if (s->nScopi==0) return;
	scope* sc=&s->scopi[s->nScopi-1];
	elencoAggiungi(&sc->est,&sc->ne,&sc->cape,nome);
}

// lo scope in cui un'assegnazione al nome scritto si compilerebbe per posizione (le stesse
// condizioni di emitAccessoNome), NULL se si compilerebbe per nome; *ris = il nome risolto
// un nome dichiarato da func, proc, class, type, enum o import e' costante (change
// nomi-dichiarati-costanti): entra nella lista delle costanti dello scope in cima, senza p-code
// (il pcode della dichiarazione lo marca da se' a runtime). In una classe: i metodi e gli enum.
void nomeCostante(parserState* s,const char* nome){
	if (s->nScopi==0) return;
	scope* sc=&s->scopi[s->nScopi-1];
	elencoAggiungi(&sc->cost,&sc->nc,&sc->capc,nome);
}

// --- classi generiche (change classi-generiche)
//
// I parametri di tipo letti da generic_par ("T:k", k = numero di vincoli, gia' emessi) aspettano qui
// l'azione di classname o di funcname/procname. Un parametro valore (change parametri-valore,
// vincoli=-1) e' "n=1": il suo tipo, gia' emesso, e' l'unico oggetto sulla pila.
void parTipoAggiungi(parserState* s,const char* nome,int vincoli){
	if (s->nParTipo==s->capParTipo){
		s->capParTipo=s->capParTipo?s->capParTipo*2:4;
		s->parTipo=realloc(s->parTipo,s->capParTipo*sizeof(char*));
	}
	char* t=malloc(strlen(nome)+16);
	if (vincoli<0) sprintf(t,"%s=1",nome);
	else sprintf(t,"%s:%d",nome,vincoli);
	s->parTipo[s->nParTipo++]=t;
}

// toglie ":k" o "=1" dal parametro (resta il nome); vero per un parametro valore
static int parTipoNome(char* t){
	char* p=strpbrk(t,":=");
	int valore=p && *p=='=';
	if (p) *p=0;
	return valore;
}

void parTipoSvuota(parserState* s){
	for(int i=0;i<s->nParTipo;i++) free(s->parTipo[i]);
	s->nParTipo=0;
}

// --- funzioni generiche (change funzioni-generiche, D1/D4)
//
// generic di una func/proc: al modulo o in una classe (metodo generico, change metodi-generici)
// emette GENERIC_FUNC "T:k U:j" e lascia i parametri a funcname/procname (parTipoFunzione)
void genericoFunzione(parserState* s){
	int modulo=s->nScopi==1 && s->scopi[0].funzione==SCOPE_MODULO;
	int classe=s->nScopi==2 && s->scopi[1].funzione==SCOPE_CLASSE;
	if (!modulo && !classe) {               // non dovrebbe accadere: le func stanno al modulo o nelle classi
		emit_s(P_COMMENT,"da fare generics ...");
		parTipoSvuota(s);
		return;
	}
	int l=1;
	for(int i=0;i<s->nParTipo;i++) l+=strlen(s->parTipo[i])+1;
	char* op=malloc(l);
	op[0]=0;
	for(int i=0;i<s->nParTipo;i++) {if (i) strcat(op," ");strcat(op,s->parTipo[i]);}
	emit_s(P_GENERIC_FUNC,op);
	free(op);
	s->parTipoFunz=1;                       // il tipo del risultato legge T per nome
}

// funcname/procname, con lo scope della funzione appena aperto: i parametri di tipo in partipo
void parTipoFunzione(parserState* s){
	if (!s->parTipoFunz) return;
	scope* sc=&s->scopi[s->nScopi-1];
	for(int i=0;i<s->nParTipo;i++) {
		char* t=s->parTipo[i];
		if (parTipoNome(t)) elencoAggiungi(&sc->partipov,&sc->npv,&sc->cappv,t);
		elencoAggiungi(&sc->partipo,&sc->npt,&sc->cappt,t);
	}
	parTipoSvuota(s);
	s->parTipoFunz=0;
}

// il nome e' un parametro di tipo della func/proc generica che si sta compilando (firma o corpo)
static int parametroDiTipoFunz(parserState* s,const char* nome){
	if (s->parTipoFunz) {
		size_t n=strlen(nome);
		for(int i=0;i<s->nParTipo;i++)
			if (strncmp(s->parTipo[i],nome,n)==0 && (s->parTipo[i][n]==':' || s->parTipo[i][n]=='=')) return 1;
		return 0;
	}
	if (s->nScopi<2) return 0;
	scope* sc=&s->scopi[s->nScopi-1];
	return sc->funzione==SCOPE_FUNZIONE && elencoHa(sc->partipo,sc->npt,nome);
}

// un nome dichiarato nella funzione (var, parametro, variabile di ciclo) non puo' essere un
// parametro di tipo
static void controllaNonParTipo(parserState* s,const char* nome){
	if (s->parTipoFunz || !parametroDiTipoFunz(s,nome)) return;
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	scope* sc=&s->scopi[s->nScopi-1];
	diagPos(riga,colonna,"'%s' is a %s parameter and cannot be declared\n",nome,elencoHa(sc->partipov,sc->npv,nome)?"value":"type");
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}

// classname: CLASS nome, o GENERIC_CLASS "nome T:k U:j" con i parametri di tipo, che nello scope
// della classe sono membri costanti e parametri (LOAD_PARTIPO nei metodi)
void classeApri(parserState* s,const char* nome){
	if (s->nParTipo==0) emit_s(P_CLASS,nome);
	else {
		int l=strlen(nome)+1;
		for(int i=0;i<s->nParTipo;i++) l+=strlen(s->parTipo[i])+1;
		char* op=malloc(l);
		strcpy(op,nome);
		for(int i=0;i<s->nParTipo;i++) {strcat(op," ");strcat(op,s->parTipo[i]);}
		emit_s(P_GENERIC_CLASS,op);
		free(op);
	}
	scopeDichiara(s,nome);
	nomeCostante(s,nome);
	scopeApri(s,SCOPE_CLASSE);
	scopeNome(s,nome);
	scope* sc=&s->scopi[s->nScopi-1];
	for(int i=0;i<s->nParTipo;i++) {
		char* t=s->parTipo[i];
		if (parTipoNome(t)) elencoAggiungi(&sc->partipov,&sc->npv,&sc->cappv,t);   // solo il nome
		scopeDichiara(s,t);
		nomeCostante(s,t);
		elencoAggiungi(&sc->partipo,&sc->npt,&sc->cappt,t);
	}
	parTipoSvuota(s);
}

// il nome e' un parametro di tipo della classe che contiene il metodo in cima
static int parametroDiTipo(parserState* s,const char* nome){
	if (!scopeInMetodo(s)) return 0;
	scope* cl=&s->scopi[s->nScopi-2];
	return elencoHa(cl->partipo,cl->npt,nome);
}

static scope* scopeDellAccesso(parserState* s,const char* nome,const char** ris){
	nome=nomeRisolto(s,nome);
	*ris=nome;
	if (scopePosizione(s,nome)>=0) return &s->scopi[s->nScopi-1];
	if (scopePosizioneModulo(s,nome)>=0) return &s->scopi[0];
	return NULL;
}

// il nome scritto, assegnato qui, e' una costante visibile al compilatore? Se si', errore alla
// posizione data. perRif: passato come @nome
static void controllaScritturaPura(parserState* s,const char* nome,int perRif,int riga,int colonna,int byte);
static void condivisaControlla(parserState* s,const char* nome,int riga,int colonna,int byte);
static void controllaAssegnabile(parserState* s,const char* nome,int perRif,int riga,int colonna,int byte){
	const char* r;
	condivisaControlla(s,nomeRisolto(s,nome),riga,colonna,byte);
	controllaScritturaPura(s,nome,perRif,riga,colonna,byte);
	scope* sc=scopeDellAccesso(s,nome,&r);
	int parTipo=sc==NULL && parametroDiTipoFunz(s,nome);  // T di una func, U di un metodo: costanti
	// in un metodo, un nome non locale che e' un metodo o un enum della classe che lo contiene
	if (!sc && scopeInMetodo(s)) sc=&s->scopi[s->nScopi-2];
	if (sc && s->listaVar && !s->inConst) scritturaInLista(s,(int)(sc-s->scopi),r,perRif,riga,colonna,byte);
	if (!parTipo && (!sc || !elencoHa(sc->cost,sc->nc,r))) return;
	if (perRif) diagPos(riga,colonna,"'%s' is a constant and cannot be passed by reference\n",nome);
	else diagPos(riga,colonna,"'%s' is a constant and cannot be assigned\n",nome);
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}

// come sopra, alla posizione dell'ultimo ID letto (azioni ridotte subito dopo il nome)
void controllaAssegnabileId(parserState* s,const char* nome,int perRif){
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	controllaAssegnabile(s,nome,perRif,riga,colonna,byte);
}

// le variabili di un for each o di una comprehension (ridotte a IN: l'ultimo ID e' l'ultima variabile)
void controllaForeach(parserState* s,const char* nome,const char* chiave){
	controllaAssegnabileId(s,nome,0);
	if (chiave) controllaAssegnabileId(s,chiave,0);
}

// thismodule.k := ... (o this.k fuori dalle classi): il ref appena compilato e' solo THISMODULE
// (nessun p-code dopo) e k e' una costante del modulo
static void controllaLocalePunto(parserState* s,const char* nome);
static int scopePuro(parserState* s);
void controllaStoreX(parserState* s,const char* nome){
	controllaLocalePunto(s,nome);
	if (scopePuro(s) && s->fineThis>=0 && s->fineThis==emit_pos()) {   // this.x := in una funzione pura
		int riga,colonna,byte;
		ultimoId(s,&riga,&colonna,&byte);
		diagPos(riga,colonna,"'%s' cannot be assigned in a pure func\n",nome);
		mostraSeCorrente(s,riga,byte);
		s->errors++;
	}
	if (s->fineThismodule!=emit_pos() || s->nScopi==0 || s->scopi[0].funzione!=SCOPE_MODULO) return;
	scope* m=&s->scopi[0];
	if (!elencoHa(m->cost,m->nc,nome)) return;
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	diagPos(riga,colonna,"'%s' is a constant and cannot be assigned\n",nome);
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}

// fine del corpo di una classe (lo scope della classe e' in cima): lo scope, con i nomi usati nei
// metodi, va tra le classi in sospeso con la posizione del buffer dove andra' CLASSUSE; poi ENDCLASS
// un'istruzione del corpo di una classe, e -? "frase" come corpo di una classe (change domande-classi):
// TODO va fra gli inizializzatori, quindi si ferma chi costruisce un'istanza e non la dichiarazione
void membroClasse(parserState* s){
	if (s->nScopi>0) s->scopi[s->nScopi-1].nMembri++;
}
static void classeDaScrivereErrore(parserState* s,int riga,int colonna,int byte){
	diagPos(riga,colonna,"'-?' must be the only statement of a class body\n");
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}
static void intervalloIniziale(parserState* s,int a);
static scope* classeInWith(parserState* s,int i);
void classeDaScrivere(parserState* s,const char* frase){
	if (s->nScopi==0) return;
	scope* c=&s->scopi[s->nScopi-1];
	if (c->nMembri>0) {
		if (c->daScrivere!=2) classeDaScrivereErrore(s,s->menoRiga,s->menoColonna,s->menoByte);
		c->daScrivere=2;
		return;
	}
	c->daScrivere=1;c->daScrivereRiga=s->menoRiga;c->daScrivereColonna=s->menoColonna;
	int a=emit_pos();
	emit_line(s->menoRiga,"");
	emit_s(P_TODO,frase);
	emit(P_POP);
	intervalloIniziale(s,a);
}
static void controllaEffettiThis(parserState* s,scope* c);
void scopeChiudiClasse(parserState* s){
	if (s->nScopi>0 && s->scopi[s->nScopi-1].daScrivere==1 && s->scopi[s->nScopi-1].nMembri>1)
		classeDaScrivereErrore(s,s->scopi[s->nScopi-1].daScrivereRiga,s->scopi[s->nScopi-1].daScrivereColonna,0);
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE){
		if (s->nClassi==s->capClassi){
			s->capClassi=s->capClassi?s->capClassi*2:8;
			s->classi=realloc(s->classi,s->capClassi*sizeof(classeSospesa));
		}
		controllaEffettiThis(s,&s->scopi[s->nScopi-1]);    // change attributi-negli-effetti
		classeSospesa* c=&s->classi[s->nClassi++];
		c->pos=emit_pos();
		scopeSospendi(s,&c->sc);
		emit(P_ENDCLASS);
		return;
	}
	emit(P_ENDCLASS);
	scopeChiudi(s);
}

// --- inizializzatori degli attributi (vedi la change inizializzatori-attributi, D1)
//
// In un corpo di classe "var T x := e" emette nel corpo "VAR x" (lo slot della classe vale nil) e
// un intervallo "LINE <riga>  <e>  STORE x  POP" che alla chiusura della classe va nel metodo
// nascosto "PROC campi.init ENDPARM ... ENDPROC", eseguito per ogni istanza prima di Init.
// L'espressione si compila in uno scope di funzione sopra quello della classe, cioe' come il corpo
// di un metodo: this e' THIS, i nomi del modulo finiscono in CLASSUSE. Fuori dalle classi non
// cambia niente (VAR_STORE).

// var x senza inizializzazione (var_list): VAR, o BLOCK_VAR con il nome nascosto in un blocco
// var default (change var-default). Il valore vuoto lo sceglie l'interprete dal tipo (un alias non lo
// conosce il compilatore): EMPTY x lo mette sopra il tipo, e VAR_STORE lo usa come un valore iniziale.
// In una classe DEFAULT x segna l'attributo e l'inizializzatore, in campi.init, e' EMPTY_OF x
static void intervalloIniziale(parserState* s,int a);
static scope* classeInWith(parserState* s,int i);
static void varVuota(parserState* s,const char* nome,int riga,int colonna,int byte){
	if (classeInWith(s,s->nScopi-1)) {
		diagPos(riga,colonna,"an attribute inside a with cannot have an initializer\n");
		mostraSeCorrente(s,riga,byte);
		s->errors++;
	}
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE) {
		emit_s(P_VAR,nome);
		emit_s(P_DEFAULT,nome);
		int a=emit_pos();
		emit_line(s->lineNo,s->rigaTesto);
		emit_s(P_EMPTY_OF,nome);
		emit_s(P_STORE,nome);
		emit(P_POP);
		intervalloIniziale(s,a);
		scopeDichiara(s,nome);
		return;
	}
	char* nascosto=variabileDiBlocco(s,nome,riga,colonna,byte);
	emit_s(P_EMPTY,nascosto?nascosto:nome);
	emit_s(nascosto?P_BLOCK_VAR_STORE:P_VAR_STORE,nascosto?nascosto:nome);
	if (nascosto) free(nascosto);
	else scopeDichiara(s,nome);
}
void varSenzaValore(parserState* s,const char* nome){
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	if (s->inDefault) {varVuota(s,nome,riga,colonna,byte);return;}
	if (s->inConst) {
		diagPos(riga,colonna,"constant '%s' needs a value\n",nome);
		mostraSeCorrente(s,riga,byte);
		s->errors++;
	}
	char* nascosto=variabileDiBlocco(s,nome,riga,colonna,byte);
	if (nascosto) {
		emit_s(P_BLOCK_VAR,nascosto);
		declVarRegistra(s,nascosto,0,riga,colonna,byte,-1);
		free(nascosto);
		return;
	}
	emit_s(P_VAR,nome);
	scopeDichiara(s,nome);
	declVarRegistra(s,nome,0,riga,colonna,byte,-1);
}

// --- stati delle classi (change stati-classi)
//
// "with <cond> [Nome]" in un corpo di classe: la condizione si compila in uno scope di funzione
// sopra quello della classe (come un inizializzatore: this, campi e metodi col nome nudo) e si
// avvolge sul posto nella funzione nascosta "BOOL_TYPE FUNC with.<k> ENDPARM ... STORE_RESULT POP
// ENDFUNC"; segue "CLASS_WITH k padre riga [Nome]". I metodi del blocco cominciano con
// "STATE_PRE Classe k", le var del blocco sono seguite da "GUARD k nomi".

// lo scope della classe se ha un with aperto, altrimenti NULL; i = indice dello scope
static scope* classeInWith(parserState* s,int i){
	if (i<0 || i>=s->nScopi) return NULL;
	scope* c=&s->scopi[i];
	return c->funzione==SCOPE_CLASSE && c->nw>0?c:NULL;
}

void withClasseApri(parserState* s){
	s->withRiga=s->lineNo;
	s->withInizio=emit_pos();
	emit_line(s->lineNo,s->rigaTesto);
	scopeApri(s,SCOPE_FUNZIONE);
	s->scopi[s->nScopi-1].inizializzatore=1;   // inherited non ha senso nella condizione
	s->scopi[s->nScopi-1].chiamatePure=1;      // change funzioni-pure: la condizione chiama solo funzioni pure
}

void withClasseTesta(parserState* s,const char* nome){
	scopeChiudi(s);                            // lo scope di funzione della condizione
	if (s->nScopi==0 || s->scopi[s->nScopi-1].funzione!=SCOPE_CLASSE) return;
	scope* c=&s->scopi[s->nScopi-1];
	membroClasse(s);
	int k=++c->withConta;
	int padre=c->nw>0?c->withPila[c->nw-1]:0;
	emit(P_STORE_RESULT);
	emit(P_POP);
	emit(P_ENDFUNC);
	int fine=emit_pos();
	char op[300];
	snprintf(op,sizeof op,"with.%d",k);
	emit(P_BOOL_TYPE);
	emit_s(P_FUNC,op);
	emit(P_ENDPARM);
	emit_rotate(s->withInizio,fine);           // l'intestazione davanti alla condizione
	if (nome) snprintf(op,sizeof op,"%d %d %d %s",k,padre,s->withRiga,nome);
	else snprintf(op,sizeof op,"%d %d %d",k,padre,s->withRiga);
	emit_s(P_CLASS_WITH,op);
	if (nome) {scopeDichiara(s,nome);nomeCostante(s,nome);}
	if (c->nw==c->capw){
		c->capw=c->capw?c->capw*2:4;
		c->withPila=realloc(c->withPila,c->capw*sizeof(int));
	}
	c->withPila[c->nw++]=k;
}

// --- invarianti (change invarianti) ---
//
// Di ciclo: in testa al corpo di while/for/for each/repeat. Il codice (con la sua LINE) si sposta
// subito dopo la LABEL del test, seguito dalla LINE della riga del ciclo (gli errori della condizione
// restano su quella riga); per repeat prima della condizione di until. Di classe: come la condizione
// di un with di classe, la funzione nascosta invariant.<k> (e invariant.<k>.m per il messaggio),
// poi CLASS_INVARIANT "<k> <riga> <1|2>"

void contrattoApri(parserState* s);
void contrattoChiudi(parserState* s);

// la riga dell'ultima LINE prima della posizione pos del buffer (0 se non c'e')
static int rigaPrima(int pos){
	int i=pos;
	while (i>0) {
		int fine=i-1;                          // il '\n' della riga precedente
		int ini=fine;
		while (ini>0 && emit_buf[ini-1]!='\n') ini--;
		if (emit_buf[ini]==(char)(P_LINE+31)) return atoi(emit_buf+ini+1);
		i=ini;
	}
	return 0;
}

void cicloApri(parserState* s,int dest){
	if (s->nCicli==s->capCicli){
		s->capCicli=s->capCicli?s->capCicli*2:8;
		s->cicli=realloc(s->cicli,s->capCicli*sizeof(*s->cicli));
	}
	struct cicloInv* c=&s->cicli[s->nCicli++];
	c->dest=c->fine=dest;c->a=c->b=-1;
}
void cicloChiudi(parserState* s){if (s->nCicli>0) s->nCicli--;}

// la funzione nascosta della condizione o del messaggio di un invariant di classe: apre lo scope come
// la condizione di un with (withClasseApri)
static void invFunzApri(parserState* s){
	s->invInizio=emit_pos();
	emit_line(s->lineNo,s->rigaTesto);
	scopeApri(s,SCOPE_FUNZIONE);
	s->scopi[s->nScopi-1].inizializzatore=1;   // inherited non ha senso nella condizione
	s->scopi[s->nScopi-1].chiamatePure=1;      // contesto puro: le chiamate sono marcate P
}
static void invFunzChiudi(parserState* s,const char* nome){
	scopeChiudi(s);
	if (s->invTipo!=2) {emit_tronca(s->invInizio);return;}
	emit(P_STORE_RESULT);
	emit(P_POP);
	emit(P_ENDFUNC);
	int fine=emit_pos();
	emit(P_ANY_TYPE);                          // any: un risultato non bool e' l'errore dell'invariante
	emit_s(P_FUNC,nome);
	emit(P_ENDPARM);
	emit_rotate(s->invInizio,fine);            // l'intestazione davanti alla condizione
}

void invariantApri(parserState* s){
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE) {
		if (classeInWith(s,s->nScopi-1)) {
			diagPos(s->invRiga,s->invColonna,"an invariant cannot be inside a with\n");
			mostraSeCorrente(s,s->invRiga,s->invByte);
			s->errors++;
			s->invTipo=3;
		} else {
			s->invTipo=2;
			s->invK=++s->scopi[s->nScopi-1].invConta;
			s->invRigaDecl=s->lineNo;
		}
		invFunzApri(s);
		return;
	}
	s->inContratto++;                          // contesto puro: le chiamate sono marcate P
	if (s->invCiclo && s->nCicli>0) {
		s->invTipo=1;
		// la LINE della riga dell'invariant e' l'ultimo pcode emesso (dopo il primo token della riga)
		s->invInizio=emit_ultimaLinea>=0?emit_ultimaLinea:emit_pos();
		emit_inserisci(s->invInizio,P_CHECK,"");
	} else {
		diagPos(s->invRiga,s->invColonna,"'invariant' must be at the start of a loop body or in a class body\n");
		mostraSeCorrente(s,s->invRiga,s->invByte);
		s->errors++;
		s->invTipo=0;
		s->invInizio=emit_pos();
	}
}

// i due punti del messaggio: per un invariant di classe chiude la funzione della condizione e apre
// quella del messaggio
void invariantDuePunti(parserState* s){
	if (s->invTipo<2) return;
	char nome[64];
	snprintf(nome,sizeof nome,"invariant.%d",s->invK);
	invFunzChiudi(s,nome);
	invFunzApri(s);
}

void invariantChiudi(parserState* s,int n){
	char nome[64];
	if (s->invTipo>=2) {
		if (n==2) snprintf(nome,sizeof nome,"invariant.%d.m",s->invK);
		else snprintf(nome,sizeof nome,"invariant.%d",s->invK);
		invFunzChiudi(s,nome);
		if (s->invTipo==2) {
			snprintf(nome,sizeof nome,"%d %d %d",s->invK,s->invRigaDecl,n);
			emit(P_CHECK);
			emit_s(P_CLASS_INVARIANT,nome);
		}
		return;
	}
	contrattoChiudi(s);
	if (s->invTipo==0) {emit_tronca(s->invInizio);return;}
	emit_i(P_INVARIANT,n);
	struct cicloInv* c=&s->cicli[s->nCicli-1];
	if (c->dest<0) {                           // repeat: si sposta prima di until (ripetiInvarianti)
		if (c->a<0) c->a=s->invInizio;
		c->b=emit_pos();
		return;
	}
	emit_line(rigaPrima(c->dest),"");          // dopo l'invariante, di nuovo la riga del ciclo
	int len=emit_pos()-s->invInizio;
	emit_rotate(c->fine,s->invInizio);         // l'invariante subito dopo la LABEL (e i precedenti)
	c->fine+=len;
}

// until di repeat: gli invarianti del corpo si spostano in fondo, prima della condizione
void ripetiInvarianti(parserState* s){
	if (s->nCicli==0) return;
	struct cicloInv* c=&s->cicli[s->nCicli-1];
	if (c->dest>=0 || c->a<0) return;
	int riga=rigaPrima(emit_pos());            // la riga di until
	emit_rotate(c->a,c->b);
	emit_line(riga,"");
}

// end del blocco with
void withClasseChiudi(parserState* s){
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE && s->scopi[s->nScopi-1].nw>0)
		s->scopi[s->nScopi-1].nw--;
}

// funcname/procname, prima di aprire lo scope del metodo: Init e Done non possono stare in un with
void withNomeMetodo(parserState* s,const char* nome){
	if ((strcmp(nome,"Init")!=0 && strcmp(nome,"Done")!=0) || classeInWith(s,s->nScopi-1)==NULL) return;
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	diagPos(riga,colonna,"%s cannot be inside a with\n",nome);
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}

// inizio del corpo di un metodo dentro un with: il pre implicito, prima di tutto il resto
static void withPreMetodo(parserState* s){
	scope* c=classeInWith(s,s->nScopi-2);
	scope* f=&s->scopi[s->nScopi-1];
	if (c==NULL || f->funzione!=SCOPE_FUNZIONE || c->nome==NULL || f->nome==NULL) return;
	char op[600];
	snprintf(op,sizeof op,"%s %d %s",c->nome,c->withPila[c->nw-1],f->nome);
	emit(P_CHECK);
	emit_s(P_STATE_PRE,op);
}

// fine di una var in un with: GUARD k nomi
static void withGuardia(parserState* s){
	scope* c=classeInWith(s,s->nScopi-1);
	if (c==NULL || s->nNomiDecl==0) return;
	size_t len=16;
	for(int i=0;i<s->nNomiDecl;i++) len+=strlen(s->nomiDecl[i])+1;
	char* op=malloc(len);
	snprintf(op,len,"%d",c->withPila[c->nw-1]);
	for(int i=0;i<s->nNomiDecl;i++){strcat(op," ");strcat(op,s->nomiDecl[i]);}
	emit(P_CHECK);
	emit_s(P_GUARD,op);
	free(op);
}

// ASSIGN di un var_list: in una classe apre l'intervallo
void varInitApri(parserState* s){
	ultimoId(s,&s->varRiga,&s->varColonna,&s->varByte);  // il nome della var, per gli errori dei blocchi
	if (s->inDefault) {
		diagPos(s->varRiga,s->varColonna,"a default variable cannot have a value\n");
		mostraSeCorrente(s,s->varRiga,s->varByte);
		s->errors++;
	}
	if (classeInWith(s,s->nScopi-1)) {         // change stati-classi
		if (s->listaVar && !s->inConst) {      // il testo dipende da un const in coda: in varChiudi
			if (s->nWithRinv==s->capWithRinv){
				s->capWithRinv=s->capWithRinv?s->capWithRinv*2:4;
				s->withRinv=realloc(s->withRinv,s->capWithRinv*sizeof(*s->withRinv));
			}
			s->withRinv[s->nWithRinv++]=(struct posRinv){s->varRiga,s->varColonna,s->varByte};
		} else {
			diagPos(s->varRiga,s->varColonna,s->inConst?"a constant attribute cannot be inside a with\n":"an attribute inside a with cannot have an initializer\n");
			mostraSeCorrente(s,s->varRiga,s->varByte);
			s->errors++;
		}
	}
	if (s->nScopi==0 || s->scopi[s->nScopi-1].funzione!=SCOPE_CLASSE) return;
	s->initAttivo=1;
	s->initInizio=emit_pos();
	emit_line(s->lineNo,s->rigaTesto);
	scopeApri(s,SCOPE_FUNZIONE);
	s->scopi[s->nScopi-1].inizializzatore=1;
}

// [a, posizione corrente) e' un intervallo del metodo nascosto campi.init
static void intervalloIniziale(parserState* s,int a){
	if (s->nInitInt+2>s->capInitInt){
		s->capInitInt=s->capInitInt?s->capInitInt*2:16;
		s->initInt=realloc(s->initInt,s->capInitInt*sizeof(int));
	}
	s->initInt[s->nInitInt++]=a;
	s->initInt[s->nInitInt++]=emit_pos();
}

// fine dell'inizializzatore di nome
void varInitChiudi(parserState* s,const char* nome){
	if (!s->initAttivo) {
		// il nome si dichiara dopo l'inizializzatore (var x := x legge la x di fuori)
		char* nascosto=variabileDiBlocco(s,nome,s->varRiga,s->varColonna,s->varByte);
		if (nascosto) {
			emit_s(P_BLOCK_VAR_STORE,nascosto);
			if (s->inConst) costanteDichiara(s,nascosto);
			else declVarRegistra(s,nascosto,1,s->varRiga,s->varColonna,s->varByte,-1);
			free(nascosto);
			return;
		}
		emit_s(P_VAR_STORE,nome);
		scopeDichiara(s,nome);
		if (s->inConst) costanteDichiara(s,nome);
		else declVarRegistra(s,nome,1,s->varRiga,s->varColonna,s->varByte,-1);
		return;
	}
	s->initAttivo=0;
	scopeChiudi(s);                            // lo scope di funzione dell'espressione
	// un attributo const (change costanti-attributo): STORE_INIT scrive anche se il nome e' costante;
	// CONST nel corpo della classe, dopo VAR, marca il nome nel layout della classe
	int store=emit_pos();
	emit_s(s->inConst?P_STORE_INIT:P_STORE,nome);
	emit(P_POP);
	int fine=emit_pos();
	emit_s(P_VAR,nome);
	if (s->inConst) emit_s(P_CONST,nome);
	emit_rotate(s->initInizio,fine);           // VAR x (e CONST x) davanti all'intervallo
	int a=s->initInizio+(emit_pos()-fine);
	int storeOra=store+(a-s->initInizio);      // la riga STORE x dopo la rotazione
	intervalloIniziale(s,a);
	scopeDichiara(s,nome);
	if (s->inConst) nomeCostante(s,nome);     // nel cost della classe: x := ... in un metodo e' un errore
	else declVarRegistraIn(s,nome,1,s->varRiga,s->varColonna,s->varByte,a,storeOra);
}

// fine del corpo della classe, prima di ENDCLASS: gli intervalli vanno in fondo nell'ordine del
// testo dentro "PROC campi.init ENDPARM ... ENDPROC", e il tutto prima della LINE della riga di
// end (l'ultima emessa), cosi' gli errori di ENDCLASS citano ancora quella riga
void campiInitChiudi(parserState* s){
	if (s->nInitInt==0) return;
	int linea=emit_ultimaLinea;
	for(int k=0;k<s->nInitInt;k+=2){
		int a=s->initInt[k],b=s->initInt[k+1];
		emit_rotate(a,b);
		for(int j=k+2;j<s->nInitInt;j++) if (s->initInt[j]>=b) s->initInt[j]-=b-a;
		if (linea>=b) linea-=b-a;
		for(int c=0;c<s->nCorpi;c++) if (s->corpi[c].dest>=b) s->corpi[c].dest-=b-a;   // change corpi-separati
	}
	int inizio=emit_pos();
	for(int k=0;k<s->nInitInt;k+=2) inizio-=s->initInt[k+1]-s->initInt[k];
	int testa=emit_pos();
	emit_s(P_PROC,"campi.init");
	emit(P_ENDPARM);
	emit_rotate(inizio,testa);                 // l'intestazione davanti agli intervalli
	emit(P_ENDPROC);
	if (linea>=0 && linea<inizio) emit_rotate(linea,inizio); // la LINE di end (e cio' che segue) dopo il metodo
	s->nInitInt=0;
}

// fine sorgente, scope del modulo ancora aperto e completo: per ogni classe in sospeso tiene i nomi
// usati nei metodi che non sono suoi membri e che il modulo dichiara (anche dopo la classe) e, se ne
// resta qualcuno, inserisce "CLASSUSE nome nome ..." alla sua posizione; ogni corpo separato (change
// corpi-separati) va alla sua. Dall'ultima posizione alla prima: un inserimento sposta solo quello
// che segue, quindi le posizioni precedenti restano valide. Classi e corpi sono gia' in ordine di
// posizione, e la posizione di una classe viene dopo quelle dei suoi metodi.
void inserisciFineSorgente(parserState* s){
	if (s->nScopi==0 || s->scopi[0].funzione!=SCOPE_MODULO) return;
	scope* modulo=&s->scopi[0];
	int k=s->nCorpi-1;
	for(int c=s->nClassi-1;c>=-1;c--){
		for(;k>=0 && (c<0 || s->corpi[k].dest>s->classi[c].pos);k--)
			emit_inserisciTesto(s->corpi[k].dest,s->corpi[k].testo,s->corpi[k].len);
		if (c<0) break;
		scope* cl=&s->classi[c].sc;
		int len=0;
		for(int i=0;i<cl->nu;i++) len+=strlen(cl->usati[i])+1;
		char* op=malloc(len+1);
		op[0]='\0';
		for(int i=0;i<cl->nu;i++){
			if (scopeCerca(cl,cl->usati[i])>=0 || scopeCerca(modulo,cl->usati[i])<0) continue;
			if (op[0]) strcat(op," ");
			strcat(op,cl->usati[i]);
		}
		if (op[0]) emit_inserisci(s->classi[c].pos,P_CLASSUSE,op);
		free(op);
	}
}

// testa del ciclo for each, comune allo statement e alle comprehension: la collezione (o le
// due della visita parallela, n==2) e' gia' sullo stack, la trasforma in iteratore, registra le variabili (liberandone i nomi),
// assegna le due label e apre il ciclo
void foreachFine(parserState* s,foreachloop* n);
void foreachTesta(foreachloop* n,parserState* sState){
	// le variabili dichiarate nella testa diventano visibili adesso, dopo la collezione
	for(int i=0;i<2;i++) if (n->testa && n->vis[i]) bloccoAttiva(sState,n->vis[i],n->nas[i]);
	if (n->n==2) emit_i(P_FOREACH_INIT,2); else emit(P_FOREACH_INIT);
	emit_s(P_FOREACH_VAR,nomeRisolto(sState,n->name));
	if (n->key) emit_s(P_FOREACH_KEY,nomeRisolto(sState,n->key));
	dispose(&n->name);
	if (n->key) dispose(&n->key);
	n->start=sState->labelCnt++;
	n->last=sState->labelCnt++;
	emit_i(P_LABEL,n->start);
	n->testaPos=emit_pos();
	emit_i(P_FOREACH_NEXT,n->last);
	n->clausole=0;n->withPos=-1;n->fino=NULL;n->finoLen=n->finoRiga=0;
}

// --- with, while e until nella testa di un for each o di una comprehension (change chiusura-for-each)
//
// Il ciclo e': LABEL start, FOREACH_NEXT last, <while> IF_FALSE last, <with> IF_FALSE start, corpo,
// GOTO start (con until: <until> IF_FALSE start), LABEL last, POP. La testa e' in fondo al buffer e nessuno ne ha
// registrato le posizioni: il while si scambia con un with scritto prima, l'until si stacca e torna in
// fondo dopo il corpo (foreachChiudi).
void clausolaApri(parserState* s,clausola* c,int quale){
	c->quale=quale;
	c->pos=emit_pos();
	c->riga=rigaPrima(c->pos);
	c->dRiga=s->clRiga;c->dColonna=s->clColonna;c->dByte=s->clByte;
}
void clausolaChiudi(parserState* s,foreachloop* n,clausola* c){
	if (n->clausole&c->quale) {
		diagPos(c->dRiga,c->dColonna,"'%s' is repeated\n",c->quale==CL_WITH?"with":c->quale==CL_WHILE?"while":"until");
		mostraSeCorrente(s,c->dRiga,c->dByte);
		s->errors++;
		emit_tronca(c->pos);
		return;
	}
	n->clausole|=c->quale;
	if (c->quale==CL_WITH) {
		n->withPos=c->pos;
		emit_i(P_IF_FALSE,n->start);
	} else if (c->quale==CL_WHILE) {
		emit_i(P_IF_FALSE,n->last);
		if (n->withPos>=0) {
			int lw=c->pos-n->withPos,lh=emit_pos()-c->pos;
			emit_rotate(n->withPos,c->pos);
			if (emit_ultimaLinea>=c->pos) emit_ultimaLinea-=lw;
			else if (emit_ultimaLinea>=n->withPos) emit_ultimaLinea+=lh;
		}
	} else {
		n->finoRiga=c->riga;
		n->fino=emit_stacca(c->pos,&n->finoLen);
	}
}

// riemette in fondo il p-code [da,a) con label nuove: gli invarianti all'uscita di until
static void copiaConLabel(parserState* s,int da,int a){
	int (*coppie)[2]=NULL,n=0,cap2=0,c;          // label vecchia e nuova
	size_t cap=a-da+1;
	char* op=malloc(cap);
	for(int p=da;p<a;) {
		int dopo=emit_leggi(p,&c,op,(int)cap);
		if (c==P_LABEL || c==P_GOTO || c==P_IF_FALSE || c==P_IF_OR || c==P_IF_AND || c==P_FOR_TEST || c==P_FOREACH_NEXT) {   // CASE e CASE_STATE no: solo espressioni
			int l=atoi(op),i=0;
			while (i<n && coppie[i][0]!=l) i++;
			if (i==n) {
				if (n==cap2) {cap2=cap2?cap2*2:16;coppie=realloc(coppie,cap2*sizeof(*coppie));}
				coppie[n][0]=l;coppie[n++][1]=s->labelCnt++;
			}
			emit_i(c,coppie[i][1]);
		} else if (c==P_LINE) emit_line(atoi(op),"");
		else if (op[0]) emit_s(c,op);
		else emit(c);
		p=dopo;
	}
	free(coppie);
	free(op);
}

// fine del corpo di un for each o dell'elemento di una comprehension: la condizione di until, il salto
// alla testa e l'uscita. corpo: e' un for each, che puo' avere invarianti: si controllano anche
// quando si esce da qui
void foreachChiudi(parserState* s,foreachloop* n,int corpo){
	if (n->fino) {
		int riga=rigaPrima(emit_pos());
		struct cicloInv* c=corpo && s->nCicli>0?&s->cicli[s->nCicli-1]:NULL;
		if (riga!=n->finoRiga) emit_line(n->finoRiga,"");
		emit_inserisciTesto(emit_pos(),n->fino,n->finoLen);
		free(n->fino);
		n->fino=NULL;
		emit_i(P_IF_FALSE,n->start);
		if (c && c->fine>c->dest) copiaConLabel(s,c->dest,c->fine);
		emit_i(P_LABEL,n->last);
		emit(P_POP);
		if (rigaPrima(emit_pos())!=riga) emit_line(riga,"");   // altre istruzioni sulla riga dell'end
	} else {
		emit_i(P_GOTO,n->start);
		emit_i(P_LABEL,n->last);
		emit(P_POP);
	}
	foreachFine(s,n);
}

// --- variabili dichiarate nella testa dei cicli (change variabile-nella-testa)
//
// "for int i := ...", "for each int v, str k in ...", e le stesse teste nelle comprehension: la
// variabile e' una variabile di blocco del blocco di testa, che avvolge testa e corpo (for each e
// comprehension lo aprono sempre, in for_each; for solo con il tipo). La testa la riserva (nome
// nascosto, posizione) ed emette subito BLOCK_VAR, che consuma il tipo appena emesso; diventa
// visibile solo dopo la collezione (foreachTesta) o dopo inizio/fine/passo (forVariabile).

// type ID nella testa: riserva il nome ed emette BLOCK_VAR e POP (il tipo e' in cima alla pila)
varTesta testaVar(parserState* s,char* nome){
	varTesta v;
	ultimoId(s,&v.riga,&v.colonna,&v.byte);
	v.vis=nome;
	v.nas=variabileRiserva(s,nome,v.riga,v.colonna,v.byte);
	if (v.nas) emit_s(P_BLOCK_VAR,v.nas);
	else {                                  // nessuno scope di blocco (non succede): il nome scritto
		emit_s(P_VAR,nome);
		v.nas=malloc(strlen(nome)+1);
		strcpy(v.nas,nome);
	}
	emit(P_POP);                            // il tipo: BLOCK_VAR, come VAR, lo lascia sulla pila
	return v;
}

// un nome senza tipo nella testa, con la sua posizione (serve all'errore delle forme miste)
varTesta testaNome(parserState* s,char* nome){
	varTesta v;
	ultimoId(s,&v.riga,&v.colonna,&v.byte);
	v.vis=nome;
	v.nas=NULL;
	return v;
}

// for con il tipo: il blocco di testa e la variabile riservata
varTesta forTesta(parserState* s,char* nome){
	bloccoApri(s);
	return testaVar(s,nome);
}

// il nome con cui il for usa la variabile (FOR_TO, FOR_NEXT): con il tipo la rende visibile e
// ritorna il nascosto, senza il nome risolto come prima; il nome scritto e' liberato
char* forVariabile(parserState* s,varTesta* v){
	if (!v->nas) return nomeRisoltoCopia(s,v->vis);
	bloccoAttiva(s,v->vis,v->nas);
	free(v->vis);
	return v->nas;
}

static char* copiaNome(const char* n){
	char* c=malloc(strlen(n)+1);
	strcpy(c,n);
	return c;
}

// la testa di un for each o di una comprehension con le variabili v e k (k NULL se una sola):
// dichiarate entrambe, nessuna, o una sola (errore: si prosegue con il tipo dove c'e').
// mark: la posizione di for_each, dove finisce l'espressione di una comprehension
void foreachVariabili(parserState* s,foreachloop* n,int mark,int nColl,varTesta* v,varTesta* k){
	n->mark=mark;
	n->n=nColl;
	n->testa=v->nas || (k && k->nas);
	n->vis[0]=n->vis[1]=n->nas[0]=n->nas[1]=NULL;
	if (!n->testa) {                        // la forma di sempre
		controllaForeach(s,v->vis,k?k->vis:NULL);
		n->name=v->vis;
		n->key=k?k->vis:NULL;
		return;
	}
	if (k && (!v->nas || !k->nas)) {
		varTesta* senza=v->nas?k:v;
		diagPos(senza->riga,senza->colonna,"declare both '%s' and '%s' in the loop head, or neither\n",v->vis,k->vis);
		mostraSeCorrente(s,senza->riga,senza->byte);
		s->errors++;
	}
	if (k && v->nas && k->nas && strcmp(v->vis,k->vis)==0) {
		diagPos(k->riga,k->colonna,"name '%s' is already declared in this block\n",k->vis);
		mostraSeCorrente(s,k->riga,k->byte);
		s->errors++;
	}
	varTesta* var[2]={v,k};
	char** dest[2]={&n->name,&n->key};
	for(int i=0;i<2;i++) {
		if (!var[i]) {*dest[i]=NULL;continue;}
		if (var[i]->nas) {
			n->vis[i]=var[i]->vis;
			n->nas[i]=var[i]->nas;
			*dest[i]=copiaNome(var[i]->nas);
		} else *dest[i]=var[i]->vis;    // forma mista: il nome esistente
	}
}

// fine di un for each o di una comprehension: chiude il blocco di testa, libera i nomi
void foreachFine(parserState* s,foreachloop* n){
	bloccoChiudi(s);
	for(int i=0;i<2;i++) {
		if (n->vis[i]) free(n->vis[i]);
		if (n->nas[i]) free(n->nas[i]);
		n->vis[i]=n->nas[i]=NULL;
	}
}

// --- quantificatori all ed exists (change quantificatori, D2)

void emitLoadNome(parserState* s,const char* nome);

// intervallo: gli estremi (e il passo) sono sulla pila; manca il passo: 1 o -1. Attiva la
// variabile ed emette FOR_TO/FOR_DOWNTO e il test del for
void quantIntervallo(parserState* s,quantif* q,quantDa* d,int senzaPasso,int giu){
	q->esiste=d->esiste;
	q->intervallo=1;
	if (senzaPasso) emit_s(P_INT_CONST,giu?"-1":"1");
	q->nome=forVariabile(s,&d->v);
	emit_s(giu?P_FOR_DOWNTO:P_FOR_TO,q->nome);
	q->lt=s->labelCnt++;
	q->lfine=s->labelCnt++;
	emit_i(P_LABEL,q->lt);
	emitLoadNome(s,q->nome);
	emit_i(P_FOR_TEST,q->lfine);
}

// dopo il predicato: all esce con FALSE al primo falso, exists con TRUE al primo vero; a fine
// dominio il contrario. Le uscite tolgono l'iteratore (POP) o fine e passo del for (POP POP)
void quantFine(parserState* s,quantif* q){
	int lt=q->intervallo?q->lt:q->f.start;
	int lfine=q->intervallo?q->lfine:q->f.last;
	int lsalto=s->labelCnt++;              // all: il predicato e' falso; exists: e' falso, si continua
	int lesito=s->labelCnt++;
	int pop=q->intervallo?2:1;
	emit_i(P_IF_FALSE,lsalto);
	if (!q->esiste) {                       // vero: si continua
		if (q->intervallo) emit_s(P_FOR_NEXT,q->nome);
		emit_i(P_GOTO,lt);
		emit_i(P_LABEL,lsalto);
		for(int i=0;i<pop;i++) emit(P_POP);
		emit(P_FALSE);
	} else {                                // vero: trovato
		for(int i=0;i<pop;i++) emit(P_POP);
		emit(P_TRUE);
		emit_i(P_GOTO,lesito);
		emit_i(P_LABEL,lsalto);
		if (q->intervallo) emit_s(P_FOR_NEXT,q->nome);
		emit_i(P_GOTO,lt);
	}
	if (!q->esiste) emit_i(P_GOTO,lesito);
	emit_i(P_LABEL,lfine);
	for(int i=0;i<pop;i++) emit(P_POP);
	emit(q->esiste?P_FALSE:P_TRUE);
	emit_i(P_LABEL,lesito);
	if (q->intervallo) {
		bloccoChiudi(s);
		free(q->nome);
	} else foreachFine(s,&q->f);
}

// lsq/lbr: l'inizio di una comprehension (o di una costante)
marcaCompr comprMarca(parserState* s){
	marcaCompr m;
	m.pos=emit_pos();
	m.nu=scopeInMetodo(s)?s->scopi[s->nScopi-2].nu:-1;
	return m;
}

// i pcode dell'espressione che accedono a una variabile per nome: il nuovo pcode con il nome
// nascosto (LOAD_LOCAL/STORE_LOCAL con la posizione, gli altri con il nome), 0 se non si tocca.
// Un pcode nuovo che porta un nome di variabile va aggiunto qui (vedi AGENTS.md)
static int pcodeRiscritto(int c){
	switch (c) {
		case P_LOAD: case P_LOAD_LOCAL: case P_LOAD_MODULE: return P_LOAD_LOCAL;
		case P_STORE: case P_STORE_LOCAL: case P_STORE_MODULE: return P_STORE_LOCAL;
		case P_LOADREF: return P_LOADREF;
		case P_FOREACH_VAR: return P_FOREACH_VAR;
		case P_FOREACH_KEY: return P_FOREACH_KEY;
		case P_PURE_READ: return P_PURE_READ;   // la variabile della testa non e' del modulo: si toglie
		// STORE_INIT no: nomina sempre un attributo, mai una variabile della testa di una comprehension
	}
	return 0;
}

// riemette la coda del buffer [da, fine) riga per riga, con i nomi vis[i] (NULL: saltato) dei
// pcode di pcodeRiscritto sostituiti dai nascosti nas[i]
static void riscriviCoda(parserState* s,int da,char** vis,char** nas,int nv){
	int n=emit_len-da;
	if (n<=0) return;
	char* testo=malloc(n+1);
	memcpy(testo,emit_buf+da,n);
	testo[n]=0;
	emit_tronca(da);
	for(char* r=testo;*r;) {
		char* fine=strchr(r,'\n');
		int lun=fine?(int)(fine-r)+1:(int)strlen(r);
		int c=(unsigned char)r[0]-31;
		int nuovo=pcodeRiscritto(c);
		int fatto=0;
		if (nuovo) {
			const char* op=r+1;
			int lnome=0;
			while (op[lnome] && op[lnome]!=' ' && op[lnome]!='\n') lnome++;
			for(int i=0;i<nv && !fatto;i++) {
				if (!vis[i] || (int)strlen(vis[i])!=lnome || strncmp(op,vis[i],lnome)!=0) continue;
				int pos=scopePosizione(s,nas[i]);
				if (nuovo==P_PURE_READ) ;       // la variabile della testa non e' del modulo: il controllo si toglie
				else if (nuovo==P_LOAD_LOCAL || nuovo==P_STORE_LOCAL) {
					if (pos>=0) emit_printf("%c%s %d\n",(char)(nuovo+31),nas[i],pos);
					else emit_s(nuovo==P_LOAD_LOCAL?P_LOAD:P_STORE,nas[i]);
				} else emit_s(nuovo,nas[i]);
				fatto=1;
			}
		}
		if (!fatto) emit_printf("%.*s",lun,r);
		r+=lun;
	}
	free(testo);
}

// fine di una comprehension: porta l'espressione [S,mark) nel ciclo, in fondo al buffer. Con le
// variabili dichiarate nella testa l'espressione, compilata prima della testa, le nomina con il
// nome scritto: la si riemette con il nome nascosto (vedi il design, D3), e in un metodo si tolgono
// dai nomi usati della classe quelli aggiunti per loro
void comprSposta(parserState* s,marcaCompr* S,foreachloop* h){
	emit_rotate(S->pos,h->mark);
	if (!h->testa) return;
	riscriviCoda(s,emit_len-(h->mark-S->pos),h->vis,h->nas,2);
	if (S->nu>=0 && scopeInMetodo(s)) {     // i nomi usati della classe aggiunti dall'espressione
		scope* cl=&s->scopi[s->nScopi-2];
		int j=S->nu;
		for(int i=S->nu;i<cl->nu;i++) {
			int via=(h->vis[0] && strcmp(cl->usati[i],h->vis[0])==0) || (h->vis[1] && strcmp(cl->usati[i],h->vis[1])==0);
			if (via) free(cl->usati[i]); else cl->usati[j++]=cl->usati[i];
		}
		cl->nu=j;
	}
}

// lettura/assegnamento di un nome nudo: LOAD_LOCAL/STORE_LOCAL "<nome> <pos>" se e' gia'
// dichiarato nel corpo corrente (o nel modulo, al livello del modulo), LOAD_MODULE/STORE_MODULE
// se il codice e' in una func/proc del modulo e il modulo lo ha gia' dichiarato, altrimenti
// LOAD/STORE per nome
static void controllaLetturaPura(parserState* s,const char* nome);
void emitAccessoNome(parserState* s,int pcodeNome,int pcodeLocale,int pcodeModulo,const char* nome){
	nome=nomeRisolto(s,nome);               // una var di un blocco aperto: il suo nome nascosto
	int pcode=pcodeLocale;
	// T di una func generica (firma o corpo): sempre per nome, lo trova il contesto dei parametri;
	// U di un metodo generico: LOAD_PARTIPO "U", lessicale (un campo dell'istanza non lo nasconde)
	if (parametroDiTipoFunz(s,nome)) {
		int metodo=s->parTipoFunz?s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE:scopeInMetodo(s);
		emit_s(metodo && pcodeNome==P_LOAD?P_LOAD_PARTIPO:pcodeNome,nome);
		return;
	}
	if (pcodeNome==P_LOAD) {
		int riga,colonna,byte;
		ultimoId(s,&riga,&colonna,&byte);
		condivisaControlla(s,nome,riga,colonna,byte);
	}
	int pos=scopePosizione(s,nome);
	if (pos<0 && pcodeNome==P_LOAD && !parametroDiTipo(s,nome)) controllaLetturaPura(s,nome);
	if (pos<0 && pcodeNome==P_LOAD && parametroDiTipo(s,nome)){   // T in un metodo: lessicale
		scope* cl=&s->scopi[s->nScopi-2];
		char* op=malloc(strlen(cl->nome)+strlen(nome)+2);
		sprintf(op,"%s %s",cl->nome,nome);
		emit_s(P_LOAD_PARTIPO,op);
		free(op);
		return;
	}
	if (pos<0 && scopeInMetodo(s)){        // non locale in un metodo: candidato al blocco nella classe
		scope* cl=&s->scopi[s->nScopi-2];
		elencoAggiungi(&cl->usati,&cl->nu,&cl->capu,nome);
	}
	if (pos>=0 && scopeERif(s,nome))       // parametro per referenza: si passa dalla referenza
		pcode=pcodeLocale==P_LOAD_LOCAL?P_LOAD_REF_LOCAL:P_STORE_REF_LOCAL;
	if (pos<0) {pcode=pcodeModulo;pos=scopePosizioneModulo(s,nome);}
	// un nome di from si assegna per nome: puo' essere una costante del modulo d'origine
	if (pos>=0 && pcodeNome==P_STORE && s->nScopi>0 && s->scopi[0].funzione==SCOPE_MODULO
	    && elencoHa(s->scopi[0].est,s->scopi[0].ne,nome)
	    && (pcode==pcodeModulo || s->nScopi==1)) pos=-1;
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
	nomeCostante(s,nome);
}

// --- letterali interi (change interi-senza-trabocco): devono stare in un int a 64 bit.
// Il confronto e' sul testo, senza zeri iniziali: 0 dentro, 1 il minimo cambiato di segno, 2 fuori
#define INT_MASSIMO "9223372036854775807"
#define INT_MINIMO_ASSOLUTO "9223372036854775808"
static int letteraleIntero(const char* v){
	size_t n;
	int c;
	while (v[0]=='0' && v[1]!='\0') v++;
	n=strlen(v);
	if (n<strlen(INT_MASSIMO)) return 0;
	if (n>strlen(INT_MASSIMO)) return 2;
	c=strcmp(v,INT_MASSIMO);
	if (c<=0) return 0;
	return strcmp(v,INT_MINIMO_ASSOLUTO)==0?1:2;
}

static void erroreLetterale(parserState* s,const char* v,int riga,int colonna,int byte){
	diagPos(riga,colonna,"integer constant out of range: %s\n",v);
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}

static void intMinFuoriIntervallo(parserState* s){
	s->intMinPendente=0;
	erroreLetterale(s,INT_MINIMO_ASSOLUTO,s->intMinRiga,s->intMinColonna,s->intMinByte);
}

// fact ::= INT_CONST: un letterale oltre il massimo e' un errore, il minimo cambiato di segno
// resta in sospeso (il p-code si emette comunque, per non sbilanciare la pila del parser)
void emitIntConst(parserState* s,const char* v){
	int k=letteraleIntero(v);
	if (k==2) erroreLetterale(s,v,s->intRiga,s->intColonna,s->intByte);
	if (k==1) {
		s->intMinPendente=1;
		s->intMinToken=s->nToken;
		s->intMinRiga=s->intRiga;s->intMinColonna=s->intColonna;s->intMinByte=s->intByte;
		s->intMinInizio=emit_pos();
	}
	emit_s(P_INT_CONST,v);
	if (k==1) s->intMinFine=emit_pos();
}

// operando di CALL (change formato-call): "<n>" e, se servono, uno spazio e le lettere dei flag,
// N = parametri per nome o referenze, S = ribaltamento x!. Nella grammatica par_expr/par_list
// portano il numero degli elementi nei bit bassi e i flag in questi bit alti
#define CALL_FLAG_NOMI     (1<<24)
#define CALL_FLAG_RIBALTA  (1<<25)
#define CALL_CONTEGGIO     ((1<<24)-1)

// unisce due par_list/par_expr: i flag in OR, i conteggi sommati
int unisciArgomenti(int a,int b){
	return ((a|b)&~CALL_CONTEGGIO)+(a&CALL_CONTEGGIO)+(b&CALL_CONTEGGIO);
}

// CALL senza flag e' quella di sempre (emit_i); con i flag l'operando e' una stringa
static int contestoPuro(parserState* s);
void emitCall(parserState* s,int v){
	int n=v&CALL_CONTEGGIO;
	int pura=contestoPuro(s);
	if (!(v&~CALL_CONTEGGIO) && !pura) {emit_i(P_CALL,n);return;}
	char op[32];
	snprintf(op,sizeof op,"%d %s%s%s",n,(v&CALL_FLAG_NOMI)?"N":"",(v&CALL_FLAG_RIBALTA)?"S":"",pura?"P":"");
	emit_s(P_CALL,op);
}

// fact ::= MINUS fact: se il fact e' il letterale in sospeso, si riscrive come il minimo
// (INT_CONST -9223372036854775808, senza UMINUS); altrimenti UMINUS
void emitMenoUnario(parserState* s){
	if (s->intMinPendente && s->intMinFine==emit_pos()) {
		s->intMinPendente=0;
		emit_tronca(s->intMinInizio);
		emit_s(P_INT_CONST,"-" INT_MINIMO_ASSOLUTO);
		return;
	}
	emit(P_UMINUS);
}

// case_const: il segno e' nella regola, quindi si controlla subito (meno: il minimo e' ammesso)
void emitCaseIntConst(parserState* s,const char* v,int meno){
	char n[64];
	int k=letteraleIntero(v);
	if (k==2 || (k==1 && !meno)) erroreLetterale(s,v,s->intRiga,s->intColonna,s->intByte);
	snprintf(n,sizeof(n),"%s%s",meno?"-":"",v);
	emit_s(P_INT_CONST,n);
}

// alias di tipo: il tipo e' gia' sullo stack (il nonterminale type l'ha emesso prima del nome),
// il pcode TYPEDECL lo dichiara col nome; il nome entra nello scope corrente come gli altri
// nomi del modulo (posizione, per LOAD_LOCAL/LOAD_MODULE degli usi successivi)
void emitTipoAlias(parserState* s,const char* nome){
	emit_s(P_TYPEDECL,nome);
	scopeDichiara(s,nome);
	nomeCostante(s,nome);
}

// this: nel predicato with di un tipo e' il valore controllato (lettura del nome, come prima);
// in un metodo e' l'istanza (THIS); nel corpo di una classe fuori dai metodi e' un errore;
// altrove (modulo, func/proc del modulo) e' il modulo, come thismodule
// inherited (change chiamata-ereditata): LOAD_INHERITED "<classe> <metodo>", la classe e il metodo
// in cui e' scritto, cosi' la base e' risolta lessicalmente (purelexical.cpl 13.6)
void emitInherited(parserState* s){
	const char* errore=NULL;
	scope* m=NULL;
	scope* c=NULL;
	if (scopeInMetodo(s)) {m=&s->scopi[s->nScopi-1];c=&s->scopi[s->nScopi-2];}
	if (m==NULL || m->inizializzatore || m->nome==NULL || c->nome==NULL) errore="inherited outside a method";
	else if (!c->haBasi) errore="inherited in a class without base classes";
	if (errore!=NULL){
		diagPos(s->inhRiga,s->inhColonna,"%s\n",errore);
		mostraSeCorrente(s,s->inhRiga,s->inhByte);
		s->errors++;
		emit_s(P_LOAD_INHERITED,"");           // la pila del p-code resta bilanciata; il .pcd non arriva a PCODEEND
		return;
	}
	char op[512];
	snprintf(op,sizeof(op),"%s %s",c->nome,m->nome);
	emit_s(P_LOAD_INHERITED,op);
}

// --- chiamata qualificata con la base (change chiamata-base-qualificata)

void catenaInizia(parserState* s,const char* nome){snprintf(s->catena,sizeof(s->catena),"%s",nome);}
void catenaAggiungi(parserState* s,const char* nome){
	size_t n=strlen(s->catena);
	snprintf(s->catena+n,sizeof(s->catena)-n,".%s",nome);
}

// il testo della catena del nome di un generico, salvato prima dei suoi argomenti e ripristinato dopo
// (una pila: gli argomenti possono essere a loro volta generici)
void catenaSalva(parserState* s){
	if (s->nCatSalv==s->capCatSalv){
		s->capCatSalv=s->capCatSalv?s->capCatSalv*2:4;
		s->catSalv=realloc(s->catSalv,s->capCatSalv*sizeof(char*));
	}
	s->catSalv[s->nCatSalv++]=strdup(s->catena);
}
void catenaRipristina(parserState* s){
	if (s->nCatSalv==0) return;
	char* c=s->catSalv[--s->nCatSalv];
	snprintf(s->catena,sizeof(s->catena),"%s",c);
	free(c);
}

// base_nome: la base appena letta (il testo dell'ultimo dottedid) nello scope della classe
void scopeBase(parserState* s){
	if (s->nScopi==0 || s->scopi[s->nScopi-1].funzione!=SCOPE_CLASSE) return;
	scope* sc=&s->scopi[s->nScopi-1];
	elencoAggiungi(&sc->basi,&sc->nbasi,&sc->capbasi,s->catena);
}

// ref ::= ID: la lettura del nome, ricordando dove comincia la catena
void refCatenaInizia(parserState* s,const char* nome){
	s->refInizio=emit_pos();
	s->refLocale=scopePosizione(s,nomeRisolto(s,nome))>=0;
	s->refNu=scopeInMetodo(s)?s->scopi[s->nScopi-2].nu:0;
	emitLoadNome(s,nome);
	snprintf(s->refTesto,sizeof(s->refTesto),"%s",nome);
	s->refFine=emit_pos();
}

// ref ::= ref DOT ID: se il ref e' la catena appena letta (niente emesso dopo), non locale, scritta
// come una base della classe del metodo, la lettura si sostituisce con LOAD_INHERITED sulla base
static void controllaLocalePunto(parserState* s,const char* nome);
void refCatenaPunto(parserState* s,const char* nome){
	controllaLocalePunto(s,nome);
	int continua=s->refFine>=0 && s->refFine==emit_pos();
	if (continua && !s->refLocale && scopeInMetodo(s)){
		scope* m=&s->scopi[s->nScopi-1];
		scope* c=&s->scopi[s->nScopi-2];
		if (!m->inizializzatore && m->nome!=NULL && c->nome!=NULL)
			for(int k=0;k<c->nbasi;k++) if (strcmp(c->basi[k],s->refTesto)==0){
				emit_tronca(s->refInizio);
				for(int i=s->refNu;i<c->nu;i++) free(c->usati[i]);   // X (o m) non e' un uso del nome del modulo
				if (c->nu>s->refNu) c->nu=s->refNu;
				char op[600];
				snprintf(op,sizeof(op),"%s %s %d",c->nome,m->nome,k);
				emit_s(P_LOAD_INHERITED,op);
				emit_s(P_LOADX,nome);
				s->refFine=-1;
				return;
			}
	}
	emit_s(P_LOADX,nome);
	if (continua){
		size_t n=strlen(s->refTesto);
		snprintf(s->refTesto+n,sizeof(s->refTesto)-n,".%s",nome);
		s->refFine=emit_pos();
	} else s->refFine=-1;
}

// --- nomi local (change nomi-locali)
//
// local dopo var/const o dopo i parametri di func/proc: il nome si raggiunge solo come nome nudo.
// Ammesso al livello del modulo fuori dai blocchi e nel corpo di una classe; il p-code e' LOCAL con
// i nomi come operando, emesso dopo la dichiarazione (per func e proc dopo ENDFUNC/ENDPROC).

// un nome della lista di var/const che si sta leggendo
void varNomeRaccogli(parserState* s,const char* nome){
	elencoAggiungi(&s->nomiDecl,&s->nNomiDecl,&s->capNomiDecl,nome);
}

// lo scope di indice i ammette local? (modulo senza blocchi aperti, o classe); altrimenti l'errore
static int localeAmmesso(parserState* s,int i){
	if (i>=0 && i<s->nScopi){
		scope* sc=&s->scopi[i];
		if (sc->funzione==SCOPE_CLASSE || (sc->funzione==SCOPE_MODULO && sc->nb==0)) return 1;
	}
	diagPos(s->localRiga,s->localColonna,"'local' is allowed only at module level and in a class body\n");
	mostraSeCorrente(s,s->localRiga,s->localByte);
	s->errors++;
	return 0;
}

// fine di una dichiarazione var/const: con local emette LOCAL "a b" e ricorda i nomi nello scope
void varLocaleChiudi(parserState* s,int locale){
	if (locale && s->nNomiDecl>0 && localeAmmesso(s,s->nScopi-1)){
		scope* sc=&s->scopi[s->nScopi-1];
		size_t len=1;
		for(int i=0;i<s->nNomiDecl;i++) len+=strlen(s->nomiDecl[i])+1;
		char* op=malloc(len);
		op[0]='\0';
		for(int i=0;i<s->nNomiDecl;i++){
			if (i>0) strcat(op," ");
			strcat(op,s->nomiDecl[i]);
			elencoAggiungi(&sc->locali,&sc->nl,&sc->capl,s->nomiDecl[i]);
		}
		emit_s(P_LOCAL,op);
		free(op);
	}
	withGuardia(s);                            // change stati-classi
	for(int i=0;i<s->nNomiDecl;i++) free(s->nomiDecl[i]);
	s->nNomiDecl=0;
}

// --- reads e modifies (change reads-modifies): quali variabili del modulo una funzione legge e modifica.
// Il compilatore controlla solo le liste; che il codice le rispetti lo controlla verify. EFFECTS sta
// dopo ENDFUNC/ENDPROC/ABSTRACT, quindi le chiamate non lo incontrano
#define EFFETTI_PURI "a pure %s cannot have 'reads' or 'modifies'\n"
static int moduloInterno(const char* nome);
void effettiModulo(parserState* s,const char* nome){
	if (!moduloInterno(nome)) elencoAggiungi(&s->effModuli,&s->nEffModuli,&s->capEffModuli,nome);
}
// p e v uniti con un punto; li libera
char* nomePuntato(char* p,char* v){
	char* r=malloc(strlen(p)+strlen(v)+2);
	sprintf(r,"%s.%s",p,v);
	free(p);free(v);
	return r;
}
// un import (change import-con-punti): dichiara il primo componente, una volta sola: import geo.base e import geo.altro
// mettono due moduli nello stesso geo. L'elenco dei moduli tiene il nome intero
void importDichiara(parserState* s,const char* nome){
	char* radice=malloc(strlen(nome)+1);
	strcpy(radice,nome);
	radice[strcspn(radice,".")]='\0';
	if (!elencoHa(s->radiciImport,s->nRadiciImport,radice)){
		elencoAggiungi(&s->radiciImport,&s->nRadiciImport,&s->capRadiciImport,radice);
		scopeDichiara(s,radice);
		nomeCostante(s,radice);
	}
	free(radice);
	effettiModulo(s,nome);
}
static void effettiTesto(scope* f,const char* t){
	size_t l=f->effetti?strlen(f->effetti):0;
	f->effetti=realloc(f->effetti,l+strlen(t)+1);
	strcpy(f->effetti+l,t);
}
void effettiApri(parserState* s,int bit){
	if (s->nScopi==0) return;
	scope* f=&s->scopi[s->nScopi-1];
	if (f->effClausole&bit) errorePuro(s,s->effRiga,s->effColonna,s->effByte,"'%s' is repeated\n",bit==1?"reads":"modifies");
	if (f->pura) errorePuro(s,s->effRiga,s->effColonna,s->effByte,EFFETTI_PURI,s->funzProc==TOK_PROC?"proc":"func");
	f->effClausole|=bit;
	effettiTesto(f,bit==1?" reads=":" modifies=");
}
void effettiNome(parserState* s,const char* nome){
	if (s->nScopi==0) return;
	scope* f=&s->scopi[s->nScopi-1];
	int l=f->effetti?(int)strlen(f->effetti):0,byte,riga,colonna;
	if (l>0 && f->effetti[l-1]!='=') effettiTesto(f,",");
	effettiTesto(f,nome);
	if (strcmp(nome,"?")==0) return;
	ultimoId(s,&riga,&colonna,&byte);
	if (s->nEffNomi==s->capEffNomi){
		s->capEffNomi=s->capEffNomi?s->capEffNomi*2:8;
		s->effNomi=realloc(s->effNomi,s->capEffNomi*sizeof(*s->effNomi));
	}
	struct nomeEffetto* e=&s->effNomi[s->nEffNomi++];
	e->nome=malloc(strlen(nome)+1);
	strcpy(e->nome,nome);
	e->riga=riga;e->colonna=colonna;
}
// this.x (nome) o this ("") in una lista: solo nella firma di un metodo
void effettiThisApri(parserState* s){
	s->effThisRiga=s->thisRiga;s->effThisColonna=s->thisColonna;s->effThisByte=s->thisByte;
}
void effettiThis(parserState* s,const char* nome){
	if (s->nScopi==0) return;
	scope* f=&s->scopi[s->nScopi-1];
	if (!scopeInMetodo(s)){
		errorePuro(s,s->effThisRiga,s->effThisColonna,s->effThisByte,"'%s' is allowed only in the lists of a method\n","this");
		return;
	}
	int l=f->effetti?(int)strlen(f->effetti):0,byte,riga,colonna;
	if (l>0 && f->effetti[l-1]!='=') effettiTesto(f,",");
	effettiTesto(f,"this");
	if (nome[0]=='\0') return;
	effettiTesto(f,".");
	effettiTesto(f,nome);
	ultimoId(s,&riga,&colonna,&byte);
	if (s->nEffAttr==s->capEffAttr){
		s->capEffAttr=s->capEffAttr?s->capEffAttr*2:8;
		s->effAttr=realloc(s->effAttr,s->capEffAttr*sizeof(*s->effAttr));
	}
	struct nomeEffetto* e=&s->effAttr[s->nEffAttr++];
	e->nome=malloc(strlen(nome)+1);
	strcpy(e->nome,nome);
	e->riga=riga;e->colonna=colonna;
}
// alla fine della classe c: senza basi i suoi attributi si conoscono tutti (con le basi li controlla verify)
static void controllaEffettiThis(parserState* s,scope* c){
	for(int i=0;i<s->nEffAttr;i++){
		struct nomeEffetto* e=&s->effAttr[i];
		if (c && !c->haBasi && (scopeCerca(c,e->nome)<0 || elencoHa(c->cost,c->nc,e->nome))){
			diagPos(e->riga,e->colonna,"'%s' is not a variable attribute of this class\n",e->nome);
			s->errors++;
		}
		free(e->nome);
	}
	free(s->effAttr);
	s->effAttr=NULL;
	s->nEffAttr=s->capEffAttr=0;
}
// fine della funzione, con il suo scope ancora in cima
void effettiChiudi(parserState* s){
	if (s->nScopi<2) return;
	scope* f=&s->scopi[s->nScopi-1];
	if (f->effetti==NULL || f->nome==NULL) return;
	char* op=malloc(strlen(f->nome)+strlen(f->effetti)+1);
	sprintf(op,"%s%s",f->nome,f->effetti);
	emit_s(P_EFFECTS,op);
	free(op);
}
// a fine sorgente: ogni nome e' una variabile del modulo (anche presa con from) o un modulo importato.
// Nella sessione interattiva i nomi dei pezzi precedenti non si vedono
static void controllaEffetti(parserState* s,int repl){
	for(int i=0;i<s->nEffNomi;i++){
		struct nomeEffetto* e=&s->effNomi[i];
		scope* m=s->nScopi>0 && s->scopi[0].funzione==SCOPE_MODULO?&s->scopi[0]:NULL;
		int variabile=m && scopeCerca(m,e->nome)>=0 && !elencoHa(m->cost,m->nc,e->nome);
		if (m && !variabile && !repl && !elencoHa(s->effModuli,s->nEffModuli,e->nome)){
			diagPos(e->riga,e->colonna,"'%s' is not a variable of this module nor an imported module\n",e->nome);
			s->errors++;
		}
		free(e->nome);
	}
	free(s->effNomi);
	controllaEffettiThis(s,NULL);                      // una classe non finita, dopo un errore di sintassi
	for(int i=0;i<s->nEffModuli;i++) free(s->effModuli[i]);
	free(s->effModuli);
	for(int i=0;i<s->nRadiciImport;i++) free(s->radiciImport[i]);
	free(s->radiciImport);
	s->radiciImport=NULL;s->nRadiciImport=s->capRadiciImport=0;
	s->effNomi=NULL;s->effModuli=NULL;
	s->nEffNomi=s->capEffNomi=s->nEffModuli=s->capEffModuli=0;
}

// --- eventi e osservatori (change eventi) ---
//
// Un evento e' una proc con il corpo scritto qui, il giro degli osservatori
//   EMITEVENT "- <evento>", LABEL t, <pre>, EMITEVENT <fine>, [<until> IF_FALSE t | GOTO t], LABEL <fine>, POP, ENDPROC
// Il primo mette sullo stack gli osservatori collegati adesso, "EMITEVENT <l>" chiama il prossimo o salta a l.
void contrattiChiudi(parserState* s);
void corpoApri(parserState* s);
void funzioneLocaleChiudi(parserState* s,int locale);
static void osservatoreErrore(parserState* s,const char* msg,const char* nome){
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	errorePuro(s,riga,colonna,byte,msg,nome);
}
// observer v.e nella firma: si emette dopo la proc (OBSERVER "<proc> <v> <e>")
void osservatoreFirma(parserState* s,const char* v,const char* e){
	if (s->nScopi<2) return;
	scope* f=&s->scopi[s->nScopi-1];
	if (f->funzione!=SCOPE_FUNZIONE || f->nome==NULL) return;
	if (s->funzProc==TOK_FUNC) {osservatoreErrore(s,"a func cannot be an observer: '%s' must be a proc\n",f->nome);return;}
	if (f->npt>0) {osservatoreErrore(s,"a generic proc cannot be an observer\n","");return;}
	if (f[-1].funzione==SCOPE_CLASSE && (strcmp(f->nome,"Init")==0 || strcmp(f->nome,"Done")==0)) {osservatoreErrore(s,"%s cannot be an observer\n",f->nome);return;}
	f->osserva=realloc(f->osserva,strlen(v)+strlen(e)+2);
	sprintf(f->osserva,"%s %s",v,e);
}
static void osservatoreChiudi(parserState* s){
	if (s->nScopi<2) return;
	scope* f=&s->scopi[s->nScopi-1];
	if (f->osserva==NULL || f->nome==NULL) return;
	char* op=malloc(strlen(f->nome)+strlen(f->osserva)+2);
	sprintf(op,"%s %s",f->nome,f->osserva);
	emit_s(P_OBSERVER,op);
	free(op);
}
// il giro comincia prima del pre, che quindi si controlla anche dopo ogni osservatore: ognuno deve lasciarlo vero
void eventoApri(parserState* s){
	if (s->nScopi>0 && (s->scopi[s->nScopi-1].effClausole&1)) errorePuro(s,s->effRiga,s->effColonna,s->effByte,"'%s' is not allowed on an event\n","reads");
	corpoApri(s);
	const char* nome=s->nScopi>0 && s->scopi[s->nScopi-1].nome?s->scopi[s->nScopi-1].nome:"";
	if (s->nScopi>1 && s->scopi[s->nScopi-2].funzione==SCOPE_CLASSE && (strcmp(nome,"Init")==0 || strcmp(nome,"Done")==0)) osservatoreErrore(s,"%s cannot be an event\n",nome);
	char* op=malloc(strlen(nome)+3);
	sprintf(op,"- %s",nome);
	emit_s(P_EMITEVENT,op);
	free(op);
	s->eventoTesta=s->labelCnt++;
	s->eventoUscita=s->labelCnt++;
	emit_i(P_LABEL,s->eventoTesta);
}
// dopo la freccia. Un post non c'e': senza osservatori nessuno lo garantirebbe
void eventoGiro(parserState* s){
	if (s->nCornici>0 && s->nInt>s->cornici[s->nCornici-1].baseInt) errorePuro(s,s->frecciaRiga,colonnaDi(s->rigaTesto,s->frecciaByte),s->frecciaByte,"an event cannot have a post condition\n","");
	emit_i(P_EMITEVENT,s->eventoUscita);
	s->inContratto++;                                       // le chiamate di until devono essere pure
}
void eventoFine(parserState* s,int fino){
	contrattoChiudi(s);
	emit_i(fino?P_IF_FALSE:P_GOTO,s->eventoTesta);
	emit_i(P_LABEL,s->eventoUscita);
	emit(P_POP);
}
void eventoChiudi(parserState* s){
	contrattiChiudi(s);
	emit(P_ENDPROC);
	funzioneLocaleChiudi(s,0);
	scopeChiudi(s);
}

// fine di una func/proc (lo scope della funzione e' ancora in cima): con local emette LOCAL f
void funzioneLocaleChiudi(parserState* s,int locale){
	effettiChiudi(s);
	osservatoreChiudi(s);
	if (s->nScopi>=2 && s->scopi[s->nScopi-1].promesso && s->scopi[s->nScopi-1].nome)
		promessiEmetti(s->scopi[s->nScopi-2].aperta,&s->scopi[s->nScopi-1].nome,1,s->scopi[s->nScopi-1].motivo);
	if (!locale || s->nScopi<2) return;
	scope* f=&s->scopi[s->nScopi-1];
	if (f->nome==NULL || !localeAmmesso(s,s->nScopi-2)) return;
	scope* sc=&s->scopi[s->nScopi-2];
	elencoAggiungi(&sc->locali,&sc->nl,&sc->capl,f->nome);
	emit_s(P_LOCAL,f->nome);
}

// ref DOT nome subito dopo THIS (in un metodo) o THISMODULE: errore se il nome e' local
static void controllaLocalePunto(parserState* s,const char* nome){
	scope* sc=NULL;
	if (s->fineThis>=0 && s->fineThis==emit_pos() && scopeInMetodo(s)) sc=&s->scopi[s->nScopi-2];
	else if (s->fineThismodule>=0 && s->fineThismodule==emit_pos() && s->nScopi>0 && s->scopi[0].funzione==SCOPE_MODULO) sc=&s->scopi[0];
	if (sc==NULL || !elencoHa(sc->locali,sc->nl,nome)) return;
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	diagPos(riga,colonna,"'%s' is local: use the bare name\n",nome);
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}

void thismodulePuro(parserState* s,int riga,int colonna,int byte);
void emitThis(parserState* s){
	if (s->inWithTipo>0) {emitLoadNome(s,"this");return;}
	if (scopeInMetodo(s)) {emit(P_THIS);s->fineThis=emit_pos();return;}
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE){
		diagPos(s->thisRiga,s->thisColonna,"this outside a method in a class body\n");
		mostraSeCorrente(s,s->thisRiga,s->thisByte);
		s->errors++;
		emit(P_THIS);                          // la pila del p-code resta bilanciata; il .pcd non arriva a PCODEEND
		return;
	}
	thismodulePuro(s,s->thisRiga,s->thisColonna,s->thisByte);
	emit(P_THISMODULE);
	s->fineThismodule=emit_pos();
}

// parametri variadici: ordine nella lista dei parametri. Al massimo un '...' e un '*', dopo il '...'
// nessun parametro regolare, dopo il '*' niente. L'errore e' sul nome del parametro (l'ultimo ID:
// la riduzione arriva con la virgola o la parentesi), il p-code si emette comunque.
static void erroreParametro(parserState* s,const char* fmt,const char* a,const char* b){
	diagPos(s->idRiga,s->idColonna,fmt,a,b);
	mostraSeCorrente(s,s->idRiga,s->idByte);
	s->errors++;
}

// all'apertura di una lista di parametri (nome di func, proc, evento)
void parametriInizio(parserState* s){
	int byte;
	s->parVA[0]=s->parVD[0]='\0';
	ultimoId(s,&s->firmaRiga,&s->firmaColonna,&byte);
	s->firmaPos=emit_pos();
}

// tipo: 0 regolare (anche con default), '.' variadico posizionale, '*' variadico nominato
void parametroOrdine(parserState* s,const char* nome,int tipo){
	if (tipo && s->funzProc==TOK_EVENT) {erroreParametro(s,"an event cannot have variadic parameters\n","","");return;}
	if (tipo=='.' && s->parVA[0]) erroreParametro(s,"only one '...' parameter is allowed\n","","");
	else if (tipo=='*' && s->parVD[0]) erroreParametro(s,"only one '*' parameter is allowed\n","","");
	else if (s->parVD[0]) erroreParametro(s,"parameter '%s' follows the named variadic parameter '%s'\n",nome,s->parVD);
	else if (tipo==0 && s->parVA[0]) erroreParametro(s,"parameter '%s' follows the variadic parameter '%s'\n",nome,s->parVA);
	if (tipo=='.' && !s->parVA[0]) snprintf(s->parVA,sizeof(s->parVA),"%s",nome);
	if (tipo=='*' && !s->parVD[0]) snprintf(s->parVD,sizeof(s->parVD),"%s",nome);
}

// --- contratti: pre e post in testa al corpo di una func/proc/metodo, post anche in coda
//
// La testa si riconosce sui token (una regola di grammatica andrebbe in conflitto con le righe
// vuote, che sono istruzioni EOL): dopo la riga di firma di una func/proc con corpo la testa e'
// aperta; la chiude il primo token di un'istruzione che non e' pre/post (righe vuote e di commento
// non contano). Un pre a testa chiusa e' un errore posizionato sul token.
// La coda (change post-in-coda): un post a testa chiusa, direttamente nel corpo di una func/proc/
// metodo o di un begin (la cima della pila dei blocchi dello scanner), apre la coda; da li' solo
// altri post e l'end di quel blocco. Un'altra istruzione e' l'errore, sul primo post della coda.
static void erroreContratto(parserState* s,const char* cosa,int riga,int colonna,int byte,int coda){
	diagPos(riga,colonna,coda?"'%s' must be at the start or at the end of a func, proc, method or begin block\n":
	                          "'%s' must be at the start of a func, proc, method or begin block\n",cosa);
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}
static int cimaCorpo(scannerStatus* sc){
	if (sc->nBlocchi<=0 || sc->nBlocchi>MAX_APERTE) return 0;
	const char* t=sc->blocchi[sc->nBlocchi-1].testo;
	return strcmp(t,"func")==0 || strcmp(t,"proc")==0 || strcmp(t,"begin")==0 || strcmp(t,"law")==0;
}
static void testaCorpo(parserState* s,scannerStatus* sc,int codice,int riga,int colonna,int byte){
	if (s->inizioTok && codice!=TOK_EOL) {
		if (s->coda && codice!=TOK_POST) {
			// a fine file (codice 0) basta l'errore di sintassi sul blocco aperto: con --repl e' un
			// pezzo incompleto, non un errore
			if (!(codice==TOK_END && sc->nBlocchi==s->codaProf) && codice!=0)
				erroreContratto(s,"post",s->codaRiga,s->codaColonna,s->codaByte,1);
			s->coda=0;
		}
		if (codice==TOK_PRE || codice==TOK_POST) {
			s->contrRiga=riga;s->contrColonna=colonna;s->contrByte=byte;
			if (!s->testa) {
				if (codice==TOK_PRE) erroreContratto(s,"pre",riga,colonna,byte,0);
				else if (!cimaCorpo(sc)) erroreContratto(s,"post",riga,colonna,byte,1);
				else if (!s->coda) {
					s->coda=1;s->codaProf=sc->nBlocchi;
					s->codaRiga=riga;s->codaColonna=colonna;s->codaByte=byte;
				}
			}
		} else if (codice==TOK_DOMANDA) {               // change elaborazione: solo la prima istruzione, prima dei pre
			s->domandaMale=!s->primaIstr;
			s->domandaClasse=s->primaIstr==2;
			s->domRiga=riga;s->domColonna=colonna;s->domByte=byte;
		} else s->testa=0;
		s->primaIstr=0;
		if (codice==TOK_MINUS) {s->menoRiga=riga;s->menoColonna=colonna;s->menoByte=byte;}
		if (codice==TOK_INVARIANT) {
			s->invRiga=riga;s->invColonna=colonna;s->invByte=byte;s->invCiclo=s->testaCiclo;
		} else s->testaCiclo=0;
		s->primoIstr=codice;
	}
	// "..." in fondo a una firma: come abstract, qui non c'e' un corpo (nPar: non quello di un variadico)
	if (codice==TOK_ABSTRACT || codice==TOK_NATIVE || (codice==TOK_PUNTINI && sc->nPar==0 && s->primoIstr!=TOK_PUNTINI)) s->abstractIstr=1;
	if (codice==TOK_ID && s->prec1==TOK_NATIVE) s->abstractIstr=0;   // native auto: il corpo comincia qui
	if (codice==TOK_EOL) {
		if ((s->primoIstr==TOK_FUNC || s->primoIstr==TOK_PROC || s->primoIstr==TOK_BEGIN || s->primoIstr==TOK_PUNTINI) && !s->abstractIstr) s->testa=s->primaIstr=1;
		if (s->primoIstr==TOK_CLASS) s->primaIstr=2;     // change domande-classi
		if (s->primoIstr==TOK_WHILE || s->primoIstr==TOK_FOR || s->primoIstr==TOK_REPEAT) s->testaCiclo=1;
		s->primoIstr=0;
		s->abstractIstr=0;
		s->inizioTok=1;
	} else s->inizioTok=0;
}

// registra un intervallo [a,b) del buffer: tipo 0 un post, tipo 1 il salvataggio di un old
static void intervallo(parserState* s,int tipo,int a,int b){
	if (s->nInt+3>s->capInt){
		s->capInt=s->capInt?s->capInt*2:24;
		s->intervalli=realloc(s->intervalli,s->capInt*sizeof(int));
	}
	s->intervalli[s->nInt++]=tipo;
	s->intervalli[s->nInt++]=a;
	s->intervalli[s->nInt++]=b;
}

// di ogni domanda del sorgente, il p-code dei contratti del suo corpo (pre, post) nel formato del .pcd:
// l'impronta di chi chiama la funzione usa questi al posto del corpo. theDomandeMet: "Classe.metodo" per i
// metodi di una classe con una domanda, anche se loro non ne hanno (change domande-classi)
static char** theDomande=NULL;
static char** theDomandeMet=NULL;
static int nDomande=0;
static int domandaNuova(const char* classe,const char* metodo){
	theDomande=realloc(theDomande,(nDomande+1)*sizeof(char*));
	theDomandeMet=realloc(theDomandeMet,(nDomande+1)*sizeof(char*));
	theDomande[nDomande]=theDomandeMet[nDomande]=NULL;
	if (classe) {
		theDomandeMet[nDomande]=malloc(strlen(classe)+strlen(metodo)+2);
		sprintf(theDomandeMet[nDomande],"%s.%s",classe,metodo);
	}
	return ++nDomande;
}

// apre una cornice dei contratti: da qui si contano post e old
static void corniceApri(parserState* s,int blocco){
	if (s->nCornici==s->capCornici){
		s->capCornici=s->capCornici?s->capCornici*2:8;
		s->cornici=realloc(s->cornici,s->capCornici*sizeof(*s->cornici));
	}
	struct cornice* c=&s->cornici[s->nCornici++];
	c->inizio=c->finePre=emit_pos();
	c->baseInt=s->nInt;
	c->baseOld=s->nOld;
	c->blocco=blocco;
	c->id=blocco?++s->nNascosti:0;
	c->domanda=0;
	// change domande-classi: di una classe con una domanda servono i contratti di ogni metodo
	if (!blocco && s->nScopi>1) {
		scope *f=&s->scopi[s->nScopi-1],*cl=f-1;
		if (cl->funzione==SCOPE_CLASSE && cl->domanda && cl->nome && f->nome) c->domanda=domandaNuova(cl->nome,f->nome);
	}
}

// --- le domande =? (change elaborazione; le impronte in domande.c) ---

static void errorePuro(parserState* s,int riga,int colonna,int byte,const char* msg,const char* nome);
void preFinito(parserState* s);

static void domandeSvuota(void){
	for(int i=0;i<nDomande;i++) {free(theDomande[i]);free(theDomandeMet[i]);}
	nDomande=0;
}
static void domandaContratti(int n,int a,int b){
	char** t=&theDomande[n-1];
	if (b<=a) return;
	int l=*t?(int)strlen(*t):0;
	*t=realloc(*t,l+b-a+1);
	memcpy(*t+l,emit_buf+a,b-a);
	(*t)[l+b-a]='\0';
}
void domanda(parserState* s,const char* frase,const char* esito,const char* impronta){
	if (s->domandaMale || (s->nCornici==0 && !s->domandaClasse)) {
		errorePuro(s,s->domRiga,s->domColonna,s->domByte,"%s must be the first statement of a func, proc, method, class or begin block\n","'=?'");
		return;
	}
	if (esito && strcmp(esito,"ok")!=0 && strcmp(esito,"ko")!=0 && strcmp(esito,"ask")!=0) {
		errorePuro(s,s->idRiga,s->idColonna,s->idByte,"after '=?' only 'ok', 'ko' or 'ask' is allowed, not '%s'\n",esito);
		return;
	}
	int n;
	if (s->domandaClasse) {
		n=domandaNuova(NULL,NULL);
		if (s->nScopi>0) s->scopi[s->nScopi-1].domanda=1;
	} else {
		struct cornice* c=&s->cornici[s->nCornici-1];
		if (!c->domanda) c->domanda=domandaNuova(NULL,NULL);
		n=c->domanda;
	}
	char* op=malloc(strlen(frase)+40);
	sprintf(op,"%s %s %08d %s",esito?esito:"open",esito?impronta:"-",n,frase);
	emit_s(P_QUESTION,op);
	free(op);
	if (!s->domandaClasse) preFinito(s);        // resta nella testata: NATIVE va dopo (il corpo tradotto non la vede)
}

// un pre appena emesso: NATIVE va dopo l'ultimo della testata (change librerie-native)
void preFinito(parserState* s){
	if (s->nCornici>0) s->cornici[s->nCornici-1].finePre=emit_pos();
}

// inizio del corpo (fine della riga di firma)
// --- funzioni pure (change funzioni-pure) ---

// lo scope in cima e' il corpo di una funzione dichiarata pure
static int scopePuro(parserState* s){
	return s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_FUNZIONE && s->scopi[s->nScopi-1].pura;
}
// le chiamate si marcano P: corpo di una funzione pura, condizione di un with di classe,
// espressione di pre/post/assert/assume
static int contestoPuro(parserState* s){
	if (s->inContratto>0) return 1;
	if (s->nScopi==0) return 0;
	scope* t=&s->scopi[s->nScopi-1];
	return t->funzione==SCOPE_FUNZIONE && (t->pura || t->chiamatePure);
}
// change opzioni-check: CHECK segna dove comincia il pezzo; la fine e' il suo PRE, POST, ASSERT, ASSUME, STATE...
void contrattoApri(parserState* s){s->inContratto++;s->inizioContratto=emit_pos();emit(P_CHECK);}
void contrattoChiudi(parserState* s){if (s->inContratto>0) s->inContratto--;}

static void errorePuro(parserState* s,int riga,int colonna,int byte,const char* msg,const char* nome){
	diagPos(riga,colonna,msg,nome);
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}

// modificatori dopo i parametri: bit 1 local, bit 2 pure, ciascuno al piu' una volta
int modificatoreFunzione(parserState* s,int m,int bit){
	int riga=bit==1?s->localRiga:s->pureRiga,colonna=bit==1?s->localColonna:s->pureColonna;
	int byte=bit==1?s->localByte:s->pureByte;
	if (m&bit) {errorePuro(s,riga,colonna,byte,"'%s' is repeated\n",bit==1?"local":"pure");return m;}
	if (bit==2 && s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_FUNZIONE){
		scope* f=&s->scopi[s->nScopi-1];
		f->pura=1;
		if (f->effClausole) errorePuro(s,riga,colonna,byte,EFFETTI_PURI,s->funzProc==TOK_PROC?"proc":"func");
		if (f->nr>0) errorePuro(s,riga,colonna,byte,"a pure %s cannot have reference parameters\n",s->funzProc==TOK_PROC?"proc":"func");
	}
	return m|bit;
}

// dopo uno stacco: le posizioni "subito dopo l'ultimo ref" non valgono piu'
static void posizioniAzzera(parserState* s){
	s->fineThis=s->fineThismodule=-1;
	s->refFine=-1;
}

// --- generatori (change generatori) ---
//
// "func T f(...) generator": il tipo del risultato diventa generator[T] (GENERATOR_TYPE prima di FUNC) e dopo l'ultimo
// pre del corpo va GENERATOR (generatoreCorpo), dove la chiamata si ferma e da' l'oggetto generatore

static int scopeGeneratore(parserState* s){
	return s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_FUNZIONE && s->scopi[s->nScopi-1].generatore;
}
static void erroreGeneratore(parserState* s,const char* msg){
	errorePuro(s,s->genRiga,s->genColonna,s->genByte,"%s\n",msg);
}
// generator fra i modificatori (bit 4)
int generatoreFirma(parserState* s,int m){
	if (m&4) {erroreGeneratore(s,"'generator' is repeated");return m;}
	if (s->funzProc!=TOK_FUNC) {erroreGeneratore(s,"'generator' is allowed only for a func");return m;}
	if (s->nScopi==0 || s->scopi[s->nScopi-1].funzione!=SCOPE_FUNZIONE) return m;
	scope* f=&s->scopi[s->nScopi-1];
	f->generatore=1;
	if (f->nr>0) erroreGeneratore(s,"a generator cannot have reference parameters");
	int len=emit_inserisci(emit_precedente(s->firmaPos),P_GENERATOR_TYPE,"");
	s->firmaPos+=len;
	if (s->implFunz) {s->implInizio+=len;s->implFine+=len;}   // i tipi di <f>, emessi dopo i parametri
	posizioniAzzera(s);
	return m|4;
}
// alla fine del corpo, prima di contrattiChiudi (senza post ne' old la cornice non ha intervalli)
static void generatoreCorpo(parserState* s){
	if (!scopeGeneratore(s) || s->nCornici==0) return;
	emit_inserisci(s->cornici[s->nCornici-1].finePre,P_GENERATOR,"");
}
void yieldControlla(parserState* s){
	if (!scopeGeneratore(s)) erroreGeneratore(s,"'yield' is allowed only in a generator");
	else if (s->inOwn) erroreGeneratore(s,"'yield' cannot be inside an own");
	else if (s->nTry>0) erroreGeneratore(s,"'yield' cannot be inside a try");   // TRY gira in un ciclo annidato
}
void resultControlla(parserState* s){
	if (scopeGeneratore(s)) erroreGeneratore(s,"'result' cannot be used in a generator");
}

// lettura di un nome nudo non locale in una funzione pura: membri della classe (metodo), parametri
// di tipo e nomi costanti del modulo si', variabili del modulo no; un nome che il modulo non ha
// ancora dichiarato si controlla a fine sorgente
static void controllaLetturaPura(parserState* s,const char* nome){
	if (!scopePuro(s)) return;
	if (parametroDiTipoFunz(s,nome)) return;
	if (scopeInMetodo(s)){
		scope* cl=&s->scopi[s->nScopi-2];
		for(int i=0;i<cl->n;i++) if (strcmp(cl->nomi[i],nome)==0) return;
	}
	if (s->scopi[0].funzione!=SCOPE_MODULO) return;
	scope* m=&s->scopi[0];
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	if (scopeCerca(m,nome)>=0){
		if (elencoHa(m->cost,m->nc,nome)) return;
		// preso con from: una copia, costante solo se lo era nel modulo d'origine, che il compilatore
		// non vede: lo controlla PURE_READ a runtime
		if (elencoHa(m->est,m->ne,nome)) {emit_s(P_PURE_READ,nome);return;}
		errorePuro(s,riga,colonna,byte,"'%s' is a module variable: a pure func cannot read it\n",nome);
		return;
	}
	if (s->nPuriDiff==s->capPuriDiff){
		s->capPuriDiff=s->capPuriDiff?s->capPuriDiff*2:8;
		s->puriDiff=realloc(s->puriDiff,s->capPuriDiff*sizeof(*s->puriDiff));
	}
	emit_s(P_PURE_READ,nome);               // dichiarato dopo, magari con from: anche a runtime
	s->puriDiff[s->nPuriDiff].nome=malloc(strlen(nome)+1);
	strcpy(s->puriDiff[s->nPuriDiff].nome,nome);
	s->puriDiff[s->nPuriDiff].riga=riga;
	s->puriDiff[s->nPuriDiff].colonna=colonna;
	s->nPuriDiff++;
}

// a fine sorgente: un nome letto da una funzione pura e dichiarato dopo come variabile del modulo
void controllaPuriDifferiti(parserState* s){
	for(int i=0;i<s->nPuriDiff;i++){
		const char* nome=s->puriDiff[i].nome;
		if (s->nScopi>0 && s->scopi[0].funzione==SCOPE_MODULO && scopeCerca(&s->scopi[0],nome)>=0){
			scope* m=&s->scopi[0];
			if (!elencoHa(m->cost,m->nc,nome) && !elencoHa(m->est,m->ne,nome)){
				diagPos(s->puriDiff[i].riga,s->puriDiff[i].colonna,"'%s' is a module variable: a pure func cannot read it\n",nome);
				s->errors++;
			}
		}
		free(s->puriDiff[i].nome);
	}
	free(s->puriDiff);
	s->puriDiff=NULL;s->nPuriDiff=s->capPuriDiff=0;
}

// scrittura (o @nome) di un nome nudo in una funzione pura: solo i nomi del corpo
static void controllaScritturaPura(parserState* s,const char* nome,int perRif,int riga,int colonna,int byte){
	if (!scopePuro(s)) return;
	if (perRif) {errorePuro(s,riga,colonna,byte,"'@%s' cannot be passed in a pure func\n",nome);return;}
	if (scopePosizione(s,nomeRisolto(s,nome))<0) errorePuro(s,riga,colonna,byte,"'%s' cannot be assigned in a pure func\n",nome);
}

// ? (stampa) in una funzione pura
void stampaPura(parserState* s,const char* cosa){
	if (scopePuro(s)) errorePuro(s,s->stampaRiga,s->stampaColonna,s->stampaByte,"'%s' cannot be used in a pure func\n",cosa);
}
// thismodule (anche this fuori dalle classi) in una funzione pura
void thismodulePuro(parserState* s,int riga,int colonna,int byte){
	if (scopePuro(s)) errorePuro(s,riga,colonna,byte,"%s cannot be used in a pure func\n","thismodule");
}
void thismoduleRef(parserState* s){thismodulePuro(s,s->tmRiga,s->tmColonna,s->tmByte);}

// --- leggi e test (change leggi-e-test) ---

void corpoApri(parserState* s);
void contrattiChiudi(parserState* s);

// una func, proc o classe dichiarata dal modulo (chiamata con il solo scope del modulo aperto): un
// soggetto possibile di una legge
void soggettoRegistra(parserState* s,const char* nome,int tipi){
	if (s->nScopi!=1 || s->scopi[0].funzione!=SCOPE_MODULO) return;
	int n=s->nSoggetti;
	elencoAggiungi(&s->soggetti,&s->nSoggetti,&s->capSoggetti,nome);
	if (s->nSoggetti==n) return;               // gia' nell'elenco
	s->sogTipi=realloc(s->sogTipi,s->nSoggetti*sizeof(int));
	s->sogTipi[n]=s->parTipoFunz?s->nParTipo:tipi;
}

// <f> dopo i parametri: in una classe IMPLEMENTS come prima; in una func/proc i tipi emessi si
// ricordano, e implFunzChiudi li sposta dopo ENDFUNC/ENDPROC con IMPLEMENTS_FUNC, che gira una
// volta alla dichiarazione (prima IMPLEMENTS stava nel corpo e falliva a ogni chiamata)
void implApri(parserState* s){
	s->implInizio=emit_pos();
	s->implRiga=s->tokRiga;
}
void implChiudi(parserState* s,int n){
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_FUNZIONE){
		s->implFunz=1;
		s->implFine=emit_pos();
		s->implN=n;
	} else emit_i(P_IMPLEMENTS,n);
}
// dopo ENDFUNC/ENDPROC/ABSTRACT (lo scope della funzione e' ancora in cima)
void implFunzChiudi(parserState* s){
	if (!s->implFunz) return;
	s->implFunz=0;
	scope* f=&s->scopi[s->nScopi-1];
	int a=s->implInizio,b=s->implFine,linea=emit_pos();
	emit_line(s->implRiga,"");                 // gli errori della dichiarazione sulla riga della firma
	emit_rotate(a,b);                          // i tipi in fondo, dopo la LINE
	emit_ultimaLinea=linea-(b-a);
	char op[300];
	snprintf(op,sizeof(op),"%d %s",s->implN,f->nome?f->nome:"");
	emit_s(P_IMPLEMENTS_FUNC,op);
}

// law <soggetto>.<nome>: la funzione nascosta law.<soggetto>.<nome>, risultato any; il soggetto
// sara' l'ultimo parametro (leggeParametri). Il controllo sul soggetto si fa a fine sorgente
void leggeApri(parserState* s,const char* soggetto,const char* nome){
	int riga=s->idPrecRiga,colonna=s->idPrecColonna;
	for(int i=0;i<s->nLeggi;i++)
		if (strcmp(s->leggi[i].soggetto,soggetto)==0 && strcmp(s->leggi[i].nome,nome)==0){
			diagPos(riga,colonna,"law %s.%s is already declared\n",soggetto,nome);
			mostraSeCorrente(s,riga,s->idPrecByte);
			s->errors++;
			break;
		}
	if (s->nLeggi==s->capLeggi){
		s->capLeggi=s->capLeggi?s->capLeggi*2:8;
		s->leggi=realloc(s->leggi,s->capLeggi*sizeof(*s->leggi));
	}
	struct legge* l=&s->leggi[s->nLeggi++];
	l->soggetto=strdup(soggetto);l->nome=strdup(nome);l->riga=riga;l->colonna=colonna;
	l->nTipi=s->parTipoFunz?s->nParTipo:0;     // law [T] s.n (change sort-e-compare): GENERIC_FUNC e' gia' emesso
	char nascosto[300];
	snprintf(nascosto,sizeof(nascosto),"law.%s.%s",soggetto,nome);
	emit(P_ANY_TYPE);
	emit_s(P_FUNC,nascosto);
	scopeDichiara(s,nascosto);
	nomeCostante(s,nascosto);
	scopeApri(s,SCOPE_FUNZIONE);
	scopeNome(s,nascosto);
	parTipoFunzione(s);
	parametriInizio(s);
	s->funzProc=TOK_FUNC;
	s->inLegge=1;
}
static struct legge* leggeCorrente(parserState* s){return &s->leggi[s->nLeggi-1];}

// un parametro di una legge non puo' essere per referenza, variadico o con un default
void parametroLegge(parserState* s){
	if (s->inLegge) erroreParametro(s,"a law parameter cannot be by reference, variadic or have a default%s%s\n","","");
}

// fine dei parametri: il soggetto come ultimo parametro, di tipo any; dentro la legge il suo nome e'
// l'implementazione sotto esame (il test lo passa)
void leggeParametri(parserState* s){
	struct legge* l=leggeCorrente(s);
	if (scopeCerca(&s->scopi[s->nScopi-1],l->soggetto)>=0){
		diagPos(l->riga,l->colonna,"law %s.%s: a parameter cannot be named like the subject\n",l->soggetto,l->nome);
		s->errors++;
	}
	emit(P_ANY_TYPE);
	emit_s(P_PARM,l->soggetto);
	scopeDichiara(s,l->soggetto);
	emit(P_ENDPARM);
}

// forma a una riga: un corpo puro che assegna l'espressione al risultato
void leggeCortaApri(parserState* s){
	s->scopi[s->nScopi-1].pura=1;
	corpoApri(s);
}
static void leggeFine(parserState* s){
	contrattiChiudi(s);
	emit(P_ENDFUNC);
	scopeChiudi(s);
	s->inLegge=0;
}
void leggeCortaChiudi(parserState* s){
	emit(P_STORE_RESULT);
	emit(P_POP);
	leggeFine(s);
}
// forma con corpo: almeno un post; la legge vale true quando il corpo arriva in fondo
void leggeCorpoChiudi(parserState* s){
	int post=0;
	if (s->nCornici>0)
		for(int k=s->cornici[s->nCornici-1].baseInt;k<s->nInt;k+=3) if (s->intervalli[k]==0) post++;
	if (post==0){
		struct legge* l=leggeCorrente(s);
		diagPos(l->riga,l->colonna,"law %s.%s needs at least one post\n",l->soggetto,l->nome);
		s->errors++;
	}
	emit(P_TRUE);
	emit(P_STORE_RESULT);
	emit(P_POP);
	leggeFine(s);
}

// a fine sorgente: il soggetto di ogni legge e' una func, proc o classe del modulo. Con controlla 0
// (sessione interattiva: un pezzo non vede i pezzi prima) si libera soltanto
void controllaLeggi(parserState* s,int controlla){
	for(int i=0;i<s->nLeggi;i++){
		struct legge* l=&s->leggi[i];
		if (controlla && !elencoHa(s->soggetti,s->nSoggetti,l->soggetto)){
			diagPos(l->riga,l->colonna,"law %s.%s: '%s' is not a func, proc or class of this module\n",l->soggetto,l->nome,l->soggetto);
			s->errors++;
		} else if (controlla && l->nTipi>0){
			int k=0;
			while (strcmp(s->soggetti[k],l->soggetto)!=0) k++;
			if (s->sogTipi[k]<=0){
				diagPos(l->riga,l->colonna,"law %s.%s: '%s' is not a generic func or proc\n",l->soggetto,l->nome,l->soggetto);
				s->errors++;
			} else if (s->sogTipi[k]!=l->nTipi){
				diagPos(l->riga,l->colonna,"law %s.%s takes %d type parameters, '%s' takes %d\n",l->soggetto,l->nome,l->nTipi,l->soggetto,s->sogTipi[k]);
				s->errors++;
			}
		}
		free(l->soggetto);free(l->nome);
	}
	free(s->leggi);s->leggi=NULL;s->nLeggi=s->capLeggi=0;
	for(int i=0;i<s->nSoggetti;i++) free(s->soggetti[i]);
	free(s->sogTipi);s->sogTipi=NULL;
	free(s->soggetti);s->soggetti=NULL;s->nSoggetti=s->capSoggetti=0;
}

// test: TEST "<tipo> Lfine" si inserisce in testa alla fine, quando si conosce il tipo; ogni pezzo
// (la funzione, un campione, un argomento, il valore atteso) finisce con TEST_SEP
void testApri(parserState* s){
	s->testInizio=emit_pos();
	s->testFine=s->labelCnt++;
}
void testChiudi(parserState* s,char tipo){
	char op[40];
	emit_i(P_LABEL,s->testFine);
	snprintf(op,sizeof(op),"%c %d",tipo,s->testFine);
	emit_inserisci(s->testInizio,P_TEST,op);
}


void corpoApri(parserState* s){
	if (s->nScopi>0 && s->scopi[s->nScopi-1].pura) emit(P_PURE);   // change funzioni-pure: la testata
	withPreMetodo(s);                          // change stati-classi: prima dei salvataggi di old e dei pre
	// change eventi: il pre dell'evento vale nel corpo di chi lo osserva, quindi si controlla come gli altri (OBSERVER "<v> <e>")
	if (s->nScopi>0 && s->scopi[s->nScopi-1].osserva) {emit(P_CHECK);emit_s(P_OBSERVER,s->scopi[s->nScopi-1].osserva);}
	corniceApri(s,0);
}

// begin ["etichetta"]: BEGIN, il blocco (scope) e la sua cornice dei contratti
void beginApri(parserState* s,const char* etichetta){
	emit_s(P_BEGIN,etichetta?etichetta:"");
	bloccoApri(s);
	corniceApri(s,1);
}

// --- la freccia dei contratti (change freccia-contratti) ---
// "A >> B" nella testata: A si compila come "pre A : testo", B come "post B : testo". Il testo e'
// quello della riga tra l'inizio della condizione e la sua fine, senza spazi agli estremi; se la
// condizione va su piu' righe non c'e' messaggio (PRE 1 / POST 1, "pre failed")

void postApri(parserState* s);
void postChiudi(parserState* s,int n);

// emette il testo [a,b) della riga corrente come STR_CONST e ritorna 2, oppure 1 se non c'e'
static int frecciaMessaggio(parserState* s,int riga,int a,int fineRiga,int b){
	if (riga!=fineRiga || riga!=s->lineNo || a<0 || b<=a) return 1;
	int n=(int)strlen(s->rigaTesto);
	if (b>n) b=n;
	while (a<b && (s->rigaTesto[a]==' ' || s->rigaTesto[a]=='\t')) a++;
	while (b>a && (s->rigaTesto[b-1]==' ' || s->rigaTesto[b-1]=='\t')) b--;
	if (b<=a) return 1;
	char* t=malloc(b-a+1);
	memcpy(t,s->rigaTesto+a,b-a);
	t[b-a]='\0';
	emit_s(P_STR_CONST,t);
	free(t);
	return 2;
}
// prima di A: il primo token di A e' quello che il parser sta per ricevere
void frecciaPreApri(parserState* s){
	contrattoApri(s);
	s->condRiga=s->tokRiga;s->condByte=s->tokByte;
}
// dopo A: il token che il parser sta per ricevere e' >>
void frecciaPreChiudi(parserState* s){
	contrattoChiudi(s);
	int n=frecciaMessaggio(s,s->condRiga,s->condByte,s->tokRiga,s->tokByte);
	emit_i(P_PRE,n);
	preFinito(s);
}
// dopo >>: il post comincia con la LINE della riga della freccia
void frecciaPostApri(parserState* s){
	contrattoApri(s);
	s->contrRiga=s->frecciaRiga;
	postApri(s);
	s->condRiga=s->tokRiga;s->condByte=s->tokByte;
}
// fine della riga: B finisce con l'ultimo token passato
void frecciaPostChiudi(parserState* s){
	contrattoChiudi(s);
	int n=frecciaMessaggio(s,s->condRiga,s->condByte,s->ultimaRiga,s->ultimaFine);
	postChiudi(s,n);
}

// change istruzione-state: state o.S. Chiamata alla riduzione che precede l'oggetto: il token corrente e' il suo primo
void stateApri(parserState* s){
	if (s->nStati==s->capStati) {s->capStati=s->capStati?s->capStati*2:8;s->stati=realloc(s->stati,s->capStati*sizeof(*s->stati));}
	s->stati[s->nStati++][0]=emit_pos();
	contrattoApri(s);
	s->condRiga=s->tokRiga;s->condByte=s->tokByte;
}
// ultimo ID = lo stato: l'oggetto, come e' scritto, sta fra condByte e il punto
void stateChiudi(parserState* s,const char* stato){
	contrattoChiudi(s);
	char op[4200];
	int n=snprintf(op,sizeof(op),"%s ",stato);
	int a=s->condByte,b=s->idByte;
	if (s->condRiga==s->idRiga && s->idRiga==s->lineNo && a>=0 && b>a && b<=(int)strlen(s->rigaTesto)){
		while (b>a && strchr(" \t.",s->rigaTesto[b-1])!=NULL) b--;
		snprintf(op+n,sizeof(op)-n,"%.*s",b-a,s->rigaTesto+a);
	}
	s->stati[s->nStati-1][1]=emit_pos();
	emit_s(P_STATE,op);
}
// state a.X, b.Y : messaggio (change messaggio-di-state). Il messaggio e' scritto dopo le voci e vale per tutte: ognuna
// si riemette come <oggetto> <messaggio> STATE "X: a", con il CHECK davanti, e la forma senza messaggio si toglie
void stateMessaggio(parserState* s){
	contrattoChiudi(s);
	int inizio=s->stati[0][0],fine=emit_pos(),c,riga=rigaPrima(inizio);
	char op[4200],con[4210];
	for(int i=0;i<s->nStati;i++){
		if (rigaPrima(emit_pos())!=riga) emit_line(riga,"");     // un messaggio su piu' righe, fra parentesi
		copiaConLabel(s,s->stati[i][0],s->stati[i][1]);
		copiaConLabel(s,s->statoMsg,fine);
		emit_leggi(s->stati[i][1],&c,op,sizeof(op));
		int n=(int)strcspn(op," ");
		snprintf(con,sizeof(con),"%.*s:%s",n,op,op+n);
		emit_s(P_STATE,con);
	}
	int len;
	char* t=emit_stacca(fine,&len);
	emit_tronca(inizio);
	emit_inserisciTesto(inizio,t,len);
	free(t);
	for(int p=inizio,q;(q=emit_leggi(p,&c,op,sizeof(op)))>=0;p=q) if (c==P_LINE) emit_ultimaLinea=p;
}
void switchStateApri(parserState* s){
	if (s->nSwitchState<(int)(sizeof(s->rigaSwitchState)/sizeof(int))) s->rigaSwitchState[s->nSwitchState]=s->ultimaRiga;
	s->nSwitchState++;
}
void switchStateFine(parserState* s){
	char op[40];
	int n=s->nSwitchState;
	snprintf(op,sizeof(op),"- %d",n>0 && n<=(int)(sizeof(s->rigaSwitchState)/sizeof(int))?s->rigaSwitchState[n-1]:0);
	emit_s(P_STATE,op);
}
void emitCaseState(int l,char* stato){
	if (stato==NULL) {emit(P_NIL);emit_i(P_CASE,l);return;}
	char op[2100];
	snprintf(op,sizeof(op),"%d %s",l,stato);
	emit_s(P_CASE_STATE,op);
	free(stato);
}

// post: l'intervallo comincia con una LINE della riga del post, cosi' spostato in fondo al corpo
// un errore cita ancora la sua riga
void postApri(parserState* s){
	if (scopeGeneratore(s) && s->nCornici>0 && !s->cornici[s->nCornici-1].blocco)
		errorePuro(s,s->contrRiga,s->contrColonna,s->contrByte,"'%s' cannot be used in a generator\n","post");
	s->inPost++;
	s->inizioPost=s->inizioContratto;          // il CHECK di contrattoApri
	emit_line(s->contrRiga,s->rigaTesto);
}
void postChiudi(parserState* s,int n){
	emit_i(P_POST,n);
	s->inPost--;
	if (s->nCornici>0) intervallo(s,0,s->inizioPost,emit_pos());
}

// old.x nel post: la prima volta nel corpo emette (e registra per spostarlo all'inizio del corpo)
// il salvataggio "ANY_TYPE, x, VAR_STORE old.x, POP" e dichiara il nome nascosto old.x; poi lo legge.
// Il nome col punto non si puo' scrivere nel sorgente. x si legge qui, nella testa: vede i
// parametri (anche per referenza), il modulo, i campi, non le variabili del corpo
void emitOld(parserState* s,const char* nome){
	if (!s->inPost) {
		diagPos(s->oldRiga,s->oldColonna,"'old' can only be used in a post condition\n");
		mostraSeCorrente(s,s->oldRiga,s->oldByte);
		s->errors++;
		emitLoadNome(s,nome);                  // la pila del p-code resta bilanciata
		return;
	}
	// in un blocco begin old.x.<n>, salvato con BLOCK_VAR_STORE: il blocco puo' girare in un ciclo
	struct cornice* c=s->nCornici>0?&s->cornici[s->nCornici-1]:NULL;
	int blocco=c && c->blocco;
	char* nascosto=malloc(strlen(nome)+20);
	if (blocco) sprintf(nascosto,"old.%s.%d",nome,c->id); else sprintf(nascosto,"old.%s",nome);
	int gia=0;
	for(int i=c?c->baseOld:0;i<s->nOld;i++) if (strcmp(s->oldNomi[i],nascosto)==0) gia=1;
	if (!gia) {
		int a=emit_pos();
		emit(P_CHECK);
		emit(P_ANY_TYPE);
		emitLoadNome(s,nome);
		emit_s(blocco?P_BLOCK_VAR_STORE:P_VAR_STORE,nascosto);
		emit(P_POP);
		if (c) intervallo(s,1,a,emit_pos());
		scopeDichiara(s,nascosto);
		elencoAggiungi(&s->oldNomi,&s->nOld,&s->capOld,nascosto);
	}
	emitLoadNome(s,nascosto);
	free(nascosto);
}

// sposta [a,b) in fondo al buffer e aggiorna gli intervalli registrati: le posizioni dopo b
// scendono, quelle dentro [a,b) (un salvataggio dentro un post) vanno in fondo con il blocco
static void spostaInFondo(parserState* s,int a,int b){
	int len=emit_pos();
	if (b>=len) return;                        // gia' in fondo
	emit_rotate(a,b);
	for(int k=0;k<s->nInt;k+=3){
		int* i=&s->intervalli[k+1];            // inizio: dentro se a<=i<b
		int* f=&s->intervalli[k+2];            // fine: dentro se a<f<=b
		if (*i>=b) *i-=b-a; else if (*i>=a) *i+=len-b;
		if (*f>b) *f-=b-a; else if (*f>a) *f+=len-b;
	}
}

// fine della cornice in cima (prima di ENDFUNC/ENDPROC, o di ENDBEGIN): i post vanno in fondo
// (nell'ordine in cui sono scritti), poi i salvataggi di old all'inizio del corpo, prima dei pre.
// Ritorna dove cominciano i post, ora in fondo al buffer (la fine se non ce ne sono)
static int corniceChiudi(parserState* s){
	if (s->nCornici==0) return emit_pos();
	struct cornice* c=&s->cornici[s->nCornici-1];
	int primoPost=-1;
	if (c->domanda) domandaContratti(c->domanda,c->inizio,c->finePre);
	for(int k=c->baseInt;k<s->nInt;k+=3)
		if (s->intervalli[k]==0) {
			spostaInFondo(s,s->intervalli[k+1],s->intervalli[k+2]);
			if (primoPost<0) primoPost=k;
		}
	if (c->domanda && primoPost>=0) domandaContratti(c->domanda,s->intervalli[primoPost+1],emit_pos());
	int primoSalv=-1;
	for(int k=c->baseInt;k<s->nInt;k+=3)
		if (s->intervalli[k]==1) {
			spostaInFondo(s,s->intervalli[k+1],s->intervalli[k+2]);
			if (primoSalv<0) primoSalv=k;
		}
	int lunPost=0;
	if (primoPost>=0) lunPost=(primoSalv>=0?s->intervalli[primoSalv+1]:emit_pos())-s->intervalli[primoPost+1];
	if (primoSalv>=0) {
		int inizioSalv=s->intervalli[primoSalv+1];   // i salvataggi sono contigui in fondo
		emit_rotate(c->inizio,inizioSalv);           // il corpo (pre, istruzioni, post) va dopo di loro
	}
	s->nInt=c->baseInt;
	for(int i=c->baseOld;i<s->nOld;i++) free(s->oldNomi[i]);
	s->nOld=c->baseOld;
	s->nCornici--;
	s->testa=0;
	return emit_pos()-lunPost;
}

// in un metodo POSTS segna dove cominciano i post: le ridefinizioni li ereditano (change contratti-ereditati)
void contrattiChiudi(parserState* s){
	int post=corniceChiudi(s);
	if (post<emit_pos() && s->nScopi>1 && s->scopi[s->nScopi-1].funzione==SCOPE_FUNZIONE && s->scopi[s->nScopi-2].funzione==SCOPE_CLASSE)
		{emit_inserisci(post,P_POSTS,"");emit_inserisci(post,P_CHECK,"");}
}

static int replOpzione,replIncompleto;         // definite piu' avanti, con erroreSintassi

// --- corpi separati (change corpi-separati) ---
//
// "func int f(int i) ..." dichiara, "... func f" (o "... proc C.m") piu' avanti da' il corpo. Alla
// dichiarazione si emette la funzione senza corpo e si mettono da parte lo scope, i contratti della
// freccia (staccati dal buffer) e la posizione dove va il corpo; la ripresa riapre gli scope, rimette
// i contratti in fondo al buffer, compila il corpo e lo stacca subito, cosi' le posizioni del resto
// non si muovono. I corpi vanno al loro posto in inserisciFineSorgente: il p-code e' quello di un
// corpo scritto nella dichiarazione, e interprete e verify non ne sanno nulla.

// "..." in fondo alla firma: lo scope della funzione e la cornice aperta da corpoApri sono in cima
static char* nativoTesto=NULL;               // da nativoSospendi a corpoSospendi
static void nativoRiprendi(parserState* s,corpoSospeso* c);
static void nativoPost(parserState* s,corpoSospeso* c,int l);
static int nativeOpzione;
static int nativoToglie(parserState* s,char** nativo,int riga,int colonna);
static int nativoLabel;
void corpoSospendi(parserState* s,int genere,int modif){
	int fine=genere==TOK_FUNC?P_ENDFUNC:P_ENDPROC;
	if (s->nScopi<2 || s->nCornici==0 || s->scopi[s->nScopi-1].nome==NULL) {   // dopo un errore di sintassi
		free(nativoTesto);nativoTesto=NULL;
		contrattiChiudi(s);emit(fine);implFunzChiudi(s);scopeChiudi(s);
		return;
	}
	if (s->nCorpi==s->capCorpi){
		s->capCorpi=s->capCorpi?s->capCorpi*2:8;
		s->corpi=realloc(s->corpi,s->capCorpi*sizeof(corpoSospeso));
	}
	corpoSospeso* c=&s->corpi[s->nCorpi++];
	memset(c,0,sizeof(*c));
	scope* f=&s->scopi[s->nScopi-1];
	scope* cl=&s->scopi[s->nScopi-2];
	int inClasse=cl->funzione==SCOPE_CLASSE && cl->nome!=NULL;
	c->nome=malloc(strlen(f->nome)+(inClasse?strlen(cl->nome):0)+2);
	sprintf(c->nome,"%s%s%s",inClasse?cl->nome:"",inClasse?".":"",f->nome);
	c->genere=genere;
	c->nativo=nativoTesto;nativoTesto=NULL;
	c->riga=s->firmaRiga;c->colonna=s->firmaColonna;
	c->classe=inClasse?s->nClassi:-1;          // le classi non si annidano: e' la prossima che si chiude
	// la cornice: intervalli (relativi all'inizio del corpo) e nomi old, poi il suo p-code
	struct cornice* k=&s->cornici[--s->nCornici];
	c->nInt=s->nInt-k->baseInt;
	c->intervalli=malloc((c->nInt+1)*sizeof(int));
	for(int i=0;i<c->nInt;i++) c->intervalli[i]=s->intervalli[k->baseInt+i]-(i%3?k->inizio:0);
	s->nInt=k->baseInt;
	c->nOld=s->nOld-k->baseOld;
	c->oldNomi=malloc((c->nOld+1)*sizeof(char*));
	for(int i=0;i<c->nOld;i++) c->oldNomi[i]=s->oldNomi[k->baseOld+i];
	s->nOld=k->baseOld;
	s->testa=0;
	c->testo=emit_stacca(k->inizio,&c->len);
	posizioniAzzera(s);
	// i tipi di <f>, emessi prima del corpo, vanno dopo ENDFUNC (implFunzChiudi)
	c->dest=emit_pos()-(s->implFunz?s->implFine-s->implInizio:0);
	emit(fine);
	funzioneLocaleChiudi(s,modif&1);
	implFunzChiudi(s);
	scopeSospendi(s,&c->f);
}

// "... func f", "... proc C.m": riapre la dichiarazione. Se non si puo', il corpo si compila in uno
// scope vuoto (per segnalarne gli errori di sintassi) e si scarta
void corpoRiprendi(parserState* s,int genere,const char* classe,const char* nome){
	char* n=malloc(strlen(nome)+(classe?strlen(classe):0)+2);
	sprintf(n,"%s%s%s",classe?classe:"",classe?".":"",nome);
	int riga,colonna,byte,trovato=-1;
	ultimoId(s,&riga,&colonna,&byte);
	for(int i=0;i<s->nCorpi;i++)
		if (strcmp(s->corpi[i].nome,n)==0 && (trovato<0 || s->corpi[trovato].ripreso)) trovato=i;
	corpoSospeso* c=trovato<0?NULL:&s->corpi[trovato];
	int errori=s->errors;
	if (c==NULL) {diagPos(riga,colonna,"%s is not declared with '...'\n",n);s->errors++;}
	else if (c->ripreso) {diagPos(riga,colonna,"%s already has a body\n",n);s->errors++;}
	else if (c->genere!=genere) {diagPos(riga,colonna,"%s is declared as a %s\n",n,c->genere==TOK_FUNC?"func":"proc");s->errors++;}
	if (s->errors>errori) mostraSeCorrente(s,riga,byte);
	free(n);
	s->ripresaInizio=emit_pos();
	s->ripresaScopi=s->nScopi;
	if (c==NULL || c->ripreso) {
		s->ripresa=-2;
		if (classe) {scopeApri(s,SCOPE_CLASSE);scopeNome(s,classe);scopeBasi(s,1);}
		scopeApri(s,SCOPE_FUNZIONE);
		scopeNome(s,nome);
		corniceApri(s,0);
		return;
	}
	s->ripresa=trovato;
	c->ripreso=1;
	if (c->classe>=0 && c->classe<s->nClassi) scopeRiapri(s,&s->classi[c->classe].sc);
	scopeRiapri(s,&c->f);
	corniceApri(s,0);
	emit_inserisciTesto(emit_pos(),c->testo,c->len);
	for(int i=0;i+2<c->nInt;i+=3)
		intervallo(s,c->intervalli[i],s->ripresaInizio+c->intervalli[i+1],s->ripresaInizio+c->intervalli[i+2]);
	s->cornici[s->nCornici-1].finePre=emit_pos();   // i pre della freccia
	for(int i=0;i<c->nOld;i++) {elencoAggiungi(&s->oldNomi,&s->nOld,&s->capOld,c->oldNomi[i]);free(c->oldNomi[i]);}
	c->nOld=0;
	free(c->testo);
	c->testo=NULL;c->len=0;
}

// end del corpo ripreso
void corpoRipresoChiudi(parserState* s){
	if (s->ripresa==-1) return;
	corpoSospeso* c=s->ripresa>=0?&s->corpi[s->ripresa]:NULL;
	if (c) nativoToglie(s,&c->nativo,c->riga,c->colonna);
	if (c && c->nativo) nativoRiprendi(s,c);
	generatoreCorpo(s);
	contrattiChiudi(s);
	if (c && c->nativo) nativoPost(s,c,nativoLabel);
	int len;
	char* testo=emit_stacca(s->ripresaInizio,&len);
	posizioniAzzera(s);
	if (c) {c->testo=testo;c->len=len;} else free(testo);
	int classe=c && c->classe>=0 && c->classe<s->nClassi;
	while (s->nScopi>s->ripresaScopi+classe) scopeChiudi(s);
	if (classe && s->nScopi>s->ripresaScopi) scopeSospendi(s,&s->classi[c->classe].sc);
	s->ripresa=-1;
}

// fine del sorgente (prima di PCODEEND): le dichiarazioni con "..." rimaste senza corpo. In una
// sessione interattiva il pezzo e' solo incompleto: il corpo arriva con le righe dopo
void corpiMancanti(parserState* s){
	for(int i=0;i<s->nCorpi;i++){
		corpoSospeso* c=&s->corpi[i];
		if (c->ripreso) continue;
		if (replOpzione && s->errors==0) {replIncompleto=1;return;}
		diagPos(c->riga,c->colonna,"%s has no body: '... %s %s' is missing\n",c->nome,c->genere==TOK_FUNC?"func":"proc",c->nome);
		s->errors++;
	}
}

// end di un blocco begin: i contratti del blocco, poi i post (compilati in testa, prima delle var
// del blocco) riscritti con i nomi nascosti delle var dichiarate nel blocco, che a fine blocco
// vedono con i valori finali; poi la chiusura dello scope e ENDBEGIN
void beginChiudi(parserState* s){
	int inizioPost=corniceChiudi(s);
	scope* sc=scopeBlocchi(s);
	if (sc && sc->nb>0 && inizioPost<emit_pos()) {
		int da=sc->blocchi[sc->nb-1];
		if (sc->nv>da) riscriviCoda(s,inizioPost,sc->vis+da,sc->nas+da,sc->nv-da);
	}
	bloccoChiudi(s);
	emit(P_ENDBEGIN);
}

// --- eccezioni: try/catch/finally e raise (vedi la change eccezioni, D1)
//
//   TRY "Lc Lf"  corpo  ENDTRY Lf  LABEL Lc
//   [ tipo CATCH "e Ln"  corpo  ENDCATCH Lf  LABEL Ln ]...
//   LABEL Lf  FINALLY  corpo del finally  ENDFINALLY
//
// Il finally si emette una volta sola: da un blocco si esce solo per caduta o per eccezione
// (return e break sono esclusi dal linguaggio).
// --- thread (change thread-a-turno) ---
//
// Le variabili shared si usano solo dentro un own che le elenca: ogni uso di un nome del modulo passa da
// condivisaControlla (lettura: emitAccessoNome; scrittura, @x, teste dei cicli: controllaAssegnabile). Un nome che il
// modulo non ha ancora dichiarato si guarda a fine sorgente, come per le funzioni pure
static void condivisaRimanda(parserState* s,const char* nome,int come,int riga,int colonna){
	if (s->nCondDiff==s->capCondDiff){
		s->capCondDiff=s->capCondDiff?s->capCondDiff*2:8;
		s->condDiff=realloc(s->condDiff,s->capCondDiff*sizeof(*s->condDiff));
	}
	struct nomeCondiviso* c=&s->condDiff[s->nCondDiff++];
	c->nome=strdup(nome);
	c->come=come;c->riga=riga;c->colonna=colonna;
}
// il nome (risolto) e' di qualcosa di piu' vicino del modulo?
static int condivisaNascosta(parserState* s,const char* nome){
	if (s->nScopi<2) return 0;
	if (scopeCerca(&s->scopi[s->nScopi-1],nome)>=0 || parametroDiTipoFunz(s,nome) || parametroDiTipo(s,nome)) return 1;
	return s->nScopi>2 && scopeCerca(&s->scopi[s->nScopi-2],nome)>=0;      // un membro della classe
}
#define COND_FUORI "'%s' is shared: use it inside 'own %s'\n"
#define COND_WHEN "'%s' cannot be used in this condition: only the variables listed by own, local names and constants\n"
static void condivisaControlla(parserState* s,const char* nome,int riga,int colonna,int byte){
	if (s->nScopi==0 || s->scopi[0].funzione!=SCOPE_MODULO) return;
	if (condivisaNascosta(s,nome)) return;
	if (s->inOwn && elencoHa(s->ownNomi,s->nOwnNomi,nome)) return;
	scope* m=&s->scopi[0];
	if (scopeCerca(m,nome)<0) {condivisaRimanda(s,nome,s->inOwn==2?2:0,riga,colonna);return;}
	if (s->inOwn==2 && strchr(nome,'.')==NULL && !elencoHa(m->cost,m->nc,nome)) {errorePuro(s,riga,colonna,byte,COND_WHEN,nome);return;}
	if (!elencoHa(s->condivise,s->nCondivise,nome)) return;
	diagPos(riga,colonna,COND_FUORI,nome,nome);
	mostraSeCorrente(s,riga,byte);
	s->errors++;
}
void controllaCondiviseDifferite(parserState* s){
	for(int i=0;i<s->nCondDiff;i++){
		struct nomeCondiviso* c=&s->condDiff[i];
		if (s->nScopi>0 && s->scopi[0].funzione==SCOPE_MODULO) {
			scope* m=&s->scopi[0];
			int cond=elencoHa(s->condivise,s->nCondivise,c->nome),errore=1;
			if (c->come==1) {
				if (!cond && (scopeCerca(m,c->nome)>=0 || !replOpzione)) diagPos(c->riga,c->colonna,"'%s' is not shared\n",c->nome); else errore=0;
			}
			else if (c->come==2 && scopeCerca(m,c->nome)>=0 && !elencoHa(m->cost,m->nc,c->nome)) diagPos(c->riga,c->colonna,COND_WHEN,c->nome);
			else if (cond) diagPos(c->riga,c->colonna,COND_FUORI,c->nome,c->nome);
			else errore=0;
			s->errors+=errore;
		}
		free(c->nome);
	}
	free(s->condDiff);
	s->condDiff=NULL;s->nCondDiff=s->capCondDiff=0;
}

// own a, b
void ownInizia(parserState* s){
	if (s->inOwn) errorePuro(s,s->ownRiga,s->ownColonna,s->ownByte,"'own' cannot be inside another own%s\n","");
	else if (scopePuro(s)) errorePuro(s,s->ownRiga,s->ownColonna,s->ownByte,"'own' cannot be used in a pure func%s\n","");
	for(int i=0;i<s->nOwnNomi;i++) free(s->ownNomi[i]);
	s->nOwnNomi=0;
	s->inOwn=0;
}
void ownNome(parserState* s,const char* nome){
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	if (elencoHa(s->ownNomi,s->nOwnNomi,nome)) {errorePuro(s,riga,colonna,byte,"'%s' is repeated\n",nome);return;}
	const char* r=nomeRisolto(s,nome);
	if (condivisaNascosta(s,r) || strcmp(r,nome)!=0 || (s->nScopi>0 && scopeCerca(&s->scopi[0],nome)>=0 && !elencoHa(s->condivise,s->nCondivise,nome)))
		errorePuro(s,riga,colonna,byte,"'%s' is not shared\n",nome);
	else if (s->nScopi>0 && scopeCerca(&s->scopi[0],nome)<0) condivisaRimanda(s,nome,1,riga,colonna);
	if (scopeInMetodo(s)) {                          // la classe non puo' avere un membro con questo nome
		scope* cl=&s->scopi[s->nScopi-2];
		elencoAggiungi(&cl->usati,&cl->nu,&cl->capu,nome);
	}
	elencoAggiungi(&s->ownNomi,&s->nOwnNomi,&s->capOwnNomi,nome);
}
void ownApri(parserState* s,int quando){
	size_t len=32;
	for(int i=0;i<s->nOwnNomi;i++) len+=strlen(s->ownNomi[i])+1;
	char* op=malloc(len);
	s->ownFine=s->labelCnt++;
	if (s->nScopi>0) s->scopi[s->nScopi-1].conOwn=1;
	sprintf(op,"%d %d",s->ownFine,quando);
	for(int i=0;i<s->nOwnNomi;i++) {strcat(op," ");strcat(op,s->ownNomi[i]);}
	emit_s(P_OWN,op);
	free(op);
	s->inOwn=quando?2:1;
	if (quando) s->inContratto++;                    // le chiamate della condizione vogliono func pure
}
void ownCorpo(parserState* s){
	if (s->inOwn==2 && s->inContratto>0) s->inContratto--;
	s->inOwn=1;
	bloccoApri(s);
}
void ownChiudi(parserState* s){
	bloccoChiudi(s);
	emit(P_ENDOWN);
	emit_i(P_LABEL,s->ownFine);
	s->inOwn=0;
}
// start f(x): la chiamata appena compilata diventa START, con lo stesso operando
void startEmetti(parserState* s){
	char op[64];
	int cod=0,pos=emit_precedente(emit_pos());
	if (pos>=0) emit_leggi(pos,&cod,op,sizeof op);
	if (contestoPuro(s)) errorePuro(s,s->startRiga,s->startColonna,s->startByte,"'start' cannot be used in a pure func or in a contract%s\n","");
	else if (cod!=P_CALL) errorePuro(s,s->startRiga,s->startColonna,s->startByte,"'start' needs a call: start f(...)%s\n","");
	else emit_cambiaPcode(pos,P_START);
}

static void emitDueParti(int pcode,const char* a,int b){
	char* op=malloc(strlen(a)+16);
	sprintf(op,"%s %d",a,b);
	emit_s(pcode,op);
	free(op);
}

void tryApri(parserState* s){
	if (s->nTry==s->capTry){
		s->capTry=s->capTry?s->capTry*2:8;
		s->tries=realloc(s->tries,s->capTry*sizeof(*s->tries));
	}
	struct bloccoTry* t=&s->tries[s->nTry++];
	t->lc=s->labelCnt++;
	t->lf=s->labelCnt++;
	t->ln=-1;
	t->nCatch=0;
	t->finally=0;
	t->riga=s->tryRiga;t->colonna=s->tryColonna;t->byte=s->tryByte;
	char lc[16];
	sprintf(lc,"%d",t->lc);
	emitDueParti(P_TRY,lc,t->lf);
}

// fine del corpo del try: uscita normale verso il finally, poi l'arrivo delle eccezioni
void tryFineCorpo(parserState* s){
	if (s->nTry==0) return;
	struct bloccoTry* t=&s->tries[s->nTry-1];
	emit_i(P_ENDTRY,t->lf);
	emit_i(P_LABEL,t->lc);
}

// catch (T e): il tipo e' gia' emesso; e e' dichiarata dal catch (nello scope, e a runtime da CATCH)
void catchApri(parserState* s,const char* nome){
	if (s->nTry==0) return;
	struct bloccoTry* t=&s->tries[s->nTry-1];
	t->ln=s->labelCnt++;
	t->nCatch++;
	// la variabile e' del blocco del catch, aperto qui (lo chiude catch_catch): nome nascosto e.<n>
	bloccoApri(s);
	int riga,colonna,byte;
	ultimoId(s,&riga,&colonna,&byte);
	char* blocco=variabileDiBlocco(s,nome,riga,colonna,byte);
	if (blocco) {
		emitDueParti(P_CATCH,blocco,t->ln);
		free(blocco);
		s->inCatch++;
		return;
	}
	emitDueParti(P_CATCH,nome,t->ln);
	// senza scope di blocco (non succede: try e' un'istruzione di un corpo o del modulo) la regola
	// vecchia: e e il nome nascosto catch.e, che a runtime dice che lo slot e' di un catch
	if (scopePosizione(s,nome)<0) {
		char* nascosto=malloc(strlen(nome)+7);
		sprintf(nascosto,"catch.%s",nome);
		scopeDichiara(s,nome);
		scopeDichiara(s,nascosto);
		free(nascosto);
	}
	s->inCatch++;
}

void catchChiudi(parserState* s){
	if (s->nTry==0) return;
	struct bloccoTry* t=&s->tries[s->nTry-1];
	emit_i(P_ENDCATCH,t->lf);
	emit_i(P_LABEL,t->ln);
	s->inCatch--;
}

// inizio del finally (c=1) o finally assente (c=0): qui arrivano tutte le uscite del blocco
void finallyApri(parserState* s,int c){
	if (s->nTry==0) return;
	struct bloccoTry* t=&s->tries[s->nTry-1];
	t->finally=c;
	emit_i(P_LABEL,t->lf);
	emit(P_FINALLY);
}

void tryChiudi(parserState* s){
	if (s->nTry==0) return;
	struct bloccoTry* t=&s->tries[--s->nTry];
	emit(P_ENDFINALLY);
	if (t->nCatch==0 && !t->finally){
		diagPos(t->riga,t->colonna,"'try' needs a catch or a finally\n");
		mostraSeCorrente(s,t->riga,t->byte);
		s->errors++;
	}
}

// raise senza valore: rilancia l'eccezione del catch che si sta eseguendo, quindi solo dentro un catch
void raiseNudo(parserState* s){
	if (s->inCatch==0){
		diagPos(s->raiseRiga,s->raiseColonna,"'raise' without a value outside a catch\n");
		mostraSeCorrente(s,s->raiseRiga,s->raiseByte);
		s->errors++;
	}
	emit_i(P_RAISE,0);
}

// l'azione %syntax_error della grammatica (definita dopo cpl2.c, vedi D3)
void erroreSintassi(parserState* st,int major,const char* testo);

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
			diagPos(s->dataRiga,s->dataColonna,"invalid date and time: %s\n",value);
			mostraSeCorrente(s,s->dataRiga,s->dataByte);
			s->errors++;
			emit_s(P_DATETIME_CONST,forma?canon:value);
			return;
		}
		emit_s(P_DATETIME_CONST,canon);
		return;
	}
	if (chiuso && dataParte(body,bn,data)){
		if (!dateValida(data)){
			diagPos(s->dataRiga,s->dataColonna,"invalid date: %s\n",value);
			mostraSeCorrente(s,s->dataRiga,s->dataByte);
			s->errors++;
		}
		emit_s(P_DATE_CONST,data);
		return;
	}
	if (chiuso && oraParte(body,bn,ora)){
		if (!oraValida(ora)){
			diagPos(s->dataRiga,s->dataColonna,"invalid time: %s\n",value);
			mostraSeCorrente(s,s->dataRiga,s->dataByte);
			s->errors++;
		}
		emit_s(P_TIME_CONST,ora);
		return;
	}
	// forma non riconosciuta: con un ':' e' un'ora scritta male, altrimenti una data
	int ora_=strchr(value,':')!=NULL;
	diagPos(s->dataRiga,s->dataColonna,ora_?"invalid time: %s\n":"invalid date: %s\n",value);
	mostraSeCorrente(s,s->dataRiga,s->dataByte);
	s->errors++;
	emit_s(ora_?P_TIME_CONST:P_DATE_CONST,value);
}

// testo di un token negli elenchi degli attesi (vedi D4). Un token nuovo va aggiunto qui,
// altrimenti esce come "token <n>"
static const char* testiToken[]={
	[TOK_EOL]="end of line", [TOK_IMPORT]="'import'", [TOK_FROM]="'from'", [TOK_COMMA]="','",
	[TOK_ID]="a name", [TOK_DOT]="'.'", [TOK_END]="'end'", [TOK_ABSTRACT]="'abstract'", [TOK_MODULE]="'module'", [TOK_NATIVE]="'native'",
	[TOK_FUNC]="'func'", [TOK_PROC]="'proc'", [TOK_EVENT]="'event'", [TOK_LPAR]="'('",
	[TOK_RPAR]="')'", [TOK_LOCAL]="'local'", [TOK_PURE]="'pure'", [TOK_READS]="'reads'", [TOK_MODIFIES]="'modifies'", [TOK_LAW]="'law'", [TOK_TEST]="'test'", [TOK_OBSERVER]="'observer'", [TOK_CONST]="'const'",
	[TOK_AT]="'@'", [TOK_ASSIGN]="':='", [TOK_MULT]="'*'", [TOK_LT]="'<'", [TOK_GT]="'>'",
	[TOK_CLASS]="'class'", [TOK_WITH]="'with'", [TOK_LSQ]="'['", [TOK_RSQ]="']'",
	[TOK_ENUM]="'enum'", [TOK_TYPE]="'type'", [TOK_VAR]="'var'", [TOK_DEFAULT]="'default'", [TOK_NOT]="'not'",
	[TOK_VBAR]="'|'", [TOK_INT]="'int'", [TOK_STR]="'str'", [TOK_BOOL]="'bool'",
	[TOK_FLOAT]="'float'", [TOK_DATE]="'date'", [TOK_TIME]="'clocktime'",
	[TOK_DATETIME]="'datetime'", [TOK_ANY]="'any'", [TOK_QUESTIONMARK]="'?'",
	[TOK_ARRAY]="'array'", [TOK_DICT]="'dict'", [TOK_TUPLE]="'tuple'", [TOK_COLON]="':'",
	[TOK_ELSE]="'else'", [TOK_ELSEIF]="'elseif'", [TOK_IF]="'if'", [TOK_FOR]="'for'",
	[TOK_TO]="'to'", [TOK_STEP]="'step'", [TOK_DOWNTO]="'downto'", [TOK_SWITCH]="'switch'", [TOK_BEGIN]="'begin'", [TOK_ALL]="'all'", [TOK_EXISTS]="'exists'",
	[TOK_CASE]="'case'", [TOK_INT_CONST]="a number", [TOK_MINUS]="'-'", [TOK_PLUS]="'+'",
	[TOK_STR_CONST]="a string", [TOK_TRUE]="'true'", [TOK_FALSE]="'false'", [TOK_NIL]="'nil'",
	[TOK_EACH]="'each'", [TOK_IN]="'in'", [TOK_WHILE]="'while'", [TOK_UNTIL]="'until'",
	[TOK_REPEAT]="'repeat'", [TOK_TRY]="'try'", [TOK_CATCH]="'catch'", [TOK_FINALLY]="'finally'",
	[TOK_RAISE]="'raise'", [TOK_PRE]="'pre'", [TOK_POST]="'post'", [TOK_ASSERT]="'assert'",
	[TOK_INVARIANT]="'invariant'",
	[TOK_ASSUME]="'assume'", [TOK_STATE]="'state'", [TOK_REDEF]="'redef'", [TOK_LISKOV]="'liskov'", [TOK_RESULT]="'result'", [TOK_IMPLIES]="'implies'",
	[TOK_OR]="'or'", [TOK_AND]="'and'", [TOK_LE]="'<='", [TOK_EQ]="'='", [TOK_GE]="'>='", [TOK_FRECCIA]="'>>'", [TOK_PUNTINI]="'...'", [TOK_DOMANDA]="'=?'", [TOK_STAMPACONT]="'?\?'", [TOK_IMPRONTA]="a fingerprint",
	[TOK_NE]="'<>'", [TOK_DIV]="'/'", [TOK_MOD]="'mod'", [TOK_IDIV]="'div'",
	[TOK_FLOAT_CONST]="a number", [TOK_DATE_CONST]="a date literal", [TOK_IS]="'is'",
	[TOK_IIF]="'iif'", [TOK_OLD]="'old'", [TOK_INHERITED]="'inherited'",
	[TOK_THISMODULE]="'thismodule'", [TOK_THIS]="'this'", [TOK_LBR]="'{'", [TOK_RBR]="'}'",
	[TOK_THREAD]="'thread'", [TOK_START]="'start'", [TOK_OWN]="'own'", [TOK_WHEN]="'when'",
	[TOK_GENERATOR]="'generator'", [TOK_YIELD]="'yield'", [TOK_BUILTIN]="'builtin'", [TOK_DICTNOMI]="'Dict'",
};

// il testo del codice t; "token <n>" per un codice senza testo in tabella (buf di almeno 16 byte)
const char* testoToken(int t,char* buf){
	if (t==0) return "end of file";
	if (t>0 && t<(int)(sizeof(testiToken)/sizeof(testiToken[0])) && testiToken[t]!=NULL) return testiToken[t];
	sprintf(buf,"token %d",t);
	return buf;
}

// il token trovato a parole: simboli fra apici, parole riservate, nomi e costanti con il testo
static void descriviTrovato(int major,const char* testo,char* out,size_t n){
	char buf[16];
	if (major==0) snprintf(out,n,"end of file");
	else if (major==TOK_EOL) snprintf(out,n,testo!=NULL && testo[0]==';'?"';'":"end of line");
	else if (major==TOK_ID) snprintf(out,n,"name '%s'",testo);
	else if (major==TOK_INT_CONST || major==TOK_FLOAT_CONST) snprintf(out,n,"number %s",testo);
	else if (major==TOK_STR_CONST) snprintf(out,n,"string \"%s\"",testo);
	else if (major==TOK_DATE_CONST) snprintf(out,n,"date literal %s",testo);
	else if (testo!=NULL && ((testo[0]>='a' && testo[0]<='z') || (testo[0]>='A' && testo[0]<='Z')))
		snprintf(out,n,"reserved word '%s'",testo);
	else if (testo!=NULL && testo[0]) snprintf(out,n,"'%s'",testo);
	else snprintf(out,n,"%s",testoToken(major,buf));
}

// --- moduli descrittivi (change moduli-descrittivi)
//
// Un sorgente che comincia con "builtin module <nome>" descrive un modulo scritto in C++ dentro
// l'interprete: solo firme con native al posto del corpo, costanti con native, alias type e classi di
// sole firme. Si controlla e basta: nessun .pcd. Che cosa puo' contenere si decide sui token, prima
// della grammatica, come la testa dei contratti: cosi' i sorgenti normali non cambiano.

// i moduli interni: gli stessi del registro dell'interprete (moduliNativi) piu' builtin. Un modulo
// nativo nuovo va aggiunto qui e descritto in nativi/ (lo controlla nativi_test.sh)
static const char* moduliInterni[]={"builtin","file","ipc","math","os","param","socket","term","time","zip"};
static int moduloInterno(const char* nome){
	for(size_t i=0;i<sizeof(moduliInterni)/sizeof(moduliInterni[0]);i++) if (strcmp(moduliInterni[i],nome)==0) return 1;
	return 0;
}

static void erroreDescrittivo(parserState* s){
	errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,"%s can only contain declarations\n","a builtin module");
	s->istrSaltata=1;
}

// chiamata per ogni token, prima di testaCorpo e tracciaBlocchi (la pila dei blocchi e' quella prima
// del token)
static void descrittivoToken(parserState* s,scannerStatus* sc,int codice,int riga,int colonna,int byte){
	if (codice==0) return;
	if (codice==TOK_EOL){
		// una firma o una costante finita senza native (se un errore di sintassi non l'ha gia' segnalata)
		if (s->descrittivo && !s->istrSaltata && !s->nativeIstr && s->errors==s->istrErrori &&
		    (s->primoIstr==TOK_FUNC || s->primoIstr==TOK_PROC || s->primoIstr==TOK_CONST || s->primoIstr==TOK_EVENT)) erroreDescrittivo(s);
		s->nativeIstr=0;
		s->istrSaltata=0;
		return;
	}
	if (s->inizioTok){
		s->istrRiga=riga;s->istrColonna=colonna;s->istrByte=byte;
		s->istrErrori=s->errors;
		s->testataOk=s->nPieni==0;
	}
	if (s->nPieni<2){
		s->nPieni++;
		if (s->nPieni==2 && codice==TOK_MODULE && s->testataOk && s->prec1==TOK_BUILTIN && !replOpzione) s->descrittivo=1;
	}
	if (codice==TOK_NATIVE) {s->nativeIstr=1;s->nativeRiga=riga;s->nativeColonna=colonna;s->nativeByte=byte;}
	if (s->prec1==TOK_CLASS) {s->classeRiga=riga;s->classeColonna=colonna;s->classeByte=byte;}
	if (s->prec1==TOK_MODULE) {s->moduloRiga=riga;s->moduloColonna=colonna;s->moduloByte=byte;}
	if (!s->descrittivo || !s->inizioTok || codice==TOK_END) return;
	// la cima dei blocchi: niente = livello del modulo; class = solo firme; altro = il corpo di una
	// dichiarazione gia' segnalata
	const char* cima=sc->nBlocchi>0 && sc->nBlocchi<=MAX_APERTE?sc->blocchi[sc->nBlocchi-1].testo:NULL;
	int ok;
	if (sc->nBlocchi==0) ok=codice==TOK_FUNC || codice==TOK_PROC || codice==TOK_CONST || codice==TOK_TYPE || codice==TOK_CLASS || codice==TOK_BUILTIN;
	else if (cima!=NULL && strcmp(cima,"class")==0) ok=codice==TOK_FUNC || codice==TOK_PROC || codice==TOK_EVENT;
	else {s->istrSaltata=1;return;}
	if (!ok) erroreDescrittivo(s);
}

// builtin module <nome>
void moduloDescrittivo(parserState* s,const char* nome){
	if (!s->testataOk || !s->descrittivo)
		errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,
		           replOpzione?"'%s' is not allowed in the interactive session\n":"'%s' must be the first statement\n","builtin module");
	else if (!moduloInterno(nome))
		errorePuro(s,s->moduloRiga,s->moduloColonna,s->moduloByte,"'%s' is not a builtin module\n",nome);
}

// --- native (change librerie-native): il corpo di una func/proc del modulo e' nella libreria C++ accanto
// al .pcd. Il corpo cpl2 diventa: [PURE] NATIVE_ARGS n, old, pre, NATIVE "<L|-> f firma", [corpo di
// riserva, LABEL L], post. La firma e' scritta nell'operando: l'interprete la confronta con quella della
// libreria prima di eseguire il modulo

// le func/proc native del sorgente, per --native
typedef struct nativa {
	char* nome;
	int riga;
	char* ris;          // "int!", "array[int]!" (solo native auto), "" per una proc
	int n;
	char** parm;        // i nomi
	char** tipi;
	char* firma;
	int automatica;     // native auto (change traduzione-cpp)
	char* partipo;      // change oggetti-cpp: " T U ", i parametri di una func generica; NULL se non lo e'
	char impronta[12];  // " #3f2a91c0", calcolata a fine sorgente (improntePcode)
} nativa;
static nativa* theNative=NULL;
static int nNative=0,capNative=0;
// native link (change librerie-da-collegare): i nomi per -l, nell'ordine del testo e senza ripetizioni
static char** theLibrerie=NULL;
static int nLibrerie=0;

static void nativeSvuota(void){
	for(int i=0;i<nNative;i++){
		for(int j=0;j<theNative[i].n;j++) {free(theNative[i].parm[j]);free(theNative[i].tipi[j]);}
		free(theNative[i].ris);free(theNative[i].parm);free(theNative[i].tipi);free(theNative[i].nome);free(theNative[i].firma);free(theNative[i].partipo);
	}
	nNative=0;
	for(int i=0;i<nLibrerie;i++) free(theLibrerie[i]);
	nLibrerie=0;
}

// native link "sqlite3": in un modulo descrittivo l'ha gia' rifiutata descrittivoToken
void nativoLink(parserState* s,const char* parola){
	if (s->descrittivo) return;
	if (strcmp(parola,"link")!=0)
		errorePuro(s,s->idRiga,s->idColonna,s->idByte,"only 'native link' can start a statement, not 'native %s'\n",parola);
	else if (replOpzione) errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,"'%s' is not allowed in the interactive session\n","native link");
}
// il nome finisce in un comando della shell (costruisci.c): solo caratteri che li' non vogliono dire niente
void nativoLibreria(parserState* s,const char* nome){
	int ok=nome[0]!='\0' && nome[0]!='-';
	for(const char* p=nome;*p;p++)
		if (!((*p>='a' && *p<='z') || (*p>='A' && *p<='Z') || (*p>='0' && *p<='9') || strchr("_+-.",*p)!=NULL)) ok=0;
	if (!ok) {errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,"invalid library name: \"%s\"\n",nome);return;}
	for(int i=0;i<nLibrerie;i++) if (strcmp(theLibrerie[i],nome)==0) return;
	theLibrerie=realloc(theLibrerie,(nLibrerie+1)*sizeof(char*));
	theLibrerie[nLibrerie]=malloc(strlen(nome)+1);
	strcpy(theLibrerie[nLibrerie++],nome);
}

// native in fondo a una firma: dove e' ammesso (i tipi li guarda nativoFirma)
static int nativoAutomatica=0;                 // si legge un native auto: metodi, generici e ogni tipo (change oggetti-cpp)
// change modulo-time: event e(...) native
void eventoNativo(parserState* s){
	if (!s->descrittivo) errorePuro(s,s->nativeRiga,s->nativeColonna,s->nativeByte,"a 'native' %s is allowed only in a builtin module\n","event");
}
void nativoControlla(parserState* s){
	if (s->descrittivo || s->inConst) return;   // const ... native: costanteNativa
	if (scopeGeneratore(s)) {errorePuro(s,s->nativeRiga,s->nativeColonna,s->nativeByte,"a generator cannot be '%s'\n","native");return;}
	scope* f=s->nScopi>0?&s->scopi[s->nScopi-1]:NULL;
	if (replOpzione)
		errorePuro(s,s->nativeRiga,s->nativeColonna,s->nativeByte,"'%s' is not allowed in the interactive session\n","native");
	else if (!nativoAutomatica && (s->nScopi!=2 || f->funzione!=SCOPE_FUNZIONE || f->npt>0))
		errorePuro(s,s->nativeRiga,s->nativeColonna,s->nativeByte,"'%s' is allowed only for a func or proc of the module\n","native");
}

// il tipo emesso subito prima di pos: una base, con o senza !, e per native auto (change contenitori-cpp) un
// array o un dict. NULL se e' un altro tipo; *inizio e' dove comincia
static char* nativoTipoDa(int pos,int* inizio){
	char op[8];
	int c=0,non=0;
	do {pos=emit_precedente(pos);if (pos<0) return NULL;emit_leggi(pos,&c,op,sizeof(op));} while (c==P_LINE);
	if (c==P_NOT_TYPE) {
		non=1;
		do {pos=emit_precedente(pos);if (pos<0) return NULL;emit_leggi(pos,&c,op,sizeof(op));} while (c==P_LINE);
	}
	*inizio=pos;
	const char* t=c==P_INT_TYPE?"int":c==P_FLOAT_TYPE?"float":c==P_BOOL_TYPE?"bool":c==P_STR_TYPE?"str":NULL;
	char* r;
	if (t!=NULL) {r=malloc(strlen(t)+2);sprintf(r,"%s%s",t,non?"!":"");return r;}
	if (!nativoAutomatica || (c!=P_ARRAY_TYPE && c!=P_DICT_TYPE)) return NULL;
	char* el=nativoTipoDa(pos,inizio);
	if (el==NULL) return NULL;
	r=malloc(strlen(el)+10);
	sprintf(r,"%s[%s]%s",c==P_ARRAY_TYPE?"array":"dict",el,non?"!":"");
	free(el);
	return r;
}
static char* nativoTipo(int pos){int i;return nativoTipoDa(pos,&i);}

// la testata di una func/proc native: legge la firma dal p-code gia' emesso, la controlla, la registra
// per --native e mette NATIVE_ARGS in testa al corpo. Ritorna "f firma" (da liberare), NULL con un errore
static char* nativoFirma(parserState* s,int genere){
	int m=nativoAutomatica && s->nScopi==3 && s->scopi[1].funzione==SCOPE_CLASSE && s->scopi[1].nome!=NULL;   // un metodo: "C.m"
	if (s->descrittivo || replOpzione || s->nScopi!=2+m || s->nCornici==0) return NULL;
	scope* fs=&s->scopi[1+m];
	if (fs->funzione!=SCOPE_FUNZIONE || fs->nome==NULL || (fs->npt>0 && !nativoAutomatica)) return NULL;
	char* f=malloc(strlen(fs->nome)+(m?strlen(s->scopi[1].nome):0)+2);
	sprintf(f,"%s%s%s",m?s->scopi[1].nome:"",m?".":"",fs->nome);
	nativa x;
	memset(&x,0,sizeof(x));
	int errori=s->errors,c,pos=s->firmaPos,dentro=0;
	static char op[2000];
	if (genere==TOK_FUNC && (x.ris=nativoTipo(emit_precedente(pos)))==NULL) {
		if (nativoAutomatica) x.ris=strdup("any");
		else {
			diagPos(s->firmaRiga,s->firmaColonna,"native '%s': the result must be int, float, bool or str\n",f);
			s->errors++;
		}
	}
	if (x.ris==NULL) x.ris=strdup("");
	while (pos>=0){
		int dopo=emit_leggi(pos,&c,op,sizeof(op));
		if (dopo<0 || (c==P_ENDPARM && !dentro)) break;
		if (c==P_ENDPARM_DEFAULT) dentro=0;
		else if (!dentro && (c==P_PARM || c==P_PARM_DEFAULT || c==P_PARM_REF || c==P_PARM_REF_DEFAULT || c==P_PARM_VA || c==P_PARM_VD)){
			x.parm=realloc(x.parm,(x.n+1)*sizeof(char*));
			x.tipi=realloc(x.tipi,(x.n+1)*sizeof(char*));
			x.tipi[x.n]=c==P_PARM || c==P_PARM_DEFAULT?nativoTipo(pos):NULL;
			if (x.tipi[x.n]==NULL && nativoAutomatica) x.tipi[x.n]=strdup("any");
			if (x.tipi[x.n]==NULL) {
				x.tipi[x.n]=strdup("?");
				diagPos(s->firmaRiga,s->firmaColonna,"native '%s': parameter '%s' must be int, float, bool or str\n",f,op);
				s->errors++;
			}
			x.parm[x.n++]=strdup(op);
			dentro=c==P_PARM_DEFAULT || c==P_PARM_REF_DEFAULT;
		}
		pos=dopo;
	}
	size_t lun=32+strlen(x.ris);
	for(int j=0;j<x.n;j++) lun+=strlen(x.tipi[j])+2;
	x.firma=malloc(lun);
	strcpy(x.firma,genere==TOK_FUNC?"func ":"proc ");
	if (genere==TOK_FUNC) {strcat(x.firma,x.ris);strcat(x.firma," ");}
	strcat(x.firma,"(");
	for(int j=0;j<x.n;j++) {if (j) strcat(x.firma,", ");strcat(x.firma,x.tipi[j]);}
	strcat(x.firma,")");
	x.nome=f;
	x.riga=s->firmaRiga;
	if (fs->npt>0) {
		size_t l=2;
		for(int j=0;j<fs->npt;j++) l+=strlen(fs->partipo[j])+1;
		x.partipo=malloc(l);
		strcpy(x.partipo," ");
		for(int j=0;j<fs->npt;j++) {strcat(x.partipo,fs->partipo[j]);strcat(x.partipo," ");}
	}
	if (nNative==capNative) {capNative=capNative?capNative*2:16;theNative=realloc(theNative,capNative*sizeof(nativa));}
	theNative[nNative++]=x;
	// NATIVE_ARGS all'inizio della cornice, prima degli old e dei pre
	struct cornice* k=&s->cornici[s->nCornici-1];
	sprintf(op,"%d",x.n);
	int len=emit_inserisci(k->inizio,P_NATIVE_ARGS,op);
	for(int i=k->baseInt;i+2<s->nInt;i+=3) {s->intervalli[i+1]+=len;s->intervalli[i+2]+=len;}
	k->inizio+=len;k->finePre+=len;
	if (s->errors>errori) return NULL;
	char* t=malloc(strlen(f)+strlen(x.firma)+14);
	sprintf(t,"%s %s",f,x.firma);
	return t;
}

// func f() native: il corpo e' solo NATIVE (contrattiChiudi porta poi i post in fondo)
void nativoChiudi(parserState* s,int genere){
	char* t=nativoFirma(s,genere);
	if (t==NULL) return;
	char* op=malloc(strlen(t)+3);
	sprintf(op,"- %s",t);
	emit_s(P_NATIVE,op);
	free(op);free(t);
}

// func f() native ...: il corpo di riserva arriva con "... func f"
void nativoSospendi(parserState* s,int genere){
	if (s->descrittivo) erroreDescrittivo(s);
	free(nativoTesto);
	nativoTesto=nativoFirma(s,genere);
}

// native auto (change traduzione-cpp): come native ..., ma il C++ lo scrive il compilatore. Si riduce alla
// parola auto, prima del corpo o dei "..."
static void nativoAutoFirma(parserState* s);
void nativoAuto(parserState* s,const char* parola){
	int e=s->errors;
	nativoAutomatica=1;
	nativoControlla(s);
	nativoAutomatica=0;
	if (strcmp(parola,"auto")!=0)
		errorePuro(s,s->idRiga,s->idColonna,s->idByte,"after 'native' only 'auto' or '...' is allowed, not '%s'\n",parola);
	else if (s->descrittivo) erroreDescrittivo(s);
	free(nativoTesto);nativoTesto=NULL;
	if (s->errors==e) nativoAutoFirma(s);
	else {s->autoInizio=s->firmaPos;s->autoRiga=s->firmaRiga;s->autoColonna=s->firmaColonna;}
}
// module native auto, class C native auto (change oggetti-cpp)
static int autoParola(parserState* s,const char* parola){
	if (strcmp(parola,"auto")==0) return 1;
	errorePuro(s,s->idRiga,s->idColonna,s->idByte,"after 'native' only 'auto' is allowed here, not '%s'\n",parola);
	return 0;
}
void moduloAuto(parserState* s,const char* parola){
	if (!autoParola(s,parola)) return;
	if (replOpzione) errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,"'%s' is not allowed in the interactive session\n","module native auto");
	else if (!s->testataOk) errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,"'%s' must be the first statement\n","module native auto");
	else s->moduloAuto=1;
}
// module local (change moduli-locali): MODULE_LOCAL in testa al p-code; chi importa lo controlla l'interprete
int moduloLocale(parserState* s){
	if (replOpzione) errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,"'%s' is not allowed in the interactive session\n","module local");
	else if (!s->testataOk) errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,"'%s' must be the first statement\n","module local");
	else {emit(P_MODULE_LOCAL);return 1;}
	return 0;
}
void classeAuto(parserState* s,const char* parola){
	if (!autoParola(s,parola)) return;
	if (replOpzione) errorePuro(s,s->nativeRiga,s->nativeColonna,s->nativeByte,"'%s' is not allowed in the interactive session\n","native");
	else if (s->descrittivo) erroreDescrittivo(s);
	else if (s->nScopi>0) s->scopi[s->nScopi-1].segnoAuto=1;
}
// class C not liskov (change redef-e-liskov)
// liskov scritto per esteso (change liskov-facoltativo): lo stesso p-code della classe senza la parola
static void liskovEmetti(int vale,const char* motivo){
	if (motivo==NULL) {emit_i(P_LISKOV,vale);return;}
	char* op=malloc(strlen(motivo)+3);
	sprintf(op,"%d %s",vale,motivo);
	emit_s(P_LISKOV,op);
	free(op);
}
void classeNormale(parserState* s,const char* parola,const char* motivo){
	if (strcmp(parola,"liskov")!=0) errorePuro(s,s->idRiga,s->idColonna,s->idByte,"only 'liskov' or 'not liskov' is allowed here, not '%s'\n",parola);
	liskovEmetti(1,motivo);
}
void classeAperta(parserState* s,const char* parola,const char* motivo){
	if (strcmp(parola,"liskov")!=0) errorePuro(s,s->idRiga,s->idColonna,s->idByte,"after 'not' only 'liskov' is allowed, not '%s'\n",parola);
	liskovEmetti(0,motivo);
	if (s->nScopi>0 && s->scopi[s->nScopi-1].funzione==SCOPE_CLASSE) s->scopi[s->nScopi-1].aperta=1;
}
// redef T x, y (change redef-e-liskov): l'attributo resta quello della base, quindi il nome non entra nello scope
void redefApri(parserState* s){
	scope* c=&s->scopi[s->nScopi-1];
	if (c->nw>0) errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,"'%s' cannot be inside a with\n","redef");
	else if (!c->haBasi) errorePuro(s,s->istrRiga,s->istrColonna,s->istrByte,"'%s' in a class without base classes\n","redef");
	c->redefDa=c->nrd;
}
void redefNome(parserState* s,const char* nome){
	scope* c=&s->scopi[s->nScopi-1];
	if (elencoHa(c->redef,c->nrd,nome)) errorePuro(s,s->idRiga,s->idColonna,s->idByte,"name '%s' is already narrowed in this class\n",nome);
	else elencoAggiungi(&c->redef,&c->nrd,&c->caprd,nome);
}
void redefChiudi(parserState* s){
	scope* c=&s->scopi[s->nScopi-1];
	size_t l=1;
	for(int i=c->redefDa;i<c->nrd;i++) l+=strlen(c->redef[i])+1;
	char* op=malloc(l);
	op[0]='\0';
	for(int i=c->redefDa;i<c->nrd;i++) {if (i>c->redefDa) strcat(op," ");strcat(op,c->redef[i]);}
	emit_s(P_REDEF,op);
	free(op);
	membroClasse(s);
}
// la fine della firma di una func, proc o metodo senza native: in un modulo o in una classe segnati e' native auto
void corpoAuto(parserState* s){
	free(nativoTesto);nativoTesto=NULL;
	if (s->descrittivo || replOpzione || s->nScopi<2 || scopeGeneratore(s)) return;   // un generatore resta interpretato
	scope* c=&s->scopi[s->nScopi-2];
	if (s->moduloAuto || (c->funzione==SCOPE_CLASSE && c->segnoAuto)) nativoAutoFirma(s);
}
static void nativoAutoFirma(parserState* s){
	nativoAutomatica=1;
	nativoTesto=nativoFirma(s,s->funzProc);
	nativoAutomatica=0;
	if (nativoTesto) {
		theNative[nNative-1].automatica=1;
		strcat(nativoTesto," #00000000");      // il posto dell'impronta (improntePcode in traduci.c)
	}
	s->autoInizio=s->firmaPos;
	s->autoRiga=s->firmaRiga;s->autoColonna=s->firmaColonna;
}

// un corpo native auto con un own (change thread-a-turno): own prende e rende le variabili attorno al suo corpo, che gira
// nell'interprete. La func resta quella scritta in cpl2, senza NATIVE e senza C++
static int nativoToglie(parserState* s,char** nativo,int riga,int colonna){
	if (*nativo==NULL || strstr(*nativo," #")==NULL || s->nScopi==0 || !s->scopi[s->nScopi-1].conOwn) return 0;
	size_t l=strcspn(*nativo," ");
	for(int i=nNative-1;i>=0;i--) {
		nativa* x=&theNative[i];
		if (!x->automatica || strlen(x->nome)!=l || strncmp(x->nome,*nativo,l)!=0) continue;
		if (nativeOpzione) diagPos(riga,colonna,"note: native '%s' uses 'own': it runs in the interpreter\n",x->nome);
		for(int j=0;j<x->n;j++) {free(x->parm[j]);free(x->tipi[j]);}
		free(x->ris);free(x->parm);free(x->tipi);free(x->nome);free(x->firma);free(x->partipo);
		memmove(x,x+1,(nNative-1-i)*sizeof(nativa));
		nNative--;
		break;
	}
	free(*nativo);*nativo=NULL;
	return 1;
}

// end di un corpo scritto sotto la firma: come corpoRipresoChiudi, ma il corpo e' gia' al suo posto
static void nativoRiprendi(parserState* s,corpoSospeso* c);
static void nativoPost(parserState* s,corpoSospeso* c,int l);
void nativoAutoChiudi(parserState* s){
	corpoSospeso c;
	memset(&c,0,sizeof(c));
	c.nativo=nativoTesto;nativoTesto=NULL;
	nativoToglie(s,&c.nativo,s->autoRiga,s->autoColonna);
	if (c.nativo==NULL || s->nCornici==0) {generatoreCorpo(s);contrattiChiudi(s);free(c.nativo);return;}
	c.riga=s->autoRiga;c.colonna=s->autoColonna;
	c.nome=s->nScopi>0 && s->scopi[s->nScopi-1].nome?s->scopi[s->nScopi-1].nome:"";
	nativoRiprendi(s,&c);
	contrattiChiudi(s);
	s->ripresaInizio=s->autoInizio;
	nativoPost(s,&c,nativoLabel);
	free(c.nativo);
}

// end del corpo di riserva, prima di contrattiChiudi: NATIVE subito dopo l'ultimo pre, la sua etichetta
// in fondo; i post e gli old registrati piu' avanti si spostano
static void nativoRiprendi(parserState* s,corpoSospeso* c){
	struct cornice* k=&s->cornici[s->nCornici-1];
	char* op=malloc(strlen(c->nativo)+16);
	char riga[16];
	nativoLabel=s->labelCnt++;
	int p=k->finePre;
	sprintf(riga,"%d",c->riga);
	int len=emit_inserisci(p,P_LINE,riga);    // un errore del C++ e' alla riga della dichiarazione
	sprintf(op,"%d %s",nativoLabel,c->nativo);
	len+=emit_inserisci(p+len,P_NATIVE,op);
	free(op);
	for(int i=k->baseInt;i+2<s->nInt;i+=3)
		if (s->intervalli[i+1]>=p) {s->intervalli[i+1]+=len;s->intervalli[i+2]+=len;}
	emit_i(P_LABEL,nativoLabel);
}

// dopo contrattiChiudi: i post, dopo LABEL, non possono nominare una var del corpo di riserva, che con
// la libreria non esiste
static void nativoPost(parserState* s,corpoSospeso* c,int l){
	if (strstr(c->nativo," #")!=NULL) return;      // native auto: il traduttore tiene quella var nel frame (change oggetti-cpp)
	static char op[2000],nome[2000];
	int cod,pos=emit_pos();
	while ((pos=emit_precedente(pos))>=s->ripresaInizio){          // il primo LABEL l dal fondo
		emit_leggi(pos,&cod,op,sizeof(op));
		if (cod==P_LABEL && atoi(op)==l) break;
	}
	for(int p=pos;p>=s->ripresaInizio;){
		int dopo=emit_leggi(p,&cod,op,sizeof(op));
		if (dopo<0) break;
		p=dopo;
		if (cod!=P_LOAD_LOCAL) continue;
		op[strcspn(op," ")]='\0';
		for(int q=s->ripresaInizio;q<pos;){
			int cv;
			q=emit_leggi(q,&cv,nome,sizeof(nome));
			if (q<0) break;
			if ((cv==P_VAR || cv==P_VAR_STORE) && strncmp(nome,"old.",4)!=0 && strcmp(nome,op)==0){
				diagPos(c->riga,c->colonna,"native '%s': a post cannot use '%s', a variable of the cpl2 body\n",c->nome,op);
				s->errors++;
				return;
			}
		}
	}
}

// class str, class array...: i metodi di un tipo del linguaggio
void classeTipo(parserState* s,const char* nome){
	if (!s->descrittivo) errorePuro(s,s->classeRiga,s->classeColonna,s->classeByte,"class '%s' is allowed only in a builtin module\n",nome);
	classeApri(s,nome);
}

// const <tipo> <nome> native: una costante senza valore
void costanteNativa(parserState* s,const char* nome){
	if (!s->descrittivo) errorePuro(s,s->nativeRiga,s->nativeColonna,s->nativeByte,"a '%s' constant is allowed only in a builtin module\n","native");
	s->inConst=0;
	listaVarSvuota(s);
	emit_s(P_VAR,nome);
	scopeDichiara(s,nome);
	nomeCostante(s,nome);
}

// il sorgente comincia con "builtin module"? Si guarda prima di aprire il .pcd, che per una
// descrizione non va toccato: salta righe vuote e commenti e torna all'inizio del file
static int sorgenteDescrittivo(FILE* f){
	const char* parole[]={"builtin","module"};
	int c=getc(f),k=0;
	while (k<2 && c!=EOF){
		if (isspace(c) && !(k==1 && c=='\n')) {c=getc(f);continue;}
		if (k==0 && c==';') {c=getc(f);continue;}
		if (k==0 && c=='-'){
			if (getc(f)!='-') break;
			while ((c=getc(f))!=EOF && c!='\n');
			continue;
		}
		if (k==0 && c=='/'){
			c=getc(f);
			if (c=='/') {while ((c=getc(f))!=EOF && c!='\n');continue;}
			if (c!='*') break;
			int prec=0;
			while ((c=getc(f))!=EOF && !(prec=='*' && c=='/')) prec=c;
			if (c!=EOF) c=getc(f);
			continue;
		}
		const char* p=parole[k];
		while (*p && c==*p) {p++;c=getc(f);}
		if (*p || isalnum(c) || c=='_') break;
		k++;
	}
	rewind(f);
	return k==2;
}

#include "cpl2.c"

// D3: i token attesi si calcolano simulando il parser sulle tabelle di lemon, a partire dalla
// copia della pila presa prima del token rifiutato. Il blocco si compila solo se lemon definisce
// le macro della forma attesa; altrimenti il messaggio non elenca gli attesi.
#if defined(YY_MIN_SHIFTREDUCE) && defined(YY_MIN_REDUCE) && defined(YY_ACCEPT_ACTION) && defined(YYNRULE_WITH_ACTION)
#define ATTESI_DISPONIBILI 1
#endif

#ifdef ATTESI_DISPONIBILI
// copia gli stati della pila del parser; troppo profonda: nessuna copia, nessun atteso
static void copiaPila(yyParser* p,parserState* st){
	int n=(int)(p->yytos-p->yystack)+1;
	if (n>MAX_PILA) {st->nPila=0;return;}
	for(int i=0;i<n;i++) st->pila[i]=p->yystack[i].stateno;
	st->nPila=n;
}

// il parser, nello stato copiato, accetterebbe il terminale t? Le riduzioni tolgono gli stati
// della parte destra e vanno allo stato del simbolo sinistro, come yy_reduce, senza eseguire
// nessuna azione (niente p-code, niente scope); uno shift o l'accettazione dicono di si'.
static int atteso(const parserState* st,int t){
	int pila[MAX_PILA+1];
	int n=st->nPila;
	if (n<=0) return 0;
	memcpy(pila,st->pila,(size_t)n*sizeof(int));
	for(int passi=0;passi<10000;passi++){
		int act=yy_find_shift_action((YYCODETYPE)t,(YYACTIONTYPE)pila[n-1]);
		if (act>=YY_MIN_REDUCE){
			int r=act-YY_MIN_REDUCE;
			n+=yyRuleInfoNRhs[r];               // negativo: la lunghezza della parte destra
			if (n<1 || n>=MAX_PILA) return 0;
			pila[n]=yy_find_reduce_action((YYACTIONTYPE)pila[n-1],yyRuleInfoLhs[r]);
			n++;
			continue;
		}
		if (act<=YY_MAX_SHIFTREDUCE) return 1;
		return act==YY_ACCEPT_ACTION;
	}
	return 0;
}
#define NTERMINALI YYNTOKEN
#else
static void copiaPila(yyParser* p,parserState* st){(void)p;st->nPila=0;}
#define NTERMINALI (TOK_RBR+1)
#endif

// categorie degli attesi (vedi D4): se ci sono tutti i token del nucleo, i membri presenti
// lasciano il posto al nome della categoria
static const int nucleoEspr[]={TOK_INT_CONST,TOK_ID,TOK_LPAR,0};
static const int membriEspr[]={TOK_INT_CONST,TOK_FLOAT_CONST,TOK_STR_CONST,TOK_DATE_CONST,TOK_ID,
	TOK_LPAR,TOK_LSQ,TOK_LBR,TOK_VBAR,TOK_MINUS,TOK_PLUS,TOK_NOT,TOK_TRUE,TOK_FALSE,TOK_NIL,
	TOK_THIS,TOK_THISMODULE,TOK_BUILTIN,TOK_RESULT,TOK_IIF,TOK_IS,TOK_ARRAY,TOK_DICT,TOK_INHERITED,TOK_OLD,TOK_AT,TOK_ALL,TOK_EXISTS,TOK_START,0};
static const int nucleoTipo[]={TOK_INT,TOK_STR,TOK_ARRAY,0};
static const int membriTipo[]={TOK_INT,TOK_STR,TOK_BOOL,TOK_FLOAT,TOK_DATE,TOK_TIME,TOK_DATETIME,
	TOK_ANY,TOK_QUESTIONMARK,TOK_ARRAY,TOK_DICT,TOK_TUPLE,TOK_GENERATOR,TOK_THREAD,TOK_ID,TOK_LPAR,0};

static int categoria(char* resto,const int* nucleo,const int* membri){
	for(int i=0;nucleo[i];i++) if (!resto[nucleo[i]]) return 0;
	for(int i=0;membri[i];i++) resto[membri[i]]=0;
	return 1;
}

// scrive in out ", expected a, b or c" (al piu' sei voci, oltre ", ..."), vuoto senza attesi.
// Ordine fisso: categorie, poi i token per codice, fine riga e fine file per ultimi.
#define MAX_VOCI 6
static void elencoAttesi(const char* att,char* out,size_t n){
	char resto[NTERMINALI];
	const char* voci[NTERMINALI+3];
	char buf[NTERMINALI][16];
	int nv=0;
	memcpy(resto,att,NTERMINALI);
	if (categoria(resto,nucleoEspr,membriEspr)) voci[nv++]="an expression";
	if (categoria(resto,nucleoTipo,membriTipo)) voci[nv++]="a type";
	if (resto[TOK_ID]) {voci[nv++]="a name";resto[TOK_ID]=0;}
	for(int t=1;t<NTERMINALI;t++){
		if (!resto[t] || t==TOK_EOL) continue;
		const char* v=testoToken(t,buf[t]);
		int doppio=0;
		for(int j=0;j<nv;j++) if (strcmp(voci[j],v)==0) doppio=1;  // "a number" per int e float
		if (!doppio) voci[nv++]=v;
	}
	if (resto[TOK_EOL]) voci[nv++]="end of line";
	if (resto[0]) voci[nv++]="end of file";
	out[0]='\0';
	if (nv==0) return;
	size_t l=0;
	l+=snprintf(out+l,n-l,", expected ");
	int quante=nv>MAX_VOCI?MAX_VOCI:nv;
	for(int i=0;i<quante && l<n;i++){
		const char* sep=i==0?"":(i==quante-1 && nv<=MAX_VOCI?" or ":", ");
		l+=snprintf(out+l,n-l,"%s%s",sep,voci[i]);
	}
	if (nv>MAX_VOCI && l<n) snprintf(out+l,n-l,", ...");
}

static int parolaRiservata(int major,const char* testo){
	return major!=TOK_ID && major!=0 && testo!=NULL &&
		((testo[0]>='a' && testo[0]<='z') || (testo[0]>='A' && testo[0]<='Z'));
}

// l'azione %syntax_error: messaggio con posizione, token trovato e attesi, riga con il segno, le
// note su parentesi e blocchi aperti, un suggerimento per gli sbagli frequenti (vedi D3-D7).
// Conta un errore; note e suggerimento no (D9).
// --repl (sessione interattiva dell'interprete): un input che finisce con un blocco o una
// parentesi ancora aperti e' un pezzo incompleto, non un errore. Si segnala con il codice di
// uscita 2, senza stampare niente
static int replOpzione=0;
static int replIncompleto=0;

void erroreSintassi(parserState* st,int major,const char* testo){
	if (replOpzione && major==0 && st->errors==0 && st->sc!=NULL && (st->sc->nBlocchi>0 || st->sc->nPar>0 || st->sc->continua)) {
		replIncompleto=1;
		return;
	}
	char att[NTERMINALI];
	char trovato[300],attesi[600];
	memset(att,0,sizeof(att));
#ifdef ATTESI_DISPONIBILI
	for(int t=0;t<NTERMINALI;t++) att[t]=(char)atteso(st,t);
	att[TOK_LISKOV]=0;                                                    // non si suggerisce: fuori da una classe non c'e'
	if (att[TOK_ID] && att[TOK_LOCAL] && att[TOK_CONST]) att[TOK_ID]=0;   // dopo la lista di un var il solo nome e' delegate
#endif
	descriviTrovato(major,testo,trovato,sizeof(trovato));
	elencoAttesi(att,attesi,sizeof(attesi));
	int colonna=colonnaDi(st->rigaTesto,st->tokByte);
	diagPos(st->tokRiga,colonna,"syntax error: unexpected %s%s\n",trovato,attesi);
	mostraRiga(st->tokRiga,st->rigaTesto,st->tokByte);
	scannerStatus* sc=st->sc;
	if (sc!=NULL){
		if (sc->chiusaMale)
			diagPos(sc->aperta.riga,sc->aperta.colonna,"note: '%s' opened here is closed by '%c'\n",sc->aperta.testo,sc->chiusaDa);
		if (sc->nPar>0 && sc->nPar<=MAX_APERTE){
			apertura* a=&sc->par[sc->nPar-1];
			// la parentesi appena aperta che e' essa stessa il token rifiutato non e' una nota
			if (!(a->riga==st->tokRiga && a->colonna==colonna))
				diagPos(a->riga,a->colonna,"note: '%s' opened here is still open\n",a->testo);
		}
		if (major==0 && sc->nBlocchi>0 && sc->nBlocchi<=MAX_APERTE){
			apertura* b=&sc->blocchi[sc->nBlocchi-1];
			diagPos(b->riga,b->colonna,"note: '%s' opened here has no matching '%s'\n",b->testo,b->chiusura);
		}
	}
	if (major==TOK_EQ && att[TOK_ASSIGN])
		fprintf(stderr,"hint: use ':=' to assign\n");
	else if ((major==TOK_ALL || major==TOK_EXISTS) && att[TOK_LPAR])
		// un quantificatore come operando di un operatore: si estende a destra, va fra parentesi
		fprintf(stderr,"hint: put '%s ...' in parentheses to use it as an operand\n",testo);
	else if (parolaRiservata(major,testo) && att[TOK_ID])
		fprintf(stderr,"hint: '%s' is a reserved word and cannot be used as a name\n",testo);
	else if (major==TOK_ASSIGN && st->prec1==TOK_ID && st->prec2==TOK_VAR && att[TOK_ID])
		fprintf(stderr,"hint: a declaration needs a type, e.g. var any %s := ...\n",st->precTesto);
	st->errors++;
}

// la pila dei blocchi (vedi D6): il primo token di un'istruzione apre un blocco (if, for, while,
// switch, try, begin, func, proc, class e il with del corpo di una classe, chiusi da end; repeat, chiuso
// da until) o chiude la cima (end, until); abstract o native nella stessa istruzione la richiude.
static void tracciaBlocchi(scannerStatus* s,int codice,const char* testo,int riga,int colonna){
	if (s->leggeFase==2){
		if (codice==TOK_EOL) apri(s->blocchi,&s->nBlocchi,"law","end",s->leggeRiga,s->leggeColonna);
		s->leggeFase=0;
	} else if (s->leggeFase==1){
		if (codice==TOK_LPAR) s->leggePar++;
		else if (codice==TOK_RPAR && --s->leggePar==0) s->leggeFase=2;
		else if (codice==TOK_EOL) s->leggeFase=0;
	}
	if (s->inizioIstr && codice==TOK_LAW) {s->leggeFase=1;s->leggePar=0;s->leggeRiga=riga;s->leggeColonna=colonna;}
	if (s->inizioIstr){
		switch(codice){
			case TOK_IF: case TOK_FOR: case TOK_WHILE: case TOK_SWITCH: case TOK_TRY:
			case TOK_FUNC: case TOK_PROC: case TOK_CLASS: case TOK_WITH: case TOK_BEGIN: case TOK_OWN: {
				static const struct {int c; const char* t;} parole[]={{TOK_IF,"if"},{TOK_FOR,"for"},
					{TOK_WHILE,"while"},{TOK_SWITCH,"switch"},{TOK_TRY,"try"},{TOK_FUNC,"func"},
					{TOK_PROC,"proc"},{TOK_CLASS,"class"},{TOK_WITH,"with"},{TOK_BEGIN,"begin"},{TOK_OWN,"own"}};
				const char* t=testo;
				for(size_t i=0;i<sizeof(parole)/sizeof(parole[0]);i++) if (parole[i].c==codice) t=parole[i].t;
				apri(s->blocchi,&s->nBlocchi,t,"end",riga,colonna);
				s->bloccoIstr=1;
				break;
			}
			case TOK_REPEAT:
				apri(s->blocchi,&s->nBlocchi,"repeat","until",riga,colonna);
				s->bloccoIstr=1;
				break;
			case TOK_END: case TOK_UNTIL:
				if (s->nBlocchi>0) s->nBlocchi--;
				break;
		}
	} else if (s->puntiniIstr && (codice==TOK_FUNC || codice==TOK_PROC)){   // "... func f" riprende un corpo
		apri(s->blocchi,&s->nBlocchi,codice==TOK_FUNC?"func":"proc","end",riga,colonna);
	} else if ((codice==TOK_ABSTRACT || codice==TOK_NATIVE || (codice==TOK_PUNTINI && s->nPar==0)) && s->bloccoIstr){
		if (s->nBlocchi>0) s->nBlocchi--;
		s->bloccoIstr=0;
		s->nativeIstr=codice==TOK_NATIVE;
	} else {
		if (s->nativeIstr && codice==TOK_ID && strcmp(testo,"auto")==0) {   // native auto: il corpo c'e', il blocco si riapre
			s->nBlocchi++;                                                  // (la sua apertura e' ancora in blocchi[])
			s->bloccoIstr=1;
		}
		s->nativeIstr=0;
	}
	s->puntiniIstr=(s->inizioIstr && codice==TOK_PUNTINI);
	s->inizioIstr=(codice==TOK_EOL);
	if (codice==TOK_EOL) s->bloccoIstr=s->domandaIstr=0;
}

// change istruzione-state: "state" e' il comando solo se la parola dopo, sulla stessa riga, e' un nome, this, thismodule
// o result: due nomi di seguito a inizio istruzione (o dopo switch) erano sempre un errore, quindi altrove resta un nome
static int seguitoDaNome(const scannerStatus* s){
	const char* p=s->base+s->fine;
	for(;;){
		while (*p && strchr(blankchars,*p)!=NULL) p++;
		if (p[0]!='/' || p[1]!='*' || (p=strstr(p+2,"*/"))==NULL) break;
		p+=2;
	}
	if (p==NULL || *p=='\0' || strchr(separators,*p)!=NULL || strchr("\"#0123456789",*p)!=NULL) return 0;
	char parola[2000];
	int n=0;
	while (p[n] && strchr(separators,p[n])==NULL && p[n]!='"' && p[n]!='#' && n<(int)sizeof(parola)-1) {parola[n]=p[n];n++;}
	parola[n]='\0';
	int c=getTokenCodeFromString(parola);
	return c==TOK_ID || c==TOK_THIS || c==TOK_THISMODULE || c==TOK_RESULT;
}

// change thread-a-turno: start, own e when restano nomi dappertutto, salvo dove prima c'era un errore.
// "start f": due nomi di seguito dove comincia un'espressione; dopo questi token invece start e' un tipo o il nome dichiarato
static int startQui(const parserState* st,const scannerStatus* s){
	static const int no[]={TOK_VAR,TOK_CONST,TOK_DEFAULT,TOK_REDEF,TOK_FUNC,TOK_PROC,TOK_CLASS,TOK_EVENT,TOK_EACH,TOK_ALL,TOK_EXISTS,
		TOK_FOR,TOK_TYPE,TOK_ENUM,TOK_IMPORT,TOK_FROM,TOK_DOT,TOK_ID,TOK_RSQ,TOK_NOT,TOK_OWN,TOK_INT,TOK_STR,TOK_BOOL,TOK_FLOAT,TOK_DATE,
		TOK_TIME,TOK_DATETIME,TOK_ANY,TOK_THREAD,TOK_READS,TOK_MODIFIES,TOK_OBSERVER,0};
	if (st->zonaFirma==1) return 0;
	if (!st->inizioTok) for(int i=0;no[i];i++) if (st->prec1==no[i]) return 0;
	return seguitoDaNome(s);
}

// change liskov-sui-membri: liskov e' una parola solo fra i modificatori di una firma. La condizione della freccia puo'
// cominciare subito dopo: li' un nome liskov vuole le parentesi
static int firmaToken(parserState* s,int codice,const char* testo){
	int prima=s->prec1;
	if (codice==TOK_EOL || codice==0) {s->zonaFirma=0;return codice;}
	if (s->inizioTok) {
		s->zonaFirma=codice==TOK_FUNC || codice==TOK_PROC;
		s->firmaPar=s->firmaImpl=0;
		return codice;
	}
	if (s->zonaFirma==1) {
		if (codice==TOK_LPAR) s->firmaPar++;
		else if (codice==TOK_RPAR && --s->firmaPar==0) s->zonaFirma=2;
	}
	else if (s->zonaFirma==2) {
		if (s->firmaImpl) {if (codice==TOK_GT) s->firmaImpl=0;return codice;}
		int inLista=prima==TOK_READS || prima==TOK_MODIFIES || prima==TOK_COMMA || prima==TOK_DOT || codice==TOK_COMMA || codice==TOK_DOT;
		if (codice==TOK_ID && strcmp(testo,"liskov")==0 && !inLista) return TOK_LISKOV;
		if (codice==TOK_LT && prima==TOK_RPAR) s->firmaImpl=1;
		else if (!inLista && codice!=TOK_LOCAL && codice!=TOK_PURE && codice!=TOK_GENERATOR && codice!=TOK_READS && codice!=TOK_MODIFIES &&
		         codice!=TOK_COLON && codice!=TOK_STR_CONST) {
			s->zonaFirma=codice!=TOK_FRECCIA;     // comincia altro; la prima ')' poteva anche essere del tipo del risultato
			s->firmaPar=codice==TOK_LPAR;
		}
	}
	return codice;
}

// passa un token al parser registrando prima, per le diagnostiche, la sua posizione, la pila del
// parser, i blocchi e (dopo) i due token precedenti (vedi D2, D3)
static void passaToken(yyParser* p,parserState* st,scannerStatus* s,int codice,char* testo,int riga,int byte){
	char questo[64];
	int colonna=colonnaDi(st->rigaTesto,byte);
	if (codice==TOK_ID && st->prec1==TOK_VAR && strcmp(testo,"default")==0) codice=TOK_DEFAULT;   // solo qui: altrove e' un nome
	if (codice==TOK_ID && strcmp(testo,"state")==0 && (st->inizioTok || st->prec1==TOK_SWITCH) && seguitoDaNome(s)) codice=TOK_STATE;
	if (codice==TOK_ID && strcmp(testo,"start")==0 && startQui(st,s)) {
		codice=TOK_START;
		st->startRiga=riga;st->startColonna=colonna;st->startByte=byte;
	}
	if (codice==TOK_EOL || st->inizioTok) st->ownTesta=0;
	if (codice==TOK_ID && st->inizioTok && strcmp(testo,"own")==0 && seguitoDaNome(s)) {
		codice=TOK_OWN;
		st->ownTesta=1;
		st->ownRiga=riga;st->ownColonna=colonna;st->ownByte=byte;
	} else if (codice==TOK_ID && st->ownTesta && st->prec1==TOK_ID && strcmp(testo,"when")==0) {codice=TOK_WHEN;st->ownTesta=0;}
	// change redef-e-liskov: nel corpo di una classe un'istruzione non puo' cominciare con un nome
	// (chiamatePure: la condizione di un with di classe, che il parser chiude solo con questo token)
	if (codice==TOK_ID && st->inizioTok && st->nScopi>0 && strcmp(testo,"redef")==0 &&
	    (st->scopi[st->nScopi-1].funzione==SCOPE_CLASSE || st->scopi[st->nScopi-1].chiamatePure)) codice=TOK_REDEF;
	codice=firmaToken(st,codice,testo);
	if (codice==TOK_LISKOV) {st->liskRiga=riga;st->liskColonna=colonna;st->liskByte=byte;}
	st->tokRiga=riga;
	st->tokByte=byte;
	copiaPila(p,st);
	if (codice==TOK_DATE_CONST) {st->dataRiga=riga;st->dataColonna=colonna;st->dataByte=byte;}
	if (codice==TOK_THIS) {st->thisRiga=riga;st->thisColonna=colonna;st->thisByte=byte;}
	if (codice==TOK_INHERITED) {st->inhRiga=riga;st->inhColonna=colonna;st->inhByte=byte;}
	if (codice==TOK_CONST) {st->constRiga=riga;st->constColonna=colonna;st->constByte=byte;}
	if (codice==TOK_LOCAL) {st->localRiga=riga;st->localColonna=colonna;st->localByte=byte;}
	if (codice==TOK_FUNC || codice==TOK_PROC || codice==TOK_EVENT) st->funzProc=codice;
	if (codice==TOK_GENERATOR || codice==TOK_YIELD || codice==TOK_RESULT) {st->genRiga=riga;st->genColonna=colonna;st->genByte=byte;}
	if (codice==TOK_PURE) {st->pureRiga=riga;st->pureColonna=colonna;st->pureByte=byte;}
	if (codice==TOK_WITH || codice==TOK_WHILE || codice==TOK_UNTIL) {st->clRiga=riga;st->clColonna=colonna;st->clByte=byte;}
	if (codice==TOK_READS || codice==TOK_MODIFIES) {st->effRiga=riga;st->effColonna=colonna;st->effByte=byte;}
	if (codice==TOK_THISMODULE) {st->tmRiga=riga;st->tmColonna=colonna;st->tmByte=byte;}
	if ((codice==TOK_QUESTIONMARK || codice==TOK_STAMPACONT) && st->inizioTok) {st->stampaRiga=riga;st->stampaColonna=colonna;st->stampaByte=byte;}
	if (codice==TOK_INT_CONST) {st->intRiga=riga;st->intColonna=colonna;st->intByte=byte;}
	st->nToken++;
	if (codice==TOK_ID) {
		st->idPrecRiga=st->idRiga;st->idPrecColonna=st->idColonna;st->idPrecByte=st->idByte;
		st->idRiga=riga;st->idColonna=colonna;st->idByte=byte;
	}
	if (codice==TOK_OLD) {st->oldRiga=riga;st->oldColonna=colonna;st->oldByte=byte;}
	if (codice==TOK_TRY) {st->tryRiga=riga;st->tryColonna=colonna;st->tryByte=byte;}
	if (codice==TOK_RAISE) {st->raiseRiga=riga;st->raiseColonna=colonna;st->raiseByte=byte;}
	if (codice==TOK_FRECCIA) {st->frecciaRiga=riga;st->frecciaByte=byte;}
	descrittivoToken(st,s,codice,riga,colonna,byte);
	testaCorpo(st,s,codice,riga,colonna,byte);
	tracciaBlocchi(s,codice,testo,riga,colonna);
	// il testo va copiato prima di Parse(): un'azione puo' liberarlo
	snprintf(questo,sizeof(questo),"%s",codice!=0 && testo!=NULL?testo:"");
	Parse(p,codice,testo,st);
	if (st->intMinPendente && st->intMinToken!=st->nToken) intMinFuoriIntervallo(st);   // nessun meno unario lo ha preso
	st->prec2=st->prec1;
	st->prec1=codice;
	strcpy(st->precTesto,questo);
	if (codice!=TOK_EOL && codice!=0) {st->ultimaRiga=riga;st->ultimaFine=s->fine;}   // dopo Parse: vale per il token dopo
	if (codice==TOK_EOL) s->chiusaMale=0;   // la nota "closed by" vale fino alla fine dell'istruzione
}

// lunghezza della riga senza "\r\n": il byte del fine riga
static int fineRiga(const char* line){
	int n=(int)strlen(line);
	while (n>0 && (line[n-1]=='\n' || line[n-1]=='\r')) n--;
	return n;
}

// un nome cpl2 in C++: con "_" in fondo se e' una parola riservata, una macro o un nome del raccordo
static const char* nomeCpp(const char* n,char* out){
	static const char* riservate[]={"alignas","alignof","and","and_eq","asm","auto","bitand","bitor","bool","break","case",
		"catch","char","char8_t","char16_t","char32_t","class","co_await","co_return","co_yield","compl","concept","const",
		"const_cast","consteval","constexpr","constinit","continue","cpl2","decltype","default","delete","do","double",
		"dynamic_cast","else","enum","explicit","export","extern","false","float","for","friend","goto","if","inline","int",
		"int64_t","long","mutable","namespace","new","noexcept","not","not_eq","nullptr","operator","or","or_eq","private",
		"protected","public","register","reinterpret_cast","requires","return","short","signed","sizeof","static",
		"static_assert","static_cast","std","struct","switch","template","this","thread_local","tm","throw","true","try","typedef",
		"typeid","typename","union","unsigned","using","virtual","void","volatile","wchar_t","while","xor","xor_eq",
		"assert","errno","stdin","stdout","stderr","EOF","NULL",NULL};
	strcpy(out,n);
	for(int i=0;riservate[i];i++) if (strcmp(riservate[i],n)==0) strcat(out,"_");
	return out;
}

#include "traduci.c"
#include "domande.c"
#include "costruisci.c"

// legge una riga: 0 a fine file. L'ultima puo' non avere l'a capo: si aggiunge, lo scanner ci conta
static int leggiRigaSorgente(char* line,FILE* f){
	if (fgets(line,2000,f)==NULL) {line[0]='\0';return 0;}
	if (feof(f) && line[strlen(line)-1]!='\n') strcat(line,"\n");
	return 1;
}

int parse(FILE* f){
	// parte mia
	initpcodetxt();
	emit_asm=0;
	emit_ver(PCODE_VERSIONE);
    char line[2002];               // 2000 di fgets e l'a capo aggiunto all'ultima riga
    int letta=leggiRigaSorgente(line,f);
    scannerStatus s;
    initScanner(&s);
    initScannerLine(&s,line);
    // parte lemon
    char* sToken=0;
    int hTokenId;
    yyParser *pParser;
    parserState sState;
    pParser = ParseAlloc(malloc);
    initParserState(&sState);
    sState.sc=&s;
    nativeSvuota();                        // change librerie-native
    scopeApri(&sState,SCOPE_MODULO);       // il livello del modulo: i suoi nomi hanno posizioni come un frame
    //ParseTrace(stdout,"TRACE:");
    while (letta && strcmp(line,"eof\n")!=0 && strcmp(line,"EOF\n")!=0) {
	  // setta il numero di riga per riportare la posizione degli errori
	  s.lineNo++;
	  sState.lineNo++;
	  strcpy(sState.rigaTesto,line);       // la riga resta mostrabile anche dopo la prossima fgets
	  // il LINE si emette dopo il primo token della riga: lemon riduce una regola che finisce con EOL
	  // solo vedendo il token dopo, e quelle riduzioni emettono il codice della riga precedente
	  // una riga che continua la precedente (change continuazione-riga) non ha il suo LINE: il p-code e'
	  // quello dell'istruzione scritta su una riga sola
	  int primoToken=!s.continua;
	  s.continua=0;
	  // inizializza la linea
      initScannerLine(&s,line);
      s.base=line;
      while (GetNextToken(&s, &hTokenId, &sToken)){
		// i token che devono essere stampati sul p-code vanno salvati in memoria, possono essere processati dopo il prossimo token
        if (hTokenId==TOK_INT_CONST || hTokenId==TOK_STR_CONST || hTokenId==TOK_FLOAT_CONST || hTokenId==TOK_DATE_CONST || hTokenId==TOK_IMPRONTA || hTokenId==TOK_ID) {
		  char* sss=malloc(strlen(sToken)+1);strcpy(sss,sToken);sToken=sss;
	    }
	    passaToken(pParser,&sState,&s,hTokenId,sToken,s.lineNo,s.inizio);
	    if (primoToken) {emit_line(s.lineNo,line);primoToken=0;}
      }
      //terminata la linea, deve passare alla prossima
      if (s.nPar>0) s.continua=0;      // fra parentesi '\' non serve e non cambia niente
      else if (!s.continua) // il fine linea è sospeso quando ci sono parentesi aperte
        passaToken(pParser,&sState,&s,TOK_EOL,"",s.lineNo,fineRiga(sState.rigaTesto));
      letta=leggiRigaSorgente(line,f);
    }
    // fine del file: nella posizione del fine riga dell'ultima riga letta
    passaToken(pParser,&sState,&s,0,sToken,s.lineNo,fineRiga(sState.rigaTesto));
    ParseFree(pParser, free );
    controllaEffetti(&sState,replOpzione);              // change reads-modifies: i nomi delle clausole
    controllaCondiviseDifferite(&sState);   // change thread-a-turno
    controllaPuriDifferiti(&sState);        // change funzioni-pure: i nomi letti prima della dichiarazione
    controllaLeggi(&sState,!replOpzione);   // change leggi-e-test: i soggetti delle leggi
    inserisciFineSorgente(&sState);         // i corpi separati e i CLASSUSE, ora che i nomi del modulo sono tutti noti
    scopeLibera(&sState);                   // gli scope lasciati aperti da un errore non passano al sorgente dopo
    // il p-code e' stato accumulato in memoria (vedi emit.c): ora va su emit_out. Un modulo descrittivo
    // non ne ha (change moduli-descrittivi)
    if (!sState.descrittivo) improntaDomande();
    domandeSvuota();
    if (!sState.descrittivo) improntePcode();   // change traduzione-cpp: guarda le native auto, prima di scrivere
    if (sState.descrittivo) emit_tronca(0); else emit_flush();
    return sState.errors+s.errori;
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

// un sorgente normale con il nome di un modulo interno: si compila, ma import non lo leggera' mai
static void notaModuloInterno(const char* pcd){
	const char* slash=strrchr(pcd,'/');
	char nome[2000];
	snprintf(nome,sizeof(nome),"%s",slash!=NULL?slash+1:pcd);
	nome[strlen(nome)-4]='\0';                 // senza ".pcd"
	if (moduloInterno(nome) && strcmp(nome,"builtin")!=0)
		diag("note: '%s' is a built-in module: import %s never reads this file\n",nome,nome);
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

// D6: le opzioni del compilatore. Un argomento che comincia con "-" e non e' il solo "-"
// non arriva mai fra i sorgenti. La prima (change repl) e' --repl, usata dalla sessione
// interattiva dell'interprete per sapere se un pezzo e' completo.
static int nativeOpzione=0;    // --native: scrive il raccordo per la libreria C++ (change librerie-native)
static int buildOpzione=0;     // --build: --native e poi la libreria (change native-build, costruisci.c)
#define N_OPT 3
static const cliOpzione tabOpzioni[N_OPT]={
	{"repl",0,NULL,"exit with 2, printing nothing, when the input ends inside an open block or bracket",CLI_OPZIONE,&replOpzione},
	{"native",0,NULL,"also write <x>_native.h and <x>_native.cpp for the native funcs and procs",CLI_OPZIONE,&nativeOpzione},
	{"build",0,NULL,"like --native, then build the native library <x>.so with the C++ compiler ($CXX, $CPL2_CXXFLAGS)",CLI_OPZIONE,&buildOpzione}
};

// il codice di uscita: il numero di errori; con --repl 0 (compilato), 1 (errori), 2 (incompleto)
static int codiceUscita(int errors){
	if (!replOpzione) return errors;
	return errors?1:(replIncompleto?2:0);
}

// --- --native: <x>_native.h e <x>_native.cpp accanto al .pcd, da compilare con <x>.cpp ---

#define NATIVO_MARCA "// Generated by \"cpl2-comp --native"
#define NATIVO_MARCA_PRIMA "// Generated by \"compiler --native"      // prima di nomi-dei-programmi: file che si possono riscrivere

// il tipo C++ di un tipo della firma; parm: come parametro (una str per riferimento)
static const char* tipoCpp(const char* t,int parm){
	int opt=t[strlen(t)-1]!='!';
	switch (t[0]){
		case 'i': return opt?"std::optional<int64_t>":"int64_t";
		case 'f': return opt?"std::optional<double>":"double";
		case 'b': return opt?"std::optional<bool>":"bool";
		default: return opt?(parm?"const std::optional<std::string>&":"std::optional<std::string>")
		                   :(parm?"const std::string&":"std::string");
	}
}

// apre un file del raccordo; uno che non ha scritto il compilatore non si tocca
static FILE* raccordoApri(const char* path){
	char riga[200]="";
	FILE* f=fopen(path,"r");
	if (f!=NULL){
		int ok=fgets(riga,sizeof(riga),f)==NULL || strncmp(riga,NATIVO_MARCA,strlen(NATIVO_MARCA))==0 ||
			strncmp(riga,NATIVO_MARCA_PRIMA,strlen(NATIVO_MARCA_PRIMA))==0;
		fclose(f);
		if (!ok) {diag("%s was not generated by the compiler: not overwritten\n",path);return NULL;}
	}
	f=fopen(path,"w");
	if (f==NULL) diag("cannot write %s: %s\n",path,strerror(errno));
	return f;
}

// ritorna il numero di errori
static int raccordoNativo(const char* sorgente,const char* pcd){
	if (nNative==0) {diag("note: no native func or proc\n");return 0;}
	const char* slash=strrchr(sorgente,'/');
	const char* src=slash!=NULL?slash+1:sorgente;
	char stem[2000],mod[2010],ns[2010],path[2020],n[2010];
	snprintf(stem,sizeof(stem),"%s",pcd);
	stem[strlen(stem)-4]='\0';
	slash=strrchr(stem,'/');
	const char* base=slash!=NULL?slash+1:stem;
	int ok=isalpha((unsigned char)base[0]) || base[0]=='_';
	for(const char* p=base;*p;p++) if (!isalnum((unsigned char)*p) && *p!='_') ok=0;
	if (!ok) {diag("module name '%s' is not a valid C++ name\n",base);return 1;}
	snprintf(mod,sizeof(mod),"%s",base);
	nomeCpp(mod,ns);
	int automatiche=0;
	const char* tradotto="";
	for(int i=0;i<nNative;i++) automatiche+=theNative[i].automatica;
	int contenitori=0;                             // change contenitori-cpp: un array o un dict in una firma
	int misti=0;                                   // change oggetti-cpp: un corpo usa gli oggetti dell'interprete
	if (automatiche) {                             // change traduzione-cpp
		int e=traduciTutte(sorgente,ns,&tradotto);
		if (e) return e;                             // niente file C++: il .pcd resta valido
	}
	for(int i=0;i<nNative;i++) {
		if (theNative[i].automatica && thePos[i].misto) misti=1;
		else contenitori|=conContenitori(&theNative[i]);
	}
	snprintf(path,sizeof(path),"%s_native.h",stem);
	FILE* h=raccordoApri(path);
	if (h==NULL) return 1;
	fprintf(h,NATIVO_MARCA " %s\": do not edit\n#pragma once\n#include \"cpl2_native.h\"\nnamespace %s {\n",src,ns);
	for(int i=0;i<nNative;i++){
		nativa* x=&theNative[i];
		if (x->automatica && thePos[i].misto) {
			fprintf(h,"// %s: not callable from C++, it uses the objects of the interpreter\n",x->nome);
			continue;
		}
		if (automatiche && x->automatica && thePos[i].contratti) {
			fprintf(h,"// %s: not callable from C++, its contracts cannot be translated\n",x->nome);
			continue;
		}
		if (conContenitori(x)) {
			fprintf(h,"// %s: not callable from C++, it has an array or a dict\n",x->nome);
			continue;
		}
		int w=fprintf(h,"%s %s(",x->ris[0]?tipoCpp(x->ris,0):"void",nomeCpp(x->nome,n));
		for(int j=0;j<x->n;j++) w+=fprintf(h,"%s%s %s",j?", ":"",tipoCpp(x->tipi[j],1),nomeCpp(x->parm[j],n));
		w+=fprintf(h,");");
		fprintf(h,"%*s// %s:%d\n",w<58?60-w:2,"",src,x->riga);
	}
	fprintf(h,"}\n");
	int errori=fclose(h)!=0;
	snprintf(path,sizeof(path),"%s_native.cpp",stem);
	FILE* c=raccordoApri(path);
	if (c==NULL) return errori+1;
	fprintf(c,NATIVO_MARCA " %s\": do not edit\n%s%s#include \"%s_native.h\"\n",src,
	        automatiche?(contenitori || usaContenitori?"#include \"cpl2_contenitori.h\"\n":"#include \"cpl2_auto.h\"\n"):"",misti?"#include \"cpl2_oggetti.h\"\n":"",mod);
	if (automatiche) {
		fputs(tradotto,c);
		// le stesse func per il C++ scritto a mano
		fprintf(c,"namespace %s {\n",ns);
		for(int i=0;i<nNative;i++){
			nativa* x=&theNative[i];
			if (!x->automatica || thePos[i].contratti || conContenitori(x)) continue;
			fprintf(c,"%s %s(",x->ris[0]?tipoCpp(x->ris,0):"void",nomeCpp(x->nome,n));
			for(int j=0;j<x->n;j++) fprintf(c,"%s%s p%d",j?", ":"",tipoCpp(x->tipi[j],1),j);
			fprintf(c,"){%s%scpl2_tr::checked::%s(",x->ris[0]?"return ":"",x->ris[0]?"cpl2::rt::opt(":"",nomeCpp(x->nome,n));
			for(int j=0;j<x->n;j++) fprintf(c,"%sp%d",j?",":"",j);
			fprintf(c,")%s;}\n",x->ris[0]?")":"");
		}
		fprintf(c,"}\n");
	}
	for(int i=0;i<nNative;i++){
		nativa* x=&theNative[i];
		if (x->automatica && thePos[i].misto) {
			int metodo=strchr(x->nome,'.')!=NULL,semplici=0;
			for(int j=0;j<x->n;j++) semplici|=semplicePar(x,j);
			fprintf(c,"static void n_%s(const cpl2_call* c,const cpl2_value*%s){\n  ",nomeM(i),semplici?" a":"");
			fprintf(c,"cpl2::rt::guardiaM(c,[&](cpl2::rt::M& m){ %scpl2_tr::body::%s(m,%s",risSemplice(x)?"cpl2::rt::dai(c,":"",nomeM(i),metodo?"m.o->self(m.x)":"nullptr");
			for(int j=0;j<x->n;j++) if (semplicePar(x,j))
				fprintf(c,",cpl2::rt::da<%s>::get(a[%d])",cTn(tipoDiFirma(x->tipi[j]),nilDiFirma(x->tipi[j])),j);
			fprintf(c,")%s; });\n}\n",risSemplice(x)?")":"");
			continue;
		}
		fprintf(c,"static void n_%s(const cpl2_call* c,const cpl2_value*%s){\n  ",x->nome,x->n?" a":"");
		if (x->automatica) {
			fprintf(c,"cpl2::rt::guardia%s(c,[&]{ %scpl2_tr::body::%s(",conContenitori(x)?"C":"",
			        x->ris[0]?(contenitoreT(x->ris[0])?"cpl2::rt::daiC(c,":"cpl2::rt::dai(c,"):"",nomeCpp(x->nome,n));
			for(int j=0;j<x->n;j++) {
				char g=tipoDiFirma(x->tipi[j]);
				fprintf(c,"%scpl2::rt::da<%s>::get(a[%d]",j?",":"",cTnc(g,contenitoreT(g)?tipoTesto(x->tipi[j]):NULL,nilDiFirma(x->tipi[j])),j);
				if (contenitoreT(g)) fprintf(c,",cpl2::rt::tipo(\"%s\")",x->tipi[j]);
				fprintf(c,")");
			}
			fprintf(c,")%s; });\n}\n",x->ris[0]?")":"");
			continue;
		}
		fprintf(c,"cpl2::guard(c,[&]{ ");
		char r[40];
		snprintf(r,sizeof(r),"%s",x->ris[0]?tipoCpp(x->ris,0):"");
		if (r[0]) fprintf(c,"cpl2::give<%s>(c,",r);
		fprintf(c,"::%s::%s(",ns,nomeCpp(x->nome,n));
		for(int j=0;j<x->n;j++) fprintf(c,"%scpl2::conv<%s>::from(a[%d])",j?",":"",tipoCpp(x->tipi[j],0),j);
		fprintf(c,")%s; });\n}\n",r[0]?")":"");
	}
	fprintf(c,"static const cpl2_function library_functions[]={\n");
	for(int i=0;i<nNative;i++) fprintf(c,"  {\"%s\",\"%s%s\",n_%s},\n",theNative[i].nome,theNative[i].firma,theNative[i].impronta,theNative[i].automatica && thePos[i].misto?nomeM(i):theNative[i].nome);
	fprintf(c,"};\nextern \"C\" CPL2_EXPORT const cpl2_library* cpl2_native_library(void){\n"
	          "  static const cpl2_library l={%d,\"%s\",%d,library_functions};\n  return &l;\n}\n",misti?4:contenitori?3:automatiche?2:1,mod,nNative);
	return errori+(fclose(c)!=0);
}

// la diagnostica dell'errore di scansione dice quale opzione e' stata rifiutata e
// perche': senza questo la tabella vuota renderebbe "-x" e "--out" indistinguibili
// fra loro.
static void diagOpzione(cliScansione* sc){
	char msg[600];
	cliMessaggioErrore(sc,msg,sizeof(msg));   // il testo e' in cli.c, uguale per tutti i programmi
	diag("%s\n",msg);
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
		fprintf(stderr,"out of memory for the arguments\n");
		return 1;
	}
	cliInizia(&sc,argc,argv);
	nSorgenti=cliScansiona(&sc,tabOpzioni,N_OPT,sorgenti,maxArg);
	if (sc.errore!=CLI_ERRORE_NESSUNO) {
		// un'opzione sconosciuta riguarda tutta l'invocazione, quindi nessun
		// sorgente viene tradotto: e' diverso da un sorgente che non si puo'
		// aprire, che non ferma gli altri. srcFile e' ancora NULL, quindi la
		// diagnostica esce senza prefisso come nella modalita' standard input
		diagOpzione(&sc);
		free(sorgenti);
		return 1;
	}
	if (buildOpzione) nativeOpzione=1;
	theProgramma=argc>0?argv[0]:NULL;
	for (i=0;nativeOpzione && i<=nSorgenti;i++)
		if (replOpzione || nSorgenti==0 || (i<nSorgenti && strcmp(sorgenti[i],"-")==0)) {
			diag("%s needs a source file\n",buildOpzione?"--build":"--native");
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
		return codiceUscita(errors);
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
		// srcFile non deve mai essere quello del file precedente. Nel ramo di
		// errore non esiste un percorso risolto e il messaggio nomina gia' i
		// percorsi tentati, quindi esce senza prefisso: "cannot open source: ..."
		srcFile=NULL;
		fIn=openSource(arg,&resolved);
		if (fIn==NULL) {
			// openSource tenta anche il ripiego solo se errno e' ENOENT e il nome
			// di base non ha estensione, quindi la stessa condizione dice se i
			// percorsi tentati sono due o uno solo: nel ramo dei permessi
			// fib.cpl non e' mai stato provato e non va citato
			if (errno==ENOENT && baseDot(arg)==NULL)
				diag("cannot open source: %s, %s.cpl: %s\n",arg,arg,strerror(errno));
			else
				diag("cannot open source: %s: %s\n",arg,strerror(errno));
			errors++;
			continue;
		}
		// dal percorso risolto derivano diagnostiche e nome del .pcd: per "fib"
		// risolto in "fib.cpl" il prefisso e' fib.cpl e il p-code resta fib.pcd
		srcFile=resolved;
		if (sorgenteDescrittivo(fIn)) {          // un modulo descrittivo: si controlla, il .pcd non si tocca
			errors+=parse(fIn);
			fclose(fIn);
			continue;
		}
		pcodePath(resolved,pcdPath);
		notaModuloInterno(pcdPath);
		fOut=fopen(pcdPath,"w");
		if (fOut==NULL) {
			diag("cannot open p-code: %s\n",strerror(errno));
			fclose(fIn);
			errors++;
			continue;
		}
		emit_out=fOut;
		int err=parse(fIn);
		emit_out=stdout;
		fclose(fIn);
		fclose(fOut);
		if (nativeOpzione && err==0) {
			err=raccordoNativo(resolved,pcdPath);
			if (buildOpzione && err==0 && nNative>0) err=costruisciLibreria(pcdPath);
		}
		errors+=err;
	}
	free(sorgenti);
	return codiceUscita(errors);
}
