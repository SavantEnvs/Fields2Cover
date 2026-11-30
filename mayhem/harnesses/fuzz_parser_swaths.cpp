// Fuzzes f2c::Parser::importSwathsJson / importStripsJson (GeoJSON swaths/strips) and the code
// that consumes swaths: the route sorters and the swath objectives' computeCost (incl. on empty
// swaths, the upstream FieldCoverage::computeCost fix ff76e3a).
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { f2c_fuzz_init(); return 0; }

static void consume_swaths(F2CSwaths swaths, const F2CCells& cells) {
  if (swaths.size() > 256) return;  // keep sorting/cost loops bounded
  (void)swaths.size();
  for (size_t i = 0; i < swaths.size(); ++i) {
    (void)swaths[i].length();
    (void)swaths[i].getWidth();
  }
  f2c::obj::FieldCoverage fc;
  f2c::obj::Overlaps ov;
  f2c::obj::NSwath ns;
  f2c::obj::NSwathModified nsm;
  f2c::obj::SwathLength sl;
  if (!cells.isEmpty()) {
    (void)fc.computeCost(cells, swaths);
    (void)ov.computeCost(cells, swaths);
  }
  (void)ns.computeCost(swaths);
  (void)nsm.computeCost(swaths);
  (void)sl.computeCost(swaths);
  f2c::rp::SnakeOrder snake;
  f2c::rp::BoustrophedonOrder boustro;
  (void)snake.genSortedSwaths(swaths);
  (void)boustro.genSortedSwaths(swaths, 1);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string path = f2c_write_tmp(data, size, ".geojson");
  if (path.empty()) return 0;
  try {
    F2CSwaths swaths = f2c::Parser::importSwathsJson(path);
    F2CCells cells;
    // A cell covering the swaths' bounding box, so the area-based objectives have a field.
    F2CMultiLineString lines;
    for (size_t i = 0; i < swaths.size() && i < 256; ++i) lines.addGeometry(swaths[i].getPath());
    if (lines.size() > 0) {
      OGREnvelope env;
      lines->getEnvelope(&env);
      if (std::isfinite(env.MinX) && std::isfinite(env.MaxX) && std::isfinite(env.MinY) &&
          std::isfinite(env.MaxY) && env.MaxX > env.MinX && env.MaxY > env.MinY) {
        cells = F2CCells(F2CCell(F2CLinearRing({F2CPoint(env.MinX, env.MinY),
            F2CPoint(env.MaxX, env.MinY), F2CPoint(env.MaxX, env.MaxY),
            F2CPoint(env.MinX, env.MaxY), F2CPoint(env.MinX, env.MinY)})));
      }
    }
    consume_swaths(swaths, cells);
  } catch (const std::exception&) {
  }
  try {
    F2CStrips strips = f2c::Parser::importStripsJson(path);
    for (auto& s : strips) {
      (void)s.getName();
      (void)s.getCell().area();
    }
  } catch (const std::exception&) {
  }
  unlink(path.c_str());
  return 0;
}
