#include <string_view>

#include "CdbcTest.h"

using namespace std::literals;

class VERSION : public CdbcTest {};

void *get_version_ctx(void *network_ctx) { return network_ctx; }

void on_version(void *ctx, const struct cdbc_string *version) {
  *static_cast<cdbc_string *>(ctx) = *version;
}

static struct cdbc_callbacks cbs{
    .network = {.get_version_ctx = get_version_ctx},
    .version = {.cb = on_version}};

TEST_F(VERSION, Simple) {
  const char *dbc = "VERSION \"1.0.0\"\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ((std::string_view{net.version.data, net.version.len}), "1.0.0"sv);
}

TEST_F(VERSION, RandomSpaces) {
  const char *dbc = "VERSION \t \"1.0.0\"\r";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ((std::string_view{net.version.data, net.version.len}), "1.0.0");
}

TEST_F(VERSION, EmptyVersionString) {
  const char *dbc = "VERSION \"\"";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ((std::string_view{net.version.data, net.version.len}), "");
}

TEST_F(VERSION, NoVersion) {
  const char *dbc = "";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
}
