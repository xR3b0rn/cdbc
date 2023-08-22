#include "CdbcTest.h"

class BA_DEF_ : public CdbcTest {};

TEST_F(BA_DEF_, NetworkInt) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_ \"TheNetworkAttribute\" INT 0 100;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.attr_definitions.size, 1);
  auto &def = CDBC_ARR_GET(net.attr_definitions, 0);
  EXPECT_EQ(def.object_type, cdbc_object_type_none);
  EXPECT_EQ(sv(def.name), "TheNetworkAttribute");
  EXPECT_EQ(def.value_type.kind, cdbc_value_type_variant_kind_int);
  EXPECT_EQ(def.value_type.Int.minimum, 0);
  EXPECT_EQ(def.value_type.Int.maximum, 100);
}

TEST_F(BA_DEF_, NodeHex) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_ BU_ \"NodeHexAttribute\" HEX 0 255;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &def = CDBC_ARR_GET(net.attr_definitions, 0);
  EXPECT_EQ(def.object_type, cdbc_object_type_BU_);
  EXPECT_EQ(sv(def.name), "NodeHexAttribute");
  EXPECT_EQ(def.value_type.kind, cdbc_value_type_variant_kind_hex);
  EXPECT_EQ(def.value_type.Hex.minimum, 0);
  EXPECT_EQ(def.value_type.Hex.maximum, 255);
}

TEST_F(BA_DEF_, MessageFloat) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_ BO_ \"MsgFloatAttribute\" FLOAT 5 87;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &def = CDBC_ARR_GET(net.attr_definitions, 0);
  EXPECT_EQ(def.object_type, cdbc_object_type_BO_);
  EXPECT_EQ(sv(def.name), "MsgFloatAttribute");
  EXPECT_EQ(def.value_type.kind, cdbc_value_type_variant_kind_float);
  EXPECT_EQ(def.value_type.Float.minimum, 5.);
  EXPECT_EQ(def.value_type.Float.maximum, 87.);
}

TEST_F(BA_DEF_, SignalString) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_ SG_ \"SigStringAttribute\" STRING ;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &def = CDBC_ARR_GET(net.attr_definitions, 0);
  EXPECT_EQ(def.object_type, cdbc_object_type_SG_);
  EXPECT_EQ(sv(def.name), "SigStringAttribute");
  EXPECT_EQ(def.value_type.kind, cdbc_value_type_variant_kind_string);
}

TEST_F(BA_DEF_, EnvVarEnum) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
      "BA_DEF_ EV_ \"EnvEnumAttribute\" ENUM \"A\",\"B\",\"C\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  auto &def = CDBC_ARR_GET(net.attr_definitions, 0);
  EXPECT_EQ(def.object_type, cdbc_object_type_EV_);
  EXPECT_EQ(sv(def.name), "EnvEnumAttribute");
  EXPECT_EQ(def.value_type.kind, cdbc_value_type_variant_kind_enum);
  EXPECT_EQ(def.value_type.Enum.enums.size, 3);
  EXPECT_EQ(sv(CDBC_ARR_GET(def.value_type.Enum.enums, 0).value), "A");
  EXPECT_EQ(sv(CDBC_ARR_GET(def.value_type.Enum.enums, 1).value), "B");
  EXPECT_EQ(sv(CDBC_ARR_GET(def.value_type.Enum.enums, 2).value), "C");
}
