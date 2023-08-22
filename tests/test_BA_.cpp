#include "CdbcTest.h"

class BA_ : public CdbcTest {};

TEST_F(BA_, Network) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_ \"BusType\" \"CAN\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.attr_ents.size, 1);
  auto &ba = CDBC_ARR_GET(net.attr_ents, 0);
  EXPECT_EQ(sv(ba.name), "BusType");
  EXPECT_EQ(ba.kind, cdbc_attribute_ent_kind_network);
  EXPECT_EQ(ba.network.value.kind, cdbc_attribute_value_kind_string);
  EXPECT_EQ(sv(ba.network.value.String), "CAN");
}

TEST_F(BA_, Node) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_ \"NmStationAddress\" BU_ ecu 12;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &ba = CDBC_ARR_GET(net.attr_ents, 0);
  EXPECT_EQ(sv(ba.name), "NmStationAddress");
  EXPECT_EQ(ba.kind, cdbc_attribute_ent_kind_node);
  EXPECT_EQ(sv(ba.node.name), "ecu");
  EXPECT_EQ(ba.node.value.kind, cdbc_attribute_value_kind_int);
  EXPECT_EQ(ba.node.value.Int, 12);
}

TEST_F(BA_, Message) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_ \"GenMsgCycleTime\" BO_ 1234 100;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &ba = CDBC_ARR_GET(net.attr_ents, 0);
  EXPECT_EQ(sv(ba.name), "GenMsgCycleTime");
  EXPECT_EQ(ba.kind, cdbc_attribute_ent_kind_message);
  EXPECT_EQ(ba.message.id, 1234);
  EXPECT_EQ(ba.message.value.kind, cdbc_attribute_value_kind_int);
  EXPECT_EQ(ba.message.value.Int, 100);
}

TEST_F(BA_, Signal) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_ \"GenSigStartValue\" SG_ 1234 sig 3.5;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &ba = CDBC_ARR_GET(net.attr_ents, 0);
  EXPECT_EQ(sv(ba.name), "GenSigStartValue");
  EXPECT_EQ(ba.kind, cdbc_attribute_ent_kind_signal);
  EXPECT_EQ(ba.signal.id, 1234);
  EXPECT_EQ(sv(ba.signal.name), "sig");
  EXPECT_EQ(ba.signal.value.kind, cdbc_attribute_value_kind_float);
  EXPECT_EQ(ba.signal.value.Float, 3.5);
}

TEST_F(BA_, EnvVar) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_ \"SomeEnvAttr\" EV_ evname 42;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &ba = CDBC_ARR_GET(net.attr_ents, 0);
  EXPECT_EQ(sv(ba.name), "SomeEnvAttr");
  EXPECT_EQ(ba.kind, cdbc_attribute_ent_kind_env_var);
  EXPECT_EQ(sv(ba.env_var.name), "evname");
  EXPECT_EQ(ba.env_var.value.kind, cdbc_attribute_value_kind_int);
  EXPECT_EQ(ba.env_var.value.Int, 42);
}
