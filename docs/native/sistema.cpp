// Esempio 2: i corpi in C++ di sistema.cpl
#include "sistema_native.h"
#include <chrono>
#include <cstdlib>
#include <thread>

std::optional<std::string> sistema::Ambiente(const std::string& nome) {
  const char* v = std::getenv(nome.c_str());
  if (v == nullptr) return std::nullopt;                   // nil
  return std::string(v);
}

int64_t sistema::Processori() {
  unsigned n = std::thread::hardware_concurrency();
  if (n == 0) throw cpl2::error("unknown number of processors");
  return n;
}

void sistema::Pausa(int64_t ms) {
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}
