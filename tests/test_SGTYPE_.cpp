#include "CdbcTest.h"

class SGTYPE_ : public CdbcTest {};

TEST_F(SGTYPE_, SingleSgtype) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "SGTYPE_ EngineTemp : 16@1- (1,-40) [-40|215] \"°C\" "
                    "-40, TempValueTable;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.sgtypes.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.sgtypes, 0).name), "EngineTemp");
  EXPECT_EQ(CDBC_ARR_GET(net.sgtypes, 0).bit_size, 16);
  EXPECT_EQ(CDBC_ARR_GET(net.sgtypes, 0).byte_order, cdbc_LittleEndian);
  EXPECT_EQ(CDBC_ARR_GET(net.sgtypes, 0).value_type, cdbc_Signed);
  EXPECT_EQ(CDBC_ARR_GET(net.sgtypes, 0).factor, 1.);
  EXPECT_EQ(CDBC_ARR_GET(net.sgtypes, 0).offset, -40.);
  EXPECT_EQ(CDBC_ARR_GET(net.sgtypes, 0).minimum, -40.);
  EXPECT_EQ(CDBC_ARR_GET(net.sgtypes, 0).maximum, 215.);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.sgtypes, 0).unit), "°C");
  EXPECT_EQ(CDBC_ARR_GET(net.sgtypes, 0).default_value, -40.);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.sgtypes, 0).value_table_name),
            "TempValueTable");
}
