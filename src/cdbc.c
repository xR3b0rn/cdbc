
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
  size_t lineno, colno;
  union {
    double d;
    int64_t i64;
    uint64_t ui64;
  } data;
};

struct Input {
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
  if (*tok->end == '0' && (tok->end[1] == 'x' || tok->end[1] == 'X')) {
    tok->type = cdbc_INTEGER;
    tok->data.ui64 = strtoull(tok->beg, &tok->end, 16);
  }
  return tok->beg != tok->end;
}

static int LexIntTok(struct Token *tok) {
  tok->type = cdbc_INTEGER;
  int neg = 0;
  char *beg = tok->beg;
  if (*beg == '-') {
    neg = 1;
    beg++;
  } else if (*beg == '+') {
    beg++;
  }
  if (neg) {
    tok->data.i64 = -strtoll(beg, &tok->end, 10);
  } else {
    tok->data.ui64 = strtoull(beg, &tok->end, 10);
  }
  return beg != tok->end && *tok->end != '.';
}

static int LexFloatTok(struct Token *tok) {
  tok->type = cdbc_DECIMAL;
  tok->data.d = strtod(tok->beg, &tok->end);
  return tok->beg != tok->end;
}

static int LexIdentTok(struct Token *tok) {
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

#define EXPECT(in, token_type)                                                 \
  if (in->curtok->type != token_type) {                                        \
    return token_type;                                                         \
  }                                                                            \
  ConsumeTok(in);
#define EXPECT_PEEK(in, token_type)                                            \
  if (in->curtok->type != token_type) {                                        \
    return token_type;                                                         \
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

static int LexNextTok(struct Input *in) {
  typedef int (*lexf_t)(struct Token * tok);
  static lexf_t lexf[] = {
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

static int ConsumeTok(struct Input *in) {
  int r = 0;
  struct Token *tok = in->curtok;
  in->curtok = in->nexttok;
  in->nexttok = NULL;
  if (in->curtok->type != cdbc_EOI) {
    in->nexttok = tok;
    in->nexttok->beg = in->curtok->end;
    in->nexttok->lineno = in->curtok->lineno;
    in->nexttok->colno =
        in->curtok->colno + (in->curtok->end - in->curtok->beg);
    Skip(in->nexttok);
    r = LexNextTok(in);
  }
  return r;
}

static int ParseIdent(struct Input *in,
#ifdef COUNT_ONLY
                      size_t *byte_count
#else
                      char **ident, char **mem
#endif
) {
  EXPECT_PEEK(in, cdbc_IDENT);
  size_t len = in->curtok->end - in->curtok->beg;
#ifdef COUNT_ONLY
  *byte_count += len + 1;
#else
  *ident = *mem;
  *mem += len + 1;
  memcpy(*ident, in->curtok->beg, len);
  (*ident)[len] = '\0';
#endif
  ConsumeTok(in);
  return 0;
};

static int ParseQuotedString(struct Input *in,
#ifdef COUNT_ONLY
                             size_t *byte_count
#else
                             char **ident, char **mem
#endif
) {
  EXPECT_PEEK(in, cdbc_QUOTED_STR);
  size_t len = in->curtok->end - in->curtok->beg - 2;
#ifdef COUNT_ONLY
  *byte_count += len + 1;
#else
  *ident = *mem;
  *mem += len + 1;
  memcpy(*ident, in->curtok->beg + 1, len);
  (*ident)[len] = '\0';
#endif
  ConsumeTok(in);
  return 0;
}
static int ParseVERSION(struct Input *in,
#ifdef COUNT_ONLY
                        size_t *byte_count
#else
                        char **ver, char **mem
#endif
) {
  EXPECT(in, cdbc_VERSION);
  if (in->curtok->type == cdbc_QUOTED_STR) {
    size_t len = in->curtok->end - in->curtok->beg - 2;
#ifdef COUNT_ONLY
    *byte_count += len + 1;
#else
    *ver = *mem;
    *mem += len + 1;
    memcpy(*ver, in->curtok->beg + 1, len);
    (*ver)[len] = '\0';
#endif
  }
  EXPECT(in, cdbc_QUOTED_STR);
  return 0;
}
static int ParseNS_(struct Input *in
#ifndef COUNT_ONLY
                    ,
                    int32_t *ns
#endif
) {
  EXPECT(in, cdbc_NS_);
  EXPECT(in, cdbc_COLON);
  int32_t n;
#ifndef COUNT_ONLY
  *ns = 0;
#endif
  while ((n = IsNewSymbolTok(in->curtok->type)) &&
         (IsNewSymbolTok(in->nexttok->type) || in->nexttok->type == cdbc_EOI)) {
#ifndef COUNT_ONLY
    *ns |= n;
#endif
    ConsumeTok(in);
  }
  return 0;
}

static int ParseBS_(struct Input *in
#ifndef COUNT_ONLY
                    ,
                    struct cdbc_bit_timing *bt
#endif
) {
#ifndef COUNT_ONLY
  bt->valid = 0;
#endif
  EXPECT(in, cdbc_BS_);
  EXPECT(in, cdbc_COLON);
  if (in->curtok->type == cdbc_INTEGER) {
#ifndef COUNT_ONLY
    bt->baudrate = in->curtok->data.ui64;
#endif
    ConsumeTok(in);
    EXPECT(in, cdbc_COLON);
#ifndef COUNT_ONLY
    bt->btr1 = in->curtok->data.ui64;
#endif
    EXPECT(in, cdbc_INTEGER);
    EXPECT(in, cdbc_COMMA);
#ifndef COUNT_ONLY
    bt->btr2 = in->curtok->data.ui64;
#endif
    EXPECT(in, cdbc_INTEGER);
#ifndef COUNT_ONLY
    bt->valid = 1;
#endif
  }
  return 0;
}

static int ParseBU_(struct Input *in, size_t *nnodes,
#ifdef COUNT_ONLY
                    size_t *byte_count
#else
                    char ***nodes, char **mem
#endif
) {
  EXPECT(in, cdbc_BU_);
  EXPECT(in, cdbc_COLON);
#ifdef COUNT_ONLY
  *nnodes = 0;
#else
  *nodes = (char **)*mem;
  *mem += sizeof(char *) * *nnodes;
#endif
  size_t nodes_consumed = 0;
  while (in->curtok->type == cdbc_IDENT) {
    char **ident = NULL;
#ifdef COUNT_ONLY
    (*nnodes)++;
    *byte_count += sizeof(char *);
    int r = ParseIdent(in, byte_count);
#else
    ident = &(*nodes)[nodes_consumed];
    int r = ParseIdent(in, ident, mem);
#endif
    if (r != 0) {
      return r;
    }
    nodes_consumed++;
  }
  return 0;
}

static int ParseValueDescription(struct Input *in,
#ifdef COUNT_ONLY
                                 size_t *byte_count
#else
                                 struct cdbc_value_description **valdesc,
                                 char **mem
#endif
) {
  EXPECT_PEEK(in, cdbc_INTEGER);
#ifdef COUNT_ONLY
  *byte_count += sizeof(struct cdbc_value_description);
#else
  *valdesc = (struct cdbc_value_description *)*mem;
  *mem += sizeof(struct cdbc_value_description);
  (*valdesc)->value = (uint64_t)(in->curtok->data.i64);
  (*valdesc)->next = NULL;
#endif
  ConsumeTok(in);
  EXPECT_PEEK(in, cdbc_QUOTED_STR);
  char **desc = NULL;
#ifdef COUNT_ONLY
  int r = ParseQuotedString(in, byte_count);
#else
  desc = &(*valdesc)->desc;
  int r = ParseQuotedString(in, desc, mem);
#endif
  return r;
}
static int ParseVAL_TABLE_(struct Input *in,
#ifdef COUNT_ONLY
                           size_t *byte_count
#else
                           struct cdbc_value_table *valtab, char **mem
#endif
) {
  EXPECT(in, cdbc_VAL_TABLE_);
  EXPECT_PEEK(in, cdbc_IDENT);
  size_t len_name = in->curtok->end - in->curtok->beg;
  char **name = NULL;
#ifdef COUNT_ONLY
  int r = ParseIdent(in, byte_count);
#else
  name = &valtab->name;
  int r = ParseIdent(in, name, mem);
#endif
  if (r != 0)
    return r;
  size_t consumed_valdescs = 0;
  struct cdbc_value_description **next = NULL;
#ifndef COUNT_ONLY
  valtab->valdescs = NULL;
  next = &valtab->valdescs;
#endif
  while (in->curtok->type == cdbc_INTEGER) {
#ifdef COUNT_ONLY
    int r = ParseValueDescription(in, byte_count);
#else
    int r = ParseValueDescription(in, next, mem);
#endif
    if (r != 0)
      return r;
#ifndef COUNT_ONLY
    next = &(*next)->next;
#endif
  }
  EXPECT(in, cdbc_SEMICOLON);
  return 0;
}

static int ParseSG_(struct Input *in,
#ifdef COUNT_ONLY
                    size_t *byte_count
#else
                    struct cdbc_signal *sig, char **mem
#endif
);
static int ParseNode(struct Input *in,
#ifdef COUNT_ONLY
                     size_t *byte_count
#else
                     struct cdbc_node *node, char **mem
#endif
) {
  char **name = NULL;
#ifdef COUNT_ONLY
  return ParseIdent(in, byte_count);
#else
  name = &node->name;
  return ParseIdent(in, name, mem);
#endif
}
static int ParseBO_(struct Input *in,
#ifdef COUNT_ONLY
                    size_t *byte_count
#else
                    struct cdbc_message *msg, char **mem
#endif
) {
  int r;
  EXPECT(in, cdbc_BO_);
#ifndef COUNT_ONLY
  msg->id = (uint32_t)in->toks->data.ui64;
#endif
  EXPECT(in, cdbc_INTEGER);
  char **name = NULL;
#ifdef COUNT_ONLY
  r = ParseIdent(in, byte_count);
#else
  name = &msg->name;
  r = ParseIdent(in, name, mem);
#endif
  if (r != 0) {
    return r;
  }
  EXPECT(in, cdbc_COLON);
#ifndef COUNT_ONLY
  msg->message_size = (uint8_t)in->curtok->data.ui64;
#endif
  EXPECT(in, cdbc_INTEGER);
  struct cdbc_node *trans = NULL;
#ifdef COUNT_ONLY
  *byte_count += sizeof(struct cdbc_node);
  r = ParseNode(in, byte_count);
#else
  msg->transmitter = (struct cdbc_node *)*mem;
  *mem += sizeof(struct cdbc_node);
  trans = msg->transmitter;
  r = ParseNode(in, trans, mem);
#endif
  if (r != 0) {
    return r;
  }
  struct cdbc_signal **next = NULL;
#ifndef COUNT_ONLY
  next = &msg->signals;
#endif
  while (in->curtok->type == cdbc_SG_) {
#ifdef COUNT_ONLY
    *byte_count += sizeof(struct cdbc_signal);
    r = ParseSG_(in, byte_count);
#else
    *next = (struct cdbc_signal *)*mem;
    *mem += sizeof(struct cdbc_signal);
    memset(*next, 0, sizeof(struct cdbc_signal));
    r = ParseSG_(in, *next, mem);
#endif
    if (r != 0) {
      return r;
    }
#ifndef COUNT_ONLY
    next = &((*next)->next);
#endif
  }
  return 0;
}

static int ParseSG_(struct Input *in,
#ifdef COUNT_ONLY
                    size_t *byte_count
#else
                    struct cdbc_signal *sig, char **mem
#endif
) {
  int r;
  EXPECT(in, cdbc_SG_);
#ifdef COUNT_ONLY
  r = ParseIdent(in, byte_count);
#else
  r = ParseIdent(in, &sig->name, mem);
#endif
  if (r != 0) {
    return r;
  }
  if (in->curtok->type == cdbc_IDENT) {
    size_t len = in->curtok->end - in->curtok->beg;
    if (len == 1 && *in->curtok->beg == 'M') {
#ifndef COUNT_ONLY
      sig->mux_indicator = 'M';
#endif
    } else if (*in->curtok->beg == 'm' && len > 1) {
      char *end = NULL;
#ifndef COUNT_ONLY
      sig->mux_indicator = 'm';
      sig->mux_switch_value =
#endif
          strtoull(in->curtok->beg + 1, &end, 10);
      if (in->curtok->end != end) {
        return in->curtok->type;
      }
    } else {
      return in->curtok->type;
    }
    ConsumeTok(in);
  }
  EXPECT(in, cdbc_COLON);
#ifndef COUNT_ONLY
  sig->start_bit = in->curtok->data.ui64;
#endif
  EXPECT(in, cdbc_INTEGER);
  EXPECT(in, cdbc_OR);
#ifndef COUNT_ONLY
  sig->bit_size = in->curtok->data.ui64;
#endif
  EXPECT(in, cdbc_INTEGER);
  EXPECT(in, cdbc_AT);
  if (*in->curtok->beg == '0') {
#ifndef COUNT_ONLY
    sig->byte_order = cdbc_BigEndian;
#endif
  } else if (*in->curtok->beg == '1') {
#ifndef COUNT_ONLY
    sig->byte_order = cdbc_LittleEndian;
#endif
  } else {
    return cdbc_INTEGER;
  }
  EXPECT(in, cdbc_INTEGER);
  if (*in->curtok->beg == '+') {
#ifndef COUNT_ONLY
    sig->value_type = cdbc_Unsigned;
#endif
  } else if (*in->curtok->beg == '-') {
#ifndef COUNT_ONLY
    sig->value_type = cdbc_Signed;
#endif
  } else {
    return cdbc_INTEGER;
  }
  if (in->curtok->type != cdbc_PLUS && in->curtok->type != cdbc_MINUS) {
    return cdbc_PLUS;
  }
  ConsumeTok(in);
  EXPECT(in, cdbc_BO);
  if (in->curtok->type != cdbc_INTEGER && in->curtok->type != cdbc_DECIMAL) {
    return cdbc_DECIMAL;
  }
#ifndef COUNT_ONLY
  if (in->curtok->type == cdbc_INTEGER) {
    sig->factor = (double)in->curtok->data.i64;
  } else {
    sig->factor = in->curtok->data.d;
  }
#endif
  ConsumeTok(in);
  EXPECT(in, cdbc_COMMA);
  if (in->curtok->type != cdbc_INTEGER && in->curtok->type != cdbc_DECIMAL) {
    return cdbc_DECIMAL;
  }
#ifndef COUNT_ONLY
  if (in->curtok->type == cdbc_INTEGER) {
    sig->offset = (double)in->curtok->data.i64;
  } else {
    sig->offset = in->curtok->data.d;
  }
#endif
  ConsumeTok(in);
  EXPECT(in, cdbc_BC);
  EXPECT(in, cdbc_SBO);
  if (in->curtok->type != cdbc_INTEGER && in->curtok->type != cdbc_DECIMAL) {
    return cdbc_DECIMAL;
  }
#ifndef COUNT_ONLY
  if (in->curtok->type == cdbc_INTEGER) {
    sig->minimum = (double)in->curtok->data.i64;
  } else {
    sig->minimum = in->curtok->data.d;
  }
#endif
  ConsumeTok(in);
  EXPECT(in, cdbc_OR);
  if (in->curtok->type != cdbc_INTEGER && in->curtok->type != cdbc_DECIMAL) {
    return cdbc_DECIMAL;
  }
#ifndef COUNT_ONLY
  if (in->curtok->type == cdbc_INTEGER) {
    sig->maximum = (double)in->curtok->data.i64;
  } else {
    sig->maximum = in->curtok->data.d;
  }
#endif
  ConsumeTok(in);
  EXPECT(in, cdbc_SBC);
#ifdef COUNT_ONLY
  r = ParseQuotedString(in, byte_count);
#else
  r = ParseQuotedString(in, &sig->unit, mem);
  struct cdbc_node **next_recv;
  next_recv = &sig->receivers;
  *next_recv = NULL;
#endif
  for (;;) {
#ifdef COUNT_ONLY
    *byte_count += sizeof(struct cdbc_node);
    r = ParseIdent(in, byte_count);
#else
    *next_recv = (struct cdbc_node *)*mem;
    *mem += sizeof(struct cdbc_node);
    r = ParseIdent(in, &(*next_recv)->name, mem);
#endif
    if (r != 0) {
      return r;
    }
#ifndef COUNT_ONLY
    next_recv = &(*next_recv)->next;
#endif
    if (in->curtok->type != cdbc_COMMA) {
      break;
    }
    ConsumeTok(in);
  }
  return 0;
}

static int ParseBO_TX_BU_(struct Input *in,
#ifdef COUNT_ONLY
                          size_t *byte_count
#else
                          struct cdbc_message_transmitter *msg_trans, char **mem
#endif
) {
  int r;
  EXPECT(in, cdbc_BO_TX_BU_);
#ifndef COUNT_ONLY
  msg_trans->message_id = (uint32_t)in->curtok->data.ui64;
#endif
  EXPECT(in, cdbc_INTEGER);
  ;
  EXPECT(in, cdbc_COLON);
  struct cdbc_node *tmp = NULL;
  struct cdbc_node **next = &tmp;
#ifndef COUNT_ONLY
  next = &msg_trans->transmitters;
#endif
  while (in->curtok->type == cdbc_IDENT) {
#ifdef COUNT_ONLY
    *byte_count += sizeof(struct cdbc_node);
    r = ParseNode(in, byte_count);
#else
    *next = (struct cdbc_node *)*mem;
    *mem += sizeof(struct cdbc_node);
    memset(*next, 0, sizeof(struct cdbc_node));
    r = ParseNode(in, *next, mem);
#endif
    if (r != 0) {
      return r;
    }
#ifndef COUNT_ONLY
    next = &(*next)->next;
#endif
  }
  EXPECT(in, cdbc_SEMICOLON);
  return 0;
}

static int ParseEV_(struct Input *in,
#ifdef COUNT_ONLY
                    size_t *byte_count
#else
                    struct cdbc_environment_variable *env_var, char **mem
#endif
) {
  int r;
  EXPECT(in, cdbc_EV_);
#ifdef COUNT_ONLY
  r = ParseIdent(in, byte_count);
#else
  r = ParseIdent(in, &env_var->name, mem);
#endif
  if (r != 0) {
    return r;
  }
  EXPECT(in, cdbc_COLON);
#ifndef COUNT_ONLY
  switch (in->curtok->data.ui64) {
  case 0:
    env_var->type = cdbc_env_var_type_integer;
    break;
  case 1:
    env_var->type = cdbc_env_var_type_float;
    break;
  case 2:
    env_var->type = cdbc_env_var_type_string;
    break;
  }
#endif
  EXPECT(in, cdbc_INTEGER);
  EXPECT(in, cdbc_SBO);
  if (in->curtok->type != cdbc_INTEGER && in->curtok->type != cdbc_DECIMAL) {
    return cdbc_DECIMAL;
  }
#ifndef COUNT_ONLY
  if (in->curtok->type == cdbc_INTEGER) {
    env_var->minimum = (double)in->curtok->data.ui64;
  } else if (in->curtok->type == cdbc_DECIMAL) {
    env_var->minimum = in->curtok->data.d;
  }
#endif
  ConsumeTok(in);
  EXPECT(in, cdbc_OR);
  if (in->curtok->type != cdbc_INTEGER && in->curtok->type != cdbc_DECIMAL) {
    return cdbc_DECIMAL;
  }
#ifndef COUNT_ONLY
  if (in->curtok->type == cdbc_INTEGER) {
    env_var->maximum = (double)in->curtok->data.ui64;
  } else if (in->curtok->type == cdbc_DECIMAL) {
    env_var->maximum = in->curtok->data.d;
  }
#endif
  ConsumeTok(in);
  EXPECT(in, cdbc_SBC);
#ifdef COUNT_ONLY
  r = ParseQuotedString(in, byte_count);
#else
  r = ParseQuotedString(in, &env_var->unit, mem);
#endif
  if (r != 0) {
    return r;
  }
  if (in->curtok->type != cdbc_INTEGER && in->curtok->type != cdbc_DECIMAL) {
    return cdbc_DECIMAL;
  }
#ifndef COUNT_ONLY
  if (in->curtok->type == cdbc_INTEGER) {
    env_var->init_val = (double)in->curtok->data.ui64;
  } else {
    env_var->init_val = in->curtok->data.d;
  }
#endif
  ConsumeTok(in);
#ifndef COUNT_ONLY
  env_var->id = (uint32_t)in->curtok->data.ui64;
#endif
  EXPECT(in, cdbc_INTEGER);
  enum cdbc_env_var_access_type at;
  if (in->curtok->type != cdbc_IDENT) {
    return cdbc_DUMMY_NODE;
  }
  if (strcmp(in->curtok->beg, "DUMMY_NODE_VECTOR0") == 0) {
    at = cdbc_env_var_access_type_DUMMY_NODE_VECTOR0;
  } else if (strncmp(in->curtok->beg, "DUMMY_NODE_VECTOR1", 18) == 0) {
    at = cdbc_env_var_access_type_DUMMY_NODE_VECTOR1;
  } else if (strncmp(in->curtok->beg, "DUMMY_NODE_VECTOR2", 18) == 0) {
    at = cdbc_env_var_access_type_DUMMY_NODE_VECTOR2;
  } else if (strncmp(in->curtok->beg, "DUMMY_NODE_VECTOR3", 18) == 0) {
    at = cdbc_env_var_access_type_DUMMY_NODE_VECTOR3;
  } else if (strncmp(in->curtok->beg, "DUMMY_NODE_VECTOR8000", 21) == 0) {
    at = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8000;
  } else if (strncmp(in->curtok->beg, "DUMMY_NODE_VECTOR8001", 21) == 0) {
    at = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8001;
  } else if (strncmp(in->curtok->beg, "DUMMY_NODE_VECTOR8002", 21) == 0) {
    at = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8002;
  } else if (strncmp(in->curtok->beg, "DUMMY_NODE_VECTOR8003", 21) == 0) {
    at = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8003;
  } else {
    return cdbc_DUMMY_NODE;
  }
  ConsumeTok(in);
#ifndef COUNT_ONLY
  env_var->access_type = at;
#endif
#ifdef COUNT_ONLY
  *byte_count += sizeof(struct cdbc_node);
  r = ParseNode(in, byte_count);
#else
  env_var->access_node = (struct cdbc_node *)*mem;
  memset(env_var->access_node, 0, sizeof(struct cdbc_node));
  *mem += sizeof(struct cdbc_node);
  r = ParseNode(in, env_var->access_node, mem);
#endif
  if (r != 0) {
    return r;
  }
#ifndef COUNT_ONLY
  struct cdbc_node **next = &env_var->access_node->next;
#endif
  while (in->curtok->type == cdbc_COMMA) {
    ConsumeTok(in);
#ifdef COUNT_ONLY
    *byte_count += sizeof(struct cdbc_node);
    r = ParseNode(in, byte_count);
#else
    *next = (struct cdbc_node *)*mem;
    memset(*next, 0, sizeof(struct cdbc_node));
    *mem += sizeof(struct cdbc_node);
    r = ParseNode(in, *next, mem);
    next = &(*next)->next;
#endif
  }
  EXPECT(in, cdbc_SEMICOLON);
  return 0;
}

static int ParseENVVAR_DATA_(struct Input *in,
#ifdef COUNT_ONLY
                             size_t *byte_count
#else
                             struct cdbc_environment_variable_data
                                 *env_var_data,
                             char **mem
#endif
) {
  int r;
  EXPECT(in, cdbc_ENVVAR_DATA_);
#ifdef COUNT_ONLY
  r = ParseIdent(in, byte_count);
#else
  r = ParseIdent(in, &env_var_data->name, mem);
#endif
  if (r != 0) {
    return r;
  }
  EXPECT(in, cdbc_COLON);
#ifndef COUNT_ONLY
  env_var_data->size = in->curtok->data.ui64;
#endif
  EXPECT(in, cdbc_INTEGER);
  EXPECT(in, cdbc_SEMICOLON);
  return 0;
}

static int InitInput(char *str, struct Input *in) {
  in->curtok = &in->toks[0];
  in->nexttok = &in->toks[1];
  in->nexttok->beg = str;
  in->curtok->colno = 0;
  in->curtok->lineno = 0;
  in->nexttok->colno = 0;
  in->nexttok->lineno = 0;
  Skip(in->nexttok);
  if (!LexNextTok(in)) {
    return 0;
  }
  return !ConsumeTok(in);
}

#ifdef COUNT_ONLY
#define NONE_OR_MANY(IN, BYTE_COUNT, PARSE_FUNC, BASE, MEM, TYPE, N, TOKEN)    \
  {                                                                            \
    N = 0;                                                                     \
    while (IN->curtok->type == TOKEN) {                                        \
      int r = PARSE_FUNC(IN, BYTE_COUNT);                                      \
      if (r != 0) {                                                            \
        res->lineno = in->curtok->lineno;                                      \
        res->colno = in->curtok->colno;                                        \
        return r;                                                              \
      }                                                                        \
      N++;                                                                     \
      *BYTE_COUNT += sizeof(TYPE);                                             \
    }                                                                          \
  }
#else
#define NONE_OR_MANY(IN, BYTE_COUNT, PARSE_FUNC, BASE, MEM, TYPE, N, TOKEN)    \
  {                                                                            \
    size_t consumed = 0;                                                       \
    BASE = (TYPE *)MEM;                                                        \
    MEM += N * sizeof(TYPE);                                                   \
    memset(BASE, 0, N * sizeof(TYPE));                                         \
    while (IN->curtok->type == TOKEN) {                                        \
      int r = PARSE_FUNC(IN, BASE + consumed, &MEM);                           \
      if (r != 0) {                                                            \
        res->lineno = in->curtok->lineno;                                      \
        res->colno = in->curtok->colno;                                        \
        return r;                                                              \
      }                                                                        \
      consumed++;                                                              \
    }                                                                          \
  }
#endif

static int ParseNetwork(struct Input *in, struct cdbc_network *net,
                        struct cdbc_result *res,
#ifdef COUNT_ONLY
                        size_t *byte_count
#else
                        char *mem
#endif
) {
  int r;
  r = ParseVERSION(in,
#ifdef COUNT_ONLY
                   byte_count
#else
                   &net->version, &mem
#endif
  );
  if (r != 0) {
    res->lineno = in->curtok->lineno;
    res->colno = in->curtok->colno;
    return r;
  }
#ifdef COUNT_ONLY
  r = ParseNS_(in);
#else
  r = ParseNS_(in, &net->new_symbols);
#endif
  if (r != 0 && r != cdbc_NS_) {
    res->lineno = in->curtok->lineno;
    res->colno = in->curtok->colno;
    return r;
  }
#ifdef COUNT_ONLY
  r = ParseBS_(in);
#else
  r = ParseBS_(in, &net->bit_timing);
#endif
  if (r != 0) {
    res->lineno = in->curtok->lineno;
    res->colno = in->curtok->colno;
    return r;
  }
#ifdef COUNT_ONLY
  r = ParseBU_(in, &net->nnodes, byte_count);
#else
  r = ParseBU_(in, &net->nnodes, &net->nodes, &mem);
#endif
  if (r != 0) {
    res->lineno = in->curtok->lineno;
    res->colno = in->curtok->colno;
    return r;
  }
  NONE_OR_MANY(in, byte_count, ParseVAL_TABLE_, net->val_tables, mem,
               struct cdbc_value_table, net->nval_tables, cdbc_VAL_TABLE_);
  NONE_OR_MANY(in, byte_count, ParseBO_, net->msgs, mem, struct cdbc_message,
               net->nmsgs, cdbc_BO_);
  NONE_OR_MANY(in, byte_count, ParseBO_TX_BU_, net->msg_trans, mem,
               struct cdbc_message_transmitter, net->nmsg_trans,
               cdbc_BO_TX_BU_);
  NONE_OR_MANY(in, byte_count, ParseEV_, net->env_vars, mem,
               struct cdbc_environment_variable, net->nenv_vars, cdbc_EV_);
  NONE_OR_MANY(in, byte_count, ParseENVVAR_DATA_, net->env_vars_data, mem,
               struct cdbc_environment_variable_data, net->nenv_vars_data,
               cdbc_ENVVAR_DATA_);
  if (in->curtok->type != cdbc_EOI) {
    res->lineno = in->curtok->lineno;
    res->colno = in->curtok->colno;
    return -in->curtok->type;
  }
  return 0;
}
