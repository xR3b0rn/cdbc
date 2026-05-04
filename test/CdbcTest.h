#pragma once

#include <gtest/gtest.h>

#include <cdbc/cdbc.h>

class CdbcTest : public testing::Test {
protected:
  virtual void SetUp() override;
  virtual void TearDown() override;

  int FromMemory(const char *dbc);

  cdbc_network net;
  cdbc_result res;
};
