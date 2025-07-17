#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cdbc/cdbc.h>

static void free_value_encoding_description(
    struct cdbc_value_encoding_description *valdesc) {
  free(valdesc->desc);
}

static void free_value_table(struct cdbc_value_table *val_table) {
  free(val_table->name);
  for (size_t i = 0; i < val_table->num_valdescs; i++) {
    free_value_encoding_description(&val_table->valdescs[i]);
  }
  free(val_table->valdescs);
}

static void free_node(struct cdbc_node *node) { free(node->name); }

static void free_sig(struct cdbc_signal *sig) {
  free(sig->name);
  free(sig->unit);
  for (size_t i = 0; i < sig->num_receivers; i++) {
    free_node(&sig->receivers[i]);
  }
  free(sig->receivers);
}

static void free_msg(struct cdbc_message *msg) {
  free(msg->name);
  free_node(&msg->transmitter);
  for (size_t i = 0; i < msg->num_sigs; i++) {
    free_sig(&msg->sigs[i]);
  }
  free(msg->sigs);
}

static void free_msg_trans(struct cdbc_message_transmitter *msg_trans) {
  for (size_t i = 0; i < msg_trans->num_transmitters; i++) {
    free_node(&msg_trans->transmitters[i]);
  }
  free(msg_trans->transmitters);
}

static void free_env_var(struct cdbc_environment_variable *env_var) {

  free(env_var->name);
  free(env_var->unit);
  for (size_t i = 0; i < env_var->num_access_nodes; i++) {
    free_node(&env_var->access_nodes[i]);
  }
  free(env_var->access_nodes);
}

static void
free_env_vars_data(struct cdbc_environment_variable_data *env_vars_data) {
  free(env_vars_data->name);
}

static void free_sgtype(struct cdbc_sgtype *sgtype) {
  free(sgtype->name);
  free(sgtype->unit);
  free(sgtype->value_table_name);
}

static void free_comment(struct cdbc_comment *comment) {
  switch (comment->choice) {
  case cdbc_comment_type_network:
    free(comment->network.comment);
    break;
  case cdbc_comment_type_node:
    free(comment->node.node_name);
    free(comment->node.comment);
    break;
  case cdbc_comment_type_message:
    free(comment->message.comment);
    break;
  case cdbc_comment_type_signal:
    free(comment->signal.signal_name);
    free(comment->signal.comment);
    break;
  case cdbc_comment_type_env_var:
    free(comment->env_var.env_var_name);
    free(comment->env_var.comment);
    break;
  }
}

static void free_value_type_variant(struct cdbc_value_type_variant *vtv) {
  if (vtv) {
    if (vtv->choice == cdbc_attribute_definition_value_type_enum) {
      for (size_t i = 0; i < vtv->Enum.num_enums; i++) {
        free(vtv->Enum.enums[i].value);
      }
      free(vtv->Enum.enums);
    }
  }
}

static void
free_attribute_definition(struct cdbc_attribute_definition *attr_def) {
  free(attr_def->name);
  free_value_type_variant(&attr_def->value_type);
}

static void free_attribute_value_variant(
    struct cdbc_attribute_value_variant *attr_val_var) {
  if (attr_val_var->choice == cdbc_attribute_value_type_string) {
    free(attr_val_var->str);
  }
}

static void free_attr_default(struct cdbc_attribute_default *attr_def) {
  free(attr_def->name);
  free_attribute_value_variant(&attr_def->value);
}

static void free_attribute_variant(struct cdbc_attribute_variant *attr_var) {
  free(attr_var->name);
  switch (attr_var->choice) {
  case cdbc_attribute_type_network:
    free_attribute_value_variant(&attr_var->network.value);
    break;
  case cdbc_attribute_type_node:
    free(attr_var->node.name);
    free_attribute_value_variant(&attr_var->node.value);
    break;
  case cdbc_attribute_type_msg:
    free_attribute_value_variant(&attr_var->msg.value);
    break;
  case cdbc_attribute_type_sig:
    free(attr_var->sig.name);
    free_attribute_value_variant(&attr_var->sig.value);
    break;
  case cdbc_attribute_type_env_var:
    free(attr_var->env_var.name);
    free_attribute_value_variant(&attr_var->env_var.value);
    break;
  }
}

static void free_attr_ent(struct cdbc_attribute_ent *attr_ent) {
  free_attribute_variant(&attr_ent->attr);
}

static void free_value_description(struct cdbc_value_description *val_desc) {
  switch (val_desc->choice) {
  case cdbc_value_description_type_signal:
    free(val_desc->sig.name);
    for (size_t i = 0; i < val_desc->sig.num_descs; i++) {
      free_value_encoding_description(&val_desc->sig.descs[i]);
    }
    free(val_desc->sig.descs);
    break;
  case cdbc_value_description_type_env_var:
    free(val_desc->env_var.name);
    for (size_t i = 0; i < val_desc->env_var.num_descs; i++) {
      free_value_encoding_description(&val_desc->env_var.descs[i]);
    }
    free(val_desc->env_var.descs);
    break;
  }
}

static void free_signal_name(struct cdbc_signal_name *signal_name) {
  free(signal_name->name);
}

static void free_sig_group(struct cdbc_sig_group *sig_group) {
  free(sig_group->name);
  for (size_t i = 0; i < sig_group->num_signal_names; i++) {
    free_signal_name(&sig_group->signal_names[i]);
  }
  free(sig_group->signal_names);
}

static void free_sig_valtype(struct cdbc_sig_valtype *sig_valtype) {
  free(sig_valtype->sig_name);
}

static void free_signal_multiplexer_value(
    struct cdbc_signal_multiplexer_value *sig_mux_val) {
  free(sig_mux_val->sig_name);
  free(sig_mux_val->switch_name);
  free(sig_mux_val->ranges);
}

void cdbc_dbc_free(struct cdbc_network *net) {
  free(net->version.str);
  for (size_t i = 0; i < net->num_bu_nodes; i++) {
    free_node(&net->bu_nodes[i]);
  }
  for (size_t i = 0; i < net->num_val_tables; i++) {
    free_value_table(&net->val_tables[i]);
  }
  for (size_t i = 0; i < net->num_msgs; i++) {
    free_msg(&net->msgs[i]);
  }
  for (size_t i = 0; i < net->num_msg_trans; i++) {
    free_msg_trans(&net->msg_trans[i]);
  }
  for (size_t i = 0; i < net->num_env_vars; i++) {
    free_env_var(&net->env_vars[i]);
  }
  for (size_t i = 0; i < net->num_env_vars_data; i++) {
    free_env_vars_data(&net->env_vars_data[i]);
  }
  for (size_t i = 0; i < net->num_sgtypes; i++) {
    free_sgtype(&net->sgtypes[i]);
  }
  for (size_t i = 0; i < net->num_comments; i++) {
    free_comment(&net->comments[i]);
  }
  for (size_t i = 0; i < net->num_attr_definitions; i++) {
    free_attribute_definition(&net->attr_definitions[i]);
  }
  for (size_t i = 0; i < net->num_attr_defaults; i++) {
    free_attr_default(&net->attr_defaults[i]);
  }
  for (size_t i = 0; i < net->num_attr_ents; i++) {
    free_attr_ent(&net->attr_ents[i]);
  }
  for (size_t i = 0; i < net->num_val_descs; i++) {
    free_value_description(&net->val_descs[i]);
  }
  for (size_t i = 0; i < net->num_sig_groups; i++) {
    free_sig_group(&net->sig_groups[i]);
  }
  for (size_t i = 0; i < net->num_sig_valtypes; i++) {
    free_sig_valtype(&net->sig_valtypes[i]);
  }
  for (size_t i = 0; i < net->num_sig_mux_vals; i++) {
    free_signal_multiplexer_value(&net->sig_mux_vals[i]);
  }
  free(net->bu_nodes);
  free(net->val_tables);
  free(net->msgs);
  free(net->msg_trans);
  free(net->env_vars);
  free(net->env_vars_data);
  free(net->sgtypes);
  free(net->comments);
  free(net->attr_definitions);
  free(net->attr_defaults);
  free(net->attr_ents);
  free(net->val_descs);
  free(net->sig_groups);
  free(net->sig_valtypes);
  free(net->sig_mux_vals);
}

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
  if (IsMinus(*tok->end)) {
    tok->type = cdbc_MINUS;
    tok->end++;
  }
  return tok->beg != tok->end;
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

#define EXPECT(ctx, token_type, R)                                             \
  if (CurTokType(ctx) != token_type) {                                         \
    R = token_type;                                                            \
    break;                                                                     \
  }                                                                            \
  ConsumeTok(ctx);
#define EXPECT_PEEK(ctx, token_type, R)                                        \
  if (CurTokType(ctx) != token_type) {                                         \
    R = token_type;                                                            \
    break;                                                                     \
  }
#define EXPECT_PARSE(CTX, FUNC, DST, R)                                        \
  {                                                                            \
    R = FUNC(CTX, DST);                                                        \
    if (R != cdbc_OK) {                                                        \
      break;                                                                   \
    }                                                                          \
  }

#define EXPECT_IDENT(CTX, DST, R)                                              \
  DST = malloc(CurTokIdentLen(CTX));                                           \
  EXPECT_PARSE(CTX, _ParseIdent, DST, R);

#define EXPECT_QUOTED_STRING(CTX, DST, R)                                      \
  DST = malloc(CurTokQuotedStringLen(CTX) + 1);                                \
  EXPECT(CTX, cdbc_QUOTED_STR, R);                                             \
  memcpy(DST, CurTokBeg(CTX) + 1, CurTokQuotedStringLen(CTX));                 \
  DST[CurTokQuotedStringLen(CTX)] = '\0';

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
  int r = cdbc_OK;
  do {
    EXPECT_PEEK(ctx, cdbc_INTEGER, r);
    *i = CurTokData(ctx)->i64;
    ConsumeTok(ctx);
  } while (0);
  return r;
}

static int ParseUnsignedInteger8(struct parse_ctx *ctx, uint8_t *ui) {
  int r = cdbc_OK;
  do {
    EXPECT_PEEK(ctx, cdbc_INTEGER, r);
    *ui = (uint8_t)CurTokData(ctx)->ui64;
    ConsumeTok(ctx);
  } while (0);
  return r;
}

static int ParseUnsignedInteger32(struct parse_ctx *ctx, uint32_t *ui) {
  int r = cdbc_OK;
  do {
    EXPECT_PEEK(ctx, cdbc_INTEGER, r);
    *ui = (uint32_t)CurTokData(ctx)->ui64;
    ConsumeTok(ctx);
  } while (0);
  return r;
}

static int ParseUnsignedInteger64(struct parse_ctx *ctx, uint64_t *ui) {
  int r = cdbc_OK;
  do {
    EXPECT_PEEK(ctx, cdbc_INTEGER, r);
    *ui = CurTokData(ctx)->ui64;
    ConsumeTok(ctx);
  } while (0);
  return r;
}

static int ParseDecimal(struct parse_ctx *ctx, double *d) {
  int r = cdbc_OK;
  do {
    EXPECT_PEEK(ctx, cdbc_DECIMAL, r);
    *d = CurTokData(ctx)->d;
    ConsumeTok(ctx);
  } while (0);
  return r;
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
  do {
    EXPECT(ctx, cdbc_INTEGER, r);
  } while (0);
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
  do {
    EXPECT(ctx, cdbc_INTEGER, r);
  } while (0);
  return r;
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
  int r = cdbc_OK;
  do {
    EXPECT_PEEK(ctx, cdbc_IDENT, r);
    size_t len = CurTokEnd(ctx) - CurTokBeg(ctx);
    memcpy(ident, CurTokBeg(ctx), len);
    ident[len] = '\0';
    ConsumeTok(ctx);
  } while (0);
  return r;
}

static int ParseNode(struct parse_ctx *ctx, struct cdbc_node *node) {
  memset(node, 0, sizeof(struct cdbc_node));
  int r = cdbc_OK;
  do {
    EXPECT_IDENT(ctx, node->name, r);
  } while (0);
  if (r != cdbc_OK) {
    free(node->name);
  }
  return r;
}

static int ParseVERSION(struct parse_ctx *ctx, struct cdbc_version *version) {
  memset(version, 0, sizeof(struct cdbc_version));
  int r = cdbc_OK;
  do {
    version->str = NULL;
    EXPECT(ctx, cdbc_VERSION, r);
    EXPECT_QUOTED_STRING(ctx, version->str, r);
  } while (0);
  if (r != cdbc_OK) {
    free(version->str);
  }
  return r;
}

static int ParseNS_(struct parse_ctx *ctx, int32_t *ns) {
  memset(ns, 0, sizeof(int32_t));
  int r = cdbc_OK;
  int32_t n;
  do {
    EXPECT(ctx, cdbc_NS_, r);
    EXPECT(ctx, cdbc_COLON, r);
    while (*(CurTokBeg(ctx) - 1) != '\n' &&
           (n = IsNewSymbolTok(CurTokType(ctx)))) {
      *ns |= n;
      ConsumeTok(ctx);
    }
  } while (0);
  return r;
}

static int ParseBS_(struct parse_ctx *ctx, struct cdbc_bit_timing *bt) {
  memset(bt, 0, sizeof(struct cdbc_bit_timing));
  int r = cdbc_OK;
  bt->valid = 0;
  do {
    EXPECT(ctx, cdbc_BS_, r);
    EXPECT(ctx, cdbc_COLON, r);
    if (CurTokType(ctx) == cdbc_INTEGER) {
      bt->valid = 1;
      EXPECT_PARSE(ctx, ParseUnsignedInteger64, &bt->baudrate, r);
      EXPECT(ctx, cdbc_COLON, r);
      EXPECT_PARSE(ctx, ParseUnsignedInteger64, &bt->btr1, r);
      EXPECT(ctx, cdbc_COMMA, r);
      EXPECT_PARSE(ctx, ParseUnsignedInteger64, &bt->btr2, r);
    }
  } while (0);
  return r;
}

static int ParseBU_(struct parse_ctx *ctx, struct cdbc_bu_nodes *bu_nodes) {
  memset(bu_nodes, 0, sizeof(struct cdbc_bu_nodes));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_BU_, r);
    EXPECT(ctx, cdbc_COLON, r);
    VEC_INIT(bu_nodes->num_nodes, bu_nodes->nodes);
    while (CurTokType(ctx) == cdbc_IDENT) {
      VEC_RESERVE(bu_nodes->num_nodes, bu_nodes->nodes);
      EXPECT_PARSE(ctx, ParseNode, &bu_nodes->nodes[bu_nodes->num_nodes], r);
      bu_nodes->num_nodes++;
    }
    VEC_FIX_SIZE(bu_nodes->num_nodes, bu_nodes->nodes);
  } while (0);
  if (r != cdbc_OK) {
    for (size_t i = 0; i < bu_nodes->num_nodes; i++) {
      free_node(&bu_nodes->nodes[i]);
    }
    free(bu_nodes->nodes);
  }
  return r;
}

static int
ParseValueEncodingDescription(struct parse_ctx *ctx,
                              struct cdbc_value_encoding_description *vdesc) {
  memset(vdesc, 0, sizeof(struct cdbc_value_encoding_description));
  int r = cdbc_OK;
  do {
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &vdesc->value, r);
    EXPECT_QUOTED_STRING(ctx, vdesc->desc, r);
  } while (0);
  if (r != cdbc_OK) {
    free(vdesc->desc);
  }
  return r;
}

static int ParseVAL_TABLE_(struct parse_ctx *ctx,
                           struct cdbc_value_table *vtab) {
  memset(vtab, 0, sizeof(struct cdbc_value_table));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_VAL_TABLE_, r);
    EXPECT_IDENT(ctx, vtab->name, r);
    VEC_INIT(vtab->num_valdescs, vtab->valdescs);
    while (CurTokType(ctx) == cdbc_INTEGER) {
      VEC_RESERVE(vtab->num_valdescs, vtab->valdescs);
      EXPECT_PARSE(ctx, ParseValueEncodingDescription,
                   &vtab->valdescs[vtab->num_valdescs], r);
      vtab->num_valdescs++;
    }
    VEC_FIX_SIZE(vtab->num_valdescs, vtab->valdescs);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    for (size_t i = 0; i < vtab->num_valdescs; i++) {
      free_value_encoding_description(&vtab->valdescs[i]);
    }
    free(vtab->valdescs);
    free(vtab->name);
  }
  return r;
}

static int ParseSG_(struct parse_ctx *ctx, struct cdbc_signal *sig);

static int ParseBO_(struct parse_ctx *ctx, struct cdbc_message *msg) {
  memset(msg, 0, sizeof(struct cdbc_message));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_BO_, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &msg->id, r);
    EXPECT_IDENT(ctx, msg->name, r);
    EXPECT(ctx, cdbc_COLON, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger8, &msg->message_size, r);
    EXPECT_PARSE(ctx, ParseNode, &msg->transmitter, r);
    VEC_INIT(msg->num_sigs, msg->sigs);
    while (CurTokType(ctx) == cdbc_SG_) {
      VEC_RESERVE(msg->num_sigs, msg->sigs);
      EXPECT_PARSE(ctx, ParseSG_, &msg->sigs[msg->num_sigs], r);
      msg->num_sigs++;
    }
    VEC_FIX_SIZE(msg->num_sigs, msg->sigs);
  } while (0);
  if (r != cdbc_OK) {
    for (size_t i = 0; i < msg->num_sigs; i++) {
      free_sig(&msg->sigs[i]);
    }
    free(msg->sigs);
    free(msg->name);
  }
  return r;
}

static int ParseSG_(struct parse_ctx *ctx, struct cdbc_signal *sig) {
  memset(sig, 0, sizeof(struct cdbc_signal));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_SG_, r);
    EXPECT_IDENT(ctx, sig->name, r);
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
          r = -CurTokType(ctx);
          break;
        }
      } else {
        r = -CurTokType(ctx);
        break;
      }
      ConsumeTok(ctx);
    }
    EXPECT(ctx, cdbc_COLON, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sig->start_bit, r);
    EXPECT(ctx, cdbc_OR, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sig->bit_size, r);
    EXPECT(ctx, cdbc_AT, r);
    EXPECT_PARSE(ctx, ParseByteOrder, &sig->byte_order, r);
    EXPECT_PARSE(ctx, ParseValueType, &sig->value_type, r);
    EXPECT(ctx, cdbc_BO, r);
    EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sig->factor, r);
    EXPECT(ctx, cdbc_COMMA, r);
    EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sig->offset, r);
    EXPECT(ctx, cdbc_BC, r);
    EXPECT(ctx, cdbc_SBO, r);
    EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sig->minimum, r);
    EXPECT(ctx, cdbc_OR, r);
    EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sig->maximum, r);
    EXPECT(ctx, cdbc_SBC, r);
    EXPECT_QUOTED_STRING(ctx, sig->unit, r);

    VEC_INIT(sig->num_receivers, sig->receivers);
    while (CurTokType(ctx) == cdbc_IDENT) {
      VEC_RESERVE(sig->num_receivers, sig->receivers);
      EXPECT_PARSE(ctx, ParseNode, &sig->receivers[sig->num_receivers], r);
      sig->num_receivers++;
      if (CurTokType(ctx) != cdbc_COMMA) {
        break;
      }
      ConsumeTok(ctx);
    }
    VEC_FIX_SIZE(sig->num_receivers, sig->receivers)
  } while (0);
  if (r != cdbc_OK) {
    for (size_t i = 0; i < sig->num_receivers; i++) {
      free_node(&sig->receivers[i]);
    }
    free(sig->receivers);
    free(sig->unit);
    free(sig->name);
  }
  return r;
}

static int ParseBO_TX_BU_(struct parse_ctx *ctx,
                          struct cdbc_message_transmitter *msg_trans) {
  memset(msg_trans, 0, sizeof(struct cdbc_message_transmitter));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_BO_TX_BU_, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &msg_trans->message_id, r);
    EXPECT(ctx, cdbc_COLON, r);
    VEC_INIT(msg_trans->num_transmitters, msg_trans->transmitters);
    while (CurTokType(ctx) == cdbc_IDENT) {
      VEC_RESERVE(msg_trans->num_transmitters, msg_trans->transmitters);
      EXPECT_PARSE(ctx, ParseNode,
                   &msg_trans->transmitters[msg_trans->num_transmitters], r);
      msg_trans->num_transmitters++;
    }
    VEC_FIX_SIZE(msg_trans->num_transmitters, msg_trans->transmitters);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    for (size_t i = 0; i < msg_trans->num_transmitters; i++) {
      free_node(&msg_trans->transmitters[i]);
    }
    free(msg_trans->transmitters);
  }
  return r;
}
static int ParseEV_(struct parse_ctx *ctx,
                    struct cdbc_environment_variable *env_var) {
  memset(env_var, 0, sizeof(struct cdbc_environment_variable));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_EV_, r);
    EXPECT_IDENT(ctx, env_var->name, r);
    EXPECT(ctx, cdbc_COLON, r);
    EXPECT_PARSE(ctx, ParseEnvVarType, &env_var->type, r);
    EXPECT(ctx, cdbc_SBO, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64OrDecimal, &env_var->minimum, r);
    EXPECT(ctx, cdbc_OR, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64OrDecimal, &env_var->maximum, r);
    EXPECT(ctx, cdbc_SBC, r);
    EXPECT_QUOTED_STRING(ctx, env_var->unit, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64OrDecimal, &env_var->init_val, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &env_var->id, r);
    EXPECT_PARSE(ctx, ParseEnvVarAccessType, &env_var->access_type, r);
    VEC_INIT(env_var->num_access_nodes, env_var->access_nodes);
    VEC_RESERVE(env_var->num_access_nodes, env_var->access_nodes);
    EXPECT_PARSE(ctx, ParseNode, &env_var->access_nodes[0], r);
    env_var->num_access_nodes++;
    while (CurTokType(ctx) == cdbc_COMMA) {
      ConsumeTok(ctx);
      VEC_RESERVE(env_var->num_access_nodes, env_var->access_nodes);
      EXPECT_PARSE(ctx, ParseNode,
                   &env_var->access_nodes[env_var->num_access_nodes], r);
      env_var->num_access_nodes++;
    }
    VEC_FIX_SIZE(env_var->num_access_nodes, env_var->access_nodes);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    for (size_t i = 0; i < env_var->num_access_nodes; i++) {
      free_node(&env_var->access_nodes[i]);
    }
    free(env_var->access_nodes);
    free(env_var->unit);
    free(env_var->name);
  }
  return r;
}

static int
ParseENVVAR_DATA_(struct parse_ctx *ctx,
                  struct cdbc_environment_variable_data *env_var_data) {
  memset(env_var_data, 0, sizeof(struct cdbc_environment_variable_data));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_ENVVAR_DATA_, r);
    EXPECT_IDENT(ctx, env_var_data->name, r);
    EXPECT(ctx, cdbc_COLON, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &env_var_data->size, r);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    free(env_var_data->name);
  }
  return r;
}

static int ParseSGTYPE_(struct parse_ctx *ctx, struct cdbc_sgtype *sgtype) {
  memset(sgtype, 0, sizeof(struct cdbc_sgtype));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_SGTYPE_, r);
    EXPECT_IDENT(ctx, sgtype->name, r);
    EXPECT(ctx, cdbc_COLON, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sgtype->bit_size, r);
    EXPECT(ctx, cdbc_AT, r);
    EXPECT_PARSE(ctx, ParseByteOrder, &sgtype->byte_order, r);
    EXPECT_PARSE(ctx, ParseValueType, &sgtype->value_type, r);
    EXPECT(ctx, cdbc_BO, r);
    EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->factor, r);
    EXPECT(ctx, cdbc_COMMA, r);
    EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->offset, r);
    EXPECT(ctx, cdbc_BC, r);
    EXPECT(ctx, cdbc_SBO, r);
    EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->minimum, r);
    EXPECT(ctx, cdbc_OR, r);
    EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->maximum, r);
    EXPECT(ctx, cdbc_SBC, r);
    EXPECT_QUOTED_STRING(ctx, sgtype->unit, r);
    EXPECT_PARSE(ctx, ParseSignedInteger64OrDecimal, &sgtype->default_value, r);
    EXPECT(ctx, cdbc_COMMA, r);
    EXPECT_IDENT(ctx, sgtype->value_table_name, r);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    free(sgtype->value_table_name);
    free(sgtype->unit);
    free(sgtype->name);
  }
  return r;
}

static int ParseCM_(struct parse_ctx *ctx, struct cdbc_comment *comment) {
  memset(comment, 0, sizeof(struct cdbc_comment));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_CM_, r);
    switch (CurTokType(ctx)) {
    case cdbc_QUOTED_STR:
      do {
        ConsumeTok(ctx);
        comment->choice = cdbc_comment_type_network;
        EXPECT_QUOTED_STRING(ctx, comment->network.comment, r);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        free(comment->network.comment);
      }
      break;
    case cdbc_BU_:
      do {
        ConsumeTok(ctx);
        comment->choice = cdbc_comment_type_node;
        EXPECT_IDENT(ctx, comment->node.node_name, r);
        EXPECT_QUOTED_STRING(ctx, comment->node.comment, r);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        free(comment->node.comment);
        free(comment->node.node_name);
      }
      break;
    case cdbc_BO_:
      do {
        ConsumeTok(ctx);
        comment->choice = cdbc_comment_type_message;
        EXPECT_PARSE(ctx, ParseUnsignedInteger32, &comment->message.message_id,
                     r);
        EXPECT_QUOTED_STRING(ctx, comment->message.comment, r);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        free(comment->message.comment);
      }
      break;
    case cdbc_SG_:
      do {
        ConsumeTok(ctx);
        comment->choice = cdbc_comment_type_signal;
        EXPECT_PARSE(ctx, ParseUnsignedInteger32, &comment->signal.message_id,
                     r);
        EXPECT_IDENT(ctx, comment->signal.signal_name, r);
        EXPECT_QUOTED_STRING(ctx, comment->signal.comment, r);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        free(comment->signal.comment);
        free(comment->signal.signal_name);
      }
      break;
    case cdbc_EV_:
      do {
        ConsumeTok(ctx);
        comment->choice = cdbc_comment_type_env_var;
        EXPECT_IDENT(ctx, comment->env_var.env_var_name, r);
        EXPECT_QUOTED_STRING(ctx, comment->env_var.comment, r);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        free(comment->env_var.comment);
        free(comment->env_var.env_var_name);
      }
      break;
    default:
      return -CurTokType(ctx);
    }
  } while (0);
  return r;
}

static int ParseObjectType(struct parse_ctx *ctx,
                           enum cdbc_object_type *object_type) {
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
  int r = cdbc_OK;
  do {
    EXPECT_QUOTED_STRING(ctx, e->value, r);
  } while (0);
  return cdbc_OK;

err_value:
  free(e->value);
  return r;
}

static int ParseValueTypeVariant(struct parse_ctx *ctx,
                                 struct cdbc_value_type_variant *value_type) {
  memset(value_type, 0, sizeof(struct cdbc_value_type_variant));
  int r = cdbc_OK;
  char lit[7] = {0};
  do {
    EXPECT_PARSE(ctx, _ParseIdent, lit, r);
    if (strcmp(lit, "INT") == 0) {
      value_type->choice = cdbc_attribute_definition_value_type_int;
      EXPECT_PARSE(ctx, ParseSignedInteger64, &value_type->Int.minimum, r);
      EXPECT_PARSE(ctx, ParseSignedInteger64, &value_type->Int.maximum, r);
    } else if (strcmp(lit, "HEX") == 0) {
      value_type->choice = cdbc_attribute_definition_value_type_hex;
      EXPECT_PARSE(ctx, ParseSignedInteger64, &value_type->Int.minimum, r);
      EXPECT_PARSE(ctx, ParseSignedInteger64, &value_type->Int.maximum, r);
    } else if (strcmp(lit, "FLOAT") == 0) {
      value_type->choice = cdbc_attribute_definition_value_type_float;
      EXPECT_PARSE(ctx, ParseDecimal, &value_type->Float.minimum, r);
      EXPECT_PARSE(ctx, ParseDecimal, &value_type->Float.maximum, r);
    } else if (strcmp(lit, "STRING") == 0) {
      value_type->choice = cdbc_attribute_definition_value_type_string;
    } else if (strcmp(lit, "ENUM") == 0) {
      value_type->choice = cdbc_attribute_definition_value_type_enum;
      VEC_INIT(value_type->Enum.num_enums, value_type->Enum.enums);
      while (CurTokType(ctx) == cdbc_QUOTED_STR) {
        VEC_RESERVE(value_type->Enum.num_enums, value_type->Enum.enums);
        EXPECT_PARSE(ctx, ParseValueTypeVariantEnum,
                     &value_type->Enum.enums[value_type->Enum.num_enums], r);
        value_type->Enum.num_enums++;
      }
      VEC_FIX_SIZE(value_type->Enum.num_enums, value_type->Enum.enums);
    } else {
      r = -CurTokType(ctx);
      break;
    }
  } while (0);
  if (r != cdbc_OK) {
    free_value_type_variant(value_type);
  }
  return r;
}

static int ParseBA_DEF_(struct parse_ctx *ctx,
                        struct cdbc_attribute_definition *attr_def) {
  memset(attr_def, 0, sizeof(struct cdbc_attribute_definition));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_BA_DEF_, r);
    EXPECT_PARSE(ctx, ParseObjectType, &attr_def->object_type, r);
    EXPECT_QUOTED_STRING(ctx, attr_def->name, r);
    EXPECT_PARSE(ctx, ParseValueTypeVariant, &attr_def->value_type, r);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    free_value_type_variant(&attr_def->value_type);
    free(attr_def->name);
  }
  return r;
}

static int
ParseAttributeValue(struct parse_ctx *ctx,
                    struct cdbc_attribute_value_variant *attr_value) {
  memset(attr_value, 0, sizeof(struct cdbc_attribute_value_variant));
  int r = cdbc_OK;
  if (ParseSignedInteger64(ctx, &attr_value->i64) == cdbc_OK) {
    attr_value->choice = cdbc_attribute_value_type_int;
    return cdbc_OK;
  } else if (ParseDecimal(ctx, &attr_value->d) == cdbc_OK) {
    attr_value->choice = cdbc_attribute_value_type_float;
    return cdbc_OK;
  } else if (CurTokType(ctx) == cdbc_QUOTED_STR) {
    int r = cdbc_OK;
    do {
      EXPECT_QUOTED_STRING(ctx, attr_value->str, r);
      attr_value->choice = cdbc_attribute_value_type_string;
      return cdbc_OK;
    } while (0);
    free(attr_value->str);
    return r;
  }
  return -CurTokType(ctx);
}

static int ParseBA_DEF_DEF_REL_(struct parse_ctx *ctx,
                                struct cdbc_attribute_default *attr_def) {
  memset(attr_def, 0, sizeof(struct cdbc_attribute_default));
  int r = cdbc_OK;
  do {
    if (CurTokType(ctx) != cdbc_BA_DEF_DEF_REL_ &&
        CurTokType(ctx) != cdbc_BA_DEF_DEF_) {
      r = -CurTokType(ctx);
      return r;
    }
    ConsumeTok(ctx);
    EXPECT_QUOTED_STRING(ctx, attr_def->name, r);
    EXPECT_PARSE(ctx, ParseAttributeValue, &attr_def->value, r);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    free_attribute_value_variant(&attr_def->value);
    free(attr_def->name);
  }
  return r;
}

static int ParseBA_(struct parse_ctx *ctx,
                    struct cdbc_attribute_ent *attr_ent) {
  memset(attr_ent, 0, sizeof(struct cdbc_attribute_ent));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_BA_, r);
    EXPECT_QUOTED_STRING(ctx, attr_ent->attr.name, r);
    switch (CurTokType(ctx)) {
    case cdbc_INTEGER:
    case cdbc_DECIMAL:
    case cdbc_QUOTED_STR:
      do {
        attr_ent->attr.choice = cdbc_attribute_type_network;
        EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.network.value,
                     r);
      } while (0);
      if (r != cdbc_OK) {
        free_attribute_value_variant(&attr_ent->attr.network.value);
      }
      break;
    case cdbc_BU_:
      do {
        attr_ent->attr.choice = cdbc_attribute_type_node;
        ConsumeTok(ctx);
        EXPECT_IDENT(ctx, attr_ent->attr.node.name, r);
        EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.node.value, r);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        free_attribute_value_variant(&attr_ent->attr.node.value);
        free(attr_ent->attr.node.name);
      }
      break;
    case cdbc_BO_:
      do {
        attr_ent->attr.choice = cdbc_attribute_type_msg;
        ConsumeTok(ctx);
        EXPECT_PARSE(ctx, ParseUnsignedInteger32, &attr_ent->attr.msg.id, r);
        EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.msg.value, r);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        free_attribute_value_variant(&attr_ent->attr.msg.value);
      }
      break;
    case cdbc_SG_:
      do {
        attr_ent->attr.choice = cdbc_attribute_type_sig;
        ConsumeTok(ctx);
        EXPECT_PARSE(ctx, ParseUnsignedInteger32, &attr_ent->attr.sig.id, r);
        EXPECT_IDENT(ctx, attr_ent->attr.sig.name, r);
        EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.sig.value, r);

        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        free_attribute_value_variant(&attr_ent->attr.sig.value);
        free(attr_ent->attr.sig.name);
      }
      break;
    case cdbc_EV_:
      do {
        attr_ent->attr.choice = cdbc_attribute_type_env_var;
        ConsumeTok(ctx);
        EXPECT_IDENT(ctx, attr_ent->attr.env_var.name, r);
        EXPECT_PARSE(ctx, ParseAttributeValue, &attr_ent->attr.env_var.value,
                     r);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        free_attribute_value_variant(&attr_ent->attr.env_var.value);
        free(attr_ent->attr.env_var.name);
      }
      break;
    default:
      r = -CurTokType(ctx);
      break;
    }
  } while (0);
  if (r != cdbc_OK) {
    free(attr_ent->attr.name);
  }
  return r;
}

static int ParseVAL_(struct parse_ctx *ctx,
                     struct cdbc_value_description *val_desc) {
  memset(val_desc, 0, sizeof(struct cdbc_value_description));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_VAL_, r);
    if (ParseUnsignedInteger32(ctx, &val_desc->sig.id) == cdbc_OK) {
      do {
        val_desc->choice = cdbc_value_description_type_signal;
        EXPECT_IDENT(ctx, val_desc->sig.name, r);
        VEC_INIT(val_desc->sig.num_descs, val_desc->sig.descs);
        while (CurTokType(ctx) == cdbc_INTEGER) {
          VEC_RESERVE(val_desc->sig.num_descs, val_desc->sig.descs);
          EXPECT_PARSE(ctx, ParseValueEncodingDescription,
                       &val_desc->sig.descs[val_desc->sig.num_descs], r);
          val_desc->sig.num_descs++;
        }
        VEC_FIX_SIZE(val_desc->sig.num_descs, val_desc->sig.descs);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        for (size_t i = 0; i < val_desc->sig.num_descs; i++) {
          free_value_encoding_description(&val_desc->sig.descs[i]);
        }
        free(val_desc->sig.descs);
        free(val_desc->sig.name);
      }
    } else {
      do {
        val_desc->choice = cdbc_value_description_type_env_var;
        EXPECT_IDENT(ctx, val_desc->env_var.name, r);
        VEC_INIT(val_desc->env_var.num_descs, val_desc->env_var.descs);
        while (CurTokType(ctx) == cdbc_INTEGER) {
          VEC_RESERVE(val_desc->env_var.num_descs, val_desc->env_var.descs);
          EXPECT_PARSE(ctx, ParseValueEncodingDescription,
                       &val_desc->env_var.descs[val_desc->env_var.num_descs],
                       r);
          val_desc->env_var.num_descs++;
        }
        VEC_FIX_SIZE(val_desc->env_var.num_descs, val_desc->env_var.descs);
        EXPECT(ctx, cdbc_SEMICOLON, r);
      } while (0);
      if (r != cdbc_OK) {
        for (size_t i = 0; i < val_desc->env_var.num_descs; i++) {
          free_value_encoding_description(&val_desc->env_var.descs[i]);
        }
        free(val_desc->env_var.descs);
        free(val_desc->env_var.name);
      }
    }
  } while (0);
  return r;
}

static int ParseSignalName(struct parse_ctx *ctx,
                           struct cdbc_signal_name *sig_name) {
  memset(sig_name, 0, sizeof(struct cdbc_signal_name));
  int r = cdbc_OK;
  do {
    EXPECT_IDENT(ctx, sig_name->name, r);
  } while (0);
  return r;
}

static int ParseSIG_GROUP_(struct parse_ctx *ctx,
                           struct cdbc_sig_group *sig_group) {
  memset(sig_group, 0, sizeof(struct cdbc_sig_group));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_SIG_GROUP_, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &sig_group->msg_id, r);
    EXPECT_IDENT(ctx, sig_group->name, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sig_group->reps, r);
    EXPECT(ctx, cdbc_COLON, r);
    VEC_INIT(sig_group->num_signal_names, sig_group->signal_names);
    while (CurTokType(ctx) == cdbc_IDENT) {
      VEC_RESERVE(sig_group->num_signal_names, sig_group->signal_names);
      EXPECT_PARSE(ctx, ParseSignalName,
                   &sig_group->signal_names[sig_group->num_signal_names], r);
      sig_group->num_signal_names++;
    }
    VEC_FIX_SIZE(sig_group->num_signal_names, sig_group->signal_names);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    for (size_t i = 0; i < sig_group->num_signal_names; i++) {
      free(sig_group->signal_names[i].name);
    }
    free(sig_group->signal_names);
    free(sig_group->name);
  }
  return r;
}

static int ParseSIG_VALTYPE_(struct parse_ctx *ctx,
                             struct cdbc_sig_valtype *sig_valtype) {
  memset(sig_valtype, 0, sizeof(struct cdbc_sig_valtype));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_SIG_VALTYPE_, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &sig_valtype->msg_id, r);
    EXPECT_IDENT(ctx, sig_valtype->sig_name, r);
    EXPECT(ctx, cdbc_COLON, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger64, &sig_valtype->value, r);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    free(sig_valtype->sig_name);
  }
  return r;
}

static int ParseRange(struct parse_ctx *ctx, struct cdbc_range *range) {
  memset(range, 0, sizeof(struct cdbc_range));
  int r = cdbc_OK;
  do {
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &range->from, r);
    if (CurTokType(ctx) == cdbc_INTEGER && *CurTokBeg(ctx) == '-') {
      int64_t tmp;
      EXPECT_PARSE(ctx, ParseSignedInteger64, &tmp, r);
      range->to = labs(tmp);
    } else {
      EXPECT(ctx, cdbc_MINUS, r);
      EXPECT_PARSE(ctx, ParseUnsignedInteger32, &range->to, r);
    }
  } while (0);
  return r;
}

static int ParseSG_MUL_VAL_(struct parse_ctx *ctx,
                            struct cdbc_signal_multiplexer_value *sig_mux) {
  memset(sig_mux, 0, sizeof(struct cdbc_signal_multiplexer_value));
  int r = cdbc_OK;
  do {
    EXPECT(ctx, cdbc_SG_MUL_VAL_, r);
    EXPECT_PARSE(ctx, ParseUnsignedInteger32, &sig_mux->msg_id, r);
    EXPECT_IDENT(ctx, sig_mux->sig_name, r);
    EXPECT_IDENT(ctx, sig_mux->switch_name, r);
    VEC_INIT(sig_mux->num_ranges, sig_mux->ranges);
    if (CurTokType(ctx) == cdbc_INTEGER) {
      VEC_RESERVE(sig_mux->num_ranges, sig_mux->ranges);
      EXPECT_PARSE(ctx, ParseRange, &sig_mux->ranges[0], r);
      sig_mux->num_ranges++;
      while (CurTokType(ctx) == cdbc_COMMA) {
        ConsumeTok(ctx);
        VEC_RESERVE(sig_mux->num_ranges, sig_mux->ranges);
        EXPECT_PARSE(ctx, ParseRange, &sig_mux->ranges[sig_mux->num_ranges], r);
        sig_mux->num_ranges++;
      }
    }
    VEC_FIX_SIZE(sig_mux->num_ranges, sig_mux->ranges);
    EXPECT(ctx, cdbc_SEMICOLON, r);
  } while (0);
  if (r != cdbc_OK) {
    free(sig_mux->ranges);
    free(sig_mux->switch_name);
    free(sig_mux->sig_name);
  }
  return r;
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

#define NONE_OR_MANY(CTX, TOKEN, SIZE, PTR, PARSE_FUNC, R)                     \
  {                                                                            \
    VEC_INIT(SIZE, PTR);                                                       \
    for (size_t i = 0; CurTokType(CTX) == TOKEN; i++) {                        \
      VEC_RESERVE(SIZE, PTR);                                                  \
      EXPECT_PARSE(CTX, PARSE_FUNC, &PTR[i], R);                               \
      SIZE++;                                                                  \
    }                                                                          \
    VEC_FIX_SIZE(SIZE, PTR);                                                   \
  }

static int ParseNetwork(struct parse_ctx *ctx, struct cdbc_network *net) {
  int r = cdbc_OK;
  memset(net, 0, sizeof(struct cdbc_network));
  do {
    EXPECT_PARSE(ctx, ParseVERSION, &net->version, r);
    EXPECT_PARSE(ctx, ParseNS_, &net->new_symbols, r);
    EXPECT_PARSE(ctx, ParseBS_, &net->bit_timing, r);
    if (CurTokType(ctx) == cdbc_BU_) {
      ConsumeTok(ctx);
      EXPECT(ctx, cdbc_COLON, r);
      VEC_INIT(net->num_bu_nodes, net->bu_nodes);
      while (CurTokType(ctx) == cdbc_IDENT) {
        VEC_RESERVE(net->num_bu_nodes, net->bu_nodes);
        EXPECT_PARSE(ctx, ParseNode, &net->bu_nodes[net->num_bu_nodes], r);
        net->num_bu_nodes++;
      }
      VEC_FIX_SIZE(net->num_bu_nodes, net->bu_nodes);
    }

    NONE_OR_MANY(ctx, cdbc_VAL_TABLE_, net->num_val_tables, net->val_tables,
                 ParseVAL_TABLE_, r);
    NONE_OR_MANY(ctx, cdbc_BO_, net->num_msgs, net->msgs, ParseBO_, r);
    NONE_OR_MANY(ctx, cdbc_BO_TX_BU_, net->num_msg_trans, net->msg_trans,
                 ParseBO_TX_BU_, r);
    NONE_OR_MANY(ctx, cdbc_EV_, net->num_env_vars, net->env_vars, ParseEV_, r);
    NONE_OR_MANY(ctx, cdbc_ENVVAR_DATA_, net->num_env_vars_data,
                 net->env_vars_data, ParseENVVAR_DATA_, r);
    NONE_OR_MANY(ctx, cdbc_SGTYPE_, net->num_sgtypes, net->sgtypes,
                 ParseSGTYPE_, r);
    NONE_OR_MANY(ctx, cdbc_CM_, net->num_comments, net->comments, ParseCM_, r);
    NONE_OR_MANY(ctx, cdbc_BA_DEF_, net->num_attr_definitions,
                 net->attr_definitions, ParseBA_DEF_, r);

    // // Can't use NONE_OR_MANY here, since we want treat
    // cdbc_BA_DEF_DEF_REL_ and
    // // cdbc_BA_DEF_DEF_ the same way
    {
      VEC_INIT(net->num_attr_defaults, net->attr_defaults);
      while (CurTokType(ctx) == cdbc_BA_DEF_DEF_REL_ ||
             CurTokType(ctx) == cdbc_BA_DEF_DEF_) {
        VEC_RESERVE(net->num_attr_defaults, net->attr_defaults);
        EXPECT_PARSE(ctx, ParseBA_DEF_DEF_REL_,
                     &net->attr_defaults[net->num_attr_defaults], r);
        net->num_attr_defaults++;
      }
      VEC_FIX_SIZE(net->num_attr_defaults, net->attr_defaults);
    }

    NONE_OR_MANY(ctx, cdbc_BA_, net->num_attr_ents, net->attr_ents, ParseBA_,
                 r);
    NONE_OR_MANY(ctx, cdbc_VAL_, net->num_val_descs, net->val_descs, ParseVAL_,
                 r);
    NONE_OR_MANY(ctx, cdbc_SIG_GROUP_, net->num_sig_groups, net->sig_groups,
                 ParseSIG_GROUP_, r);
    NONE_OR_MANY(ctx, cdbc_SIG_VALTYPE_, net->num_sig_valtypes,
                 net->sig_valtypes, ParseSIG_VALTYPE_, r);
    NONE_OR_MANY(ctx, cdbc_SG_MUL_VAL_, net->num_sig_mux_vals,
                 net->sig_mux_vals, ParseSG_MUL_VAL_, r);

    if (CurTokType(ctx) != cdbc_EOI) {
      r = -CurTokType(ctx);
    }
  } while (0);
  if (r != cdbc_OK) {
    for (size_t i = 0; i < net->num_val_tables; i++) {
      free_value_table(&net->val_tables[i]);
    }
    free(net->val_tables);
    for (size_t i = 0; i < net->num_val_tables; i++) {
      free_value_table(&net->val_tables[i]);
    }
    free(net->val_tables);
    for (size_t i = 0; i < net->num_val_tables; i++) {
      free_value_table(&net->val_tables[i]);
    }
    free(net->val_tables);
    for (size_t i = 0; i < net->num_val_tables; i++) {
      free_value_table(&net->val_tables[i]);
    }
    free(net->val_tables);
    for (size_t i = 0; i < net->num_val_tables; i++) {
      free_value_table(&net->val_tables[i]);
    }
    free(net->val_tables);
    for (size_t i = 0; i < net->num_val_tables; i++) {
      free_value_table(&net->val_tables[i]);
    }
    free(net->val_tables);
    for (size_t i = 0; i < net->num_val_tables; i++) {
      free_value_table(&net->val_tables[i]);
    }
    free(net->val_tables);
    for (size_t i = 0; i < net->num_val_tables; i++) {
      free_value_table(&net->val_tables[i]);
    }
    free(net->val_tables);
    for (size_t i = 0; i < net->num_bu_nodes; i++) {
      free_node(&net->bu_nodes[i]);
    }
    free(net->bu_nodes);
    free(net->version.str);
  }
  return r;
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
