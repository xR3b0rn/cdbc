#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

typedef void *(*cdbc_alloc_t)(size_t nbytes, void *ud);

enum cdbc_token_type {
  cdbc_OK = 0,
  cdbc_EOI,
  cdbc_TAB,
  cdbc_INTEGER,
  cdbc_DECIMAL,
  cdbc_IDENT,
  cdbc_COLON,
  cdbc_COMMA,
  cdbc_OR,
  cdbc_AT,
  cdbc_BO,
  cdbc_BC,
  cdbc_SBO,
  cdbc_SBC,
  cdbc_CBO,
  cdbc_CBC,
  cdbc_PLUS,
  cdbc_MINUS,
  cdbc_SEMICOLON,
  cdbc_QUOTED_STR,

  cdbc_SIGTYPE_VALTYPE_,
  cdbc_BA_DEF_DEF_REL_,
  cdbc_BA_DEF_SGTYPE_,
  cdbc_SIG_TYPE_REF_,
  cdbc_ENVVAR_DATA_,
  cdbc_SIG_VALTYPE_,
  cdbc_SG_MUL_VAL_,
  cdbc_BA_DEF_DEF_,
  cdbc_BA_DEF_REL_,
  cdbc_SGTYPE_VAL_,
  cdbc_VAL_TABLE_,
  cdbc_BA_SGTYPE_,
  cdbc_SIG_GROUP_,
  cdbc_BU_SG_REL_,
  cdbc_BU_EV_REL_,
  cdbc_BU_BO_REL_,
  cdbc_BO_TX_BU_,
  cdbc_NS_DESC_,
  cdbc_CAT_DEF_,
  cdbc_EV_DATA_,
  cdbc_BA_REL_,
  cdbc_SGTYPE_,
  cdbc_BA_DEF_,
  cdbc_FILTER,
  cdbc_DEF_,
  cdbc_VAL_,
  cdbc_CAT_,
  cdbc_BA_,
  cdbc_BO_,
  cdbc_CM_,
  cdbc_SG_,
  cdbc_BS_,
  cdbc_VERSION,
  cdbc_NS_,
  cdbc_BU_,
  cdbc_EV_,

  cdbc_DUMMY_NODE, // Pseudo token for error handling only

  cdbc_TOO_MANY_SIGNALS,
  cdbc_TOO_MANY_MSG_TRANSMITTERS,
  cdbc_TOO_MANY_SIG_RECEIVERS,
  cdbc_TOO_MANY_ENV_VAR_ACCESS_NODES,
  cdbc_TOO_MANY_ATTRIBUTE_DEFINITION_ENUMS,
};

enum {
  cdbc_new_symbol_CM_ = 1,
  cdbc_new_symbol_BA_DEF_ = 1 << 1,
  cdbc_new_symbol_BA_ = 1 << 2,
  cdbc_new_symbol_VAL_ = 1 << 3,
  cdbc_new_symbol_CAT_DEF_ = 1 << 4,
  cdbc_new_symbol_CAT_ = 1 << 5,
  cdbc_new_symbol_FILTER = 1 << 6,
  cdbc_new_symbol_BA_DEF_DEF_ = 1 << 7,
  cdbc_new_symbol_EV_DATA_ = 1 << 8,
  cdbc_new_symbol_ENVVAR_DATA_ = 1 << 9,
  cdbc_new_symbol_SGTYPE_ = 1 << 10,
  cdbc_new_symbol_SGTYPE_VAL_ = 1 << 11,
  cdbc_new_symbol_BA_DEF_SGTYPE_ = 1 << 12,
  cdbc_new_symbol_BA_SGTYPE_ = 1 << 13,
  cdbc_new_symbol_SIG_TYPE_REF_ = 1 << 14,
  cdbc_new_symbol_VAL_TABLE_ = 1 << 15,
  cdbc_new_symbol_SIG_GROUP_ = 1 << 16,
  cdbc_new_symbol_SIG_VALTYPE_ = 1 << 17,
  cdbc_new_symbol_SIGTYPE_VALTYPE_ = 1 << 18,
  cdbc_new_symbol_BO_TX_BU_ = 1 << 19,
  cdbc_new_symbol_BA_DEF_REL_ = 1 << 20,
  cdbc_new_symbol_BA_REL_ = 1 << 21,
  cdbc_new_symbol_BA_DEF_DEF_REL_ = 1 << 22,
  cdbc_new_symbol_BU_SG_REL_ = 1 << 23,
  cdbc_new_symbol_BU_EV_REL_ = 1 << 24,
  cdbc_new_symbol_BU_BO_REL_ = 1 << 25,
  cdbc_new_symbol_SG_MUL_VAL_ = 1 << 26,
  cdbc_new_symbol_NS_DESC_ = 1 << 27,
};

struct cdbc_bit_timing {
  int valid;
  size_t baudrate;
  size_t btr1;
  size_t btr2;
};

struct cdbc_value_encoding_description {
  uint64_t value;
  char *desc;
  struct cdbc_value_encoding_description *next;
};

struct cdbc_value_table {
  char *name;
  struct cdbc_value_encoding_description *valdescs;
  struct cdbc_value_table *next;
};

enum cdbc_byte_order {
  cdbc_BigEndian,
  cdbc_LittleEndian,
};

enum cdbc_value_type {
  cdbc_Unsigned,
  cdbc_Signed,
};

struct cdbc_node {
  char *name;
};

struct cdbc_nodes {
  struct cdbc_node node;
  struct cdbc_nodes *next;
};

struct cdbc_signal {
  char *name;
  char mux_indicator;
  uint64_t mux_switch_value;
  uint64_t start_bit;
  uint64_t bit_size;
  enum cdbc_byte_order byte_order;
  enum cdbc_value_type value_type;
  double factor;
  double offset;
  double minimum;
  double maximum;
  char *unit;
  struct cdbc_nodes *receivers;
  struct cdbc_signal *next;
};

struct cdbc_message {
  uint32_t id;
  char *name;
  uint8_t message_size;
  struct cdbc_node transmitter;
  struct cdbc_signal *sigs;
  struct cdbc_message *next;
};

struct cdbc_message_transmitter {
  uint32_t message_id;
  struct cdbc_nodes *transmitters;
  struct cdbc_message_transmitter *next;
};

enum cdbc_env_var_type {
  cdbc_env_var_type_integer,
  cdbc_env_var_type_float,
  cdbc_env_var_type_string,
};

enum cdbc_env_var_access_type {
  cdbc_env_var_access_type_DUMMY_NODE_VECTOR0,
  cdbc_env_var_access_type_DUMMY_NODE_VECTOR1,
  cdbc_env_var_access_type_DUMMY_NODE_VECTOR2,
  cdbc_env_var_access_type_DUMMY_NODE_VECTOR3,
  cdbc_env_var_access_type_DUMMY_NODE_VECTOR8000,
  cdbc_env_var_access_type_DUMMY_NODE_VECTOR8001,
  cdbc_env_var_access_type_DUMMY_NODE_VECTOR8002,
  cdbc_env_var_access_type_DUMMY_NODE_VECTOR8003,
};

struct cdbc_environment_variable {
  char *name;
  enum cdbc_env_var_type type;
  double minimum;
  double maximum;
  char *unit;
  double init_val;
  uint32_t id;
  enum cdbc_env_var_access_type access_type;
  struct cdbc_nodes access_nodes;
  struct cdbc_environment_variable *next;
};

struct cdbc_environment_variable_data {
  char *name;
  uint64_t size;
  struct cdbc_environment_variable_data *next;
};

struct cdbc_sgtype {
  char *name;
  uint64_t bit_size;
  enum cdbc_byte_order byte_order;
  enum cdbc_value_type value_type;
  double factor;
  double offset;
  double minimum;
  double maximum;
  char *unit;
  double default_value;
  char *value_table_name;
  struct cdbc_sgtype *next;
};

enum cdbc_comment_type {
  cdbc_comment_type_network,
  cdbc_comment_type_node,
  cdbc_comment_type_message,
  cdbc_comment_type_signal,
  cdbc_comment_type_env_var,
};

struct cdbc_comment {
  enum cdbc_comment_type choice;
  union {
    struct {
      char *comment;
    } network;
    struct {
      char *node_name;
      char *comment;
    } node;
    struct {
      uint32_t message_id;
      char *comment;
    } message;
    struct {
      uint32_t message_id;
      char *signal_name;
      char *comment;
    } signal;
    struct {
      char *env_var_name;
      char *comment;
    } env_var;
  };
  struct cdbc_comment *next;
};

enum cdbc_object_type {
  cdbc_object_type_none,
  cdbc_object_type_BU_,
  cdbc_object_type_BO_,
  cdbc_object_type_SG_,
  cdbc_object_type_EV_,
};

enum cdbc_attribute_definition_value_type {
  cdbc_attribute_definition_value_type_int,
  cdbc_attribute_definition_value_type_hex,
  cdbc_attribute_definition_value_type_float,
  cdbc_attribute_definition_value_type_string,
  cdbc_attribute_definition_value_type_enum,
};

struct value_type_enum {
  char *value;
  struct value_type_enum *next;
};

struct cdbc_value_type_variant {
  enum cdbc_attribute_definition_value_type choice;
  union {
    struct {
      int64_t minimum;
      int64_t maximum;
    } Int;
    struct {
      int64_t minimum;
      int64_t maximum;
    } Hex;
    struct {
      double minimum;
      double maximum;
    } Float;
    struct value_type_enum *Enum;
  };
};

struct cdbc_attribute_definition {
  enum cdbc_object_type object_type;
  char *name;
  struct cdbc_value_type_variant value_type;
  struct cdbc_attribute_definition *next;
};

enum cdbc_attribute_value_type {
  cdbc_attribute_value_type_int,
  cdbc_attribute_value_type_float,
  cdbc_attribute_value_type_string,
};

struct cdbc_attribute_value_variant {
  enum cdbc_attribute_value_type choice;
  union {
    int64_t i64;
    double d;
    char *str;
  };
};

struct cdbc_attribute_default {
  char *name;
  struct cdbc_attribute_value_variant value;
  struct cdbc_attribute_default *next;
};

enum cdbc_attribute_type {
  cdbc_attribute_type_network,
  cdbc_attribute_type_node,
  cdbc_attribute_type_msg,
  cdbc_attribute_type_sig,
  cdbc_attribute_type_env_var,
};

struct cdbc_attribute_variant {
  char *name;
  enum cdbc_attribute_type choice;
  union {
    struct {
      struct cdbc_attribute_value_variant value;
    } network;
    struct {
      char *name;
      struct cdbc_attribute_value_variant value;
    } node;
    struct {
      uint32_t id;
      struct cdbc_attribute_value_variant value;
    } msg;
    struct {
      uint32_t id;
      char *name;
      struct cdbc_attribute_value_variant value;
    } sig;
    struct {
      char *name;
      struct cdbc_attribute_value_variant value;
    } env_var;
  };
};

struct cdbc_attribute_ent {
  struct cdbc_attribute_variant attr;
  struct cdbc_attribute_ent *next;
};

struct cdbc_value_description {
  union {
    struct {
      uint32_t id;
      char *name;
      struct cdbc_value_encoding_description *desc;
    } sig;
    struct {
      char *name;
      struct cdbc_value_encoding_description *desc;
    } env_var;
  };
  struct cdbc_value_description *next;
};

struct cdbc_signal_name {
  char *name;
  struct cdbc_signal_name *next;
};

struct cdbc_sig_group {
  uint32_t msg_id;
  char *name;
  uint64_t reps;
  struct cdbc_signal_name *signal_names;
  struct cdbc_sig_group *next;
};

struct cdbc_sig_valtype {
  uint32_t msg_id;
  char *sig_name;
  uint64_t value;
  struct cdbc_sig_valtype *next;
};

struct cdbc_range {
  uint32_t from;
  uint32_t to;
  struct cdbc_range *next;
};

struct cdbc_signal_multiplexer_value {
  uint32_t msg_id;
  char *sig_name;
  char *switch_name;
  struct cdbc_range *ranges;
  struct cdbc_signal_multiplexer_value *next;
};

struct cdbc_result {
  int res;
  size_t lineno, colno;
};

struct cdbc_bu_nodes {
  struct cdbc_nodes *nodes;
};

struct cdbc_version {
  char *version;
};

struct cdbc_network {
  struct cdbc_version version;
  int32_t new_symbols;
  struct cdbc_bit_timing bit_timing;
  struct cdbc_bu_nodes bu_nodes;
  struct cdbc_value_table *val_tables;
  struct cdbc_message *msgs;
  struct cdbc_message_transmitter *msg_trans;
  struct cdbc_environment_variable *env_vars;
  struct cdbc_environment_variable_data *env_vars_data;
  struct cdbc_sgtype *sgtypes;
  struct cdbc_comment *comments;
  struct cdbc_attribute_definition *attr_definitions;
  struct cdbc_attribute_default *attr_defaults;
  struct cdbc_attribute_ent *attr_ents;
  struct cdbc_value_description *val_descs;
  struct cdbc_sig_group *sig_groups;
  struct cdbc_sig_valtype *sig_valtypes;
  struct cdbc_signal_multiplexer_value *sig_mux_vals;
};

int cdbc_dbc_from_memory(const char *str, struct cdbc_network *net,
                         struct cdbc_result *res);
void cdbc_dbc_free(struct cdbc_network *net);
const char *cdbc_strerror(int code);

#ifdef __cplusplus
}
#endif
