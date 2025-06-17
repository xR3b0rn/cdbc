#pragma once

#include <gtest/gtest.h>

#include <cdbc/cdbc.h>

class CdbcTest : public testing::Test {
protected:
  void SetUp() {
    memset(&res, 0, sizeof(res));
    memset(&net, 0, sizeof(net));
  }
  void TearDown() { cdbc_dbc_free(&net); }
  int FromMemory(const char *dbc) {
    return cdbc_dbc_from_memory(dbc, &net, &res);
  }

  cdbc_result res;
  cdbc_network net;
};
