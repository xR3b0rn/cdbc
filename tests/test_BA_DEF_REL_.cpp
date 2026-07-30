#include "CdbcTest.h"

class BA_DEF_REL_ : public CdbcTest {};

TEST_F(BA_DEF_REL_, SignalRelationInt) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_REL_ BU_SG_REL_ \"SigTimeoutTime\" INT 0 65535;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.attr_relation_definitions.size, 1);
  auto &def = CDBC_ARR_GET(net.attr_relation_definitions, 0);
  EXPECT_EQ(def.relation_kind, cdbc_attribute_relation_kind_BU_SG_REL_);
  EXPECT_EQ(sv(def.name), "SigTimeoutTime");
  EXPECT_EQ(def.value_type.kind, cdbc_value_type_variant_kind_int);
  EXPECT_EQ(def.value_type.Int.minimum, 0);
  EXPECT_EQ(def.value_type.Int.maximum, 65535);
}

TEST_F(BA_DEF_REL_, MessageRelationEnum) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
      "BA_DEF_REL_ BU_BO_REL_ \"MsgProject\" ENUM \"A\",\"B\",\"C\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &def = CDBC_ARR_GET(net.attr_relation_definitions, 0);
  EXPECT_EQ(def.relation_kind, cdbc_attribute_relation_kind_BU_BO_REL_);
  EXPECT_EQ(sv(def.name), "MsgProject");
  EXPECT_EQ(def.value_type.kind, cdbc_value_type_variant_kind_enum);
  EXPECT_EQ(def.value_type.Enum.enums.size, 3);
  EXPECT_EQ(sv(CDBC_ARR_GET(def.value_type.Enum.enums, 0).value), "A");
  EXPECT_EQ(sv(CDBC_ARR_GET(def.value_type.Enum.enums, 1).value), "B");
  EXPECT_EQ(sv(CDBC_ARR_GET(def.value_type.Enum.enums, 2).value), "C");
}

TEST_F(BA_DEF_REL_, EnvVarRelationString) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
      "BA_DEF_REL_ BU_EV_REL_ \"EnvRelAttr\" STRING;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &def = CDBC_ARR_GET(net.attr_relation_definitions, 0);
  EXPECT_EQ(def.relation_kind, cdbc_attribute_relation_kind_BU_EV_REL_);
  EXPECT_EQ(sv(def.name), "EnvRelAttr");
  EXPECT_EQ(def.value_type.kind, cdbc_value_type_variant_kind_string);
}

TEST_F(BA_DEF_REL_, DefaultSharesAttributeDefaultArray) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_REL_ BU_SG_REL_ \"SigTimeoutTime\" INT 0 65535;\n"
                    "BA_DEF_DEF_REL_ \"SigTimeoutTime\" 0;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.attr_defaults.size, 1);
  auto &def = CDBC_ARR_GET(net.attr_defaults, 0);
  EXPECT_EQ(sv(def.name), "SigTimeoutTime");
  EXPECT_EQ(def.value.kind, cdbc_attribute_value_kind_int);
  EXPECT_EQ(def.value.Int, 0);
}

TEST_F(BA_DEF_REL_, InterleavedWithRegularAttributeSections) {
  // Mirrors real-world files (e.g. cantools' BU_BO_REL_.dbc) where a
  // relation statement is emitted between two regular BA_DEF_/BA_DEF_DEF_
  // statements instead of being grouped by kind.
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_ BO_ \"GenMsgCycleTime\" INT 0 65535;\n"
                    "BA_DEF_DEF_ \"GenMsgCycleTime\" 0;\n"
                    "BA_DEF_REL_ BU_BO_REL_ \"MsgProject\" ENUM \"A\",\"B\";\n"
                    "BA_DEF_DEF_REL_ \"MsgProject\" \"A\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.attr_definitions.size, 1);
  EXPECT_EQ(net.attr_relation_definitions.size, 1);
  EXPECT_EQ(net.attr_defaults.size, 2);
}

TEST_F(BA_DEF_REL_, BA_REL_Signal) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_REL_ \"SigTimeoutTime\" BU_SG_REL_ ECU2 SG_ 82 "
                    "signal_1 6000;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.attr_relation_ents.size, 1);
  auto &rel = CDBC_ARR_GET(net.attr_relation_ents, 0);
  EXPECT_EQ(sv(rel.name), "SigTimeoutTime");
  EXPECT_EQ(rel.relation_kind, cdbc_attribute_relation_kind_BU_SG_REL_);
  EXPECT_EQ(sv(rel.node_name), "ECU2");
  EXPECT_EQ(rel.sg.msg_id, 82);
  EXPECT_EQ(sv(rel.sg.sig_name), "signal_1");
  EXPECT_EQ(rel.sg.value.kind, cdbc_attribute_value_kind_int);
  EXPECT_EQ(rel.sg.value.Int, 6000);
}

TEST_F(BA_DEF_REL_, BA_REL_Message) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_REL_ \"MsgProject\" BU_BO_REL_ ECU1 1 2;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &rel = CDBC_ARR_GET(net.attr_relation_ents, 0);
  EXPECT_EQ(sv(rel.name), "MsgProject");
  EXPECT_EQ(rel.relation_kind, cdbc_attribute_relation_kind_BU_BO_REL_);
  EXPECT_EQ(sv(rel.node_name), "ECU1");
  EXPECT_EQ(rel.bo.msg_id, 1);
  EXPECT_EQ(rel.bo.value.kind, cdbc_attribute_value_kind_int);
  EXPECT_EQ(rel.bo.value.Int, 2);
}

TEST_F(BA_DEF_REL_, BA_REL_EnvVar) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_REL_ \"EnvRelAttr\" BU_EV_REL_ ECU1 evname 42;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &rel = CDBC_ARR_GET(net.attr_relation_ents, 0);
  EXPECT_EQ(sv(rel.name), "EnvRelAttr");
  EXPECT_EQ(rel.relation_kind, cdbc_attribute_relation_kind_BU_EV_REL_);
  EXPECT_EQ(sv(rel.node_name), "ECU1");
  EXPECT_EQ(sv(rel.ev.name), "evname");
  EXPECT_EQ(rel.ev.value.kind, cdbc_attribute_value_kind_int);
  EXPECT_EQ(rel.ev.value.Int, 42);
}
