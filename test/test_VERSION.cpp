#include "CdbcTest.h"

class VERSION : public CdbcTest {};

TEST_F(VERSION, Simple) {
  const char *dbc = "VERSION \"1.0.0\"\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_NS_);
  EXPECT_STREQ(Net().version.version, "1.0.0");
}

TEST_F(VERSION, RandomSpaces) {
  const char *dbc = "VERSION \t \"1.0.0\"\r";
  EXPECT_EQ(FromMemory(dbc), cdbc_NS_);
  EXPECT_STREQ(Net().version.version, "1.0.0");
}

TEST_F(VERSION, EmptyVersionString) {
  const char *dbc = "VERSION \"\"";
  EXPECT_EQ(FromMemory(dbc), cdbc_NS_);
  EXPECT_STREQ(Net().version.version, "");
}

TEST_F(VERSION, NoVersion) {
  const char *dbc = "";
  EXPECT_EQ(FromMemory(dbc), cdbc_VERSION);
}
