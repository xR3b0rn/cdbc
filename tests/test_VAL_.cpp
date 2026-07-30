#include "CdbcTest.h"

class VAL_ : public CdbcTest {};

TEST_F(VAL_, Signal) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "VAL_ 1234 sig 0 \"off\" 1 \"on\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.val_descs.size, 1);
  auto &val = CDBC_ARR_GET(net.val_descs, 0);
  EXPECT_EQ(val.kind, cdbc_value_description_kind_signal);
  EXPECT_EQ(val.signal.id, 1234);
  EXPECT_EQ(sv(val.signal.name), "sig");
  EXPECT_EQ(val.signal.descs.size, 2);
  EXPECT_EQ(CDBC_ARR_GET(val.signal.descs, 0).value, 0);
  EXPECT_EQ(sv(CDBC_ARR_GET(val.signal.descs, 0).desc), "off");
  EXPECT_EQ(CDBC_ARR_GET(val.signal.descs, 1).value, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(val.signal.descs, 1).desc), "on");
}

TEST_F(VAL_, EnvVar) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "VAL_ evname 0 \"disabled\" 1 \"enabled\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.val_descs.size, 1);
  auto &val = CDBC_ARR_GET(net.val_descs, 0);
  EXPECT_EQ(val.kind, cdbc_value_description_kind_env_var);
  EXPECT_EQ(sv(val.env_var.name), "evname");
  EXPECT_EQ(val.env_var.descs.size, 2);
  EXPECT_EQ(CDBC_ARR_GET(val.env_var.descs, 0).value, 0);
  EXPECT_EQ(sv(CDBC_ARR_GET(val.env_var.descs, 0).desc), "disabled");
  EXPECT_EQ(CDBC_ARR_GET(val.env_var.descs, 1).value, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(val.env_var.descs, 1).desc), "enabled");
}
