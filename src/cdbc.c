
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
static int IsSemicolon(char c) { return c == ';'; }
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
CREATE_LEX_DBC_TOK(BU_)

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
      Lexcdbc_BU_Tok,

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
  case cdbc_NS_DESC_:
    return cdbc_new_symbol_NS_DESC_;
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
static int ParseIdent(struct Input *in, char **ident, size_t *byte_count,
                      char **mem) {
  EXPECT_PEEK(in, cdbc_IDENT);
  size_t len = in->curtok->end - in->curtok->beg;
  if (!byte_count) {
    *ident = *mem;
    *mem += len + 1;
    memcpy(*ident, in->curtok->beg, len);
    (*ident)[len] = '\0';
  } else {
    *byte_count += len + 1;
  }
  ConsumeTok(in);
  return 0;
}
static int ParseQuotedString(struct Input *in, char **ident, size_t *byte_count,
                             char **mem) {
  EXPECT_PEEK(in, cdbc_QUOTED_STR);
  size_t len = in->curtok->end - in->curtok->beg - 2;
  if (!byte_count) {
    *ident = *mem;
    *mem += len + 1;
    memcpy(*ident, in->curtok->beg + 1, len);
    (*ident)[len] = '\0';
  } else {
    *byte_count += len + 1;
  }
  ConsumeTok(in);
  return 0;
}
static int ParseVERSION(struct Input *in, char **ver, size_t *byte_count,
                        char **mem) {
  EXPECT(in, cdbc_VERSION);
  if (in->curtok->type == cdbc_QUOTED_STR) {
    size_t len = in->curtok->end - in->curtok->beg - 2;
    if (!byte_count) {
      *ver = *mem;
      *mem += len + 1;
      memcpy(*ver, in->curtok->beg + 1, len);
      (*ver)[len] = '\0';
    } else {
      *byte_count += len + 1;
    }
  }
  EXPECT(in, cdbc_QUOTED_STR);
  return 0;
}
static int ParseNS_(struct Input *in, int32_t *ns, size_t *byte_count) {
  EXPECT(in, cdbc_NS_);
  EXPECT(in, cdbc_COLON);
  int32_t n;
  *ns = 0;
  while ((n = IsNewSymbolTok(in->curtok->type)) &&
         (IsNewSymbolTok(in->nexttok->type) || in->nexttok->type == cdbc_EOI)) {
    *ns |= n;
    ConsumeTok(in);
  }
  return 0;
}
static int ParseBS_(struct Input *in, struct cdbc_bit_timing *bt,
                    size_t *byte_count) {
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
  return 0;
}
static int ParseBU_(struct Input *in, size_t *nnodes, char ***nodes,
                    size_t *byte_count, char **mem) {
  EXPECT(in, cdbc_BU_);
  EXPECT(in, cdbc_COLON);
  if (!byte_count) {
    *nodes = (char **)*mem;
    *mem += sizeof(char *) * *nnodes;
  } else {
    *nnodes = 0;
  }
  size_t nodes_consumed = 0;
  while (in->curtok->type == cdbc_IDENT) {
    char **ident = NULL;
    if (!byte_count) {
      ident = &(*nodes)[nodes_consumed];
    } else {
      (*nnodes)++;
      *byte_count += sizeof(char *);
    }
    int r = ParseIdent(in, ident, byte_count, mem);
    if (r != 0) {
      return r;
    }
    ConsumeTok(in);
    nodes_consumed++;
  }
  return 0;
}
static int ParseValueDescription(struct Input *in,
                                 struct cdbc_value_description **valdesc,
                                 size_t *byte_count, char **mem) {
  EXPECT_PEEK(in, cdbc_INTEGER);
  if (!byte_count) {
    *valdesc = (struct cdbc_value_description *)*mem;
    *mem += sizeof(struct cdbc_value_description);
    (*valdesc)->value = (uint64_t)(in->curtok->data.i64);
    (*valdesc)->next = NULL;
  } else {
    *byte_count += sizeof(struct cdbc_value_description);
  }
  ConsumeTok(in);
  EXPECT_PEEK(in, cdbc_QUOTED_STR);
  char **desc = NULL;
  if (!byte_count) {
    desc = &(*valdesc)->desc;
  }
  int r = ParseQuotedString(in, desc, byte_count, mem);
  return r;
}
static int Parse_VAL_TABLE_(struct Input *in, struct cdbc_value_table *valtab,
                            size_t *byte_count, char **mem) {
  EXPECT(in, cdbc_VAL_TABLE_);
  EXPECT_PEEK(in, cdbc_IDENT);
  size_t len_name = in->curtok->end - in->curtok->beg;
  char** name = NULL;
  if (!byte_count) {
    name = &valtab->name;
  }
  int r = ParseIdent(in, name, byte_count, mem);
  if (r != 0)
    return r;
  size_t consumed_valdescs = 0;
  struct cdbc_value_description **next = NULL;
  if (!byte_count) {
    valtab->valdescs = NULL;
    next = &valtab->valdescs;
  }
  while (in->curtok->type == cdbc_INTEGER) {
    int r = ParseValueDescription(in, next, byte_count, mem);
    if (r != 0)
      return r;
    if (!byte_count) {
      next = &(*next)->next;
    }
  }
  EXPECT(in, cdbc_SEMICOLON);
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
static int ParseNetwork(struct Input *in, struct cdbc_network *net,
                        struct cdbc_result *res, size_t *byte_count,
                        char *mem) {
  int r;
  r = ParseVERSION(in, &net->version, byte_count, &mem);
  if (r != 0) {
    return r;
  }
  r = ParseNS_(in, &net->new_symbols, byte_count);
  if (r != 0 && r != cdbc_NS_) {
    return r;
  }
  r = ParseBS_(in, &net->bit_timing, byte_count);
  if (r != 0) {
    return r;
  }
  r = ParseBU_(in, &net->nnodes, &net->nodes, byte_count, &mem);
  if (r != 0) {
    return r;
  }
  if (!byte_count) {
    net->val_tables = (struct cdbc_value_table *)mem;
    mem += net->nval_tables * sizeof(struct cdbc_value_table);
  } else {
    net->nval_tables = 0;
  }
  size_t consumed_val_tables = 0;
  while (in->curtok->type == cdbc_VAL_TABLE_) {
    r = Parse_VAL_TABLE_(in, net->val_tables + consumed_val_tables, byte_count,
                         &mem);
    if (r != 0) {
      return r;
    }
    if (byte_count) {
      net->nval_tables++;
      *byte_count += sizeof(struct cdbc_value_table);
    }
    consumed_val_tables++;
  }
  return 0;
}
int cdbc_dbc_from_memory(char *str, struct cdbc_network *net,
                         struct cdbc_result *res) {
  net->membase = NULL;
  struct Input in = {0};
  InitInput(str, &in);
  size_t byte_count = 0;
  int r;
  // Ignore any errors which happened while counting the required bytes
  ParseNetwork(&in, net, res, &byte_count, NULL);
  net->membase = malloc(byte_count);
  memset(&in, 0, sizeof(in));
  InitInput(str, &in);
  r = ParseNetwork(&in, net, res, NULL, net->membase);
  return r;
}
