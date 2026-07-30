#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cdbc/cdbc.h>

#define EMIT(CTX, PARENT, ...)                                                 \
  ((CTX)->cbs.on_event                                                         \
       ? (CTX)->cbs.on_event((PARENT), &(struct cdbc_event){__VA_ARGS__})      \
       : NULL)

#define max(a, b) ({ (a) > (b) ? (a) : (b); })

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
  struct cdbc_callbacks cbs;
  struct Input in;
};

static inline int IsSpace(char c) { return c == ' ' || c == '\t'; }
static inline int IsLF(char c) { return c == '\n'; }
static inline int IsCR(char c) { return c == '\r'; }
static inline int IsAlpha(char c) {
  return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c == '_';
}
static inline int IsNum(char c) { return c >= '0' && c <= '9'; }
static inline int IsAlphaNum(char c) { return IsAlpha(c) || IsNum(c); }
static inline int IsColon(char c) { return c == ':'; }
static inline int IsSemicolon(char c) { return c == ';'; }
static inline int IsComma(char c) { return c == ','; }
static inline int IsEOI(char c) { return c == '\0'; }
static inline int IsDoubleQuote(char c) { return c == '"'; }
static inline int IsEscape(char c) { return c == '\\'; }
static inline int IsSlash(char c) { return c == '/'; }
static inline int IsStar(char c) { return c == '*'; }
static inline int IsOr(char c) { return c == '|'; }
static inline int IsAT(char c) { return c == '@'; }
static inline int IsBO(char c) { return c == '('; }
static inline int IsBC(char c) { return c == ')'; }
static inline int IsSBO(char c) { return c == '['; }
static inline int IsSBC(char c) { return c == ']'; }
static inline int IsCBO(char c) { return c == '{'; }
static inline int IsCBC(char c) { return c == '}'; }
static inline int IsPlus(char c) { return c == '+'; }
static inline int IsMinus(char c) { return c == '-'; }

static inline int LexHexTok(struct Token *tok) {
  char *end;
  tok->type = cdbc_INTEGER;
  tok->data.ui64 = strtoull(tok->beg, &end, 16);
  tok->end = end;
  return tok->beg != tok->end;
}

static inline int LexIntTok(struct Token *tok) {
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

static inline int LexFloatTok(struct Token *tok) {
  char *end;
  tok->type = cdbc_DECIMAL;
  tok->data.d = strtod(tok->beg, &end);
  tok->end = end;
  return tok->beg != tok->end;
}

static inline int LexIdentTok(struct Token *tok) {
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

static inline int LexColonTok(struct Token *tok) {
  tok->type = cdbc_COLON;
  tok->end++;
  return 1;
}

static inline int LexCommaTok(struct Token *tok) {
  tok->type = cdbc_COMMA;
  tok->end++;
  return 1;
}

static inline int LexSemicolonTok(struct Token *tok) {
  tok->type = cdbc_SEMICOLON;
  tok->end++;
  return 1;
}

static inline int LexORTok(struct Token *tok) {
  tok->type = cdbc_OR;
  tok->end++;
  return 1;
}

static inline int LexATTok(struct Token *tok) {
  tok->type = cdbc_AT;
  tok->end++;
  return 1;
}

static inline int LexBOTok(struct Token *tok) {
  tok->type = cdbc_BO;
  tok->end++;
  return 1;
}

static inline int LexBCTok(struct Token *tok) {
  tok->type = cdbc_BC;
  tok->end++;
  return 1;
}

static inline int LexSBOTok(struct Token *tok) {
  tok->type = cdbc_SBO;
  tok->end++;
  return 1;
}

static inline int LexSBCTok(struct Token *tok) {
  tok->type = cdbc_SBC;
  tok->end++;
  return 1;
}

static inline int LexCBOTok(struct Token *tok) {
  tok->type = cdbc_CBO;
  tok->end++;
  return 1;
}

static inline int LexCBCTok(struct Token *tok) {
  tok->type = cdbc_CBC;
  tok->end++;
  return 1;
}

static inline int LexPlusTok(struct Token *tok) {
  tok->type = cdbc_PLUS;
  tok->end++;
  return 1;
}

static inline int LexMinusTok(struct Token *tok) {
  tok->type = cdbc_MINUS;
  tok->end++;
  return 1;
}

static inline int LexEOITok(struct Token *tok) {
  tok->end++;
  tok->type = cdbc_EOI;
  return 1;
}

static inline int LexQuotedStrTok(struct Token *tok) {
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

#define EXPECT(CTX, TOKEN_TYPE)                                                \
  if (CurTokType(CTX) != TOKEN_TYPE) {                                         \
    return TOKEN_TYPE;                                                         \
  }                                                                            \
  ConsumeTok(ctx);

#define EXPECT_PEEK(CTX, TOKEN_TYPE)                                           \
  if (CurTokType(CTX) != TOKEN_TYPE) {                                         \
    return TOKEN_TYPE;                                                         \
  }

#define EXPECT_PARSE(FUNC, CTX, CTXCTX)                                        \
  {                                                                            \
    int r = FUNC(CTX, CTXCTX);                                                 \
    if (r != cdbc_OK) {                                                        \
      return r;                                                                \
    }                                                                          \
  }

#define EXPECT_IDENT(CTX, IDENT)                                               \
  EXPECT_PEEK(CTX, cdbc_IDENT);                                                \
  IDENT.len = CurTokEnd(CTX) - CurTokBeg(CTX);                                 \
  IDENT.data = CurTokBeg(CTX);                                                 \
  ConsumeTok(CTX);

#define EXPECT_STRING(CTX, STR) EXPECT_IDENT(CTX, STR)

#define EXPECT_QUOTED_STRING(CTX, STR)                                         \
  STR.len = CurTokQuotedStringLen(CTX);                                        \
  STR.data = CurTokBeg(CTX) + 1;                                               \
  EXPECT(CTX, cdbc_QUOTED_STR);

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
    if (!IsNum(ntok->beg[1])) {
      return LexPlusTok(ntok);
    }
  // fallthrough intentional: "+<digit>" is lexed as a number below.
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
          tok->colno++;
        }
        break;
      case '*':
        tok->beg += 2;
        tok->colno += 2;
        while (tok->beg[0] != '\0' &&
               !(tok->beg[0] == '*' && tok->beg[1] == '/')) {
          tok->beg++;
          tok->colno++;
          if (tok->beg[0] == '\n') {
            tok->colno = 0;
            tok->lineno++;
          }
        }
        if (tok->beg[0] != '\0') {
          tok->beg += 2;
          tok->colno += 2;
        }
        break;
      default:
        skipped = 0;
        break;
      }
      break;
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

static inline enum cdbc_token_type CurTokType(struct parse_ctx *ctx) {
  return ctx->in.curtok->type;
}

static inline enum cdbc_token_type NextTokType(struct parse_ctx *ctx) {
  return ctx->in.nexttok->type;
}

static inline union Variant *CurTokData(struct parse_ctx *ctx) {
  return &ctx->in.curtok->data;
}

static inline const char *CurTokBeg(struct parse_ctx *ctx) {
  return ctx->in.curtok->beg;
}

static inline const char *CurTokEnd(struct parse_ctx *ctx) {
  return ctx->in.curtok->end;
}

static inline size_t CurTokIdentLen(struct parse_ctx *ctx) {
  return CurTokEnd(ctx) - CurTokBeg(ctx) + 1;
}

static inline size_t CurTokQuotedStringLen(struct parse_ctx *ctx) {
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
  } else {
    r = -cdbc_EOI;
  }
  return r;
}

static int ParseString(void *ctx, struct cdbc_string *str) {
  EXPECT_PEEK(ctx, cdbc_IDENT);
  str->len = CurTokEnd(ctx) - CurTokBeg(ctx);
  str->data = CurTokBeg(ctx);
  ConsumeTok(ctx);
  return cdbc_OK;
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

#define EXPECT_BYTE_ORDER(CTX, DST)                                            \
  if (*CurTokBeg(CTX) == '0') {                                                \
    DST = cdbc_BigEndian;                                                      \
  } else if (*CurTokBeg(ctx) == '1') {                                         \
    DST = cdbc_LittleEndian;                                                   \
  } else {                                                                     \
    return cdbc_BYTE_ORDER_EXPECTED;                                           \
  }                                                                            \
  EXPECT(CTX, cdbc_INTEGER);

#define EXPECT_VALUE_TYPE(CTX, DST)                                            \
  if (CurTokType(CTX) == cdbc_PLUS) {                                          \
    DST = cdbc_Unsigned;                                                       \
  } else if (CurTokType(CTX) == cdbc_MINUS) {                                  \
    DST = cdbc_Signed;                                                         \
  } else {                                                                     \
    return -CurTokType(CTX);                                                   \
  }                                                                            \
  ConsumeTok(CTX);

#define EXPECT_ENV_VAR_TYPE(CTX, DST)                                          \
  switch (CurTokData(CTX)->ui64) {                                             \
  case 0:                                                                      \
    DST = cdbc_env_var_type_integer;                                           \
    break;                                                                     \
  case 1:                                                                      \
    DST = cdbc_env_var_type_float;                                             \
    break;                                                                     \
  case 2:                                                                      \
    DST = cdbc_env_var_type_string;                                            \
    break;                                                                     \
  }                                                                            \
  EXPECT(CTX, cdbc_INTEGER);

#define EXPECT_ENV_VAR_ACCESS_TYPE(CTX, DST)                                   \
  if (CurTokType(CTX) != cdbc_IDENT) {                                         \
    return cdbc_DUMMY_NODE;                                                    \
  }                                                                            \
  if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR0", 18) == 0) {               \
    DST = cdbc_env_var_access_type_DUMMY_NODE_VECTOR0;                         \
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR1", 18) == 0) {         \
    DST = cdbc_env_var_access_type_DUMMY_NODE_VECTOR1;                         \
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR2", 18) == 0) {         \
    DST = cdbc_env_var_access_type_DUMMY_NODE_VECTOR2;                         \
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR3", 18) == 0) {         \
    DST = cdbc_env_var_access_type_DUMMY_NODE_VECTOR3;                         \
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR8000", 21) == 0) {      \
    DST = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8000;                      \
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR8001", 21) == 0) {      \
    DST = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8001;                      \
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR8002", 21) == 0) {      \
    DST = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8002;                      \
  } else if (strncmp(CurTokBeg(ctx), "DUMMY_NODE_VECTOR8003", 21) == 0) {      \
    DST = cdbc_env_var_access_type_DUMMY_NODE_VECTOR8003;                      \
  } else {                                                                     \
    return cdbc_DUMMY_NODE;                                                    \
  }                                                                            \
  ConsumeTok(CTX);

#define EXPECT_UINT64(CTX, DST)                                                \
  {                                                                            \
    int res = ParseUnsignedInteger64(CTX, &DST);                               \
    if (res != cdbc_OK) {                                                      \
      return res;                                                              \
    }                                                                          \
  }

#define EXPECT_UINT32(CTX, DST)                                                \
  {                                                                            \
    int res = ParseUnsignedInteger32(CTX, &DST);                               \
    if (res != cdbc_OK) {                                                      \
      return res;                                                              \
    }                                                                          \
  }

#define EXPECT_UINT8(CTX, DST)                                                 \
  {                                                                            \
    int res = ParseUnsignedInteger8(CTX, &DST);                                \
    if (res != cdbc_OK) {                                                      \
      return res;                                                              \
    }                                                                          \
  }

#define EXPECT_INT32(CTX, DST)                                                 \
  {                                                                            \
    int res = ParseSignedInteger32(CTX, &DST);                                 \
    if (res != cdbc_OK) {                                                      \
      return res;                                                              \
    }                                                                          \
  }

#define EXPECT_INT64(CTX, DST)                                                 \
  {                                                                            \
    int res = ParseSignedInteger64(CTX, &DST);                                 \
    if (res != cdbc_OK) {                                                      \
      return res;                                                              \
    }                                                                          \
  }

#define EXPECT_DECIMAL(CTX, DST)                                               \
  {                                                                            \
    int res = ParseDecimal(CTX, &DST);                                         \
    if (res != cdbc_OK) {                                                      \
      return res;                                                              \
    }                                                                          \
  }

#define EXPECT_INT64_OR_DEC(CTX, DST)                                          \
  {                                                                            \
    int res = ParseSignedInteger64OrDecimal(CTX, &DST);                        \
    if (res != cdbc_OK) {                                                      \
      return res;                                                              \
    }                                                                          \
  }

#define EXPECT_OBJECT_TYPE(CTX, DST)                                           \
  switch (CurTokType(CTX)) {                                                   \
  case cdbc_BU_:                                                               \
    DST = cdbc_object_type_BU_;                                                \
    ConsumeTok(CTX);                                                           \
    break;                                                                     \
  case cdbc_BO_:                                                               \
    DST = cdbc_object_type_BO_;                                                \
    ConsumeTok(CTX);                                                           \
    break;                                                                     \
  case cdbc_SG_:                                                               \
    DST = cdbc_object_type_SG_;                                                \
    ConsumeTok(CTX);                                                           \
    break;                                                                     \
  case cdbc_EV_:                                                               \
    DST = cdbc_object_type_EV_;                                                \
    ConsumeTok(CTX);                                                           \
    break;                                                                     \
  case cdbc_QUOTED_STR:                                                        \
    DST = cdbc_object_type_none;                                               \
    break;                                                                     \
  default:                                                                     \
    return -CurTokType(CTX);                                                   \
  }

#define EXPECT_VALUE_TYPE_VARIANT_ENUM(CTX, DST) EXPECT_QUOTED_STRING(CTX, DST);

static int ParseVersion(struct parse_ctx *ctx, void *network_ctx) {
  EXPECT(ctx, cdbc_VERSION);
  struct cdbc_string version;
  EXPECT_QUOTED_STRING(ctx, version);
  EMIT(ctx, network_ctx, .kind = cdbc_event_version, .string = version);
  return cdbc_OK;
}

static int ParseNS_(struct parse_ctx *ctx, void *network_ctx) {
  EXPECT(ctx, cdbc_NS_);
  EXPECT(ctx, cdbc_COLON);
  for (enum cdbc_new_symbol ns = IsNewSymbolTok(CurTokType(ctx));
       *(CurTokBeg(ctx) - 1) != '\n' && ns;
       ns = IsNewSymbolTok(CurTokType(ctx))) {
    EMIT(ctx, network_ctx, .kind = cdbc_event_ns, .new_symbol = ns);
    ConsumeTok(ctx);
  }
  return cdbc_OK;
}

static int ParseBS_(struct parse_ctx *ctx, void *network_ctx) {
  int valid = 0;
  size_t baudrate = 0, btr1 = 0, btr2 = 0;
  EXPECT(ctx, cdbc_BS_);
  EXPECT(ctx, cdbc_COLON);
  if (CurTokType(ctx) == cdbc_INTEGER) {
    valid = 1;
    EXPECT_UINT64(ctx, baudrate);
    EXPECT(ctx, cdbc_COLON);
    EXPECT_UINT64(ctx, btr1);
    EXPECT(ctx, cdbc_COMMA);
    EXPECT_UINT64(ctx, btr2);
  }
  EMIT(ctx, network_ctx, .kind = cdbc_event_bs,
       .bit_timing = {.valid = valid,
                       .baudrate = baudrate,
                       .btr1 = btr1,
                       .btr2 = btr2});
  return cdbc_OK;
}

static int ParseBU_(struct parse_ctx *ctx, void *network_ctx) {
  struct cdbc_string node;
  EXPECT(ctx, cdbc_BU_);
  EXPECT(ctx, cdbc_COLON);
  while (CurTokType(ctx) == cdbc_IDENT) {
    EXPECT_STRING(ctx, node);
    EMIT(ctx, network_ctx, .kind = cdbc_event_bu, .string = node);
  }
  return cdbc_OK;
}

static int ParseValTableValueEncodingDescription(struct parse_ctx *ctx,
                                                 void *val_table_ctx) {
  uint64_t value;
  struct cdbc_string desc;
  EXPECT_UINT64(ctx, value);
  EXPECT_QUOTED_STRING(ctx, desc);
  EMIT(ctx, val_table_ctx,
       .kind = cdbc_event_val_table_value_encoding_description,
       .value_encoding_description = {.value = value, .desc = desc});
  return cdbc_OK;
}

static int ParseValValueEncodingDescription(struct parse_ctx *ctx,
                                            void *val_ctx) {
  uint64_t value;
  struct cdbc_string desc;
  EXPECT_UINT64(ctx, value);
  EXPECT_QUOTED_STRING(ctx, desc);
  EMIT(ctx, val_ctx, .kind = cdbc_event_val_value_encoding_description,
       .value_encoding_description = {.value = value, .desc = desc});
  return cdbc_OK;
}

static int ParseVAL_TABLE_(struct parse_ctx *ctx, void *network_ctx) {
  EXPECT(ctx, cdbc_VAL_TABLE_);
  struct cdbc_string ident;
  EXPECT_IDENT(ctx, ident);
  void *val_table_ctx =
      EMIT(ctx, network_ctx, .kind = cdbc_event_val_table, .string = ident);
  while (CurTokType(ctx) == cdbc_INTEGER) {
    EXPECT_PARSE(ParseValTableValueEncodingDescription, ctx, val_table_ctx);
  }
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseSG_(struct parse_ctx *ctx, void *bo_ctx);

static int ParseBO_(struct parse_ctx *ctx, void *network_ctx) {
  uint32_t id;
  struct cdbc_string name, node;
  uint8_t size;
  EXPECT(ctx, cdbc_BO_);
  EXPECT_UINT32(ctx, id);
  EXPECT_IDENT(ctx, name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_UINT8(ctx, size);
  EXPECT_IDENT(ctx, node);
  void *bo_ctx = EMIT(ctx, network_ctx, .kind = cdbc_event_bo,
                      .bo = {.id = id,
                             .name = name,
                             .message_size = size,
                             .transmitter = node});
  while (CurTokType(ctx) == cdbc_SG_) {
    EXPECT_PARSE(ParseSG_, ctx, bo_ctx);
  }
  return cdbc_OK;
}

static int ParseSG_(struct parse_ctx *ctx, void *bo_ctx) {
  EXPECT(ctx, cdbc_SG_);
  struct cdbc_string name;
  char mux_indicator = '\0';
  uint64_t mux_switch_value = 0;
  bool is_multiplexor = false;
  uint64_t start_bit, bit_size;
  enum cdbc_byte_order byte_order;
  enum cdbc_value_type value_type;
  double factor, offset, minimum, maximum;
  struct cdbc_string unit;
  EXPECT_IDENT(ctx, name);
  if (CurTokType(ctx) == cdbc_IDENT) {
    size_t len = CurTokEnd(ctx) - CurTokBeg(ctx);
    if (len == 1 && *CurTokBeg(ctx) == 'M') {
      mux_indicator = 'M';
    } else if (*CurTokBeg(ctx) == 'm' && len > 1) {
      const char *digits = CurTokBeg(ctx) + 1;
      char *end = NULL;
      mux_indicator = 'm';
      mux_switch_value = strtoull(digits, &end, 10);
      if (end == digits) {
        return -CurTokType(ctx);
      }
      if (end == CurTokEnd(ctx) - 1 && *end == 'M') {
        is_multiplexor = true;
        end++;
      }
      if (CurTokEnd(ctx) != end) {
        return -CurTokType(ctx);
      }
    } else {
      return -CurTokType(ctx);
    }
    ConsumeTok(ctx);
  }
  EXPECT(ctx, cdbc_COLON);
  EXPECT_UINT64(ctx, start_bit);
  EXPECT(ctx, cdbc_OR);
  EXPECT_UINT64(ctx, bit_size);
  EXPECT(ctx, cdbc_AT);
  EXPECT_BYTE_ORDER(ctx, byte_order);
  EXPECT_VALUE_TYPE(ctx, value_type);
  EXPECT(ctx, cdbc_BO);
  EXPECT_INT64_OR_DEC(ctx, factor);
  EXPECT(ctx, cdbc_COMMA);
  EXPECT_INT64_OR_DEC(ctx, offset);
  EXPECT(ctx, cdbc_BC);
  EXPECT(ctx, cdbc_SBO);
  EXPECT_INT64_OR_DEC(ctx, minimum);
  EXPECT(ctx, cdbc_OR);
  EXPECT_INT64_OR_DEC(ctx, maximum);
  EXPECT(ctx, cdbc_SBC);
  EXPECT_QUOTED_STRING(ctx, unit);

  void *sg_ctx = EMIT(ctx, bo_ctx, .kind = cdbc_event_sg,
                      .sg = {.name = name,
                             .mux_indicator = mux_indicator,
                             .mux_switch_value = mux_switch_value,
                             .is_multiplexor = is_multiplexor,
                             .start_bit = start_bit,
                             .bit_size = bit_size,
                             .byte_order = byte_order,
                             .value_type = value_type,
                             .factor = factor,
                             .offset = offset,
                             .minimum = minimum,
                             .maximum = maximum,
                             .unit = unit});

  struct cdbc_string receiver;
  while (CurTokType(ctx) == cdbc_IDENT) {
    EXPECT_STRING(ctx, receiver);
    EMIT(ctx, sg_ctx, .kind = cdbc_event_receiver, .string = receiver);
    if (CurTokType(ctx) != cdbc_COMMA) {
      break;
    }
    ConsumeTok(ctx);
  }
  return cdbc_OK;
}

static int ParseBO_TX_BU_(struct parse_ctx *ctx, void *network_ctx) {
  uint32_t message_id;
  EXPECT(ctx, cdbc_BO_TX_BU_);
  EXPECT_UINT32(ctx, message_id);
  EXPECT(ctx, cdbc_COLON);
  void *bo_tx_bu_ctx = EMIT(ctx, network_ctx, .kind = cdbc_event_bo_tx_bu,
                           .message_id = message_id);
  struct cdbc_string transmitter;
  while (CurTokType(ctx) == cdbc_IDENT) {
    EXPECT_STRING(ctx, transmitter);
    EMIT(ctx, bo_tx_bu_ctx, .kind = cdbc_event_transmitter,
         .string = transmitter);
    if (CurTokType(ctx) != cdbc_COMMA) {
      break;
    }
    ConsumeTok(ctx);
  }
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}
static int ParseEV_(struct parse_ctx *ctx, void *network_ctx) {
  struct cdbc_string name;
  enum cdbc_env_var_type type;
  double minimum, maximum, init_val;
  struct cdbc_string unit;
  uint32_t id;
  enum cdbc_env_var_access_type access_type;
  EXPECT(ctx, cdbc_EV_);
  EXPECT_IDENT(ctx, name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_ENV_VAR_TYPE(ctx, type);
  EXPECT(ctx, cdbc_SBO);
  EXPECT_INT64_OR_DEC(ctx, minimum);
  EXPECT(ctx, cdbc_OR);
  EXPECT_INT64_OR_DEC(ctx, maximum);
  EXPECT(ctx, cdbc_SBC);
  EXPECT_QUOTED_STRING(ctx, unit);
  EXPECT_INT64_OR_DEC(ctx, init_val);
  EXPECT_UINT32(ctx, id);
  EXPECT_ENV_VAR_ACCESS_TYPE(ctx, access_type);
  void *ev_ctx = EMIT(ctx, network_ctx, .kind = cdbc_event_ev,
                      .ev = {.name = name,
                             .type = type,
                             .minimum = minimum,
                             .maximum = maximum,
                             .unit = unit,
                             .init_val = init_val,
                             .id = id,
                             .access_type = access_type});
  struct cdbc_string node;
  EXPECT_PARSE(ParseString, ctx, &node);
  EMIT(ctx, ev_ctx, .kind = cdbc_event_access_node, .string = node);
  while (CurTokType(ctx) == cdbc_COMMA) {
    ConsumeTok(ctx);
    EXPECT_PARSE(ParseString, ctx, &node);
    EMIT(ctx, ev_ctx, .kind = cdbc_event_access_node, .string = node);
  }
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseENVVAR_DATA_(struct parse_ctx *ctx, void *network_ctx) {
  struct cdbc_string name;
  uint64_t size;
  EXPECT(ctx, cdbc_ENVVAR_DATA_);
  EXPECT_IDENT(ctx, name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_UINT64(ctx, size);
  EXPECT(ctx, cdbc_SEMICOLON);
  EMIT(ctx, network_ctx, .kind = cdbc_event_envvar_data,
       .envvar_data = {.name = name, .size = size});
  return cdbc_OK;
}

static int ParseSGTYPE_(struct parse_ctx *ctx, void *network_ctx) {
  struct cdbc_string name;
  uint64_t bit_size;
  enum cdbc_byte_order byte_order;
  enum cdbc_value_type value_type;
  double factor, offset, minimum, maximum, default_value;
  struct cdbc_string unit;
  struct cdbc_string table_name;
  EXPECT(ctx, cdbc_SGTYPE_);
  EXPECT_IDENT(ctx, name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_UINT64(ctx, bit_size);
  EXPECT(ctx, cdbc_AT);
  EXPECT_BYTE_ORDER(ctx, byte_order);
  EXPECT_VALUE_TYPE(ctx, value_type);
  EXPECT(ctx, cdbc_BO);
  EXPECT_INT64_OR_DEC(ctx, factor)
  EXPECT(ctx, cdbc_COMMA);
  EXPECT_INT64_OR_DEC(ctx, offset)
  EXPECT(ctx, cdbc_BC);
  EXPECT(ctx, cdbc_SBO);
  EXPECT_INT64_OR_DEC(ctx, minimum)
  EXPECT(ctx, cdbc_OR);
  EXPECT_INT64_OR_DEC(ctx, maximum)
  EXPECT(ctx, cdbc_SBC);
  EXPECT_QUOTED_STRING(ctx, unit);
  EXPECT_INT64_OR_DEC(ctx, default_value)
  EXPECT(ctx, cdbc_COMMA);
  EXPECT_IDENT(ctx, table_name);
  EXPECT(ctx, cdbc_SEMICOLON);
  EMIT(ctx, network_ctx, .kind = cdbc_event_sgtype,
       .sgtype = {.name = name,
                  .bit_size = bit_size,
                  .byte_order = byte_order,
                  .value_type = value_type,
                  .factor = factor,
                  .offset = offset,
                  .minimum = minimum,
                  .maximum = maximum,
                  .unit = unit,
                  .default_value = default_value,
                  .value_table_name = table_name});
  return cdbc_OK;
}

static int ParseCM_(struct parse_ctx *ctx, void *network_ctx) {
  uint32_t id;
  struct cdbc_string name, comment;
  struct cdbc_comment cm;
  EXPECT(ctx, cdbc_CM_);
  switch (CurTokType(ctx)) {
  case cdbc_QUOTED_STR:
    EXPECT_QUOTED_STRING(ctx, comment);
    cm = (struct cdbc_comment){.kind = cdbc_comment_kind_network,
                               .network = {.comment = comment}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_cm, .cm = cm);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_BU_:
    ConsumeTok(ctx);
    EXPECT_IDENT(ctx, name);
    EXPECT_QUOTED_STRING(ctx, comment);
    cm = (struct cdbc_comment){.kind = cdbc_comment_kind_node,
                               .node = {.node_name = name,
                                        .comment = comment}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_cm, .cm = cm);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_BO_:
    ConsumeTok(ctx);
    EXPECT_UINT32(ctx, id);
    EXPECT_QUOTED_STRING(ctx, comment);
    cm = (struct cdbc_comment){.kind = cdbc_comment_kind_message,
                               .message = {.message_id = id,
                                           .comment = comment}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_cm, .cm = cm);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_SG_:
    ConsumeTok(ctx);
    EXPECT_UINT32(ctx, id);
    EXPECT_IDENT(ctx, name);
    EXPECT_QUOTED_STRING(ctx, comment);
    cm = (struct cdbc_comment){.kind = cdbc_comment_kind_signal,
                               .signal = {.message_id = id,
                                          .signal_name = name,
                                          .comment = comment}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_cm, .cm = cm);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_EV_:
    ConsumeTok(ctx);
    EXPECT_IDENT(ctx, name);
    EXPECT_QUOTED_STRING(ctx, comment);
    cm = (struct cdbc_comment){.kind = cdbc_comment_kind_env_var,
                               .env_var = {.env_var_name = name,
                                           .comment = comment}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_cm, .cm = cm);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  default:
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

static int ParseValueTypeVariant(struct parse_ctx *ctx, void *ba_def_ctx) {
  struct cdbc_string lit;
  EXPECT_IDENT(ctx, lit);
  if (strncmp(lit.data, "INT", lit.len) == 0) {
    int64_t minimum, maximum;
    EXPECT_INT64(ctx, minimum);
    EXPECT_INT64(ctx, maximum);
    EMIT(ctx, ba_def_ctx, .kind = cdbc_event_value_type_variant_int,
         .int_range = {.minimum = minimum, .maximum = maximum});
  } else if (strncmp(lit.data, "HEX", lit.len) == 0) {
    int64_t minimum, maximum;
    EXPECT_INT64(ctx, minimum);
    EXPECT_INT64(ctx, maximum);
    EMIT(ctx, ba_def_ctx, .kind = cdbc_event_value_type_variant_hex,
         .int_range = {.minimum = minimum, .maximum = maximum});
  } else if (strncmp(lit.data, "FLOAT", lit.len) == 0) {
    double minimum, maximum;
    EXPECT_INT64_OR_DEC(ctx, minimum);
    EXPECT_INT64_OR_DEC(ctx, maximum);
    EMIT(ctx, ba_def_ctx, .kind = cdbc_event_value_type_variant_float,
         .float_range = {.minimum = minimum, .maximum = maximum});
  } else if (strncmp(lit.data, "STRING", lit.len) == 0) {
    EMIT(ctx, ba_def_ctx, .kind = cdbc_event_value_type_variant_string);
  } else if (strncmp(lit.data, "ENUM", lit.len) == 0) {
    void *enum_ctx =
        EMIT(ctx, ba_def_ctx, .kind = cdbc_event_value_type_variant_enum);
    struct cdbc_string enum_;
    while (CurTokType(ctx) == cdbc_QUOTED_STR) {
      EXPECT_VALUE_TYPE_VARIANT_ENUM(ctx, enum_);
      EMIT(ctx, enum_ctx, .kind = cdbc_event_value_type_enum_value,
           .string = enum_);
      if (CurTokType(ctx) != cdbc_COMMA) {
        break;
      }
      ConsumeTok(ctx);
    }
  } else {
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

static int ParseBA_DEF_(struct parse_ctx *ctx, void *network_ctx) {
  enum cdbc_object_type object_type;
  struct cdbc_string name;
  EXPECT(ctx, cdbc_BA_DEF_);
  EXPECT_OBJECT_TYPE(ctx, object_type);
  EXPECT_QUOTED_STRING(ctx, name);
  void *ba_def_ctx =
      EMIT(ctx, network_ctx, .kind = cdbc_event_ba_def,
           .ba_def = {.object_type = object_type, .name = name});
  EXPECT_PARSE(ParseValueTypeVariant, ctx, ba_def_ctx);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

#define EXPECT_RELATION_KIND(CTX, DST)                                        \
  switch (CurTokType(CTX)) {                                                  \
  case cdbc_BU_SG_REL_:                                                       \
    DST = cdbc_attribute_relation_kind_BU_SG_REL_;                           \
    ConsumeTok(CTX);                                                          \
    break;                                                                    \
  case cdbc_BU_BO_REL_:                                                       \
    DST = cdbc_attribute_relation_kind_BU_BO_REL_;                           \
    ConsumeTok(CTX);                                                          \
    break;                                                                    \
  case cdbc_BU_EV_REL_:                                                       \
    DST = cdbc_attribute_relation_kind_BU_EV_REL_;                           \
    ConsumeTok(CTX);                                                          \
    break;                                                                    \
  default:                                                                    \
    return -CurTokType(CTX);                                                  \
  }

static int ParseBA_DEF_REL_(struct parse_ctx *ctx, void *network_ctx) {
  enum cdbc_attribute_relation_kind relation_kind;
  struct cdbc_string name;
  EXPECT(ctx, cdbc_BA_DEF_REL_);
  EXPECT_RELATION_KIND(ctx, relation_kind);
  EXPECT_QUOTED_STRING(ctx, name);
  void *ba_def_rel_ctx =
      EMIT(ctx, network_ctx, .kind = cdbc_event_ba_def_rel,
           .ba_def_rel = {.relation_kind = relation_kind, .name = name});
  EXPECT_PARSE(ParseValueTypeVariant, ctx, ba_def_rel_ctx);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseBA_DEF_OrREL_(struct parse_ctx *ctx, void *network_ctx) {
  if (CurTokType(ctx) == cdbc_BA_DEF_REL_) {
    return ParseBA_DEF_REL_(ctx, network_ctx);
  }
  return ParseBA_DEF_(ctx, network_ctx);
}

static int ParseAttributeValue(struct parse_ctx *ctx,
                               struct cdbc_attribute_value_variant *value) {
  int64_t i64;
  double d;
  if (ParseSignedInteger64(ctx, &i64) == cdbc_OK) {
    *value = (struct cdbc_attribute_value_variant){
        .kind = cdbc_attribute_value_kind_int, .Int = i64};
    return cdbc_OK;
  } else if (ParseDecimal(ctx, &d) == cdbc_OK) {
    *value = (struct cdbc_attribute_value_variant){
        .kind = cdbc_attribute_value_kind_float, .Float = d};
    return cdbc_OK;
  } else if (CurTokType(ctx) == cdbc_QUOTED_STR) {
    struct cdbc_string str;
    EXPECT_QUOTED_STRING(ctx, str);
    *value = (struct cdbc_attribute_value_variant){
        .kind = cdbc_attribute_value_kind_string, .String = str};
    return cdbc_OK;
  }
  return -CurTokType(ctx);
}

static int ParseBA_DEF_DEF_REL_(struct parse_ctx *ctx, void *network_ctx) {
  struct cdbc_string name;
  struct cdbc_attribute_value_variant value;
  if (CurTokType(ctx) != cdbc_BA_DEF_DEF_REL_ &&
      CurTokType(ctx) != cdbc_BA_DEF_DEF_) {
    return -CurTokType(ctx);
  }
  ConsumeTok(ctx);
  EXPECT_QUOTED_STRING(ctx, name);
  EXPECT_PARSE(ParseAttributeValue, ctx, &value);
  EMIT(ctx, network_ctx, .kind = cdbc_event_attribute_default,
       .attribute_default = {.name = name, .value = value});
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseBA_(struct parse_ctx *ctx, void *network_ctx) {
  EXPECT(ctx, cdbc_BA_);
  struct cdbc_string name;
  struct cdbc_string name2;
  uint32_t id;
  struct cdbc_attribute_value_variant value;
  struct cdbc_attribute_ent ba;
  EXPECT_QUOTED_STRING(ctx, name);
  switch (CurTokType(ctx)) {
  case cdbc_INTEGER:
  case cdbc_DECIMAL:
  case cdbc_QUOTED_STR:
    EXPECT_PARSE(ParseAttributeValue, ctx, &value);
    ba = (struct cdbc_attribute_ent){.name = name,
                                     .kind = cdbc_attribute_ent_kind_network,
                                     .network = {.value = value}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_ba, .ba = ba);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_BU_:
    ConsumeTok(ctx);
    EXPECT_IDENT(ctx, name2);
    EXPECT_PARSE(ParseAttributeValue, ctx, &value);
    ba = (struct cdbc_attribute_ent){
        .name = name,
        .kind = cdbc_attribute_ent_kind_node,
        .node = {.name = name2, .value = value}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_ba, .ba = ba);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_BO_:
    ConsumeTok(ctx);
    EXPECT_UINT32(ctx, id);
    EXPECT_PARSE(ParseAttributeValue, ctx, &value);
    ba = (struct cdbc_attribute_ent){
        .name = name,
        .kind = cdbc_attribute_ent_kind_message,
        .message = {.id = id, .value = value}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_ba, .ba = ba);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_SG_:
    ConsumeTok(ctx);
    EXPECT_UINT32(ctx, id);
    EXPECT_IDENT(ctx, name2);
    EXPECT_PARSE(ParseAttributeValue, ctx, &value);
    ba = (struct cdbc_attribute_ent){
        .name = name,
        .kind = cdbc_attribute_ent_kind_signal,
        .signal = {.id = id, .name = name2, .value = value}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_ba, .ba = ba);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  case cdbc_EV_:
    ConsumeTok(ctx);
    EXPECT_IDENT(ctx, name2);
    EXPECT_PARSE(ParseAttributeValue, ctx, &value);
    ba = (struct cdbc_attribute_ent){
        .name = name,
        .kind = cdbc_attribute_ent_kind_env_var,
        .env_var = {.name = name2, .value = value}};
    EMIT(ctx, network_ctx, .kind = cdbc_event_ba, .ba = ba);
    EXPECT(ctx, cdbc_SEMICOLON);
    break;
  default:
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

static int ParseBA_REL_(struct parse_ctx *ctx, void *network_ctx) {
  EXPECT(ctx, cdbc_BA_REL_);
  struct cdbc_string name, node_name, sig_name, ev_name;
  enum cdbc_attribute_relation_kind relation_kind;
  uint32_t msg_id;
  struct cdbc_attribute_value_variant value;
  struct cdbc_attribute_relation_ent rel;
  EXPECT_QUOTED_STRING(ctx, name);
  EXPECT_RELATION_KIND(ctx, relation_kind);
  EXPECT_IDENT(ctx, node_name);
  switch (relation_kind) {
  case cdbc_attribute_relation_kind_BU_SG_REL_:
    EXPECT(ctx, cdbc_SG_);
    EXPECT_UINT32(ctx, msg_id);
    EXPECT_IDENT(ctx, sig_name);
    EXPECT_PARSE(ParseAttributeValue, ctx, &value);
    rel = (struct cdbc_attribute_relation_ent){
        .name = name,
        .relation_kind = relation_kind,
        .node_name = node_name,
        .sg = {.msg_id = msg_id, .sig_name = sig_name, .value = value}};
    break;
  case cdbc_attribute_relation_kind_BU_BO_REL_:
    EXPECT_UINT32(ctx, msg_id);
    EXPECT_PARSE(ParseAttributeValue, ctx, &value);
    rel = (struct cdbc_attribute_relation_ent){
        .name = name,
        .relation_kind = relation_kind,
        .node_name = node_name,
        .bo = {.msg_id = msg_id, .value = value}};
    break;
  case cdbc_attribute_relation_kind_BU_EV_REL_:
    EXPECT_IDENT(ctx, ev_name);
    EXPECT_PARSE(ParseAttributeValue, ctx, &value);
    rel = (struct cdbc_attribute_relation_ent){
        .name = name,
        .relation_kind = relation_kind,
        .node_name = node_name,
        .ev = {.name = ev_name, .value = value}};
    break;
  default:
    return -CurTokType(ctx);
  }
  EMIT(ctx, network_ctx, .kind = cdbc_event_ba_rel, .ba_rel = rel);
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseBA_OrREL_(struct parse_ctx *ctx, void *network_ctx) {
  if (CurTokType(ctx) == cdbc_BA_REL_) {
    return ParseBA_REL_(ctx, network_ctx);
  }
  return ParseBA_(ctx, network_ctx);
}

static int ParseVAL_(struct parse_ctx *ctx, void *network_ctx) {
  uint32_t id;
  void *val_ctx;
  EXPECT(ctx, cdbc_VAL_);
  if (ParseUnsignedInteger32(ctx, &id) == cdbc_OK) {
    // on signal
    struct cdbc_string name;
    EXPECT_IDENT(ctx, name);
    val_ctx = EMIT(ctx, network_ctx, .kind = cdbc_event_val,
                  .val = {.kind = cdbc_value_description_kind_signal,
                          .signal = {.id = id, .name = name}});
  } else {
    struct cdbc_string name;
    EXPECT_IDENT(ctx, name);
    val_ctx = EMIT(ctx, network_ctx, .kind = cdbc_event_val,
                  .val = {.kind = cdbc_value_description_kind_env_var,
                          .env_var = {.name = name}});
  }
  while (CurTokType(ctx) == cdbc_INTEGER) {
    EXPECT_PARSE(ParseValValueEncodingDescription, ctx, val_ctx);
  }
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseSIG_GROUP_(struct parse_ctx *ctx, void *network_ctx) {
  uint32_t id;
  struct cdbc_string name;
  struct cdbc_string signal_name;
  uint64_t reps;
  EXPECT(ctx, cdbc_SIG_GROUP_);
  EXPECT_UINT32(ctx, id);
  EXPECT_IDENT(ctx, name);
  EXPECT_UINT64(ctx, reps);
  EXPECT(ctx, cdbc_COLON);
  void *sig_group_ctx = EMIT(ctx, network_ctx, .kind = cdbc_event_sig_group,
                             .sig_group = {.id = id, .name = name, .reps = reps});
  while (CurTokType(ctx) == cdbc_IDENT) {
    EXPECT_PARSE(ParseString, ctx, &signal_name);
    EMIT(ctx, sig_group_ctx, .kind = cdbc_event_signal_name,
         .string = signal_name);
  }
  EXPECT(ctx, cdbc_SEMICOLON);
  return cdbc_OK;
}

static int ParseSIG_VALTYPE_(struct parse_ctx *ctx, void *network_ctx) {
  uint32_t id;
  struct cdbc_string sig_name;
  uint64_t value;
  EXPECT(ctx, cdbc_SIG_VALTYPE_);
  EXPECT_UINT32(ctx, id);
  EXPECT_IDENT(ctx, sig_name);
  EXPECT(ctx, cdbc_COLON);
  EXPECT_UINT64(ctx, value);
  EXPECT(ctx, cdbc_SEMICOLON);
  EMIT(ctx, network_ctx, .kind = cdbc_event_sig_valtype,
       .sig_valtype = {.msg_id = id, .sig_name = sig_name, .value = value});
  return cdbc_OK;
}

static int ParseRange(struct parse_ctx *ctx, void *sg_mul_val_ctx) {
  uint32_t from, to;
  EXPECT_UINT32(ctx, from);
  if (CurTokType(ctx) == cdbc_INTEGER && *CurTokBeg(ctx) == '-') {
    int64_t tmp;
    EXPECT_INT64(ctx, tmp);
    to = labs(tmp);
  } else {
    EXPECT(ctx, cdbc_MINUS);
    EXPECT_UINT32(ctx, to);
  }
  EMIT(ctx, sg_mul_val_ctx, .kind = cdbc_event_range,
       .range = {.from = from, .to = to});
  return cdbc_OK;
}

static int ParseSG_MUL_VAL_(struct parse_ctx *ctx, void *network_ctx) {
  uint32_t id;
  struct cdbc_string sig_name, switch_name;
  EXPECT(ctx, cdbc_SG_MUL_VAL_);
  EXPECT_UINT32(ctx, id);
  EXPECT_IDENT(ctx, sig_name);
  EXPECT_IDENT(ctx, switch_name);
  void *sg_mul_val_ctx =
      EMIT(ctx, network_ctx, .kind = cdbc_event_sg_mul_val,
           .sg_mul_val = {.id = id, .sig_name = sig_name,
                          .switch_name = switch_name});
  if (CurTokType(ctx) == cdbc_INTEGER) {
    EXPECT_PARSE(ParseRange, ctx, sg_mul_val_ctx);
    while (CurTokType(ctx) == cdbc_COMMA) {
      ConsumeTok(ctx);
      EXPECT_PARSE(ParseRange, ctx, sg_mul_val_ctx);
    }
  }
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

#define NONE_OR_MANY(PARSE_FUNC, CTX, DATA, TOKEN)                             \
  while (CurTokType(CTX) == TOKEN) {                                          \
    EXPECT_PARSE(PARSE_FUNC, CTX, DATA);                                      \
  }

#define NONE_OR_MANY2(PARSE_FUNC, CTX, DATA, TOKEN, TOKEN2)                    \
  while (CurTokType(CTX) == TOKEN || CurTokType(CTX) == TOKEN2) {              \
    EXPECT_PARSE(PARSE_FUNC, CTX, DATA);                                      \
  }

// BA_DEF_/BA_DEF_REL_, BA_DEF_DEF_/BA_DEF_DEF_REL_, and BA_/BA_REL_ are not
// always grouped by kind in real-world files -- some emitters interleave a
// relation statement between two regular ones (e.g. BA_DEF_REL_ appearing
// after a BA_DEF_DEF_ that logically belongs to an earlier group). Dispatch
// on whichever of the six tokens is next rather than assuming block order.
static int ParseAttributeSection(struct parse_ctx *ctx, void *network_ctx) {
  switch (CurTokType(ctx)) {
  case cdbc_BA_DEF_:
  case cdbc_BA_DEF_REL_:
    return ParseBA_DEF_OrREL_(ctx, network_ctx);
  case cdbc_BA_DEF_DEF_:
  case cdbc_BA_DEF_DEF_REL_:
    return ParseBA_DEF_DEF_REL_(ctx, network_ctx);
  case cdbc_BA_:
  case cdbc_BA_REL_:
    return ParseBA_OrREL_(ctx, network_ctx);
  default:
    return -CurTokType(ctx);
  }
}

static inline int IsAttributeSectionTok(enum cdbc_token_type t) {
  return t == cdbc_BA_DEF_ || t == cdbc_BA_DEF_REL_ || t == cdbc_BA_DEF_DEF_ ||
         t == cdbc_BA_DEF_DEF_REL_ || t == cdbc_BA_ || t == cdbc_BA_REL_;
}

static int ParseNetwork(struct parse_ctx *ctx, void *network_ctx) {
  if (CurTokType(ctx) == cdbc_VERSION) {
    EXPECT_PARSE(ParseVersion, ctx, network_ctx);
  }
  if (CurTokType(ctx) == cdbc_NS_) {
    EXPECT_PARSE(ParseNS_, ctx, network_ctx);
  }
  if (CurTokType(ctx) == cdbc_BS_) {
    EXPECT_PARSE(ParseBS_, ctx, network_ctx);
  }
  if (CurTokType(ctx) == cdbc_BU_) {
    EXPECT_PARSE(ParseBU_, ctx, network_ctx);
  }

  NONE_OR_MANY(ParseVAL_TABLE_, ctx, network_ctx, cdbc_VAL_TABLE_);
  NONE_OR_MANY(ParseBO_, ctx, network_ctx, cdbc_BO_);
  NONE_OR_MANY(ParseBO_TX_BU_, ctx, network_ctx, cdbc_BO_TX_BU_);
  NONE_OR_MANY(ParseEV_, ctx, network_ctx, cdbc_EV_);
  NONE_OR_MANY(ParseENVVAR_DATA_, ctx, network_ctx, cdbc_ENVVAR_DATA_);
  NONE_OR_MANY(ParseSGTYPE_, ctx, network_ctx, cdbc_SGTYPE_);
  NONE_OR_MANY(ParseCM_, ctx, network_ctx, cdbc_CM_);

  while (IsAttributeSectionTok(CurTokType(ctx))) {
    EXPECT_PARSE(ParseAttributeSection, ctx, network_ctx);
  }

  NONE_OR_MANY(ParseVAL_, ctx, network_ctx, cdbc_VAL_);
  NONE_OR_MANY(ParseSIG_GROUP_, ctx, network_ctx, cdbc_SIG_GROUP_);
  NONE_OR_MANY(ParseSIG_VALTYPE_, ctx, network_ctx, cdbc_SIG_VALTYPE_);
  NONE_OR_MANY(ParseSG_MUL_VAL_, ctx, network_ctx, cdbc_SG_MUL_VAL_);

  if (CurTokType(ctx) != cdbc_EOI) {
    return -CurTokType(ctx);
  }
  return cdbc_OK;
}

int cdbc_dbc_from_memory(const char *str, void *network_ctx,
                         struct cdbc_callbacks *cbs, struct cdbc_result *res) {
  struct parse_ctx ctx;
  ctx.cbs = *cbs;
  InitInput(&ctx, str);
  EMIT(&ctx, network_ctx, .kind = cdbc_event_init);
  res->res = ParseNetwork(&ctx, network_ctx);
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
