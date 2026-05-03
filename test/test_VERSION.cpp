#include <string_view>

#include "CdbcTest.h"

using namespace std::literals;

class VERSION : public CdbcTest {};

void on_network_before_version(void *network_ctx, void **version_ctx) {
  *version_ctx = network_ctx;
}

void on_version(void *ctx, struct cdbc_string version) {
  *static_cast<cdbc_string *>(ctx) = version;
}

static struct cdbc_network_callbacks cbs{.on_network_before_version =
                                             on_network_before_version,
                                         .on_version = on_version};

TEST_F(VERSION, Simple) {
  const char *dbc = "VERSION \"1.0.0\"\n";
  cdbc_string ver;
  EXPECT_EQ(FromMemory(dbc, &ver, &cbs), cdbc_NS_);
  EXPECT_EQ((std::string_view{ver.data, ver.len}), "1.0.0"sv);
}

TEST_F(VERSION, RandomSpaces) {
  const char *dbc = "VERSION \t \"1.0.0\"\r";
  cdbc_string ver;
  EXPECT_EQ(FromMemory(dbc, &ver, &cbs), cdbc_NS_);
  EXPECT_EQ((std::string_view{ver.data, ver.len}), "1.0.0");
}

TEST_F(VERSION, EmptyVersionString) {
  const char *dbc = "VERSION \"\"";
  cdbc_string ver;
  EXPECT_EQ(FromMemory(dbc, &ver, &cbs), cdbc_NS_);
  EXPECT_EQ((std::string_view{ver.data, ver.len}), "");
}

TEST_F(VERSION, NoVersion) {
  const char *dbc = "";
  cdbc_string ver;
  EXPECT_EQ(FromMemory(dbc, &ver, &cbs), cdbc_VERSION);
}
