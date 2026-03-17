#include <stack>

#include "CdbcTest.h"

class BU_ : public CdbcTest {};

struct BuCtx {
  std::vector<std::string_view> nodes;
};

struct NetCtx {
  BuCtx bu;
  void *cur_ctx;
};

void on_bu_begin(void *ctx) {}

void on_node(void *ctx, cdbc_string name) {}

void on_bu_end(void *ctx) {}

static cdbc_network_callbacks cbs = {
    .on_bu_begin = on_bu_begin, .on_node = on_node, .on_bu_end = on_bu_end};

TEST_F(BU_, Single) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_: asdf";
  FromMemory(dbc);
  EXPECT_STREQ(res.errstr, "");
  EXPECT_EQ(net.num_bu_nodes, 1);
  EXPECT_STREQ(net.bu_nodes[0].name, "asdf");
}

TEST_F(BU_, Multiple) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_: n0\n n1\n n2\n n3";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_bu_nodes, 4);
  EXPECT_STREQ(net.bu_nodes[0].name, "n0");
  EXPECT_STREQ(net.bu_nodes[1].name, "n1");
  EXPECT_STREQ(net.bu_nodes[2].name, "n2");
  EXPECT_STREQ(net.bu_nodes[3].name, "n3");
}

TEST_F(BU_, MultipleMixedTypesOfSpaces) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_: n0\n\tn1\r\nn2\n n3";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_bu_nodes, 4);
  EXPECT_STREQ(net.bu_nodes[0].name, "n0");
  EXPECT_STREQ(net.bu_nodes[1].name, "n1");
  EXPECT_STREQ(net.bu_nodes[2].name, "n2");
  EXPECT_STREQ(net.bu_nodes[3].name, "n3");
}

TEST_F(BU_, None) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_bu_nodes, 0);
}

TEST_F(BU_, Missing) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_bu_nodes, 0);
}
