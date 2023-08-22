#include "CdbcTest.h"

class SIG_VALTYPE_ : public CdbcTest {};

TEST_F(SIG_VALTYPE_, Single) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "SIG_VALTYPE_ 1234 sig : 1;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.sig_valtypes.size, 1);
  auto &vt = CDBC_ARR_GET(net.sig_valtypes, 0);
  EXPECT_EQ(vt.msg_id, 1234);
  EXPECT_EQ(sv(vt.sig_name), "sig");
  EXPECT_EQ(vt.value, 1);
}
