#include "CdbcTest.h"

class VAL_TABLE_ : public CdbcTest {};

TEST_F(VAL_TABLE_, ZeroEntries) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name;";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_STREQ(Net().val_tables[0].name, "val_table_name");
}

TEST_F(VAL_TABLE_, OneEntry) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name 40 "
      "\"meaning\";";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(Net().num_val_tables, 1);
  EXPECT_STREQ(Net().val_tables[0].name, "val_table_name");
  EXPECT_EQ(Net().val_tables[0].num_valdescs, 1);
  EXPECT_EQ(Net().val_tables[0].valdescs->value, 40);
  EXPECT_STREQ(Net().val_tables[0].valdescs->desc, "meaning");
}

TEST_F(VAL_TABLE_, MultipleEntries) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name 40 "
      "\"meaning\" 41 \"second meaning\";";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(Net().num_val_tables, 1);
  EXPECT_STREQ(Net().val_tables->name, "val_table_name");
  EXPECT_EQ(Net().val_tables[0].num_valdescs, 2);
  EXPECT_EQ(Net().val_tables->valdescs[0].value, 40);
  EXPECT_STREQ(Net().val_tables->valdescs[0].desc, "meaning");
  EXPECT_EQ(Net().val_tables->valdescs[1].value, 41);
  EXPECT_STREQ(Net().val_tables->valdescs[1].desc, "second meaning");
}

/*
 * Add test for multiple value tables
 */
