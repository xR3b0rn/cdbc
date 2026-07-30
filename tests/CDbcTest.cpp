#include "CdbcTest.h"

void CdbcTest::SetUp() {
  memset(&net, 0, sizeof(net));
  memset(&res, 0, sizeof(res));
}
void CdbcTest::TearDown() { cdbc_dbc_free(&net); }
int CdbcTest::FromMemory(const char *dbc) {
  struct cdbc_callbacks cbs{0};
  cdbc_init_default_ast_callbacks(&cbs);
  return cdbc_dbc_from_memory(dbc, &net, &cbs, &res);
}
