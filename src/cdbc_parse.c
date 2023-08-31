
#include "cdbc.c"

int cdbc_dbc_from_memory(char *str, struct cdbc_network *net,
                         struct cdbc_result *res) {
  int r;
  struct Input in = {0};
  memset(net, 0, sizeof(struct cdbc_network));
  InitInput(str, &in);
  size_t byte_count = 0;
  cdbc_dbc_from_memory_byte_count(str, net, res, &byte_count);
  net->membase = malloc(byte_count);
  r = ParseNetwork(&in, net, res, net->membase);
  return r;
}
