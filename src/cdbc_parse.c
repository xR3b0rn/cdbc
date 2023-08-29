
#include "cdbc.c"

int cdbc_dbc_from_memory(char *str, struct cdbc_network *net,
                         struct cdbc_result *res) {
  int r;
  net->membase = NULL;
  struct Input in = {0};
  InitInput(str, &in);
  size_t byte_count = 0;
  // Ignore any errors which happened while counting the required bytes
  r = cdbc_dbc_from_memory_byte_count(str, net, res, &byte_count);
  net->membase = malloc(byte_count);
  memset(&in, 0, sizeof(in));
  InitInput(str, &in);
  r = ParseNetwork(&in, net, res, net->membase);
  return r;
}
