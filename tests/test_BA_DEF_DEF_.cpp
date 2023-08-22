#include "CdbcTest.h"

class BA_DEF_DEF_ : public CdbcTest {};

TEST_F(BA_DEF_DEF_, IntDefault) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_DEF_ \"GenMsgCycleTime\" 0;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.attr_defaults.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.attr_defaults, 0).name), "GenMsgCycleTime");
  EXPECT_EQ(CDBC_ARR_GET(net.attr_defaults, 0).value.kind,
            cdbc_attribute_value_kind_int);
  EXPECT_EQ(CDBC_ARR_GET(net.attr_defaults, 0).value.Int, 0);
}

TEST_F(BA_DEF_DEF_, FloatDefault) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_DEF_ \"GenSigStartValue\" 3.14;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.attr_defaults.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.attr_defaults, 0).name), "GenSigStartValue");
  EXPECT_EQ(CDBC_ARR_GET(net.attr_defaults, 0).value.kind,
            cdbc_attribute_value_kind_float);
  EXPECT_EQ(CDBC_ARR_GET(net.attr_defaults, 0).value.Float, 3.14);
}

TEST_F(BA_DEF_DEF_, StringDefault) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "BA_DEF_DEF_ \"DBName\" \"default\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.attr_defaults.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.attr_defaults, 0).name), "DBName");
  EXPECT_EQ(CDBC_ARR_GET(net.attr_defaults, 0).value.kind,
            cdbc_attribute_value_kind_string);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.attr_defaults, 0).value.String), "default");
}
