#include "CdbcTest.h"

class BO_TX_BU_ : public CdbcTest {};

TEST_F(BO_TX_BU_, SingleMsgTrans) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BO_TX_BU_ 1234 : a b c d;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_msg_trans, 1);
  EXPECT_EQ(net.msg_trans[0].message_id, 1234);
  EXPECT_EQ(net.msg_trans[0].num_transmitters, 4);
  EXPECT_STREQ(net.msg_trans[0].transmitters[0].name, "a");
  EXPECT_STREQ(net.msg_trans[0].transmitters[1].name, "b");
  EXPECT_STREQ(net.msg_trans[0].transmitters[2].name, "c");
  EXPECT_STREQ(net.msg_trans[0].transmitters[3].name, "d");
}
