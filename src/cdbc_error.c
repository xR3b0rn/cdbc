#include <cdbc/cdbc.h>

#define DEF_CASE(TOK)                                                          \
  case cdbc_##TOK:                                                             \
    return #TOK;

const char *cdbc_tokstr(int code) {
  int neg = 0;
  if (code < 0) {
    neg = 1;
    code *= -1;
  }
  switch (code) {
    DEF_CASE(EOI);
    DEF_CASE(TAB);
    DEF_CASE(INTEGER);
    DEF_CASE(DECIMAL);
    DEF_CASE(IDENT);
    DEF_CASE(COLON);
    DEF_CASE(COMMA);
    DEF_CASE(OR);
    DEF_CASE(AT);
    DEF_CASE(BO);
    DEF_CASE(BC);
    DEF_CASE(SBO);
    DEF_CASE(SBC);
    DEF_CASE(CBO);
    DEF_CASE(CBC);
    DEF_CASE(PLUS);
    DEF_CASE(MINUS);
    DEF_CASE(SEMICOLON);
    DEF_CASE(QUOTED_STR);
    DEF_CASE(SIGTYPE_VALTYPE_);
    DEF_CASE(BA_DEF_DEF_REL_);
    DEF_CASE(BA_DEF_SGTYPE_);
    DEF_CASE(SIG_TYPE_REF_);
    DEF_CASE(ENVVAR_DATA_);
    DEF_CASE(SIG_VALTYPE_);
    DEF_CASE(SG_MUL_VAL_);
    DEF_CASE(BA_DEF_DEF_);
    DEF_CASE(BA_DEF_REL_);
    DEF_CASE(SGTYPE_VAL_);
    DEF_CASE(VAL_TABLE_);
    DEF_CASE(BA_SGTYPE_);
    DEF_CASE(SIG_GROUP_);
    DEF_CASE(BU_SG_REL_);
    DEF_CASE(BU_EV_REL_);
    DEF_CASE(BU_BO_REL_);
    DEF_CASE(BO_TX_BU_);
    DEF_CASE(NS_DESC_);
    DEF_CASE(CAT_DEF_);
    DEF_CASE(EV_DATA_);
    DEF_CASE(BA_REL_);
    DEF_CASE(SGTYPE_);
    DEF_CASE(BA_DEF_);
    DEF_CASE(FILTER);
    DEF_CASE(DEF_);
    DEF_CASE(VAL_);
    DEF_CASE(CAT_);
    DEF_CASE(BA_);
    DEF_CASE(BO_);
    DEF_CASE(CM_);
    DEF_CASE(SG_);
    DEF_CASE(BS_);
    DEF_CASE(VERSION);
    DEF_CASE(NS_);
    DEF_CASE(BU_);
    DEF_CASE(EV_);
  }
  return NULL;
}
