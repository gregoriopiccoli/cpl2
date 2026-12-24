// cpl2_math.h: i calcoli del modulo math (change traduzione-cpp). Come cpl2_testo.h lo includono
// l'interprete e il C++ generato per le func "native auto". Un risultato nan da argomenti che non sono
// nan e' un errore di dominio; un infinito segue IEEE (come 1.0/0.0).
#ifndef CPL2_MATH_H
#define CPL2_MATH_H
#include <cmath>
#include <initializer_list>
#include <limits>
#include <numeric>
#include "cpl2_testo.h"
namespace cpl2 { namespace mate {
constexpr double Pi=3.141592653589793, E=2.718281828459045, Inf=std::numeric_limits<double>::infinity();

[[noreturn]] __attribute__((noinline,cold)) inline void erroreDominio(const char* nome,std::initializer_list<double> a){
  std::string m=std::string(nome)+(a.size()>1?": arguments out of domain: ":": argument out of domain: ");
  bool primo=true;
  for (double x:a) { if (!primo) m+=", "; primo=false; m+=testo::daFloat(x); }
  throw std::domain_error(m);
}
[[noreturn]] __attribute__((noinline,cold)) inline void erroreInt(const char* nome,double x){
  throw std::domain_error(std::string(nome)+": the value does not fit an int: "+testo::daFloat(x));
}
[[noreturn]] __attribute__((noinline,cold)) inline void trabocco(){throw std::domain_error("integer overflow");}
// il compilatore C++ calcola da solo una funzione su una costante, con un'ultima cifra che puo' non essere
// quella della libreria (Cbrt(27.0)): l'argomento passa di qui e il calcolo si fa sempre a runtime
inline double aRuntime(double x){volatile double y=x;return y;}
// il risultato reale r della funzione nome con argomenti a
// verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
inline double reale(const char* nome,double r,std::initializer_list<double> a){
  if (std::isnan(r)) {
    bool argNan=false;
    for (double x:a) if (std::isnan(x)) argNan=true;
    if (!argNan) erroreDominio(nome,a);
  }
  return r;
}
// un double gia' intero (floor, ceil...) come int a 64 bit: [-2^63, 2^63), altrimenti errore
inline int64_t versoInt(const char* nome,double r,double x){
  if (!(r>=-9223372036854775808.0 && r<9223372036854775808.0)) erroreInt(nome,x);
  return (int64_t)r;
}
// il modulo di un int come uint64_t (anche INT64_MIN)
inline uint64_t modulo(int64_t a){return a<0?(uint64_t)0-(uint64_t)a:(uint64_t)a;}

// esponenziali e logaritmi
inline double Exp(double x){return reale("Exp",std::exp(aRuntime(x)),{x});}
inline double Ln(double x){return reale("Ln",std::log(aRuntime(x)),{x});}
// in base 10 (log10: esatto sulle potenze di 10) o in base
inline double Log(double x,double base){
  if (base==10.0) return reale("Log",std::log10(aRuntime(x)),{x});
  if (!(base>0.0) || base==1.0) erroreDominio("Log",{x,base});
  return reale("Log",std::log(aRuntime(x))/std::log(aRuntime(base)),{x,base});
}
inline double Log2(double x){return reale("Log2",std::log2(aRuntime(x)),{x});}
// intera con esponente >= 0, per quadrati successivi, con il controllo di overflow dell'aritmetica
inline int64_t PowInt(int64_t b,int64_t e){
  int64_t r=1;
  while (e>0) {
    if (e&1) { if (__builtin_mul_overflow(r,b,&r)) trabocco(); }
    e>>=1;
    if (e>0 && __builtin_mul_overflow(b,b,&b)) trabocco();
  }
  return r;
}
inline double Pow(double b,double e){return reale("Pow",std::pow(aRuntime(b),aRuntime(e)),{b,e});}
inline int64_t Sqr(int64_t x){int64_t r;if (__builtin_mul_overflow(x,x,&r)) trabocco();return r;}
inline double Sqr(double x){return x*x;}
inline double Sqrt(double x){return reale("Sqrt",std::sqrt(x),{x});}
inline double Cbrt(double x){return reale("Cbrt",std::cbrt(aRuntime(x)),{x});}
inline double Hypot(double x,double y){return reale("Hypot",std::hypot(aRuntime(x),aRuntime(y)),{x,y});}
// trigonometria (radianti)
inline double Sin(double x){return reale("Sin",std::sin(aRuntime(x)),{x});}
inline double Cos(double x){return reale("Cos",std::cos(aRuntime(x)),{x});}
inline double Tan(double x){return reale("Tan",std::tan(aRuntime(x)),{x});}
inline double Arcsin(double x){return reale("Arcsin",std::asin(aRuntime(x)),{x});}
inline double Arccos(double x){return reale("Arccos",std::acos(aRuntime(x)),{x});}
inline double Arctan(double x){return reale("Arctan",std::atan(aRuntime(x)),{x});}
inline double Arctan2(double y,double x){return reale("Arctan2",std::atan2(aRuntime(y),aRuntime(x)),{y,x});}
inline double Sinh(double x){return reale("Sinh",std::sinh(aRuntime(x)),{x});}
inline double Cosh(double x){return reale("Cosh",std::cosh(aRuntime(x)),{x});}
inline double Tanh(double x){return reale("Tanh",std::tanh(aRuntime(x)),{x});}
inline double Radians(double x){return reale("Radians",x*(Pi/180.0),{x});}
inline double Degrees(double x){return reale("Degrees",x*(180.0/Pi),{x});}

// numeri: interi con argomenti interi, float altrimenti; con un nan il risultato e' nan
inline int64_t Abs(int64_t x){if (x==INT64_MIN) trabocco();return x<0?-x:x;}
inline double Abs(double x){return std::fabs(x);}
inline int64_t Sign(int64_t x){return x>0?1:x<0?-1:0;}
inline int64_t Sign(double x){if (std::isnan(x)) erroreInt("Sign",x);return x>0.0?1:x<0.0?-1:0;}
inline int64_t Min(int64_t a,int64_t b){return std::min(a,b);}
inline double Min(double x,double y){return std::isnan(x) || std::isnan(y)?std::nan(""):x<y?x:y;}
inline int64_t Max(int64_t a,int64_t b){return std::max(a,b);}
inline double Max(double x,double y){return std::isnan(x) || std::isnan(y)?std::nan(""):x>y?x:y;}
template<class T> inline T Clamp(T x,T low,T high){
  if (low>high) throw std::domain_error("Clamp: low is greater than high");
  if constexpr (std::is_same_v<T,double>) if (std::isnan(x) || std::isnan(low) || std::isnan(high)) return std::nan("");
  return x<low?low:x>high?high:x;
}
inline int64_t Gcd(int64_t a,int64_t b){
  uint64_t g=std::gcd(modulo(a),modulo(b));
  if (g>(uint64_t)INT64_MAX) trabocco();              // gcd(INT_MIN, 0) = 2^63
  return (int64_t)g;
}
inline int64_t Lcm(int64_t a,int64_t b){
  if (a==0 || b==0) return 0;
  uint64_t ua=modulo(a), ub=modulo(b), r;
  if (__builtin_mul_overflow(ua/std::gcd(ua,ub),ub,&r) || r>(uint64_t)INT64_MAX) trabocco();
  return (int64_t)r;
}
// verso int: un int resta lui; Round: la meta' lontano da zero
inline int64_t Floor(int64_t x){return x;}
inline int64_t Floor(double x){return versoInt("Floor",std::floor(x),x);}
inline int64_t Ceil(int64_t x){return x;}
inline int64_t Ceil(double x){return versoInt("Ceil",std::ceil(x),x);}
inline int64_t Round(int64_t x){return x;}
inline int64_t Round(double x){return versoInt("Round",std::round(x),x);}
inline int64_t Trunc(int64_t x){return x;}
inline int64_t Trunc(double x){return versoInt("Trunc",std::trunc(x),x);}
inline bool IsNan(double x){return std::isnan(x);}
inline bool IsInf(double x){return std::isinf(x);}
inline bool IsFinite(double x){return std::isfinite(x);}
} }
#endif
