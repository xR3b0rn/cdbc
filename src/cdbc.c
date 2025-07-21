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

#define IS_POWER_OF_TWO(V) (V && (V & (V - 1)) == 0)

#define VEC_INIT_CAP 128 // Must be power of 2

#define VEC_INIT(SIZE, PTR)                                                    \
  SIZE = 0;                                                                    \
  PTR = malloc(sizeof(*PTR) * VEC_INIT_CAP);

#define VEC_RESERVE(SIZE, PTR)                                                 \
  if (SIZE >= VEC_INIT_CAP && IS_POWER_OF_TWO(SIZE)) {                         \
    PTR = realloc(PTR, sizeof(*PTR) * SIZE * 2);                               \
  }                                                                            \
  memset(PTR + SIZE, 0, sizeof(*PTR));

#define VEC_FIX_SIZE(SIZE, PTR)                                                \
  if (SIZE == 0) {                                                             \
    free(PTR);                                                                 \
    PTR = NULL;                                                                \
  } else if (SIZE < VEC_INIT_CAP || !IS_POWER_OF_TWO(SIZE)) {                  \
    PTR = realloc(PTR, sizeof(*PTR) * SIZE);                                   \
  }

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
  tok->type = cdbc_INTEGER;
  tok->data.ui64 = strtoull(tok->beg, &end, 16);
  tok->end = end;
  return tok->beg != tok->end;
}

static int LexIntTok(struct Token *tok) {
  const char *beg = tok->beg;
  char *end;

  tok->type = cdbc_INTEGER;
  if (*beg == '-') {
    tok->data.i64 = strtoll(beg, &end, 10);
  } else {
    if (*beg == '+') {
      beg++;
    }
    tok->data.ui64 = strtoull(beg, &end, 10);
  }
  tok->end = end;
  return beg != tok->end;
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
  tok->type = cdbc_COLON;
  tok->end++;
  return 1;
}

static int LexCommaTok(struct Token *tok) {
  tok->type = cdbc_COMMA;
  tok->end++;
  return 1;
}

static int LexSemicolonTok(struct Token *tok) {
  tok->type = cdbc_SEMICOLON;
  tok->end++;
  return 1;
}

static int LexORTok(struct Token *tok) {
  tok->type = cdbc_OR;
  tok->end++;
  return 1;
}

static int LexATTok(struct Token *tok) {
  tok->type = cdbc_AT;
  tok->end++;
  return 1;
}

static int LexBOTok(struct Token *tok) {
  tok->type = cdbc_BO;
  tok->end++;
  return 1;
}

static int LexBCTok(struct Token *tok) {
  tok->type = cdbc_BC;
  tok->end++;
  return 1;
}

static int LexSBOTok(struct Token *tok) {
  tok->type = cdbc_SBO;
  tok->end++;
  return 1;
}

static int LexSBCTok(struct Token *tok) {
  tok->type = cdbc_SBC;
  tok->end++;
  return 1;
}

static int LexCBOTok(struct Token *tok) {
  tok->type = cdbc_CBO;
  tok->end++;
  return 1;
}

static int LexCBCTok(struct Token *tok) {
  tok->type = cdbc_CBC;
  tok->end++;
  return 1;
}

static int LexPlusTok(struct Token *tok) {
  tok->type = cdbc_PLUS;
  tok->end++;
  return 1;
}

static int LexMinusTok(struct Token *tok) {
  tok->type = cdbc_MINUS;
  tok->end++;
  return 1;
}

static int LexEOITok(struct Token *tok) {
  tok->end++;
  tok->type = cdbc_EOI;
  return 1;
}

static int LexQuotedStrTok(struct Token *tok) {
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

#define LEXTOK(TOK, NAME)                                                      \
  TOK->type = cdbc_##NAME;                                                     \
  TOK->end += sizeof(#NAME) - 1;

#define EXPECT(ctx, token_type)                                                \
  if (CurTokType(ctx) != token_type) {                                         \
    return token_type;                                                         \
  }                                                                            \
  ConsumeTok(ctx);

#define EXPECT_PEEK(ctx, token_type)                                           \
  if (CurTokType(ctx) != token_type) {                                         \
    return token_type;                                                         \
  }

#define EXPECT_PARSE(CTX, FUNC, DST)                                           \
  {                                                                            \
    int r = FUNC(CTX, DST);                                                    \
    if (r != cdbc_OK) {                                                        \
      return r;                                                                \
    }                                                                          \
  }

#define EXPECT_IDENT(CTX, DST)                                                 \
  {                                                                            \
    char *proxy = malloc(CurTokIdentLen(CTX));                                 \
    DST = proxy;                                                               \
    EXPECT_PARSE(CTX, _ParseIdent, proxy);                                     \
  }

#define EXPECT_QUOTED_STRING(CTX, DST)                                         \
  {                                                                            \
    char *proxy = malloc(CurTokQuotedStringLen(CTX) + 1);                      \
    DST = proxy;                                                               \
    memcpy(proxy, CurTokBeg(CTX) + 1, CurTokQuotedStringLen(CTX));             \
    proxy[CurTokQuotedStringLen(CTX)] = '\0';                                  \
    EXPECT(CTX, cdbc_QUOTED_STR);                                              \
  }

#define TOKCMP(CUR, TOK)                                                       \
  (strncmp((CUR), TOK, sizeof(TOK) - 1) == 0 &&                                \
   !IsAlphaNum((CUR)[sizeof(TOK) - 1]))

static int LexNextTok(struct parse_ctx *ctx) {
  typedef int (*lexf_t)(struct Token *tok);
  static const lexf_t lexf[] = {};
  struct Token *ntok = ctx->in.nexttok;
  ntok->end = ntok->beg;
  switch (ntok->beg[0]) {
  case ':':
    return LexColonTok(ntok);
  case ';':
    return LexSemicolonTok(ntok);
  case ',':
    return LexCommaTok(ntok);
  case '\0':
    return LexEOITok(ntok);
  case '"':
    return LexQuotedStrTok(ntok);
  case '|':
    return LexORTok(ntok);
  case '@':
    return LexATTok(ntok);
  case '(':
    return LexBOTok(ntok);
  case ')':
    return LexBCTok(ntok);
  case '[':
    return LexSBOTok(ntok);
  case ']':
    return LexSBCTok(ntok);
  case '{':
    return LexCBOTok(ntok);
  case '}':
    return LexCBCTok(ntok);
  case '+':
    return LexPlusTok(ntok);
  case '-':
    if (!IsNum(ntok->beg[1])) {
      return LexMinusTok(ntok);
    }
  // B*
  case 'B':
    switch (ntok->beg[1]) {
    // BA*
    case 'A':
      // BA_*
      if (ntok->beg[2] == '_') {
        // BA_
        if (!IsAlphaNum(ntok->beg[3])) {
          LEXTOK(ntok, BA_);
          return 1;
          // BA_*
        } else {
          switch (ntok->beg[3]) {
          // BA_D*
          case 'D':
            // BA_DEF_*
            if (strncmp(&ntok->beg[4], "EF_", 3) == 0) {
              // BA_DEF_
              if (!IsAlphaNum(ntok->beg[7])) {
                LEXTOK(ntok, BA_DEF_);
                return 1;
                // BA_DEF_*
              } else {
                switch (ntok->beg[7]) {
                // BA_DEF_D*
                case 'D':
                  if (TOKCMP(&ntok->beg[8], "EF_")) {
                    LEXTOK(ntok, BA_DEF_DEF_);
                    return 1;
                  } else if (TOKCMP(&ntok->beg[8], "EF_REL_")) {
                    LEXTOK(ntok, BA_DEF_DEF_REL_);
                    return 1;
                  }
                  break;
                // BA_DEF_R*
                case 'R':
                  // BA_DEF_REL_
                  if (TOKCMP(&ntok->beg[8], "EL_")) {
                    LEXTOK(ntok, BA_DEF_REL_);
                    return 1;
                  }
                  break;
                // BA_DEF_S*
                case 'S':
                  // BA_DEF_SGTYPE_
                  if (TOKCMP(&ntok->beg[8], "GTYPE_")) {
                    LEXTOK(ntok, BA_DEF_SGTYPE_);
                    return 1;
                  }
                  break;
                }
              }
            }
            break;
          // BA_R*
          case 'R':
            // BA_REL_
            if (TOKCMP(&ntok->beg[4], "EL_")) {
              LEXTOK(ntok, BA_REL_);
              return 1;
            }
            break;
          // BA_S*
          case 'S':
            // BA_SGTYPE_
            if (TOKCMP(&ntok->beg[4], "GTYPE_")) {
              LEXTOK(ntok, BA_SGTYPE_);
              return 1;
            }
            break;
          }
        }
      }
      break;
    // BU*
    case 'U':
      // BU_*
      if (ntok->beg[2] == '_') {
        // BU_
        if (!IsAlphaNum(ntok->beg[3])) {
          LEXTOK(ntok, BU_);
          return 1;
          // BU_*
        } else {
          switch (ntok->beg[3]) {
          // BU_B*
          case 'B':
            // BU_BO_REL_
            if (TOKCMP(&ntok->beg[4], "O_REL_")) {
              LEXTOK(ntok, BU_BO_REL_);
              return 1;
            }
            break;
          // BU_E*
          case 'E':
            // BU_EV_REL_
            if (TOKCMP(&ntok->beg[4], "V_REL_")) {
              LEXTOK(ntok, BU_EV_REL_);
              return 1;
            }
            break;
          // BU_S*
          case 'S':
            // BU_SG_REL_
            if (TOKCMP(&ntok->beg[4], "G_REL_")) {
              LEXTOK(ntok, BU_SG_REL_);
              return 1;
            }
            break;
          }
        }
      }
      break;
    // BO*
    case 'O':
      // BO_*
      if (ntok->beg[2] == '_') {
        // BO_
        if (!IsAlphaNum(ntok->beg[3])) {
          LEXTOK(ntok, BO_);
          return 1;
          // BO_TX_BU_
        } else if (TOKCMP(&ntok->beg[3], "TX_BU_")) {
          LEXTOK(ntok, BO_TX_BU_);
          return 1;
        }
      }
      break;
    // BS*
    case 'S':
      // BS_
      if (ntok->beg[2] == '_' && !IsAlphaNum(ntok->beg[3])) {
        LEXTOK(ntok, BS_);
        return 1;
      }
      break;
    }
  // C*
  case 'C':
    switch (ntok->beg[1]) {
      // CA*
    case 'A':
      // CAT_*
      if (ntok->beg[2] == 'T' && ntok->beg[3] == '_') {
        // CAT_
        if (!IsAlphaNum(ntok->beg[4])) {
          LEXTOK(ntok, CAT_);
          return 1;
          // CAT_DEF_
        } else if (TOKCMP(&ntok->beg[4], "DEF_")) {
          LEXTOK(ntok, CAT_DEF_);
          return 1;
        }
      }
      break;
      // CM*
    case 'M':
      // CM_
      if (ntok->beg[2] == '_' && !IsAlphaNum(ntok->beg[3])) {
        LEXTOK(ntok, CM_);
        return 1;
      }
      break;
    }
    break;
  // D*
  case 'D':
    // DEF_
    if (TOKCMP(&ntok->beg[1], "EF_")) {
      LEXTOK(ntok, DEF_);
      return 1;
    }
    // E*
  case 'E':
    switch (ntok->beg[1]) {
      // EN*
    case 'N':
      // ENVVAR_DATA_
      if (TOKCMP(&ntok->beg[2], "VVAR_DATA_")) {
        LEXTOK(ntok, ENVVAR_DATA_);
        return 1;
      }
      break;
      // EV*
    case 'V':
      // EV_*
      if (ntok->beg[2] == '_') {
        // EV_
        if (!IsAlphaNum(ntok->beg[3])) {
          LEXTOK(ntok, EV_);
          return 1;
          // EV_DATA_
        } else if (TOKCMP(&ntok->beg[3], "DATA_")) {
          LEXTOK(ntok, EV_DATA_);
          return 1;
        }
      }
      break;
    }
    // F*
  case 'F':
    // FILTER
    if (TOKCMP(&ntok->beg[1], "ILTER")) {
      LEXTOK(ntok, FILTER);
      return 1;
    }
    break;
    // N*
  case 'N':
    // NS_*
    if (ntok->beg[1] == 'S' && ntok->beg[2] == '_') {
      // NS_
      if (!IsAlphaNum(ntok->beg[3])) {
        LEXTOK(ntok, NS_);
        return 1;
        // NS_DESC_
      } else if (TOKCMP(&ntok->beg[3], "DESC_")) {
        LEXTOK(ntok, NS_DESC_);
        return 1;
      }
    }
    break;
    // S*
  case 'S':
    switch (ntok->beg[1]) {
      // SG*
    case 'G':
      switch (ntok->beg[2]) {
        // SG_*
      case '_':
        // SG_
        if (!IsAlphaNum(ntok->beg[3])) {
          LEXTOK(ntok, SG_);
          return 1;
          // SG_MUL_VAL_
        } else if (TOKCMP(&ntok->beg[3], "MUL_VAL_")) {
          LEXTOK(ntok, SG_MUL_VAL_);
          return 1;
        }
        break;
        // SGT*
      case 'T':
        // SGTYPE_
        if (TOKCMP(&ntok->beg[3], "YPE_")) {
          LEXTOK(ntok, SGTYPE_);
          return 1;
        } else if (TOKCMP(&ntok->beg[3], "YPE_VAL_")) {
          LEXTOK(ntok, SGTYPE_VAL_);
          return 1;
        }
        break;
      }
      break;
    case 'I':
      if (ntok->beg[2] == 'G') {
        switch (ntok->beg[3]) {
        case '_':
          switch (ntok->beg[4]) {
          case 'G':
            if (TOKCMP(&ntok->beg[5], "ROUP_")) {
              LEXTOK(ntok, SIG_GROUP_);
              return 1;
            }
            break;
          case 'T':
            if (TOKCMP(&ntok->beg[5], "YPE_REF_")) {
              LEXTOK(ntok, SIG_TYPE_REF_);
              return 1;
            }
            break;
          case 'V':
            if (TOKCMP(&ntok->beg[5], "ALTYPE_")) {
              LEXTOK(ntok, SIG_VALTYPE_);
              return 1;
            }
            break;
          }
          break;
        case 'T':
          if (TOKCMP(&ntok->beg[3], "TYPE_VALTYPE_")) {
            LEXTOK(ntok, SIGTYPE_VALTYPE_);
            return 1;
          }
          break;
        }
      }
      break;
    }
  case 'V':
    switch (ntok->beg[1]) {
    case 'A':
      if (ntok->beg[2] == 'L' && ntok->beg[3] == '_') {
        if (!IsAlphaNum(ntok->beg[4])) {
          LEXTOK(ntok, VAL_);
          return 1;
        } else if (TOKCMP(&ntok->beg[4], "TABLE_")) {
          LEXTOK(ntok, VAL_TABLE_);
          return 1;
        }
      }
      break;
    case 'E':
      if (TOKCMP(&ntok->beg[2], "RSION")) {
        LEXTOK(ntok, VERSION);
        return 1;
      }
      break;
    }
    break;
  }

  if (ntok->beg[0] == '0' && (ntok->beg[1] == 'x' || ntok->beg[1] == 'X')) {
    LexHexTok(ntok);
  } else {
    struct Token tok[2] = {0};
    tok[0] = *ntok;
    tok[1] = *ntok;
    LexIntTok(&tok[0]);
    LexFloatTok(&tok[1]);
    size_t len_tok0 = tok[0].end - tok[0].beg;
    size_t len_tok1 = tok[1].end - tok[1].beg;
    if (len_tok0 < len_tok1) {
      *ntok = tok[1];
    } else if (!IsAlpha(ntok->beg[0])) {
      *ntok = tok[0];
    } else {
      LexIdentTok(ntok);
    }
  }

  return 0;
}

static void Skip(struct Token *tok) {
  int skipped = 1;
  while (skipped) {
    switch (tok->beg[0]) {
    case ' ':
    case '\t':
    case '\r':
      tok->beg++;
      tok->colno++;
      break;
    case '\n':
      tok->beg++;
      tok->colno = 0;
      tok->lineno++;
      break;
    case '/':
      switch (tok->beg[1]) {
      case '/':
        tok->beg += 2;
        while (tok->beg[0] != '\0' && tok->beg[0] != '\n') {
          tok->beg++;
        }
        tok->colno = 0;
        tok->lineno++;
        break;
      case '*':
        tok->beg += 2;
        tok->colno += 2;
        while (tok->beg[0] != '\0' &&
               !(tok->beg[0] == '*' && tok->beg[1] != '/')) {
          tok->beg++;
          tok->colno++;
          if (tok->beg[0] == '\n') {
            tok->colno = 0;
            tok->lineno++;
          }
        }
        tok->beg += 2;
        tok->colno += 2;
        break;
      }
    default:
      skipped = 0;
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
  default:
    return 0;
  }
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

static size_t CurTokIdentLen(struct parse_ctx *ctx) {
  return CurTokEnd(ctx) - CurTokBeg(ctx) + 1;
}

static size_t CurTokQuotedStringLen(struct parse_ctx *ctx) {
  return CurTokEnd(ctx) - CurTokBeg(ctx) - 2;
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
  int64_t i;
  int r = ParseSignedInteger64(ctx, &i);
  if (r == cdbc_OK) {
    *d = i;
    return cdbc_OK;
  }
  return ParseDecimal(ctx, d);
}

static int ParseUnsignedInteger64OrDecimal(struct parse_ctx *ctx, double *d) {
  uint64_t ui;
  int r = ParseUnsignedInteger64(ctx, &ui);
  if (r == cdbc_OK) {
    *d = ui;
    return cdbc_OK;
  }
  return ParseDecimal(ctx, d);
}

static int ParseByteOrder(struct parse_ctx *ctx,
                          enum cdbc_byte_order *byte_order) {
  int r = cdbc_OK;
  if (*CurTokBeg(ctx) == '0') {
    *byte_order = cdbc_BigEndian;
  } else if (*CurTokBeg(ctx) == '1') {
    *byte_order = cdbc_LittleEndian;
  } else {
    return cdbc_BYTE_ORDER_EXPECTED;
  }
  EXPECT(ctx, cdbc_INTEGER);
  return r;
}

static int ParseValueType(struct parse_ctx *ctx,
                          enum cdbc_value_type *value_type) {
  if (CurTokType(ctx) == cdbc_PLUS) {
    *value_type = cdbc_Unsigned;
  } else if (CurTokType(ctx) == cdbc_MINUS) {
    *value_type = cdbc_Signed;
  } else {
    return -CurTokType(ctx);
  }
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseEnvVarType(struct parse_ctx *ctx,
                           enum cdbc_env_var_type *env_var_type) {
  int r = cdbc_OK;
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

static int _ParseIdent(struct parse_ctx *ctx, char *ident) {
  EXPECT_PEEK(ctx, cdbc_IDENT);
  size_t len = CurTokEnd(ctx) - CurTokBeg(ctx);
  memcpy(ident, CurTokBeg(ctx), len);
  ident[len] = '\0';
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseNode(struct parse_ctx *ctx, struct cdbc_node *node) {
  memset(node, 0, sizeof(struct cdbc_node));
  EXPECT_IDENT(ctx, node->name);
  return cdbc_OK;
}

static int ParseVERSION(struct parse_ctx *ctx, struct cdbc_version *version) {
  memset(version, 0, sizeof(struct cdbc_version));
  EXPECT(ctx, cdbc_VERSION);
  EXPECT_QUOTED_STRING(ctx, version->str);
  return cdbc_OK;
}

static int ParseNS_(struct parse_ctx *ctx, int32_t *ns) {
  memset(ns, 0, sizeof(int32_t));
  int32_t n;
  EXPECT(ctx, cdbc_NS_);
  EXPECT(ctx, cdbc_COLON);
  while (*(CurTokBeg(ctx) - 1) != '\n' &&
         (n = IsNewSymbolTok(CurTokType(ctx)))) {
    *ns |= n;
    ConsumeTok(ctx);
  }
  return cdbc_OK;
}

static int ParseBS_(struct parse_ctx *ctx, struct cdbc_bit_timing *bt) {
  memset(bt, 0, sizeof(struct cdbc_bit_timing));
  bt->valid = 0;
  EXPECT(ctx, cdbc_BS_);
  EXPECT(ctx, cdbc_COLON);
  if (CurTokType(ctx) == cdbc_INTEGER) {
    bt->valid = 1;
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &bt->baudrate);
    EXPECT(ctx, cdbc_COLON);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &bt->btr1);
    EXPECT(ctx, cdbc_COMMA);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &bt->btr2);
  }
  return cdbc_OK;
}

static int ParseBU_(struct parse_ctx *ctx, struct cdbc_bu_nodes *bu_nodes) {
  memset(bu_nodes, 0, sizeof(struct cdbc_bu_nodes));
  EXPECT(ctx, cdbc_BU_);
  EXPECT(ctx, cdbc_COLON);
  VEC_INIT(bu_nodes->num_nodes, bu_nodes->nodes);
  while (CurTokType(ctx) == cdbc_IDENT) {
    VEC_RESERVE(bu_nodes->num_nodes, bu_nodes->nodes);
    EXPECT_PARSE(ctx, ParseNode, &bu_nodes->nodes[bu_nodes->num_nodes]);
    bu_nodes->num_nodes++;
  }
  VEC_FIX_SIZE(bu_nodes->num_nodes, bu_nodes->nodes);
  return cdbc_OK;
}

static int
ParseValueEncodingDescription(struct parse_ctx *ctx,
                              struct cdbc_value_encoding_description *vdesc) {
  memset(vdesc, 0, sizeof(struct cdbc_value_encoding_description));
  EXPECT_PARSE(ctx, ParseUnsignedInteger64, &vdesc->value);
  EXPECT_QUOTED_STRING(ctx, vdesc->desc);
  return cdbc_OK;
}

static int ParseVAL_TABLE_(struct parse_ctx *ctx,
                           struct cdbc_value_table *vtab) {
  memset(vtab, 0, sizeof(struct cdbc_value_table));
  EXPECT(ctx, cdbc_VAL_TABLE_);
  EXPECT_IDENT(ctx, vtab->name);
  VEC_INIT(vtab->num_valdescs, vtab->valdescs);
  while (CurTokType(ctx) == cdbc_INTEGER) {
    VEC_RESERVE(vtab->num_valdescs, vtab->valdescs);
    EXPECT_PARSE(ctx, ParseValueEncodingDescription,
                 &vtab->valdescs[vtab->num_valdescs]);
    vtab->num_valdescs++;
  }
  VEC_FIX_SIZE(vtab->num_valdescs, vtab->valdescs);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseSG_(struct parse_ctx *ctx, struct cdbc_signal *sig);

static int ParseBO_(struct parse_ctx *ctx, struct cdbc_message *msg) {
  memset(msg, 0, sizeof(struct cdbc_message));
  EXPECT(ctx, cdbc_BO_);
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &msg->id);
  EXPECT_IDENT(ctx, msg->name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_PARSE(ctx, ParseUnsignedInteger8, &msg->message_size);
  EXPECT_PARSE(ctx, ParseNode, &msg->transmitter);
  VEC_INIT(msg->num_sigs, msg->sigs);
  while (CurTokType(ctx) == cdbc_SG_) {
    VEC_RESERVE(msg->num_sigs, msg->sigs);
    EXPECT_PARSE(ctx, ParseSG_, &msg->sigs[msg->num_sigs]);
    msg->num_sigs++;
  }
  VEC_FIX_SIZE(msg->num_sigs, msg->sigs);
  return cdbc_OK;
}

static int ParseSG_(struct parse_ctx *ctx, struct cdbc_signal *sig) {
  memset(sig, 0, sizeof(struct cdbc_signal));
  EXPECT(ctx, cdbc_SG_);
  EXPECT_IDENT(ctx, sig->name);
  sig->mux_indicator = '\0';
  if (CurTokType(ctx) == cdbc_IDENT) {
    size_t len = CurTokEnd(ctx) - CurTokBeg(ctx);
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
  EXPECT_QUOTED_STRING(ctx, sig->unit);

  VEC_INIT(sig->num_receivers, sig->receivers);
  while (CurTokType(ctx) == cdbc_IDENT) {
    VEC_RESERVE(sig->num_receivers, sig->receivers);
    EXPECT_PARSE(ctx, ParseNode, &sig->receivers[sig->num_receivers]);
    sig->num_receivers++;
    if (CurTokType(ctx) != cdbc_COMMA) {
      break;
    }
    ConsumeTok(ctx);
  }
  VEC_FIX_SIZE(sig->num_receivers, sig->receivers)
  return cdbc_OK;
}

static int ParseBO_TX_BU_(struct parse_ctx *ctx,
                          struct cdbc_message_transmitter *msg_trans) {
  memset(msg_trans, 0, sizeof(struct cdbc_message_transmitter));
  EXPECT(ctx, cdbc_BO_TX_BU_);
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &msg_trans->message_id);
  EXPECT(ctx, cdbc_COLON);
  VEC_INIT(msg_trans->num_transmitters, msg_trans->transmitters);
  while (CurTokType(ctx) == cdbc_IDENT) {
    VEC_RESERVE(msg_trans->num_transmitters, msg_trans->transmitters);
    EXPECT_PARSE(ctx, ParseNode,
                 &msg_trans->transmitters[msg_trans->num_transmitters]);
    msg_trans->num_transmitters++;
  }
  VEC_FIX_SIZE(msg_trans->num_transmitters, msg_trans->transmitters);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}
static int ParseEV_(struct parse_ctx *ctx,
                    struct cdbc_environment_variable *env_var) {
  memset(env_var, 0, sizeof(struct cdbc_environment_variable));
  EXPECT(ctx, cdbc_EV_);
  EXPECT_IDENT(ctx, env_var->name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_PARSE(ctx, ParseEnvVarType, &env_var->type);
  EXPECT(ctx, cdbc_SBO);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64OrDecimal, &env_var->minimum);
  EXPECT(ctx, cdbc_OR);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64OrDecimal, &env_var->maximum);
  EXPECT(ctx, cdbc_SBC);
  EXPECT_QUOTED_STRING(ctx, env_var->unit);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64OrDecimal, &env_var->init_val);
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &env_var->id);
  EXPECT_PARSE(ctx, ParseEnvVarAccessType, &env_var->access_type);
  VEC_INIT(env_var->num_access_nodes, env_var->access_nodes);
  VEC_RESERVE(env_var->num_access_nodes, env_var->access_nodes);
  EXPECT_PARSE(ctx, ParseNode, &env_var->access_nodes[0]);
  env_var->num_access_nodes++;
  while (CurTokType(ctx) == cdbc_COMMA) {
    ConsumeTok(ctx);
    VEC_RESERVE(env_var->num_access_nodes, env_var->access_nodes);
    EXPECT_PARSE(ctx, ParseNode,
                 &env_var->access_nodes[env_var->num_access_nodes]);
    env_var->num_access_nodes++;
  }
  VEC_FIX_SIZE(env_var->num_access_nodes, env_var->access_nodes);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int
ParseENVVAR_DATA_(struct parse_ctx *ctx,
                  struct cdbc_environment_variable_data *env_var_data) {
  memset(env_var_data, 0, sizeof(struct cdbc_environment_variable_data));
  EXPECT(ctx, cdbc_ENVVAR_DATA_);
  EXPECT_IDENT(ctx, env_var_data->name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64, &env_var_data->size);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseSGTYPE_(struct parse_ctx *ctx, struct cdbc_sgtype *sgtype) {
  memset(sgtype, 0, sizeof(struct cdbc_sgtype));
  EXPECT(ctx, cdbc_SGTYPE_);
  EXPECT_IDENT(ctx, sgtype->name);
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
  EXPECT_QUOTED_STRING(ctx, sgtype->unit);
  EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->default_value);
  EXPECT(ctx, cdbc_COMMA);
  EXPECT_IDENT(ctx, sgtype->value_table_name);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseCM_(struct parse_ctx *ctx, struct cdbc_comment *comment) {
  memset(comment, 0, sizeof(struct cdbc_comment));
  EXPECT(ctx, cdbc_CM_);
  switch (CurTokType(ctx)) {
  case cdbc_QUOTED_STR:
    ConsumeTok(ctx);
    comment->choice = cdbc_comment_type_network;
    EXPECT_QUOTED_STRING(ctx, comment->network.comment);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_BU_:
    ConsumeTok(ctx);
    comment->choice = cdbc_comment_type_node;
    EXPECT_IDENT(ctx, comment->node.node_name);
    EXPECT_QUOTED_STRING(ctx, comment->node.comment);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_BO_:
    ConsumeTok(ctx);
    comment->choice = cdbc_comment_type_message;
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &comment->message.message_id);
    EXPECT_QUOTED_STRING(ctx, comment->message.comment);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_SG_:
    ConsumeTok(ctx);
    comment->choice = cdbc_comment_type_signal;
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &comment->signal.message_id);
    EXPECT_IDENT(ctx, comment->signal.signal_name);
    EXPECT_QUOTED_STRING(ctx, comment->signal.comment);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_EV_:
    ConsumeTok(ctx);
    comment->choice = cdbc_comment_type_env_var;
    EXPECT_IDENT(ctx, comment->env_var.env_var_name);
    EXPECT_QUOTED_STRING(ctx, comment->env_var.comment);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  default:
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

static int ParseObjectType(struct parse_ctx *ctx,
                           enum cdbc_object_type *object_type) {
  memset(object_type, 0, sizeof(enum cdbc_object_type));
  switch (CurTokType(ctx)) {
  case cdbc_BU_:
    *object_type = cdbc_object_type_BU_;
    break;
  case cdbc_BO_:
    *object_type = cdbc_object_type_BO_;
    break;
  case cdbc_SG_:
    *object_type = cdbc_object_type_SG_;
    break;
  case cdbc_EV_:
    *object_type = cdbc_object_type_EV_;
    break;
  default:
    return -CurTokType(ctx);
  }
  ConsumeTok(ctx);
  return cdbc_OK;
}

static int ParseValueTypeVariantEnum(struct parse_ctx *ctx,
                                     struct cdbc_value_type_enum *e) {
  EXPECT_QUOTED_STRING(ctx, e->value);
  return cdbc_OK;
}

static int ParseValueTypeVariant(struct parse_ctx *ctx,
                                 struct cdbc_value_type_variant *value_type) {
  memset(value_type, 0, sizeof(struct cdbc_value_type_variant));
  char lit[7] = {0};
  EXPECT_PARSE(ctx, _ParseIdent, lit);
  if (strcmp(lit, "INT") == 0) {
    value_type->choice = cdbc_attribute_definition_value_type_int;
    EXPECT_PARSE(ctx, ParseSignedInteger64, &value_type->Int.minimum);
    EXPECT_PARSE(ctx, ParseSignedInteger64, &value_type->Int.maximum);
  } else if (strcmp(lit, "HEX") == 0) {
    value_type->choice = cdbc_attribute_definition_value_type_hex;
    EXPECT_PARSE(ctx, ParseSignedInteger64, &value_type->Int.minimum);
    EXPECT_PARSE(ctx, ParseSignedInteger64, &value_type->Int.maximum);
  } else if (strcmp(lit, "FLOAT") == 0) {
    value_type->choice = cdbc_attribute_definition_value_type_float;
    EXPECT_PARSE(ctx, ParseDecimal, &value_type->Float.minimum);
    EXPECT_PARSE(ctx, ParseDecimal, &value_type->Float.maximum);
  } else if (strcmp(lit, "STRING") == 0) {
    value_type->choice = cdbc_attribute_definition_value_type_string;
  } else if (strcmp(lit, "ENUM") == 0) {
    value_type->choice = cdbc_attribute_definition_value_type_enum;
    VEC_INIT(value_type->Enum.num_enums, value_type->Enum.enums);
    while (CurTokType(ctx) == cdbc_QUOTED_STR) {
      VEC_RESERVE(value_type->Enum.num_enums, value_type->Enum.enums);
      EXPECT_PARSE(ctx, ParseValueTypeVariantEnum,
                   &value_type->Enum.enums[value_type->Enum.num_enums]);
      value_type->Enum.num_enums++;
    }
    VEC_FIX_SIZE(value_type->Enum.num_enums, value_type->Enum.enums);
  } else {
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

static int ParseBA_DEF_(struct parse_ctx *ctx,
                        struct cdbc_attribute_definition *attr_def) {
  memset(attr_def, 0, sizeof(struct cdbc_attribute_definition));
  EXPECT(ctx, cdbc_BA_DEF_);
  EXPECT_PARSE(ctx, ParseObjectType, &attr_def->object_type);
  EXPECT_QUOTED_STRING(ctx, attr_def->name);
  EXPECT_PARSE(ctx, ParseValueTypeVariant, &attr_def->value_type);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int
ParseAttributeValue(struct parse_ctx *ctx,
                    struct cdbc_attribute_value_variant *attr_value) {
  memset(attr_value, 0, sizeof(struct cdbc_attribute_value_variant));
  if (ParseSignedInteger64(ctx, &attr_value->i64) == cdbc_OK) {
    attr_value->choice = cdbc_attribute_value_type_int;
    return cdbc_OK;
  } else if (ParseDecimal(ctx, &attr_value->d) == cdbc_OK) {
    attr_value->choice = cdbc_attribute_value_type_float;
    return cdbc_OK;
  } else if (CurTokType(ctx) == cdbc_QUOTED_STR) {
    EXPECT_QUOTED_STRING(ctx, attr_value->str);
    attr_value->choice = cdbc_attribute_value_type_string;
    return cdbc_OK;
  }
  return -CurTokType(ctx);
}

static int ParseBA_DEF_DEF_REL_(struct parse_ctx *ctx,
                                struct cdbc_attribute_default *attr_def) {
  memset(attr_def, 0, sizeof(struct cdbc_attribute_default));
  if (CurTokType(ctx) != cdbc_BA_DEF_DEF_REL_ &&
      CurTokType(ctx) != cdbc_BA_DEF_DEF_) {
    return -CurTokType(ctx);
  }
  ConsumeTok(ctx);
  EXPECT_QUOTED_STRING(ctx, attr_def->name);
  EXPECT_PARSE(ctx, ParseAttributeValue, &attr_def->value);
  return cdbc_OK;
}

static int ParseBA_(struct parse_ctx *ctx,
                    struct cdbc_attribute_ent *attr_ent) {
  memset(attr_ent, 0, sizeof(struct cdbc_attribute_ent));
  EXPECT(ctx, cdbc_BA_);
  EXPECT_QUOTED_STRING(ctx, attr_ent->attr.name);
  switch (CurTokType(ctx)) {
  case cdbc_INTEGER:
  case cdbc_DECIMAL:
  case cdbc_QUOTED_STR:
    attr_ent->attr.choice = cdbc_attribute_type_network;
    EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.network.value);
    break;
  case cdbc_BU_:
    attr_ent->attr.choice = cdbc_attribute_type_node;
    ConsumeTok(ctx);
    EXPECT_IDENT(ctx, attr_ent->attr.node.name);
    EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.node.value);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_BO_:
    attr_ent->attr.choice = cdbc_attribute_type_msg;
    ConsumeTok(ctx);
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &attr_ent->attr.msg.id);
    EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.msg.value);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_SG_:
    attr_ent->attr.choice = cdbc_attribute_type_sig;
    ConsumeTok(ctx);
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &attr_ent->attr.sig.id);
    EXPECT_IDENT(ctx, attr_ent->attr.sig.name);
    EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.sig.value);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_EV_:
    attr_ent->attr.choice = cdbc_attribute_type_env_var;
    ConsumeTok(ctx);
    EXPECT_IDENT(ctx, attr_ent->attr.env_var.name);
    EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.env_var.value);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  default:
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

static int ParseVAL_(struct parse_ctx *ctx,
                     struct cdbc_value_description *val_desc) {
  memset(val_desc, 0, sizeof(struct cdbc_value_description));
  EXPECT(ctx, cdbc_VAL_);
  if (ParseUnsignedInteger32(ctx, &val_desc->sig.id) == cdbc_OK) {
    val_desc->choice = cdbc_value_description_type_signal;
    EXPECT_IDENT(ctx, val_desc->sig.name);
    VEC_INIT(val_desc->sig.num_descs, val_desc->sig.descs);
    while (CurTokType(ctx) == cdbc_INTEGER) {
      VEC_RESERVE(val_desc->sig.num_descs, val_desc->sig.descs);
      EXPECT_PARSE(ctx, ParseValueEncodingDescription,
                   &val_desc->sig.descs[val_desc->sig.num_descs]);
      val_desc->sig.num_descs++;
    }
    VEC_FIX_SIZE(val_desc->sig.num_descs, val_desc->sig.descs);
    EXPECT(ctx, cdbc_SEMICOLON);
  } else {
    val_desc->choice = cdbc_value_description_type_env_var;
    EXPECT_IDENT(ctx, val_desc->env_var.name);
    VEC_INIT(val_desc->env_var.num_descs, val_desc->env_var.descs);
    while (CurTokType(ctx) == cdbc_INTEGER) {
      VEC_RESERVE(val_desc->env_var.num_descs, val_desc->env_var.descs);
      EXPECT_PARSE(ctx, ParseValueEncodingDescription,
                   &val_desc->env_var.descs[val_desc->env_var.num_descs]);
      val_desc->env_var.num_descs++;
    }
    VEC_FIX_SIZE(val_desc->env_var.num_descs, val_desc->env_var.descs);
    EXPECT(ctx, cdbc_SEMICOLON);
  }
  return cdbc_OK;
}

static int ParseSignalName(struct parse_ctx *ctx,
                           struct cdbc_signal_name *sig_name) {
  memset(sig_name, 0, sizeof(struct cdbc_signal_name));
  EXPECT_IDENT(ctx, sig_name->name);
  return cdbc_OK;
}

static int ParseSIG_GROUP_(struct parse_ctx *ctx,
                           struct cdbc_sig_group *sig_group) {
  memset(sig_group, 0, sizeof(struct cdbc_sig_group));
  EXPECT(ctx, cdbc_SIG_GROUP_);
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &sig_group->msg_id);
  EXPECT_IDENT(ctx, sig_group->name);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sig_group->reps);
  EXPECT(ctx, cdbc_COLON);
  VEC_INIT(sig_group->num_signal_names, sig_group->signal_names);
  while (CurTokType(ctx) == cdbc_IDENT) {
    VEC_RESERVE(sig_group->num_signal_names, sig_group->signal_names);
    EXPECT_PARSE(ctx, ParseSignalName,
                 &sig_group->signal_names[sig_group->num_signal_names]);
    sig_group->num_signal_names++;
  }
  VEC_FIX_SIZE(sig_group->num_signal_names, sig_group->signal_names);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseSIG_VALTYPE_(struct parse_ctx *ctx,
                             struct cdbc_sig_valtype *sig_valtype) {
  memset(sig_valtype, 0, sizeof(struct cdbc_sig_valtype));
  EXPECT(ctx, cdbc_SIG_VALTYPE_);
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &sig_valtype->msg_id);
  EXPECT_IDENT(ctx, sig_valtype->sig_name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sig_valtype->value);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseRange(struct parse_ctx *ctx, struct cdbc_range *range) {
  memset(range, 0, sizeof(struct cdbc_range));
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &range->from);
  if (CurTokType(ctx) == cdbc_INTEGER && *CurTokBeg(ctx) == '-') {
    int64_t tmp;
    EXPECT_PARSE(ctx, ParseSignedInteger64, &tmp);
    range->to = labs(tmp);
  } else {
    EXPECT(ctx, cdbc_MINUS);
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &range->to);
  }
  return cdbc_OK;
}

static int ParseSG_MUL_VAL_(struct parse_ctx *ctx,
                            struct cdbc_signal_multiplexer_value *sig_mux) {
  memset(sig_mux, 0, sizeof(struct cdbc_signal_multiplexer_value));
  EXPECT(ctx, cdbc_SG_MUL_VAL_);
  EXPECT_PARSE(ctx, ParseUnsignedInteger32, &sig_mux->msg_id);
  EXPECT_IDENT(ctx, sig_mux->sig_name);
  EXPECT_IDENT(ctx, sig_mux->switch_name);
  VEC_INIT(sig_mux->num_ranges, sig_mux->ranges);
  if (CurTokType(ctx) == cdbc_INTEGER) {
    VEC_RESERVE(sig_mux->num_ranges, sig_mux->ranges);
    EXPECT_PARSE(ctx, ParseRange, &sig_mux->ranges[0]);
    sig_mux->num_ranges++;
    while (CurTokType(ctx) == cdbc_COMMA) {
      ConsumeTok(ctx);
      VEC_RESERVE(sig_mux->num_ranges, sig_mux->ranges);
      EXPECT_PARSE(ctx, ParseRange, &sig_mux->ranges[sig_mux->num_ranges]);
      sig_mux->num_ranges++;
    }
  }
  VEC_FIX_SIZE(sig_mux->num_ranges, sig_mux->ranges);
  EXPECT(ctx, cdbc_SEMICOLON);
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

#define NONE_OR_MANY(CTX, TOKEN, SIZE, PTR, PARSE_FUNC)                        \
  {                                                                            \
    VEC_INIT(SIZE, PTR);                                                       \
    for (size_t i = 0; CurTokType(CTX) == TOKEN; i++) {                        \
      VEC_RESERVE(SIZE, PTR);                                                  \
      EXPECT_PARSE(CTX, PARSE_FUNC, &PTR[i]);                                  \
      SIZE++;                                                                  \
    }                                                                          \
    VEC_FIX_SIZE(SIZE, PTR);                                                   \
  }

static int ParseNetwork(struct parse_ctx *ctx, struct cdbc_network *net) {
  memset(net, 0, sizeof(struct cdbc_network));
  EXPECT_PARSE(ctx, ParseVERSION, &net->version);
  EXPECT_PARSE(ctx, ParseNS_, &net->new_symbols);
  EXPECT_PARSE(ctx, ParseBS_, &net->bit_timing);
  if (CurTokType(ctx) == cdbc_BU_) {
    ConsumeTok(ctx);
    EXPECT(ctx, cdbc_COLON);
    VEC_INIT(net->num_bu_nodes, net->bu_nodes);
    while (CurTokType(ctx) == cdbc_IDENT) {
      VEC_RESERVE(net->num_bu_nodes, net->bu_nodes);
      EXPECT_PARSE(ctx, ParseNode, &net->bu_nodes[net->num_bu_nodes]);
      net->num_bu_nodes++;
    }
    VEC_FIX_SIZE(net->num_bu_nodes, net->bu_nodes);
  }

  NONE_OR_MANY(ctx, cdbc_VAL_TABLE_, net->num_val_tables, net->val_tables,
               ParseVAL_TABLE_);
  NONE_OR_MANY(ctx, cdbc_BO_, net->num_msgs, net->msgs, ParseBO_);
  NONE_OR_MANY(ctx, cdbc_BO_TX_BU_, net->num_msg_trans, net->msg_trans,
               ParseBO_TX_BU_);
  NONE_OR_MANY(ctx, cdbc_EV_, net->num_env_vars, net->env_vars, ParseEV_);
  NONE_OR_MANY(ctx, cdbc_ENVVAR_DATA_, net->num_env_vars_data,
               net->env_vars_data, ParseENVVAR_DATA_);
  NONE_OR_MANY(ctx, cdbc_SGTYPE_, net->num_sgtypes, net->sgtypes, ParseSGTYPE_);
  NONE_OR_MANY(ctx, cdbc_CM_, net->num_comments, net->comments, ParseCM_);
  NONE_OR_MANY(ctx, cdbc_BA_DEF_, net->num_attr_definitions,
               net->attr_definitions, ParseBA_DEF_);

  // // Can't use NONE_OR_MANY here, since we want treat
  // cdbc_BA_DEF_DEF_REL_ and
  // // cdbc_BA_DEF_DEF_ the same way
  {
    VEC_INIT(net->num_attr_defaults, net->attr_defaults);
    while (CurTokType(ctx) == cdbc_BA_DEF_DEF_REL_ ||
           CurTokType(ctx) == cdbc_BA_DEF_DEF_) {
      VEC_RESERVE(net->num_attr_defaults, net->attr_defaults);
      EXPECT_PARSE(ctx, ParseBA_DEF_DEF_REL_,
                   &net->attr_defaults[net->num_attr_defaults]);
      net->num_attr_defaults++;
    }
    VEC_FIX_SIZE(net->num_attr_defaults, net->attr_defaults);
  }

  NONE_OR_MANY(ctx, cdbc_BA_, net->num_attr_ents, net->attr_ents, ParseBA_);
  NONE_OR_MANY(ctx, cdbc_VAL_, net->num_val_descs, net->val_descs, ParseVAL_);
  NONE_OR_MANY(ctx, cdbc_SIG_GROUP_, net->num_sig_groups, net->sig_groups,
               ParseSIG_GROUP_);
  NONE_OR_MANY(ctx, cdbc_SIG_VALTYPE_, net->num_sig_valtypes, net->sig_valtypes,
               ParseSIG_VALTYPE_);
  NONE_OR_MANY(ctx, cdbc_SG_MUL_VAL_, net->num_sig_mux_vals, net->sig_mux_vals,
               ParseSG_MUL_VAL_);

  if (CurTokType(ctx) != cdbc_EOI) {
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

int cdbc_dbc_from_memory(const char *str, struct cdbc_network *net,
                         struct cdbc_result *res) {
  struct parse_ctx ctx;
  InitInput(&ctx, str);
  res->res = ParseNetwork(&ctx, net);
  res->lineno = ctx.in.curtok->lineno;
  res->colno = ctx.in.curtok->colno;
  res->errstr[0] = '\0';
  if (res->res != cdbc_OK) {
    const char *tokstr = cdbc_tokstr(res->res);
    if (res->res < 0) {
      snprintf(res->errstr, sizeof(res->errstr), "%zu:%zu: unexpected %s",
               res->lineno, res->colno, tokstr ? tokstr : "unkown token");
    } else if (CurTokType(&ctx) == cdbc_IDENT) {
      const char *curtok = cdbc_tokstr(CurTokType(&ctx));
      size_t len = CurTokIdentLen(&ctx);
      char ident[128] = {0};
      snprintf(ident, len < sizeof(ident) ? len : sizeof(ident), "%s",
               CurTokBeg(&ctx));
      snprintf(res->errstr, sizeof(res->errstr),
               "%zu:%zu: expected %s, got cdbc_IDENT(%s)", res->lineno,
               res->colno, tokstr ? tokstr : "unkown token", ident);
    } else {
      const char *curtok = cdbc_tokstr(CurTokType(&ctx));
      snprintf(res->errstr, sizeof(res->errstr), "%zu:%zu: expected %s, got %s",
               res->lineno, res->colno, tokstr ? tokstr : "unkown token",
               curtok ? curtok : "unkown token");
    }
  }
  return res->res;
}
