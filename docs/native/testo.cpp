// Esempio 1: i corpi in C++ di testo.cpl. Si scrive a mano solo questo file.
#include "testo_native.h"

int64_t testo::fib(int64_t n) {
  return n < 2 ? n : fib(n - 1) + fib(n - 2);
}

int64_t testo::contaVocali(const std::string& s) {
  int64_t r = 0;
  for (char c : s) if (std::string("aeiouAEIOU").find(c) != std::string::npos) r++;
  return r;
}

std::string testo::ripeti(const std::string& s, int64_t volte) {
  std::string r;
  for (int64_t i = 0; i < volte; i++) r += s;
  return r;
}
