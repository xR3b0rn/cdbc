
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cdbc/cdbc.h>

#define CDBC_MAX_IDENT_LEN 64
#define CDBC_MAX_UNIT_LEN 64

struct Token {
  enum cdbc_token_type type;
  char *beg, *end;
  union {
    double d;
    int64_t i64;
  } data;
};

struct Input {
  size_t line, col;
  struct Token toks[2];
  struct Token *curtok, *nexttok;
};
static int IsSpace(char c) { return c == ' ' || c == '\t'; }
static int IsLF(char c) { return c == '\n'; }
static int IsCR(char c) { return c == '\r'; }
static int IsAlpha(char c) {
  return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c == '_';
}
static int IsNum(char c) { return c >= '0' && c <= '9'; }
static int IsAlphaNum(char c) { return IsAlpha(c) || IsNum(c); }
static int IsColon(char c) { return c == ':'; }
static int IsComma(char c) { return c == ','; }
static int IsEOI(char c) { return c == '\0'; }
static int IsDoubleQuote(char c) { return c == '"'; }
static int IsEscape(char c) { return c == '\\'; }
static int IsSlash(char c) { return c == '/'; }
static int IsStar(char c) { return c == '*'; }
static int LexHexTok(struct Token *tok) {
  if (*tok->end == '0' && (tok->end[1] == 'x' || tok->end[1] == 'X')) {
    tok->type = cdbc_INTEGER;
    tok->data.i64 = strtoll(tok->beg, &tok->end, 16);
  }
  return tok->beg != tok->end;
}
static int LexIntTok(struct Token *tok) {
  tok->type = cdbc_INTEGER;
  tok->data.i64 = strtoll(tok->beg, &tok->end, 10);
  return tok->beg != tok->end;
}
static int LexFloatTok(struct Token *tok) {
  tok->type = cdbc_DECIMAL;
  tok->data.d = strtod(tok->beg, &tok->end);
  return tok->beg != tok->end;
}
static int LexIdent(struct Token *tok) {
  if (!IsAlpha(*tok->end))
    return 0;
  tok->end++;
  tok->type = cdbc_IDENT;
  while (IsAlphaNum(*tok->end))
    tok->end++;
  return 1;
}
static int LexColonTok(struct Token *tok) {
  if (IsColon(*tok->end)) {
    tok->type = cdbc_COLON;
    tok->end++;
  }
  return tok->beg != tok->end;
}
static int LexCommaTok(struct Token *tok) {
  if (IsComma(*tok->end)) {
    tok->type = cdbc_COMMA;
    tok->end++;
  }
  return tok->beg != tok->end;
}
static int LexEOITok(struct Token *tok) {
  if (IsEOI(*tok->end)) {
    tok->end++;
    tok->type = cdbc_EOI;
  }
  return tok->beg != tok->end;
}
static int LexQuotedStrTok(struct Token *tok) {
  if (!IsDoubleQuote(*tok->end)) {
    return 0;
  }
  tok->type = cdbc_QUOTED_STR;
  tok->end++;
  while (!IsEOI(*tok->end) && !IsDoubleQuote(*tok->end)) {
    if (IsEscape(*tok->end) && IsDoubleQuote(*(tok->end + 1)) ||
        IsEscape(*tok->end) && IsEscape(*(tok->end + 1))) {
      tok->end++;
    }
    tok->end++;
  }
  if (IsDoubleQuote(*tok->end)) {
    tok->end++;
  }
  return 1;
}
#define CREATE_LEX_DBC_TOK(STR)                                                \
  static int Lexcdbc_##STR##Tok(struct Token *tok) {                           \
    if (strncmp(tok->beg, #STR, sizeof(#STR) - 1) == 0) {                      \
      if (!IsAlphaNum(tok->beg[sizeof(#STR) - 1])) {                           \
        tok->type = cdbc_##STR;                                                \
        tok->end += sizeof(#STR) - 1;                                          \
      }                                                                        \
    }                                                                          \
    return tok->beg != tok->end;                                               \
  }

#define EXPECT(in, token_type)                                                 \
  if (in->curtok->type != token_type) {                                        \
    return token_type;                                                         \
  }                                                                            \
  ConsumeTok(in);
#define SKIP_SPACE(in)                                                         \
  if (in->curtok->type == cdbc_SPACE) {                                        \
    ConsumeTok(in);                                                            \
  }

CREATE_LEX_DBC_TOK(SIGTYPE_VALTYPE_)
CREATE_LEX_DBC_TOK(BA_DEF_DEF_REL_)
CREATE_LEX_DBC_TOK(BA_DEF_SGTYPE_)
CREATE_LEX_DBC_TOK(SIG_TYPE_REF_)
CREATE_LEX_DBC_TOK(ENVVAR_DATA_)
CREATE_LEX_DBC_TOK(SIG_VALTYPE_)
CREATE_LEX_DBC_TOK(SG_MUL_VAL_)
CREATE_LEX_DBC_TOK(BA_DEF_DEF_)
CREATE_LEX_DBC_TOK(ENVVAR_DTA_)
CREATE_LEX_DBC_TOK(BA_DEF_REL_)
CREATE_LEX_DBC_TOK(SGTYPE_VAL_)
CREATE_LEX_DBC_TOK(VAL_TABLE_)
CREATE_LEX_DBC_TOK(BA_SGTYPE_)
CREATE_LEX_DBC_TOK(SIG_GROUP_)
CREATE_LEX_DBC_TOK(BU_SG_REL_)
CREATE_LEX_DBC_TOK(BU_EV_REL_)
CREATE_LEX_DBC_TOK(BU_BO_REL_)
CREATE_LEX_DBC_TOK(BO_TX_BU_)
CREATE_LEX_DBC_TOK(NS_DESC_)
CREATE_LEX_DBC_TOK(CAT_DEF_)
CREATE_LEX_DBC_TOK(EV_DATA_)
CREATE_LEX_DBC_TOK(BA_REL_)
CREATE_LEX_DBC_TOK(SGTYPE_)
CREATE_LEX_DBC_TOK(BA_DEF_)
CREATE_LEX_DBC_TOK(VERSION)
CREATE_LEX_DBC_TOK(FILTER)
CREATE_LEX_DBC_TOK(DEF_)
CREATE_LEX_DBC_TOK(VAL_)
CREATE_LEX_DBC_TOK(CAT_)
CREATE_LEX_DBC_TOK(BA_)
CREATE_LEX_DBC_TOK(BO_)
CREATE_LEX_DBC_TOK(CM_)
CREATE_LEX_DBC_TOK(SG_)
CREATE_LEX_DBC_TOK(BS_)
CREATE_LEX_DBC_TOK(NS_)

static int LexNextTok(struct Input *in) {
  typedef int (*lexf_t)(struct Token * tok);
  static lexf_t lexf[] = {
      LexColonTok,
      LexCommaTok,
      LexEOITok,
      LexIntTok,
      LexHexTok,
      LexFloatTok,
      LexQuotedStrTok,

      Lexcdbc_SIGTYPE_VALTYPE_Tok,
      Lexcdbc_BA_DEF_DEF_REL_Tok,
      Lexcdbc_BA_DEF_SGTYPE_Tok,
      Lexcdbc_SIG_TYPE_REF_Tok,
      Lexcdbc_ENVVAR_DATA_Tok,
      Lexcdbc_SIG_VALTYPE_Tok,
      Lexcdbc_SG_MUL_VAL_Tok,
      Lexcdbc_BA_DEF_DEF_Tok,
      Lexcdbc_ENVVAR_DTA_Tok,
      Lexcdbc_BA_DEF_REL_Tok,
      Lexcdbc_SGTYPE_VAL_Tok,
      Lexcdbc_VAL_TABLE_Tok,
      Lexcdbc_BA_SGTYPE_Tok,
      Lexcdbc_SIG_GROUP_Tok,
      Lexcdbc_BU_SG_REL_Tok,
      Lexcdbc_BU_EV_REL_Tok,
      Lexcdbc_BU_BO_REL_Tok,
      Lexcdbc_BO_TX_BU_Tok,
      Lexcdbc_NS_DESC_Tok,
      Lexcdbc_CAT_DEF_Tok,
      Lexcdbc_EV_DATA_Tok,
      Lexcdbc_BA_REL_Tok,
      Lexcdbc_SGTYPE_Tok,
      Lexcdbc_BA_DEF_Tok,
      Lexcdbc_VERSIONTok,
      Lexcdbc_FILTERTok,
      Lexcdbc_DEF_Tok,
      Lexcdbc_VAL_Tok,
      Lexcdbc_CAT_Tok,
      Lexcdbc_BA_Tok,
      Lexcdbc_BO_Tok,
      Lexcdbc_CM_Tok,
      Lexcdbc_SG_Tok,
      Lexcdbc_BS_Tok,
      Lexcdbc_NS_Tok,

      LexIdent,
  };
  int succ = 0;
  for (lexf_t *f = lexf; f != lexf + (sizeof(lexf) / sizeof(lexf_t)); f++) {
    in->nexttok->end = in->nexttok->beg;
    if ((*f)(in->nexttok)) {
      succ = 1;
      break;
    }
  }
  return succ;
}
static void Skip(const char **str) {
  for (;;) {
    // Skip spaces, \t and \n
    if (IsSpace(**str) || IsLF(**str)) {
      (*str)++;
      continue;
    }
    // Skip \r\n
    if (IsCR((*str)[0]) && IsLF((*str)[1])) {
      (*str) += 2;
      continue;
    }
    // Skip // -comments
    if (IsSlash((*str)[0]) && IsSlash((*str)[1])) {
      (*str) += 2;
      while (!IsEOI(**str) && IsLF(**str))
        (*str)++;
      continue;
    }
    // Skip /**/ -comments
    if (IsSlash((*str)[0]) && IsStar((*str)[1])) {
      (*str) += 2;
      while (!IsEOI(**str) && !(IsStar((*str)[0]) && IsSlash((*str)[1])))
        (*str)++;
      (*str) += 2;
      continue;
    }
    break;
  }
}
static int32_t IsNewSymbolTok(enum cdbc_token_type tok) {
  switch (tok) {
  case cdbc_CM_:
    return cdbc_new_symbol_CM_;
  case cdbc_BA_DEF_:
    return cdbc_new_symbol_BA_DEF_;
  case cdbc_BA_:
    return cdbc_new_symbol_BA_;
  case cdbc_VAL_:
    return cdbc_new_symbol_VAL_;
  case cdbc_CAT_DEF_:
    return cdbc_new_symbol_CAT_DEF_;
  case cdbc_CAT_:
    return cdbc_new_symbol_CAT_;
  case cdbc_FILTER:
    return cdbc_new_symbol_FILTER;
  case cdbc_BA_DEF_DEF_:
    return cdbc_new_symbol_BA_DEF_DEF_;
  case cdbc_EV_DATA_:
    return cdbc_new_symbol_EV_DATA_;
  case cdbc_ENVVAR_DATA_:
    return cdbc_new_symbol_ENVVAR_DATA_;
  case cdbc_SGTYPE_:
    return cdbc_new_symbol_SGTYPE_;
  case cdbc_SGTYPE_VAL_:
    return cdbc_new_symbol_SGTYPE_VAL_;
  case cdbc_BA_DEF_SGTYPE_:
    return cdbc_new_symbol_BA_DEF_SGTYPE_;
  case cdbc_BA_SGTYPE_:
    return cdbc_new_symbol_BA_SGTYPE_;
  case cdbc_SIG_TYPE_REF_:
    return cdbc_new_symbol_SIG_TYPE_REF_;
  case cdbc_VAL_TABLE_:
    return cdbc_new_symbol_VAL_TABLE_;
  case cdbc_SIG_GROUP_:
    return cdbc_new_symbol_SIG_GROUP_;
  case cdbc_SIG_VALTYPE_:
    return cdbc_new_symbol_SIG_VALTYPE_;
  case cdbc_SIGTYPE_VALTYPE_:
    return cdbc_new_symbol_SIGTYPE_VALTYPE_;
  case cdbc_BO_TX_BU_:
    return cdbc_new_symbol_BO_TX_BU_;
  case cdbc_BA_DEF_REL_:
    return cdbc_new_symbol_BA_DEF_REL_;
  case cdbc_BA_REL_:
    return cdbc_new_symbol_BA_REL_;
  case cdbc_BA_DEF_DEF_REL_:
    return cdbc_new_symbol_BA_DEF_DEF_REL_;
  case cdbc_BU_SG_REL_:
    return cdbc_new_symbol_BU_SG_REL_;
  case cdbc_BU_EV_REL_:
    return cdbc_new_symbol_BU_EV_REL_;
  case cdbc_BU_BO_REL_:
    return cdbc_new_symbol_BU_BO_REL_;
  case cdbc_SG_MUL_VAL_:
    return cdbc_new_symbol_SG_MUL_VAL_;
  }
  return 0;
}
static int ConsumeTok(struct Input *in) {
  struct Token *tok = in->curtok;
  in->curtok = in->nexttok;
  in->nexttok = tok;
  in->nexttok->beg = in->curtok->end;
  Skip(&in->nexttok->beg);
  return LexNextTok(in);
}
static int ParseVersion(struct Input *in, struct cdbc_version *vers) {
  EXPECT(in, cdbc_VERSION);
  if (in->curtok->type == cdbc_QUOTED_STR) {
    vers->version = in->curtok->beg + 1;
    in->curtok->end[-1] = '\0';
  }
  EXPECT(in, cdbc_QUOTED_STR);
  return 0;
}
static int ParseNewSymbols(struct Input *in, struct cdbc_new_symbols *ns, size_t *byte_count) {
  if (!byte_count) {
    EXPECT(in, cdbc_NS_);
    EXPECT(in, cdbc_COLON);
    int32_t n;
    ns->ns = 0;
    while ((n = IsNewSymbolTok(in->curtok->type)) &&
           (IsNewSymbolTok(in->nexttok->type) || in->nexttok->type == cdbc_EOI)) {
      ns->ns |= n;
      ConsumeTok(in);
    }
  }
  return 0;
}
static int ParseBitTiming(struct Input *in, struct cdbc_bit_timing *bt, size_t *byte_count) {
  if (!byte_count) {
    bt->valid = 0;
    EXPECT(in, cdbc_BS_);
    EXPECT(in, cdbc_COLON);
    if (in->curtok->type == cdbc_INTEGER) {
      bt->baudrate = in->curtok->data.i64;
      ConsumeTok(in);
      EXPECT(in, cdbc_COLON);
      bt->btr1 = in->curtok->data.i64;
      EXPECT(in, cdbc_INTEGER);
      EXPECT(in, cdbc_COMMA);
      bt->btr2 = in->curtok->data.i64;
      EXPECT(in, cdbc_INTEGER);
      bt->valid = 1;
    }
  }
  return 0;
}
static int ParseSignal(struct Input *in, struct cdbc_signal *sig) {
  EXPECT(in, cdbc_SG_);
  return 0;
}
static int InitInput(char *str, struct Input *in) {
  in->curtok = &in->toks[0];
  in->nexttok = &in->toks[1];
  in->nexttok->beg = str;
  Skip(&in->nexttok->beg);
  if (!LexNextTok(in)) {
    return 0;
  }
  return !ConsumeTok(in);
}
int cdbc_dbc_from_memory(char *str, struct cdbc_network *net,
                         struct cdbc_result *res) {
  int r;
  struct Input in = {0};
  InitInput(str, &in);
  r = ParseVersion(&in, &net->version);
  if (r != 0) {
    return r;
  }
  r = ParseNewSymbols(&in, &net->new_symbols);
  if (r != 0 && r != cdbc_NS_) {
    return r;
  }
  r = ParseBitTiming(&in, &net->bit_timing);
  if (r != 0) {
    return r;
  }
  return 0;
}
