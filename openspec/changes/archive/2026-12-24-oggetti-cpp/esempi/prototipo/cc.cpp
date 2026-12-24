#include "spike.h"
#include <stdexcept>
const Tab* T; static int I,Sm,A,Tt; static int n_peso,n_next,n_testa,n_n,n_somma;
void trabocco(){throw std::domain_error("integer overflow");}
static inline int64_t mul(int64_t a,int64_t b){int64_t r;if(__builtin_mul_overflow(a,b,&r))trabocco();return r;}
static inline int64_t add(int64_t a,int64_t b){int64_t r;if(__builtin_add_overflow(a,b,&r))trabocco();return r;}
void spikeIni(const Tab* t,const int* pc){T=t;I=pc[0];Sm=pc[1];A=pc[2];Tt=pc[3];
  n_peso=t->nome("peso");n_next=t->nome("next");n_testa=t->nome("testa");n_n=t->nome("n");n_somma=t->nome("somma");}
#define P(b,k) T->passo(in,(b)+(k))
// B: ogni istruzione con passo (le LINE no: il pc basta)
static void initB(IN in){P(I,1);P(I,2);P(I,3);P(I,5);P(I,6);P(I,7);}
static void sommaB(IN in){for(int k=1;k<=7;k++)P(Sm,k);}
static void aggB(IN in){for(int k=1;k<=6;k++)P(A,k);for(int k=8;k<=12;k++)P(A,k);}
static void totB(IN in){
  P(Tt,1);P(Tt,2);P(Tt,3);P(Tt,4);P(Tt,6);P(Tt,7);P(Tt,8);
  for(;;){P(Tt,11);P(Tt,12);P(Tt,13);if(!T->cond(in))break;
    for(int k=16;k<=23;k++)P(Tt,k);
    for(int k=25;k<=28;k++)P(Tt,k);}
}
// C: gli int del corpo in C++, tutto cio' che tocca oggetti con passo
static void sommaC(IN in){int64_t k=T->slotInt(in,0);P(Sm,1);int64_t p=T->popInt(in);T->risInt(in,add(mul(p,k),1));}
static void aggC(IN in){for(int k=1;k<=6;k++)P(A,k);P(A,8);T->pushInt(in,add(T->popInt(in),1));P(A,11);P(A,12);}
static void totC(IN in){
  P(Tt,1);P(Tt,2);P(Tt,3);P(Tt,4);int64_t r=0;
  for(;;){P(Tt,11);P(Tt,12);P(Tt,13);if(!T->cond(in))break;
    for(int k=17;k<=20;k++)P(Tt,k);r=add(r,T->popInt(in));
    for(int k=25;k<=28;k++)P(Tt,k);}
  T->risInt(in,r);
}
// D: anche gli attributi con tipo dichiarato, una chiamata invece di passo+pop; oggetti locali: puntatore + slot
static int c1=-1,c2=-1,c3=-1,c4=-1,c5=-1,c6=-1;
static void initD(IN in){O t=T->self(in);T->attrSetInt(t,n_peso,&c1,T->slotInt(in,0));T->attrSet(t,n_next,&c2,T->slot(in,1));}
static void sommaD(IN in){T->risInt(in,add(mul(T->attrInt(T->self(in),n_peso,&c1),T->slotInt(in,0)),1));}
static void aggD(IN in){for(int k=1;k<=6;k++)P(A,k);O t=T->self(in);T->attrSetInt(t,n_n,&c4,add(T->attrInt(t,n_n,&c4),1));}
static void totD(IN in){
  P(Tt,1);P(Tt,2);P(Tt,3);P(Tt,4);int64_t r=0;
  O q=T->slot(in,1);
  while(q!=T->nil){
    for(int k=17;k<=20;k++)P(Tt,k);r=add(r,T->popInt(in));
    q=T->attr(q,n_next,&c5);T->setSlot(in,1,q);}
  T->risInt(in,r);
}
// E: anche la chiamata diretta fra metodi tradotti, se la classe dell'oggetto ha proprio quel corpo
static int64_t sommaDir(O t,int64_t k){return add(mul(T->attrInt(t,n_peso,&c1),k),1);}
static void totE(IN in){
  P(Tt,1);P(Tt,2);P(Tt,3);P(Tt,4);int64_t r=0,k=T->slotInt(in,0);
  static void* cm=nullptr;
  O q=T->slot(in,1);
  while(q!=T->nil){
    if(T->metodo(q,n_somma,Sm,&cm)) r=add(r,sommaDir(q,k));
    else {for(int j=17;j<=20;j++)P(Tt,j);r=add(r,T->popInt(in));}
    q=T->attr(q,n_next,&c5);T->setSlot(in,1,q);}
  T->risInt(in,r);
}
Fn spikeFn(char m,int k){
  static const Fn f[4][4]={{initB,sommaB,aggB,totB},{initB,sommaC,aggC,totC},{initD,sommaD,aggD,totD},{initD,sommaD,aggD,totE}};
  return m>='B'&&m<='E'?f[m-'B'][k]:nullptr;
}
