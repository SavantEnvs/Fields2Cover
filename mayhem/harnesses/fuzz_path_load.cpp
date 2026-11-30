// Fuzzes f2c::types::Path::loadFile (whitespace-separated path states, as Path::saveToFile writes)
// and the Path operations on the loaded result: length, serialize, discretize, populate, reduce.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { f2c_fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size > 8192) return -1;  // bounds the state count (each state is a text line)
  std::string path = f2c_write_tmp(data, size, ".txt");
  if (path.empty()) return 0;
  try {
    F2CPath p;
    p.loadFile(path);
    double len = p.length();
    (void)p.serializePath();
    if (p.size() > 0) {
      (void)p.atEnd();
      if (std::isfinite(len) && len > 0) {
        (void)p.at(len / 2);
        // step >= len/512 keeps the discretized state count bounded.
        (void)p.discretizeSwath(len / 64.0);
      }
      F2CPath q = p;
      q.populate(32);
      q.reduce(0.1);
      (void)q.length();
    }
  } catch (const std::exception&) {
  }
  unlink(path.c_str());
  return 0;
}
