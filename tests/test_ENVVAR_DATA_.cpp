#include "CdbcTest.h"

class ENVVAR_DATA_ : public CdbcTest {};

TEST_F(ENVVAR_DATA_, SingleEnvvarData) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "ENVVAR_DATA_ evname : 1234;\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.env_vars_data.size, 1);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.env_vars_data, 0).name), "evname");
  EXPECT_EQ(CDBC_ARR_GET(net.env_vars_data, 0).size, 1234);
}
