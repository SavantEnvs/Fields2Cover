// Fuzzes cell decomposition and corridor headlands on a WKT field: F2CCells::importFromWkt ->
// decomp::TrapezoidalDecomp / BoustrophedonDecomp::decompose -> hg::CorridorHL::generateHeadlands
// (upstream fix 00c79b0) -> Cells accessors on the results.
// Layout: 3 parameter bytes (decomposer/mode, split angle, corridor width), then WKT.
#include "fuzz_common.h"
#if __has_include("fields2cover/headland_generator/corridor_headland.h")
#include "fields2cover/headland_generator/corridor_headland.h"
#define F2C_FUZZ_HAVE_CORRIDOR 1
#endif

extern "C" int LLVMFuzzerInitialize(int*, char***) { f2c_fuzz_init(); return 0; }

static void touch(const F2CCells& cells) {
  (void)cells.area();
  for (size_t i = 0; i < cells.size(); ++i) {
    F2CCell c = cells.getGeometry(i);
    (void)c.area();
    for (size_t j = 0; j < c.size(); ++j) (void)c.getInteriorRing(j).length();
  }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 3 || size > 2048) return -1;  // the size cap bounds the polygon's point count
  const uint8_t sel = data[0];
  std::string wkt(reinterpret_cast<const char*>(data + 3), size - 3);
  try {
    F2CCells cells;
    cells.importFromWkt(wkt);
    double extent = f2c_extent(cells);
    if (!(extent > 0)) return 0;
    double angle = f2c_byte_to(data[1], 0.0, M_PI);
    double w = extent * f2c_byte_to(data[2], 1.0 / 256.0, 0.25);
    F2CCells dec;
    if (sel & 1) {
      f2c::decomp::BoustrophedonDecomp d;
      d.setSplitAngle(angle);
      dec = d.decompose(cells);
    } else {
      f2c::decomp::TrapezoidalDecomp d;
      d.setSplitAngle(angle);
      dec = d.decompose(cells);
    }
    touch(dec);
#ifdef F2C_FUZZ_HAVE_CORRIDOR
    f2c::hg::CorridorHL corridor;
    F2CCells no_hl = corridor.generateHeadlands(dec, w);
    touch(no_hl);
#endif
    f2c::hg::ConstHL hl;
    touch(hl.generateHeadlands(dec, w));
    f2c::obj::NSwathModified nsm;
    f2c::sg::BruteForce bf;
    for (size_t i = 0; i < dec.size() && i < 4; ++i) {
      F2CSwaths s = bf.generateSwaths(angle, w * 4, dec.getGeometry(i));
      (void)nsm.computeCost(dec.getGeometry(i), s);
    }
  } catch (const std::exception&) {
  }
  return 0;
}
