#pragma once

#include <gtest/gtest.h>

#include <cdbc/cdbc.h>

class CdbcTest : public testing::Test {
protected:
  void SetUp() {
    memset(&_res, 0, sizeof(_res));
    memset(&_net, 0, sizeof(_net));
  }
  void TearDown() { cdbc_dbc_free(&_net); }
  int FromMemory(const char *dbc) {
    return cdbc_dbc_from_memory(dbc, &_net, &_res);
  }
  const cdbc_result &Res() const { return _res; }
  const cdbc_network &Net() const { return _net; }

private:
  cdbc_result _res;
  cdbc_network _net;
};
