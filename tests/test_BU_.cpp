#include "CdbcTest.h"

class BU_ : public CdbcTest {};

TEST_F(BU_, Single) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_: asdf";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_STREQ(res.errstr, "");
  EXPECT_EQ(net.bu_nodes.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.bu_nodes, 0)), "asdf");
}

TEST_F(BU_, Multiple) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_: n0\n n1\n n2\n n3";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.bu_nodes.size, 4);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.bu_nodes, 0)), "n0");
  EXPECT_EQ(sv(CDBC_ARR_GET(net.bu_nodes, 1)), "n1");
  EXPECT_EQ(sv(CDBC_ARR_GET(net.bu_nodes, 2)), "n2");
  EXPECT_EQ(sv(CDBC_ARR_GET(net.bu_nodes, 3)), "n3");
}

TEST_F(BU_, MultipleMixedTypesOfSpaces) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_: n0\n\tn1\r\nn2\n n3";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.bu_nodes.size, 4);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.bu_nodes, 0)), "n0");
  EXPECT_EQ(sv(CDBC_ARR_GET(net.bu_nodes, 1)), "n1");
  EXPECT_EQ(sv(CDBC_ARR_GET(net.bu_nodes, 2)), "n2");
  EXPECT_EQ(sv(CDBC_ARR_GET(net.bu_nodes, 3)), "n3");
}

TEST_F(BU_, None) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.bu_nodes.size, 0);
}
