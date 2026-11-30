// Fuzzes f2c::Parser::importFieldGml / importGml: the GML field importer (tinyxml2 walk of
// gml:FeatureCollection, the srsName CRS, the OGR polygon parse) and the resulting F2CField.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { f2c_fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string path = f2c_write_tmp(data, size, ".xml");
  if (path.empty()) return 0;
  try {
    F2CField f = f2c::Parser::importFieldGml(path, true);
    (void)f.area();
    (void)f.getCRS();
    F2CCells c = f.getField();
    for (size_t i = 0; i < c.size(); ++i) (void)c.getGeometry(i).area();
    (void)f.getCellsAbsPosition().area();
  } catch (const std::exception&) {
  }
  try {
    F2CFields fs;
    f2c::Parser::importGml(path, fs);
    for (auto& f : fs) (void)f.area();
  } catch (const std::exception&) {
  }
  unlink(path.c_str());
  return 0;
}
