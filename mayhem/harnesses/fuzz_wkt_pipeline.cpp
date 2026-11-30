// Fuzzes the planning pipeline on a WKT field: F2CCells::importFromWkt (MULTIPOLYGON) ->
// hg::ConstHL headlands -> sg::BruteForce swaths (fixed angle + best angle under an objective)
// -> sg objectives' computeCost (FieldCoverage on empty swaths = upstream fix ff76e3a) ->
// rp sorters -> pp::PathPlanning with Dubins / Reeds-Shepp turns.
// Layout: 4 parameter bytes (objective/turn kind, op width, turn radius, swath angle), then WKT.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { f2c_fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 4 || size > 4096) return -1;  // the size cap bounds the polygon's point count
  const uint8_t sel = data[0];
  std::string wkt(reinterpret_cast<const char*>(data + 4), size - 4);
  try {
    F2CCells cells;
    cells.importFromWkt(wkt);
    double extent = f2c_extent(cells);
    if (!(extent > 0)) return 0;
    // Robot in metres, as the library's API expects (fields are in a projected CRS).
    double w = f2c_byte_to(data[1], 0.5, 20.0);
    double r = f2c_byte_to(data[2], 0.5, 20.0);
    double angle = f2c_byte_to(data[3], 0.0, M_PI);
    // Performance bound, not a validity check: more than ~64 swaths per sweep makes one exec take
    // seconds under ASan (planning cost grows with the swath count).
    if (extent / w > 64.0) return -1;
    F2CRobot robot(w, w);
    robot.setMinTurningRadius(r);
    robot.setMaxDiffCurv(0.1);

    f2c::hg::ConstHL hl;
    F2CCells no_hl = hl.generateHeadlands(cells, w * ((sel >> 4) & 3));
    f2c::sg::BruteForce bf;
    bf.setStepAngle(M_PI / 8);  // 8 candidate angles instead of 180
    f2c::obj::FieldCoverage fc;
    f2c::obj::NSwath ns;
    f2c::obj::NSwathModified nsm;
    f2c::obj::Overlaps ov;
    f2c::obj::SwathLength sl;
    f2c::obj::SGObjective* objs[] = {&fc, &ns, &nsm, &ov, &sl};
    f2c::obj::SGObjective& obj = *objs[(sel & 7) % 5];

    // Objectives on empty swaths (upstream fix ff76e3a).
    (void)fc.computeCost(cells, F2CSwaths());
    (void)ov.computeCost(cells, F2CSwaths());

    for (size_t i = 0; i < no_hl.size() && i < 4; ++i) {
      F2CCell cell = no_hl.getGeometry(i);
      F2CSwaths swaths = bf.generateSwaths(angle, w, cell);
      (void)fc.computeCost(cell, swaths);
      (void)nsm.computeCost(swaths);
      F2CSwaths best = bf.generateBestSwaths(obj, w, cell);
      (void)obj.computeCost(cells, best);
      if (swaths.size() == 0) continue;
      f2c::rp::SnakeOrder snake;
      f2c::rp::BoustrophedonOrder boustro;
      F2CSwaths sorted = (sel & 8) ? snake.genSortedSwaths(swaths)
                                   : boustro.genSortedSwaths(swaths);
      f2c::pp::PathPlanning pp;
      F2CPath path;
      if (sel & 0x40) {
        f2c::pp::ReedsSheppCurves rs;
        rs.setDiscretization(r / 8);  // default 1 cm makes every turn thousands of states
        path = pp.planPath(robot, sorted, rs);
      } else {
        f2c::pp::DubinsCurves dc;
        dc.setDiscretization(r / 8);
        path = pp.planPath(robot, sorted, dc);
      }
      (void)path.length();
    }
  } catch (const std::exception&) {
  }
  return 0;
}
