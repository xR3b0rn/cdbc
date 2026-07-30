#include "CdbcTest.h"

class SG_MUL_VAL_ : public CdbcTest {};

TEST_F(SG_MUL_VAL_, SingleRange) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "SG_MUL_VAL_ 1234 sig switch 8-8;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.sig_mux_vals.size, 1);
  auto &val = CDBC_ARR_GET(net.sig_mux_vals, 0);
  EXPECT_EQ(val.msg_id, 1234);
  EXPECT_EQ(sv(val.sig_name), "sig");
  EXPECT_EQ(sv(val.switch_name), "switch");
  EXPECT_EQ(val.ranges.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(val.ranges, 0).from, 8);
  EXPECT_EQ(CDBC_ARR_GET(val.ranges, 0).to, 8);
}

TEST_F(SG_MUL_VAL_, MultipleRanges) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "SG_MUL_VAL_ 1234 sig switch 8-8, 16-16, 24-24;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &val = CDBC_ARR_GET(net.sig_mux_vals, 0);
  EXPECT_EQ(val.ranges.size, 3);
  EXPECT_EQ(CDBC_ARR_GET(val.ranges, 0).from, 8);
  EXPECT_EQ(CDBC_ARR_GET(val.ranges, 0).to, 8);
  EXPECT_EQ(CDBC_ARR_GET(val.ranges, 1).from, 16);
  EXPECT_EQ(CDBC_ARR_GET(val.ranges, 1).to, 16);
  EXPECT_EQ(CDBC_ARR_GET(val.ranges, 2).from, 24);
  EXPECT_EQ(CDBC_ARR_GET(val.ranges, 2).to, 24);
}
