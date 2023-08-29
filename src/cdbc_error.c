
#include <cdbc/cdbc.h>

const char *cdbc_strerror(int code) {
  int neg = 0;
  if (code < 0) {
    neg = 1;
    code *= -1;
  }
  switch (code) {
  case cdbc_EOI:
    return neg ? "unexpected EOI" : "expected EOI";
  case cdbc_TAB:
    return neg ? "unexcpected SPACE" : "expected SPACE";
  case cdbc_INTEGER:
    return neg ? "unexpected INTEGER value" : "expected INTEGER value";
  case cdbc_DECIMAL:
    return neg ? "unexpected DECIMAL value" : "expected DECIMAL value";
  case cdbc_IDENT:
    return neg ? "unexpected INDENTIFIER" : "expected IDENTIFIER";
  case cdbc_COLON:
    return neg ? "unexpected COLON" : "expected COLON";
  case cdbc_COMMA:
    return neg ? "unexpected COMMA" : "expected COMMA";
  case cdbc_OR:
    return neg ? "unexpected OR" : "expected OR";
  case cdbc_VERSION:
    return neg ? "unexpected VERSION" : "expected VERSION";
  }
  return NULL;
}
