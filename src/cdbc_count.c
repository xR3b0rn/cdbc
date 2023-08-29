
#define COUNT_ONLY
#include "cdbc.c"

int cdbc_dbc_from_memory_byte_count(char *str, struct cdbc_network *net,
                         struct cdbc_result *res, size_t *byte_count) {
  int r;
  net->membase = NULL;
  struct Input in = {0};
  InitInput(str, &in);
  // Ignore any errors which happened while counting the required bytes
  r = ParseNetwork(&in, net, res, byte_count);
  return r;
}

