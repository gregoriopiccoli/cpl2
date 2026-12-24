// Esempio 3: i corpi in C++ di contatore.cpl
#include "contatore_native.h"
#include <map>

static std::map<int64_t, std::map<std::string, int64_t>> aperti;
static int64_t ultimo = 0;

static std::map<std::string, int64_t>& trova(int64_t h) {
  auto i = aperti.find(h);
  if (i == aperti.end()) throw cpl2::error("the counter is closed");
  return i->second;
}

int64_t contatore::apri() { aperti[++ultimo]; return ultimo; }
void contatore::aggiungi(int64_t h, const std::string& parola) { trova(h)[parola]++; }
int64_t contatore::quante(int64_t h, const std::string& parola) {
  auto& m = trova(h);
  auto i = m.find(parola);
  return i == m.end() ? 0 : i->second;
}
void contatore::chiudi(int64_t h) { trova(h); aperti.erase(h); }
