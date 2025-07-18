#include "CdbcTest.h"

class BO_SG_ : public CdbcTest {};

static struct cdbc_message nomsg{.id = 0,
                                 .name = "nomsg",
                                 .message_size = 0,
                                 .transmitter = {.name = "trans0"}};

TEST_F(BO_SG_, NoMsg) {
  const char *dbc = "VERSION \"\"\nNS_:\n\nBS_:\nBU_:\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_msgs, 0);
}

TEST_F(BO_SG_, MsgWithouSignals) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BO_ 1234 asdf : 8 trans\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_msgs, 1);
  EXPECT_EQ(net.msgs[0].num_sigs, 0);
  EXPECT_EQ(net.msgs[0].id, 1234);
  EXPECT_STREQ(net.msgs[0].name, "asdf");
  EXPECT_EQ(net.msgs[0].message_size, 8);
  EXPECT_STREQ(net.msgs[0].transmitter.name, "trans");
}

TEST_F(BO_SG_, MsgMultipleSignals) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BO_ 1234 asdf : 8 trans\n"
                    " SG_ sig0:5|10@1-(1,0)[-1|1]\"m/s\"a,b,c,d"
                    " SG_ sig1 M : 5|10@1+ (1,0) [-1|1] \"m/s\" a, b, c,d"
                    " SG_ sig2 m4:5|10@0-(1,0)[-1|1]\"m/s\"a, b, c,d";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_msgs, 1);
  EXPECT_EQ(net.msgs[0].num_sigs, 3);
  cdbc_signal *sig0 = &net.msgs[0].sigs[0];
  cdbc_signal *sig1 = &net.msgs[0].sigs[1];
  cdbc_signal *sig2 = &net.msgs[0].sigs[2];
  EXPECT_STREQ(sig0->name, "sig0");
  EXPECT_EQ(sig0->mux_indicator, '\0');
  EXPECT_EQ(sig0->start_bit, 5);
  EXPECT_EQ(sig0->bit_size, 10);
  EXPECT_EQ(sig0->byte_order, cdbc_LittleEndian);
  EXPECT_EQ(sig0->value_type, cdbc_Signed);
  EXPECT_EQ(sig0->factor, 1.);
  EXPECT_EQ(sig0->offset, 0.);
  EXPECT_EQ(sig0->minimum, -1.);
  EXPECT_EQ(sig0->maximum, 1.);
  EXPECT_STREQ(sig0->unit, "m/s");
  EXPECT_EQ(sig0->num_receivers, 4);
  cdbc_node *recv0 = &sig0->receivers[0];
  cdbc_node *recv1 = &sig0->receivers[1];
  cdbc_node *recv2 = &sig0->receivers[2];
  cdbc_node *recv3 = &sig0->receivers[3];
  EXPECT_STREQ(recv0->name, "a");
  EXPECT_STREQ(recv1->name, "b");
  EXPECT_STREQ(recv2->name, "c");
  EXPECT_STREQ(recv3->name, "d");
  EXPECT_EQ(sig1->mux_indicator, 'M');
  EXPECT_EQ(sig1->value_type, cdbc_Unsigned);
  EXPECT_EQ(sig2->mux_indicator, 'm');
  EXPECT_EQ(sig2->mux_switch_value, 4);
  EXPECT_EQ(sig2->byte_order, cdbc_BigEndian);
}

TEST_F(BO_SG_, MultipleMsgsNoSignals) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BO_ 1234 asdf1 : 8 trans\n"
                    "BO_ 4321 asdf2 : 8 trans\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.num_msgs, 2);
  EXPECT_EQ(net.msgs[0].num_sigs, 0);
  EXPECT_EQ(net.msgs[0].id, 1234);
  EXPECT_STREQ(net.msgs[0].name, "asdf1");
  EXPECT_EQ(net.msgs[0].message_size, 8);
  EXPECT_STREQ(net.msgs[0].transmitter.name, "trans");
  EXPECT_EQ(net.msgs[1].num_sigs, 0);
  EXPECT_EQ(net.msgs[1].id, 4321);
  EXPECT_STREQ(net.msgs[1].name, "asdf2");
  EXPECT_EQ(net.msgs[1].message_size, 8);
  EXPECT_STREQ(net.msgs[1].transmitter.name, "trans");
}
