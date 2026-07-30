#include "CdbcTest.h"

class EV_ : public CdbcTest {};

TEST_F(EV_, SignleEV_) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
      "EV_ evname : 1 [5|10] \"m/s\" 8.8 1234 DUMMY_NODE_VECTOR8001 "
      " a, b, c, d; \n ";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.env_vars.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.env_vars, 0).name), "evname");
  EXPECT_EQ(CDBC_ARR_GET(net.env_vars, 0).type, cdbc_env_var_type_float);
  EXPECT_EQ(CDBC_ARR_GET(net.env_vars, 0).minimum, 5.);
  EXPECT_EQ(CDBC_ARR_GET(net.env_vars, 0).maximum, 10.);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.env_vars, 0).unit), "m/s");
  EXPECT_EQ(CDBC_ARR_GET(net.env_vars, 0).init_val, 8.8);
  EXPECT_EQ(CDBC_ARR_GET(net.env_vars, 0).id, 1234);
  EXPECT_EQ(CDBC_ARR_GET(net.env_vars, 0).access_type,
            cdbc_env_var_access_type_DUMMY_NODE_VECTOR8001);
  EXPECT_EQ(CDBC_ARR_GET(net.env_vars, 0).access_nodes.size, 4);
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.env_vars, 0).access_nodes, 0)),
            "a");
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.env_vars, 0).access_nodes, 1)),
            "b");
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.env_vars, 0).access_nodes, 2)),
            "c");
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.env_vars, 0).access_nodes, 3)),
            "d");
}
