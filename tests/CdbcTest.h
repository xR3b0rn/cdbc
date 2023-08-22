#pragma once

#include <string_view>

#include <gtest/gtest.h>

#include <cdbc/cdbc.h>

inline std::string_view sv(const struct cdbc_string &s) {
  return std::string_view{s.data, s.len};
}

class CdbcTest : public testing::Test {
protected:
  virtual void SetUp() override;
  virtual void TearDown() override;

  int FromMemory(const char *dbc);

  cdbc_network net;
  cdbc_result res;
};
