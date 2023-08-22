#include "CdbcTest.h"

class VAL_TABLE_ : public CdbcTest {};

TEST_F(VAL_TABLE_, ZeroEntries) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name;";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.value_tables, 0).name), "val_table_name");
}

TEST_F(VAL_TABLE_, OneEntry) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name 40 "
      "\"meaning\";";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_STREQ(res.errstr, "");
  EXPECT_EQ(net.value_tables.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.value_tables, 0).name), "val_table_name");
  EXPECT_EQ(CDBC_ARR_GET(net.value_tables, 0).valdescs.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(CDBC_ARR_GET(net.value_tables, 0).valdescs, 0).value,
            40);
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.value_tables, 0).valdescs, 0)
                   .desc),
            "meaning");
}

TEST_F(VAL_TABLE_, MultipleEntries) {
  const char *dbc =
      "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name 40 "
      "\"meaning\" 41 \"second meaning\";";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_STREQ(res.errstr, "");
  EXPECT_EQ(net.value_tables.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.value_tables, 0).name), "val_table_name");
  EXPECT_EQ(CDBC_ARR_GET(net.value_tables, 0).valdescs.size, 2);
  EXPECT_EQ(CDBC_ARR_GET(CDBC_ARR_GET(net.value_tables, 0).valdescs, 0).value,
            40);
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.value_tables, 0).valdescs, 0)
                   .desc),
            "meaning");
  EXPECT_EQ(CDBC_ARR_GET(CDBC_ARR_GET(net.value_tables, 0).valdescs, 1).value,
            41);
  EXPECT_EQ(sv(CDBC_ARR_GET(CDBC_ARR_GET(net.value_tables, 0).valdescs, 1)
                   .desc),
            "second meaning");
}
