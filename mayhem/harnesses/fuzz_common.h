// Shared helpers for the Fields2Cover fuzz harnesses.
#pragma once
#include <cpl_error.h>
#include <unistd.h>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include "fields2cover.h"

// GDAL prints parse errors to stderr; keep the fuzzer output readable.
static inline void f2c_fuzz_init() { CPLSetErrorHandler(CPLQuietErrorHandler); }

// Every f2c importer takes a file path: write the input to a fresh file in $TMPDIR (or /tmp),
// named with the extension the format uses. Returns "" on failure. The caller unlinks it.
static inline std::string f2c_write_tmp(const uint8_t* data, size_t size, const char* suffix) {
  const char* dir = getenv("TMPDIR");
  std::string tmpl = std::string(dir && *dir ? dir : "/tmp") + "/f2c_fuzz_XXXXXX" + suffix;
  std::string buf = tmpl;
  int fd = mkstemps(&buf[0], static_cast<int>(strlen(suffix)));
  if (fd < 0) return "";
  size_t off = 0;
  while (off < size) {
    ssize_t n = write(fd, data + off, size - off);
    if (n <= 0) { close(fd); unlink(buf.c_str()); return ""; }
    off += static_cast<size_t>(n);
  }
  close(fd);
  return buf;
}

// Maps a byte to a finite positive scale in [lo, hi].
static inline double f2c_byte_to(uint8_t b, double lo, double hi) {
  return lo + (hi - lo) * (static_cast<double>(b) / 255.0);
}

// Largest side of the envelope of a geometry; 0 for empty/invalid.
template <class G>
static inline double f2c_extent(const G& g) {
  if (g.isEmpty()) return 0.0;
  OGREnvelope env;
  g->getEnvelope(&env);
  double e = std::max(env.MaxX - env.MinX, env.MaxY - env.MinY);
  return std::isfinite(e) ? e : 0.0;
}
