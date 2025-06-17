#include "CdbcTest.h"

class EV_ : public CdbcTest {};

TEST_F(EV_, SignleEV_) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
      "EV_ evname : 1 [5|10] \"m/s\" 8.8 1234 DUMMY_NODE_VECTOR8001 "
      " a, b, c, d; \n ";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_env_vars, 1);
  EXPECT_STREQ("evname", net.env_vars[0].name);
  EXPECT_EQ(net.env_vars[0].type, cdbc_env_var_type_float);
  EXPECT_EQ(net.env_vars[0].minimum, 5.);
  EXPECT_EQ(net.env_vars[0].maximum, 10.);
  EXPECT_STREQ("m/s", net.env_vars[0].unit);
  EXPECT_EQ(net.env_vars[0].init_val, 8.8);
  EXPECT_EQ(net.env_vars[0].id, 1234);
  EXPECT_EQ(net.env_vars[0].access_type,
            cdbc_env_var_access_type_DUMMY_NODE_VECTOR8001);
  EXPECT_EQ(net.env_vars[0].num_access_nodes, 4);
  EXPECT_STREQ(net.env_vars[0].access_nodes[0].name, "a");
  EXPECT_STREQ(net.env_vars[0].access_nodes[1].name, "b");
  EXPECT_STREQ(net.env_vars[0].access_nodes[2].name, "c");
  EXPECT_STREQ(net.env_vars[0].access_nodes[3].name, "d");
}
