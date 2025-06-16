#include "CdbcTest.h"

class BU_ : public CdbcTest {};

TEST_F(BU_, Single) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_: asdf";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(Net().num_bu_nodes, 1);
  EXPECT_STREQ(Net().bu_nodes[0].name, "asdf");
}

TEST_F(BU_, Multiple) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_: n0\n n1\n n2\n n3";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(Net().num_bu_nodes, 4);
  EXPECT_STREQ(Net().bu_nodes[0].name, "n0");
  EXPECT_STREQ(Net().bu_nodes[1].name, "n1");
  EXPECT_STREQ(Net().bu_nodes[2].name, "n2");
  EXPECT_STREQ(Net().bu_nodes[3].name, "n3");
}

TEST_F(BU_, MultipleMixedTypesOfSpaces) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_: n0\n\tn1\r\nn2\n n3";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(Net().num_bu_nodes, 4);
  EXPECT_STREQ(Net().bu_nodes[0].name, "n0");
  EXPECT_STREQ(Net().bu_nodes[1].name, "n1");
  EXPECT_STREQ(Net().bu_nodes[2].name, "n2");
  EXPECT_STREQ(Net().bu_nodes[3].name, "n3");
}

TEST_F(BU_, None) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(Net().num_bu_nodes, 0);
}

TEST_F(BU_, Missing) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(Net().num_bu_nodes, 0);
}
