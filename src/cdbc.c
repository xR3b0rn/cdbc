#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cdbc/cdbc.h>

union Variant {
  double d;
  int64_t i64;
  uint64_t ui64;
};

struct Token {
  enum cdbc_token_type type;
  const char *beg, *end;
  size_t lineno, colno;
  union Variant data;
};

struct Input {
  struct Token toks[2];
  struct Token *curtok, *nexttok;
};

struct parse_ctx {
  struct Input in;
  struct cdbc_result *res;
  struct cdbc_network *net;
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
static int IsSemicolon(char c) { return c == ';'; }
static int IsComma(char c) { return c == ','; }
static int IsEOI(char c) { return c == '\0'; }
static int IsDoubleQuote(char c) { return c == '"'; }
static int IsEscape(char c) { return c == '\\'; }
static int IsSlash(char c) { return c == '/'; }
static int IsStar(char c) { return c == '*'; }
static int IsOr(char c) { return c == '|'; }
static int IsAT(char c) { return c == '@'; }
static int IsBO(char c) { return c == '('; }
static int IsBC(char c) { return c == ')'; }
static int IsSBO(char c) { return c == '['; }
static int IsSBC(char c) { return c == ']'; }
static int IsCBO(char c) { return c == '{'; }
static int IsCBC(char c) { return c == '}'; }
static int IsPlus(char c) { return c == '+'; }
static int IsMinus(char c) { return c == '-'; }

static int LexHexTok(struct Token *tok) {
  char *end;
  if (*tok->end == '0' && (tok->end[1] == 'x' || tok->end[1] == 'X')) {
    tok->type = cdbc_INTEGER;
    tok->data.ui64 = strtoull(tok->beg, &end, 16);
    tok->end = end;
  }
  return tok->beg != tok->end;
}

static int LexIntTok(struct Token *tok) {
  int neg = 0;
  char *end;
  const char *beg = tok->beg;

  tok->type = cdbc_INTEGER;
  if (*beg == '-') {
    neg = 1;
    beg++;
  } else if (*beg == '+') {
    beg++;
  }
  if (neg) {
    tok->data.i64 = -strtoll(beg, &end, 10);
  } else {
    tok->data.ui64 = strtoull(beg, &end, 10);
  }
  tok->end = end;
  return beg != tok->end && *tok->end != '.';
}

static int LexFloatTok(struct Token *tok) {
  char *end;
  tok->type = cdbc_DECIMAL;
  tok->data.d = strtod(tok->beg, &end);
  tok->end = end;
  return tok->beg != tok->end;
}

static int LexIdentTok(struct Token *tok) {
  if (!IsAlpha(*tok->end)) {
    return 0;
  }
  tok->end++;
  tok->type = cdbc_IDENT;
  while (IsAlphaNum(*tok->end)) {
    tok->end++;
  }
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

static int LexSemicolonTok(struct Token *tok) {
  if (IsSemicolon(*tok->end)) {
    tok->type = cdbc_SEMICOLON;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexORTok(struct Token *tok) {
  if (IsOr(*tok->end)) {
    tok->type = cdbc_OR;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexATTok(struct Token *tok) {
  if (IsAT(*tok->end)) {
    tok->type = cdbc_AT;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexBOTok(struct Token *tok) {
  if (IsBO(*tok->end)) {
    tok->type = cdbc_BO;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexBCTok(struct Token *tok) {
  if (IsBC(*tok->end)) {
    tok->type = cdbc_BC;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexSBOTok(struct Token *tok) {
  if (IsSBO(*tok->end)) {
    tok->type = cdbc_SBO;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexSBCTok(struct Token *tok) {
  if (IsSBC(*tok->end)) {
    tok->type = cdbc_SBC;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexCBOTok(struct Token *tok) {
  if (IsCBO(*tok->end)) {
    tok->type = cdbc_CBO;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexCBCTok(struct Token *tok) {
  if (IsCBC(*tok->end)) {
    tok->type = cdbc_CBC;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexPlusTok(struct Token *tok) {
  if (IsPlus(*tok->end)) {
    tok->type = cdbc_PLUS;
    tok->end++;
  }
  return tok->beg != tok->end;
}

static int LexMinusTok(struct Token *tok) {
  if (IsMinus(*tok->end)) {
    tok->type = cdbc_MINUS;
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

#define EXPECT(ctx, token_type)                                                \
  if (CurTokType(ctx) != token_type) {                                         \
    return token_type;                                                         \
  }                                                                            \
  ConsumeTok(ctx);
#define EXPECT_PEEK(ctx, token_type)                                           \
  if (CurTokType(ctx) != token_type) {                                         \
    return token_type;                                                         \
  }
#define EXPECT_PARSE(CTX, FUNC, ATTR)                                          \
  {                                                                            \
    int r = FUNC(CTX, ATTR);                                                   \
    if (r != cdbc_OK) {                                                        \
      return r;                                                                \
    }                                                                          \
  }

CREATE_LEX_DBC_TOK(SIGTYPE_VALTYPE_)
CREATE_LEX_DBC_TOK(BA_DEF_DEF_REL_)
CREATE_LEX_DBC_TOK(BA_DEF_SGTYPE_)
CREATE_LEX_DBC_TOK(SIG_TYPE_REF_)
CREATE_LEX_DBC_TOK(ENVVAR_DATA_)
CREATE_LEX_DBC_TOK(SIG_VALTYPE_)
CREATE_LEX_DBC_TOK(SG_MUL_VAL_)
CREATE_LEX_DBC_TOK(BA_DEF_DEF_)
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
CREATE_LEX_DBC_TOK(BU_)
CREATE_LEX_DBC_TOK(EV_)

static int LexNextTok(struct parse_ctx *ctx) {
  typedef int (*lexf_t)(struct Token *tok);
  static const lexf_t lexf[] = {
      LexColonTok,
      LexSemicolonTok,
      LexCommaTok,
      LexEOITok,
      LexIntTok,
      LexHexTok,
      LexFloatTok,
      LexQuotedStrTok,
      LexORTok,
      LexATTok,
      LexBOTok,
      LexBCTok,
      LexSBOTok,
      LexSBCTok,
      LexCBOTok,
      LexCBCTok,
      LexPlusTok,
      LexMinusTok,
      LexEOITok,
      Lexcdbc_SIGTYPE_VALTYPE_Tok,
      Lexcdbc_BA_DEF_DEF_REL_Tok,
      Lexcdbc_BA_DEF_SGTYPE_Tok,
      Lexcdbc_SIG_TYPE_REF_Tok,
      Lexcdbc_ENVVAR_DATA_Tok,
      Lexcdbc_SIG_VALTYPE_Tok,
      Lexcdbc_SG_MUL_VAL_Tok,
      Lexcdbc_BA_DEF_DEF_Tok,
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
      Lexcdbc_BU_Tok,
      Lexcdbc_EV_Tok,
      LexIdentTok,
  };
  for (const lexf_t *f = lexf; f != lexf + (sizeof(lexf) / sizeof(lexf_t));
       f++) {
    ctx->in.nexttok->end = ctx->in.nexttok->beg;
    if ((*f)(ctx->in.nexttok)) {
      return 1;
    }
  }
  return 0;
}

static void Skip(struct Token *tok) {
  for (;;) {
    // Skip spaces \t
    if (IsSpace(*tok->beg)) {
      tok->beg++;
      tok->colno++;
    }
    // Skip line break \n
    else if (IsLF(*tok->beg)) {
      tok->beg++;
      tok->colno = 0;
      tok->lineno++;
    }
    // Skip \r\n
    else if (IsCR(tok->beg[0]) && IsLF(tok->beg[1])) {
      tok->beg += 2;
      tok->colno = 0;
      tok->lineno++;
    }
    // Skip \r
    else if (IsCR(tok->beg[0])) {
      tok->beg += 1;
      tok->colno++;
    }
    // Skip // -comments
    else if (IsSlash(tok->beg[0]) && IsSlash(tok->beg[1])) {
      tok->beg += 2;
      while (!IsEOI(*tok->beg) && IsLF(*tok->beg)) {
        tok->beg++;
      }
      tok->colno = 0;
      tok->lineno++;
    }
    // Skip /**/ -comments
    else if (IsSlash(tok->beg[0]) && IsStar(tok->beg[1])) {
      tok->beg += 2;
      tok->colno += 2;
      while (!IsEOI(*tok->beg) &&
             !(IsStar(tok->beg[0]) && IsSlash(tok->beg[1]))) {
        tok->beg++;
        tok->colno++;
        if (IsLF(*tok->beg)) {
          tok->colno = 0;
          tok->lineno++;
        }
      }
      tok->beg += 2;
      tok->colno += 2;
    } else {
      break;
    }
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
  case cdbc_NS_DESC_:
    return cdbc_new_symbol_NS_DESC_;
  }
  return 0;
}

static enum cdbc_token_type CurTokType(struct parse_ctx *ctx) {
  return ctx->in.curtok->type;
}

static enum cdbc_token_type NextTokType(struct parse_ctx *ctx) {
  return ctx->in.nexttok->type;
}

static union Variant *CurTokData(struct parse_ctx *ctx) {
  return &ctx->in.curtok->data;
}

static const char *CurTokBeg(struct parse_ctx *ctx) {
  return ctx->in.curtok->beg;
}

static const char *CurTokEnd(struct parse_ctx *ctx) {
  return ctx->in.curtok->end;
}

static enum cdbc_token_type ConsumeTok(struct parse_ctx *ctx) {
  int r = cdbc_OK;
  struct Token *tok;

  tok = ctx->in.curtok;
  ctx->in.curtok = ctx->in.nexttok;
  ctx->in.nexttok = NULL;
  if (CurTokType(ctx) != cdbc_EOI) {
    ctx->in.nexttok = tok;
    ctx->in.nexttok->beg = CurTokEnd(ctx);
    ctx->in.nexttok->lineno = ctx->in.curtok->lineno;
    ctx->in.nexttok->colno =
        ctx->in.curtok->colno + (CurTokEnd(ctx) - CurTokBeg(ctx));
    Skip(ctx->in.nexttok);
    r = LexNextTok(ctx);
  }
  return r;
}

static int ParseSignedInteger64(struct parse_ctx *ctx, int64_t *i) {
  EXPECT_PEEK(ctx, cdbc_INTEGER);
  *i = CurTokData(ctx)->i64;
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseUnsignedInteger8(struct parse_ctx *ctx, uint8_t *ui) {
  EXPECT_PEEK(ctx, cdbc_INTEGER);
  *ui = (uint8_t)CurTokData(ctx)->ui64;
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseUnsignedInteger32(struct parse_ctx *ctx, uint32_t *ui) {
  EXPECT_PEEK(ctx, cdbc_INTEGER);
  *ui = (uint32_t)CurTokData(ctx)->ui64;
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseUnsignedInteger64(struct parse_ctx *ctx, uint64_t *ui) {
  EXPECT_PEEK(ctx, cdbc_INTEGER);
  *ui = CurTokData(ctx)->ui64;
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseDecimal(struct parse_ctx *ctx, double *d) {
  EXPECT_PEEK(ctx, cdbc_DECIMAL);
  *d = CurTokData(ctx)->d;
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseSignedInteger64OrDecimal(struct parse_ctx *ctx, double *d) {
  {
    int64_t i;
    int r = ParseSignedInteger64(ctx, &i);
    if (r == cdbc_OK) {
      *d = i;
      return cdbc_OK;
    }
  }
  return ParseDecimal(ctx, d);
}

static int ParseUnsignedInteger64OrDecimal(struct parse_ctx *ctx, double *d) {
  {
    uint64_t ui;
    int r = ParseUnsignedInteger64(ctx, &ui);
    if (r == cdbc_OK) {
      *d = ui;
      return cdbc_OK;
    }
  }
  return ParseDecimal(ctx, d);
}

static int ParseByteOrder(struct parse_ctx *ctx,
                          enum cdbc_byte_order *byte_order) {
  if (*CurTokBeg(ctx) == '0') {
    *byte_order = cdbc_BigEndian;
  } else if (*CurTokBeg(ctx) == '1') {
    *byte_order = cdbc_LittleEndian;
  }
  EXPECT(ctx, cdbc_INTEGER);
  return cdbc_OK;
}

static int ParseValueType(struct parse_ctx *ctx,
                          enum cdbc_value_type *value_type) {
  if (*CurTokBeg(ctx) == '+') {
    *value_type = cdbc_Unsigned;
  } else if (*CurTokBeg(ctx) == '-') {
    *value_type = cdbc_Signed;
  }
  if (CurTokType(ctx) != cdbc_PLUS && CurTokType(ctx) != cdbc_MINUS) {
    return -CurTokType(ctx);
  }
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseEnvVarType(struct parse_ctx *ctx,
                           enum cdbc_env_var_type *env_var_type) {
  switch (CurTokData(ctx)->ui64) {
  case 0:
    *env_var_type = cdbc_env_var_type_integer;
    break;
  case 1:
    *env_var_type = cdbc_env_var_type_float;
    break;
  case 2:
    *env_var_type = cdbc_env_var_type_string;
    break;
  }
  EXPECT(ctx, cdbc_INTEGER);
  return cdbc_OK;
}

static int ParseEnvVarAccessType(struct parse_ctx *ctx,
                                 enum cdbc_env_var_access_type *access_type) {
  enum cdbc_env_var_access_type at;
  if (CurTokType(ctx) != cdbc_IDENT) {
    return cdbc_DUMMY_NODE;
  }
  if (strcmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR0") == 0) {
    *access_type = cdbc_env_var_access_type_DUMMY_NODE_VECTOR0;
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR1", 18) == 0) {
    *access_type = cdbc_env_var_access_type_DUMMY_NODE_VECTOR1;
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR2", 18) == 0) {
    *access_type = cdbc_env_var_access_type_DUMMY_NODE_VECTOR2;
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR3", 18) == 0) {
    *access_type = cdbc_env_var_access_type_DUMMY_NODE_VECTOR3;
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR8000", 21) == 0) {
    *access_type = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8000;
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR8001", 21) == 0) {
    *access_type = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8001;
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR8002", 21) == 0) {
    *access_type = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8002;
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR8003", 21) == 0) {
    *access_type = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8003;
  } else {
    return cdbc_DUMMY_NODE;
  }
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseIdent(struct parse_ctx *ctx, char *ident) {
  size_t len;

  EXPECT_PEEK(ctx, cdbc_IDENT);
  len = CurTokEnd(ctx) - CurTokBeg(ctx);
  len = len > CDBC_MAX_IDENT_LEN ? CDBC_MAX_IDENT_LEN : len;
  memcpy(ident, CurTokBeg(ctx), len);
  ident[len] = '\0';
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int _ParseQuotedString(struct parse_ctx *ctx, size_t max_len,
                              char *ident) {
  size_t len;

  EXPECT_PEEK(ctx, cdbc_QUOTED_STR);
  len = CurTokEnd(ctx) - CurTokBeg(ctx) - 2;
  len = len > max_len ? max_len : len;
  memcpy(ident, CurTokBeg(ctx) + 1, len);
  ident[len] = '\0';
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseUnit(struct parse_ctx *ctx, char *unit) {
  return _ParseQuotedString(ctx, CDBC_MAX_UNIT_STR_LEN, unit);
}

static int ParseComment(struct parse_ctx *ctx, char *comment) {
  return _ParseQuotedString(ctx, CDBC_MAX_COMMENT_STR_LEN, comment);
}

static int ParseVERSION(struct parse_ctx *ctx, char *ver) {
  size_t len;

  EXPECT(ctx, cdbc_VERSION);
  if (CurTokType(ctx) == cdbc_QUOTED_STR) {
    len = CurTokEnd(ctx) - CurTokBeg(ctx) - 2;
    len = len > CDBC_MAX_VERSION_STR_LEN ? CDBC_MAX_VERSION_STR_LEN : len;
    memcpy(ver, CurTokBeg(ctx) + 1, len);
    ver[len] = '\0';
  }
  EXPECT(ctx, cdbc_QUOTED_STR);
  return cdbc_OK;
}

static int ParseNS_(struct parse_ctx *ctx, int32_t *ns) {
  int32_t n;

  EXPECT(ctx, cdbc_NS_);
  EXPECT(ctx, cdbc_COLON);
  *ns = 0;
  while ((n = IsNewSymbolTok(CurTokType(ctx))) &&
         (IsNewSymbolTok(NextTokType(ctx)) || NextTokType(ctx) == cdbc_EOI)) {
    *ns |= n;
    ConsumeTok(ctx);
  }
  return cdbc_OK;
}

static int ParseBS_(struct parse_ctx *ctx, struct cdbc_bit_timing *bt) {
  bt->valid = 0;
  EXPECT(ctx, cdbc_BS_);
  EXPECT(ctx, cdbc_COLON);
  if (CurTokType(ctx) == cdbc_INTEGER) {
    bt->baudrate = CurTokData(ctx)->ui64;
    ConsumeTok(ctx);
    EXPECT(ctx, cdbc_COLON);
    bt->btr1 = CurTokData(ctx)->ui64;
    EXPECT(ctx, cdbc_INTEGER);
    EXPECT(ctx, cdbc_COMMA);
    bt->btr2 = CurTokData(ctx)->ui64;
    EXPECT(ctx, cdbc_INTEGER);
    bt->valid = 1;
  }
  return cdbc_OK;
}

static int ParseBU_(struct parse_ctx *ctx, struct cdbc_bu_nodes *bu_nodes) {
  if (CurTokType(ctx) == cdbc_BU_) {
    EXPECT(ctx, cdbc_BU_);
    EXPECT(ctx, cdbc_COLON);
    bu_nodes->num_nodes = 0;
    while (CurTokType(ctx) == cdbc_IDENT) {
      ParseIdent(ctx, bu_nodes->nodes[bu_nodes->num_nodes].name);
      bu_nodes->num_nodes++;
    }
  }
  return cdbc_OK;
}

static int ParseValueDescription(struct parse_ctx *ctx,
                                 struct cdbc_value_description *vdesc) {
  vdesc->value = CurTokData(ctx)->ui64;
  EXPECT(ctx, cdbc_INTEGER);
  EXPECT_PEEK(ctx, cdbc_QUOTED_STR);
  return _ParseQuotedString(ctx, CDBC_MAX_VALUE_DESCRIPTION_STR_LEN,
                            vdesc->desc);
}

static int ParseVAL_TABLE_(struct parse_ctx *ctx,
                           struct cdbc_value_table *vtab) {
  int r;
  struct cdbc_value_description **next;

  ConsumeTok(ctx);
  r = ParseIdent(ctx, vtab->name);
  if (r != cdbc_OK) {
    return r;
  }
  vtab->num_valdescs = 0;
  while (CurTokType(ctx) == cdbc_INTEGER) {
    r = ParseValueDescription(ctx, &vtab->valdescs[vtab->num_valdescs]);
    if (r != cdbc_OK) {
      return r;
    }
    vtab->num_valdescs++;
  }
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseSG_(struct parse_ctx *ctx, struct cdbc_signal *sig);

static int ParseNode(struct parse_ctx *ctx, struct cdbc_node *node) {
  return ParseIdent(ctx, node->name);
}

static int ParseBO_(struct parse_ctx *ctx, struct cdbc_message *msg) {
  struct cdbc_signal **next;

  EXPECT(ctx, cdbc_BO_);
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &msg->id);
  EXPECT_PARSE(ctx, ParseIdent, msg->name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_PARSE(ctx, ParseUnsignedInteger8, &msg->message_size);
  EXPECT_PARSE(ctx, ParseNode, &msg->transmitter);
  msg->num_signals = 0;
  while (CurTokType(ctx) == cdbc_SG_) {
    EXPECT_PARSE(ctx, ParseSG_, &msg->signals[msg->num_signals]);
    msg->num_signals++;
  }
  return cdbc_OK;
}

static int ParseSG_(struct parse_ctx *ctx, struct cdbc_signal *sig) {
  int r;
  size_t len;

  EXPECT(ctx, cdbc_SG_);
  EXPECT_PARSE(ctx, ParseIdent, sig->name);
  if (CurTokType(ctx) == cdbc_IDENT) {
    len = CurTokEnd(ctx) - CurTokBeg(ctx);
    if (len == 1 && *CurTokBeg(ctx) == 'M') {
      sig->mux_indicator = 'M';
    } else if (*CurTokBeg(ctx) == 'm' && len > 1) {
      char *end = NULL;
      sig->mux_indicator = 'm';
      sig->mux_switch_value = strtoull(CurTokBeg(ctx) + 1, &end, 10);
      if (CurTokEnd(ctx) != end) {
        return -CurTokType(ctx);
      }
    } else {
      return -CurTokType(ctx);
    }
    ConsumeTok(ctx);
  }
  EXPECT(ctx, cdbc_COLON);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sig->start_bit);
  EXPECT(ctx, cdbc_OR);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sig->bit_size);
  EXPECT(ctx, cdbc_AT);
  EXPECT_PARSE(ctx, ParseByteOrder, &sig->byte_order);
  EXPECT_PARSE(ctx, ParseValueType, &sig->value_type);
  EXPECT(ctx, cdbc_BO);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sig->factor);
  EXPECT(ctx, cdbc_COMMA);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sig->offset);
  EXPECT(ctx, cdbc_BC);
  EXPECT(ctx, cdbc_SBO);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sig->minimum);
  EXPECT(ctx, cdbc_OR);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sig->maximum);
  EXPECT(ctx, cdbc_SBC);
  EXPECT_PARSE(ctx, ParseUnit, sig->unit);
  sig->num_receivers = 0;
  for (;;) {
    r = ParseIdent(ctx, sig->receivers[sig->num_receivers].name);
    if (r != cdbc_OK) {
      break;
    }
    sig->num_receivers++;
    if (CurTokType(ctx) != cdbc_COMMA) {
      break;
    }
    ConsumeTok(ctx);
  }
  return cdbc_OK;
}

static int ParseBO_TX_BU_(struct parse_ctx *ctx,
                          struct cdbc_message_transmitter *msg_trans) {
  struct cdbc_node *tmp = NULL;
  struct cdbc_node **next = &tmp;

  EXPECT(ctx, cdbc_BO_TX_BU_);
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &msg_trans->message_id);
  EXPECT(ctx, cdbc_COLON);
  msg_trans->num_transmitters = 0;
  while (CurTokType(ctx) == cdbc_IDENT) {
    if (msg_trans->num_transmitters >= CDBC_MAX_MSG_TRANSMITTERS_LEN) {
      return cdbc_TOO_MANY_MSG_TRANSMITTERS;
    }
    EXPECT_PARSE(ctx, ParseNode,
                 &msg_trans->transmitters[msg_trans->num_transmitters]);
    msg_trans->num_transmitters++;
  }
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}
static int ParseEV_(struct parse_ctx *ctx,
                    struct cdbc_environment_variable *env_var) {
  EXPECT(ctx, cdbc_EV_);
  EXPECT_PARSE(ctx, ParseIdent, env_var->name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_PARSE(ctx, ParseEnvVarType, &env_var->type);
  EXPECT(ctx, cdbc_SBO);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64OrDecimal, &env_var->minimum);
  EXPECT(ctx, cdbc_OR);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64OrDecimal, &env_var->maximum);
  EXPECT(ctx, cdbc_SBC);
  EXPECT_PARSE(ctx, ParseUnit, env_var->unit);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64OrDecimal, &env_var->init_val);
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &env_var->id);
  EXPECT_PARSE(ctx, ParseEnvVarAccessType, &env_var->access_type);
  env_var->num_access_nodes = 1;
  EXPECT_PARSE(ctx, ParseNode, &env_var->access_nodes[0]);
  while (CurTokType(ctx) == cdbc_COMMA) {
    ConsumeTok(ctx);
    EXPECT_PARSE(ctx, ParseNode,
                 &env_var->access_nodes[env_var->num_access_nodes]);
    env_var->num_access_nodes++;
  }
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int
ParseENVVAR_DATA_(struct parse_ctx *ctx,
                  struct cdbc_environment_variable_data *env_var_data) {
  EXPECT(ctx, cdbc_ENVVAR_DATA_);
  EXPECT_PARSE(ctx, ParseIdent, env_var_data->name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64, &env_var_data->size);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseSGTYPE_(struct parse_ctx *ctx, struct cdbc_sgtype *sgtype) {
  EXPECT(ctx, cdbc_SGTYPE_);
  EXPECT_PARSE(ctx, ParseIdent, sgtype->name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sgtype->bit_size);
  EXPECT(ctx, cdbc_AT);
  EXPECT_PARSE(ctx, ParseByteOrder, &sgtype->byte_order);
  EXPECT_PARSE(ctx, ParseValueType, &sgtype->value_type);
  EXPECT(ctx, cdbc_BO);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->factor);
  EXPECT(ctx, cdbc_COMMA);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->offset);
  EXPECT(ctx, cdbc_BC);
  EXPECT(ctx, cdbc_SBO);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->minimum);
  EXPECT(ctx, cdbc_OR);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->maximum);
  EXPECT(ctx, cdbc_SBC);
  EXPECT_PARSE(ctx, ParseUnit, sgtype->unit);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->default_value);
  EXPECT(ctx, cdbc_COMMA);
  EXPECT_PARSE(ctx, ParseIdent, sgtype->value_table_name);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseCM_(struct parse_ctx *ctx, struct cdbc_comment *comment) {
  EXPECT(ctx, cdbc_CM_);
  switch (CurTokType(ctx)) {
  case cdbc_QUOTED_STR:
    comment->type = cdbc_comment_type_network;
    EXPECT_PARSE(ctx, ParseComment, comment->network.comment);
    break;
  case cdbc_BU_:
    comment->type = cdbc_comment_type_node;
    EXPECT_PARSE(ctx, ParseIdent, comment->node.node_name);
    EXPECT_PARSE(ctx, ParseComment, comment->node.comment);
    break;
  case cdbc_BO_:
    comment->type = cdbc_comment_type_message;
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &comment->message.message_id);
    EXPECT_PARSE(ctx, ParseComment, comment->message.comment);
    break;
  case cdbc_SG_:
    comment->type = cdbc_comment_type_signal;
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &comment->signal.message_id);
    EXPECT_PARSE(ctx, ParseIdent, comment->signal.signal_name);
    EXPECT_PARSE(ctx, ParseComment, comment->signal.comment);
    break;
  case cdbc_EV_:
    comment->type = cdbc_comment_type_env_var;
    EXPECT_PARSE(ctx, ParseIdent, comment->env_var.env_var_name);
    EXPECT_PARSE(ctx, ParseComment, comment->env_var.comment);
    break;
  default:
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

static int InitInput(struct parse_ctx *ctx, const char *str) {
  ctx->in.curtok = &ctx->in.toks[0];
  ctx->in.nexttok = &ctx->in.toks[1];
  ctx->in.nexttok->beg = str;
  ctx->in.curtok->colno = 0;
  ctx->in.curtok->lineno = 0;
  ctx->in.nexttok->colno = 0;
  ctx->in.nexttok->lineno = 0;
  Skip(ctx->in.nexttok);
  if (!LexNextTok(ctx)) {
    return 0;
  }
  return !ConsumeTok(ctx);
}

#define NONE_OR_MANY(CTX, TOKEN, TYPE, BEGIN, PARSE_FUNC)                      \
  {                                                                            \
    TYPE **cur = &BEGIN;                                                       \
    while (CurTokType(CTX) == TOKEN) {                                         \
      *cur = malloc(sizeof(TYPE));                                             \
      r = PARSE_FUNC(CTX, *cur);                                               \
      if (r != 0) {                                                            \
        CTX->res->lineno = CTX->in.curtok->lineno;                             \
        CTX->res->colno = CTX->in.curtok->colno;                               \
        return r;                                                              \
      }                                                                        \
      cur = &(*cur)->next;                                                     \
    }                                                                          \
  }

static int ParseNetwork(struct parse_ctx *ctx) {
  int r;

  memset(ctx->net, 0, sizeof(struct cdbc_network));

  r = ParseVERSION(ctx, ctx->net->version);
  if (r != 0) {
    ctx->res->lineno = ctx->in.curtok->lineno;
    ctx->res->colno = ctx->in.curtok->colno;
    return r;
  }
  r = ParseNS_(ctx, &ctx->net->new_symbols);
  if (r != 0 && r != cdbc_NS_) {
    ctx->res->lineno = ctx->in.curtok->lineno;
    ctx->res->colno = ctx->in.curtok->colno;
    return r;
  }
  r = ParseBS_(ctx, &ctx->net->bit_timing);
  if (r != 0) {
    ctx->res->lineno = ctx->in.curtok->lineno;
    ctx->res->colno = ctx->in.curtok->colno;
    return r;
  }
  r = ParseBU_(ctx, &ctx->net->bu_nodes);
  if (r != 0) {
    ctx->res->lineno = ctx->in.curtok->lineno;
    ctx->res->colno = ctx->in.curtok->colno;
    return r;
  }

  NONE_OR_MANY(ctx, cdbc_VAL_TABLE_, struct cdbc_value_table,
               ctx->net->val_tables, ParseVAL_TABLE_)
  NONE_OR_MANY(ctx, cdbc_BO_, struct cdbc_message, ctx->net->msgs, ParseBO_)
  NONE_OR_MANY(ctx, cdbc_BO_TX_BU_, struct cdbc_message_transmitter,
               ctx->net->msg_trans, ParseBO_TX_BU_)
  NONE_OR_MANY(ctx, cdbc_EV_, struct cdbc_environment_variable,
               ctx->net->env_vars, ParseEV_)
  NONE_OR_MANY(ctx, cdbc_ENVVAR_DATA_, struct cdbc_environment_variable_data,
               ctx->net->env_vars_data, ParseENVVAR_DATA_)
  NONE_OR_MANY(ctx, cdbc_SGTYPE_, struct cdbc_sgtype, ctx->net->sgtypes,
               ParseSGTYPE_)
  NONE_OR_MANY(ctx, cdbc_CM_, struct cdbc_comment, ctx->net->comments, ParseCM_)
  if (CurTokType(ctx) != cdbc_EOI) {
    ctx->res->lineno = ctx->in.curtok->lineno;
    ctx->res->colno = ctx->in.curtok->colno;
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

int cdbc_dbc_from_memory(const char *str, struct cdbc_network *net,
                         struct cdbc_result *res) {
  struct parse_ctx ctx;

  ctx.res = res;
  ctx.net = net;

  InitInput(&ctx, str);

  return ParseNetwork(&ctx);
}

#define FREE_LIST(LIST, TYPE)                                                  \
  {                                                                            \
    TYPE *next;                                                                \
    while (LIST) {                                                             \
      next = LIST->next;                                                       \
      free(LIST);                                                              \
      LIST = next;                                                             \
    }                                                                          \
  }

void cdbc_dbc_free(struct cdbc_network *net) {
  FREE_LIST(net->val_tables, struct cdbc_value_table);
  FREE_LIST(net->msgs, struct cdbc_message);
  FREE_LIST(net->msg_trans, struct cdbc_message_transmitter);
  FREE_LIST(net->env_vars, struct cdbc_environment_variable);
  FREE_LIST(net->env_vars_data, struct cdbc_environment_variable_data);
  FREE_LIST(net->sgtypes, struct cdbc_sgtype);
  FREE_LIST(net->comments, struct cdbc_comment);
}
