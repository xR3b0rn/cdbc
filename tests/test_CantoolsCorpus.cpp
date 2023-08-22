#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "CdbcTest.h"

namespace fs = std::filesystem;

namespace {

// Real-world DBC files from the cantools corpus that exercise grammar cdbc
// does not implement (yet), or data outside the range its schema stores:
//  - BA_DEF_REL_/BA_DEF_DEF_REL_ with a BU_BO_REL_ etc. subject: relation
//    attribute definitions between two objects (e.g. node<->message). cdbc's
//    grammar has no production for this DBC extension.
//  - "m2M"-style signal muxing: a signal that is itself multiplexed and also
//    a multiplexor for further signals (cascaded/extended multiplexing).
//  - INT-typed BA_DEF_ bounds written in scientific notation outside the
//    int64_t range (e.g. "-9.22337203685478E+018"); cdbc's INT variant
//    stores bounds as int64_t.
const std::set<std::string> &KnownUnsupported() {
  static const std::set<std::string> files = {
      "attributes_relation.dbc",
      "BU_BO_REL_.dbc",
      "BU_BO_REL_Message.dbc",
      "foobar.dbc",
      "issue_784.dbc",
      "issue_168.DBC",
      "issue_184_extended_mux_cascaded.dbc",
      "multiplex_2.dbc",
      "big_numbers.dbc",
  };
  return files;
}

std::string ReadFile(const fs::path &path) {
  std::ifstream f(path, std::ios::binary);
  std::ostringstream ss;
  ss << f.rdbuf();
  return ss.str();
}

std::vector<fs::path> CollectDbcFiles() {
  std::vector<fs::path> files;
  for (auto &entry : fs::directory_iterator(CDBC_CANTOOLS_CORPUS_DIR)) {
    if (!entry.is_regular_file()) {
      continue;
    }
    std::string ext = entry.path().extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                    [](unsigned char c) { return std::tolower(c); });
    if (ext == ".dbc") {
      files.push_back(entry.path());
    }
  }
  std::sort(files.begin(), files.end());
  return files;
}

std::string SanitizeTestName(const fs::path &path) {
  std::string name = path.filename().string();
  std::replace_if(
      name.begin(), name.end(),
      [](unsigned char c) { return !std::isalnum(c); }, '_');
  return name;
}

}  // namespace

class CantoolsCorpus : public CdbcTest,
                       public testing::WithParamInterface<fs::path> {};

TEST_P(CantoolsCorpus, Parses) {
  const fs::path &path = GetParam();
  std::string dbc = ReadFile(path);
  int result = FromMemory(dbc.c_str());
  bool known_unsupported = KnownUnsupported().count(path.filename().string());
  if (!known_unsupported) {
    EXPECT_EQ(result, cdbc_OK) << path.filename().string() << ": "
                               << res.errstr;
  } else {
    EXPECT_NE(result, cdbc_OK)
        << path.filename().string()
        << " now parses successfully -- remove it from KnownUnsupported()";
  }
}

INSTANTIATE_TEST_SUITE_P(DbcFiles, CantoolsCorpus,
                         testing::ValuesIn(CollectDbcFiles()),
                         [](const testing::TestParamInfo<fs::path> &info) {
                           return SanitizeTestName(info.param);
                         });
