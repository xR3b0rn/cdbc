#include "CdbcTest.h"

class BO_SG_ : public CdbcTest {};

TEST_F(BO_SG_, NoMsg) {
  const char *dbc = "VERSION \"\"\nNS_:\n\nBS_:\nBU_:\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.msgs.size, 0);
}

TEST_F(BO_SG_, MsgWithouSignals) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BO_ 1234 asdf : 8 trans\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.msgs.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 0).sigs.size, 0);
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 0).id, 1234);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.msgs, 0).name), "asdf");
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 0).message_size, 8);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.msgs, 0).transmitter), "trans");
}

TEST_F(BO_SG_, MsgMultipleSignals) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BO_ 1234 asdf : 8 trans\n"
                    " SG_ sig0:5|10@1-(1,0)[-1|1]\"m/s\"a,b,c,d"
                    " SG_ sig1 M : 5|10@1+ (1,0) [-1|1] \"m/s\" a, b, c,d"
                    " SG_ sig2 m4:5|10@0-(1,0)[-1|1]\"m/s\"a, b, c,d";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.msgs.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 0).sigs.size, 3);
  cdbc_signal *sig0 = &CDBC_ARR_GET(CDBC_ARR_GET(net.msgs, 0).sigs, 0);
  cdbc_signal *sig1 = &CDBC_ARR_GET(CDBC_ARR_GET(net.msgs, 0).sigs, 1);
  cdbc_signal *sig2 = &CDBC_ARR_GET(CDBC_ARR_GET(net.msgs, 0).sigs, 2);
  EXPECT_EQ(sv(sig0->name), "sig0");
  EXPECT_EQ(sig0->mux_indicator, '\0');
  EXPECT_EQ(sig0->start_bit, 5);
  EXPECT_EQ(sig0->bit_size, 10);
  EXPECT_EQ(sig0->byte_order, cdbc_LittleEndian);
  EXPECT_EQ(sig0->value_type, cdbc_Signed);
  EXPECT_EQ(sig0->factor, 1.);
  EXPECT_EQ(sig0->offset, 0.);
  EXPECT_EQ(sig0->minimum, -1.);
  EXPECT_EQ(sig0->maximum, 1.);
  EXPECT_EQ(sv(sig0->unit), "m/s");
  EXPECT_EQ(sig0->receivers.size, 4);
  EXPECT_EQ(sv(CDBC_ARR_GET(sig0->receivers, 0)), "a");
  EXPECT_EQ(sv(CDBC_ARR_GET(sig0->receivers, 1)), "b");
  EXPECT_EQ(sv(CDBC_ARR_GET(sig0->receivers, 2)), "c");
  EXPECT_EQ(sv(CDBC_ARR_GET(sig0->receivers, 3)), "d");
  EXPECT_EQ(sig0->is_multiplexor, false);
  EXPECT_EQ(sig1->mux_indicator, 'M');
  EXPECT_EQ(sig1->is_multiplexor, false);
  EXPECT_EQ(sig1->value_type, cdbc_Unsigned);
  EXPECT_EQ(sig2->mux_indicator, 'm');
  EXPECT_EQ(sig2->mux_switch_value, 4);
  EXPECT_EQ(sig2->is_multiplexor, false);
  EXPECT_EQ(sig2->byte_order, cdbc_BigEndian);
}

TEST_F(BO_SG_, ExtendedMultiplexorSignal) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BO_ 1234 asdf : 8 trans\n"
                    " SG_ sw M : 0|8@1+ (1,0) [0|0] \"\" rx"
                    " SG_ sig m2M : 8|8@1+ (1,0) [0|0] \"\" rx"
                    " SG_ nested m0 : 16|8@1+ (1,0) [0|0] \"\" rx";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.msgs.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 0).sigs.size, 3);
  cdbc_signal *sw = &CDBC_ARR_GET(CDBC_ARR_GET(net.msgs, 0).sigs, 0);
  cdbc_signal *sig = &CDBC_ARR_GET(CDBC_ARR_GET(net.msgs, 0).sigs, 1);
  cdbc_signal *nested = &CDBC_ARR_GET(CDBC_ARR_GET(net.msgs, 0).sigs, 2);
  EXPECT_EQ(sw->mux_indicator, 'M');
  EXPECT_EQ(sw->is_multiplexor, false);
  EXPECT_EQ(sig->mux_indicator, 'm');
  EXPECT_EQ(sig->mux_switch_value, 2);
  EXPECT_EQ(sig->is_multiplexor, true);
  EXPECT_EQ(nested->mux_indicator, 'm');
  EXPECT_EQ(nested->mux_switch_value, 0);
  EXPECT_EQ(nested->is_multiplexor, false);
}

TEST_F(BO_SG_, MultipleMsgsNoSignals) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BO_ 1234 asdf1 : 8 trans\n"
                    "BO_ 4321 asdf2 : 8 trans\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.msgs.size, 2);
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 0).sigs.size, 0);
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 0).id, 1234);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.msgs, 0).name), "asdf1");
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 0).message_size, 8);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.msgs, 0).transmitter), "trans");
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 1).sigs.size, 0);
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 1).id, 4321);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.msgs, 1).name), "asdf2");
  EXPECT_EQ(CDBC_ARR_GET(net.msgs, 1).message_size, 8);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.msgs, 1).transmitter), "trans");
}
