#include "CdbcTest.h"

class SIG_GROUP_ : public CdbcTest {};

TEST_F(SIG_GROUP_, SingleSignal) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "SIG_GROUP_ 1234 grp 1 : sig0;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.sig_groups.size, 1);
  auto &grp = CDBC_ARR_GET(net.sig_groups, 0);
  EXPECT_EQ(grp.msg_id, 1234);
  EXPECT_EQ(sv(grp.name), "grp");
  EXPECT_EQ(grp.reps, 1);
  EXPECT_EQ(grp.signal_names.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(grp.signal_names, 0)), "sig0");
}

TEST_F(SIG_GROUP_, MultipleSignals) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "SIG_GROUP_ 1234 grp 2 : sig0 sig1 sig2;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &grp = CDBC_ARR_GET(net.sig_groups, 0);
  EXPECT_EQ(grp.reps, 2);
  EXPECT_EQ(grp.signal_names.size, 3);
  EXPECT_EQ(sv(CDBC_ARR_GET(grp.signal_names, 0)), "sig0");
  EXPECT_EQ(sv(CDBC_ARR_GET(grp.signal_names, 1)), "sig1");
  EXPECT_EQ(sv(CDBC_ARR_GET(grp.signal_names, 2)), "sig2");
}
