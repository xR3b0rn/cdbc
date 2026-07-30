#include "CdbcTest.h"

class BO_TX_BU_ : public CdbcTest {};

TEST_F(BO_TX_BU_, SingleMsgTrans) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BO_TX_BU_ 1234 : a,b,c,d;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.msg_trans.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(net.msg_trans, 0).message_id, 1234);
  EXPECT_EQ(CDBC_ARR_GET(net.msg_trans, 0).transmitters.size, 4);
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.msg_trans, 0).transmitters, 0)),
            "a");
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.msg_trans, 0).transmitters, 1)),
            "b");
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.msg_trans, 0).transmitters, 2)),
            "c");
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.msg_trans, 0).transmitters, 3)),
            "d");
}
