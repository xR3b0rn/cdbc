#include <string_view>

#include "CdbcTest.h"

using namespace std::literals;

class VERSION : public CdbcTest {};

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
