#include "CdbcTest.h"

class BS_ : public CdbcTest {};

TEST_F(BS_, Single) {
  {
    const char *dbc = "BS_: 1234:5678,4321";
    EXPECT_EQ(FromMemory(dbc), cdbc_OK);
    EXPECT_TRUE(net.bit_timing.valid);
    EXPECT_EQ(net.bit_timing.baudrate, 1234);
    EXPECT_EQ(net.bit_timing.btr1, 5678);
    EXPECT_EQ(net.bit_timing.btr2, 4321);
  }
}
