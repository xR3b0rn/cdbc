#include "CdbcTest.h"

class NS_ : public CdbcTest {};

TEST_F(NS_, Single) {
  const char *dbc = "VERSION \"\"\n"
                    "NS_:\r\n"
                    "\tCM_";
  EXPECT_EQ(FromMemory(dbc), cdbc_BS_);
  EXPECT_EQ(Net().new_symbols, cdbc_new_symbol_CM_);
}

TEST_F(NS_, Missing) {
  const char *dbc = "VERSION \"\"\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_NS_);
}

TEST_F(NS_, None) {
  const char *dbc = "VERSION \"\"\nNS_:";
  EXPECT_EQ(FromMemory(dbc), cdbc_BS_);
  EXPECT_EQ(Net().new_symbols, 0);
}

TEST_F(NS_, Multiple) {
  const char *dbc = "VERSION \"\"\n"
                    "NS_:\n"
                    " NS_DESC_\n"
                    " CM_\n"
                    " BA_DEF_\n"
                    " BA_\n"
                    " VAL_\n"
                    " CAT_DEF_\n"
                    " CAT_\n"
                    " FILTER\n"
                    " BA_DEF_DEF_\n"
                    " EV_DATA_\n"
                    " ENVVAR_DATA_\n"
                    " SGTYPE_\n"
                    " SGTYPE_VAL_\n"
                    " BA_DEF_SGTYPE_\n"
                    " BA_SGTYPE_\n"
                    " SIG_TYPE_REF_\n"
                    " VAL_TABLE_\n"
                    " SIG_GROUP_\n"
                    " SIG_VALTYPE_\n"
                    " SIGTYPE_VALTYPE_\n"
                    " BO_TX_BU_\n"
                    " BA_DEF_REL_\n"
                    " BA_REL_\n"
                    " BA_DEF_DEF_REL_\n"
                    " BU_SG_REL_\n"
                    " BU_EV_REL_\n"
                    " BU_BO_REL_\n"
                    " SG_MUL_VAL_\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_BS_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_CM_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BA_DEF_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BA_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_VAL_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_CAT_DEF_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_CAT_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_FILTER);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BA_DEF_DEF_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_EV_DATA_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_ENVVAR_DATA_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_SGTYPE_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_SGTYPE_VAL_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BA_DEF_SGTYPE_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BA_SGTYPE_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_VAL_TABLE_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_SIG_GROUP_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_SIG_VALTYPE_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_SIGTYPE_VALTYPE_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BO_TX_BU_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BA_DEF_REL_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BA_REL_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BA_DEF_DEF_REL_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BU_SG_REL_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BU_EV_REL_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_BU_BO_REL_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_SG_MUL_VAL_);
  EXPECT_TRUE(Net().new_symbols & cdbc_new_symbol_NS_DESC_);
}
