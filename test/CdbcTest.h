#pragma once

#include <gtest/gtest.h>

#include <cdbc/cdbc.h>

class CdbcTest : public testing::Test {
protected:
  void SetUp() { memset(&res, 0, sizeof(res)); }
  void TearDown() {}
  int FromMemory(const char *dbc, void *network_ctx,
                 struct cdbc_callbacks *cbs) {
    return cdbc_dbc_from_memory(dbc, network_ctx, cbs, &res);
  }

  cdbc_result res;
};
