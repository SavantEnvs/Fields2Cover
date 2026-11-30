// Fuzzes f2c::Parser::importJson / importCellJson: the GeoJSON field/cell importer
// (nlohmann::json walk, ring/point extraction) and the F2CField/F2CCell it builds.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { f2c_fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string path = f2c_write_tmp(data, size, ".json");
  if (path.empty()) return 0;
  try {
    F2CFields fs;
    f2c::Parser::importJson(path, fs);
    for (auto& f : fs) {
      (void)f.area();
      (void)f.getField().exportToWkt();
    }
  } catch (const std::exception&) {
  }
  try {
    F2CCell c = f2c::Parser::importCellJson(path);
    (void)c.area();
    (void)c.size();
    if (c.size() > 0) (void)c.getExteriorRing().length();
  } catch (const std::exception&) {
  }
  unlink(path.c_str());
  return 0;
}
