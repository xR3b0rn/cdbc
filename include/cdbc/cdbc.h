
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

#define CDBC_MAX_IDENT_LEN 64
#define CDBC_MAX_UNIT_LEN 64

typedef void *(*cdbc_alloc_t)(size_t nbytes, void *ud);

enum cdbc_token_type {
  cdbc_EOI = 1,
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
};

struct cdbc_result {
  size_t lineno, colno;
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
struct cdbc_value_description {
  uint64_t value;
  char *desc;
  struct cdbc_value_description *next;
};
struct cdbc_value_table {
  char *name;
  struct cdbc_value_description *valdescs;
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
  struct cdbc_node *next;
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
  struct cdbc_node *receivers;
  struct cdbc_signal *next;
};
struct cdbc_message {
  uint32_t id;
  char *name;
  uint8_t message_size;
  struct cdbc_node *transmitter;
  struct cdbc_signal *signals;
};
struct cdbc_message_transmitter {
  uint32_t message_id;
  struct cdbc_node *transmitters;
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
  struct cdbc_node *access_node;
};

struct cdbc_environment_variable_data {
  char *name;
  uint64_t size;
};

struct cdbc_network {
  void *membase;
  char *version;
  int32_t new_symbols;
  struct cdbc_bit_timing bit_timing;
  size_t nnodes;
  char **nodes;
  size_t nval_tables;
  struct cdbc_value_table *val_tables;
  size_t nmsgs;
  struct cdbc_message *msgs;
  size_t nmsg_trans;
  struct cdbc_message_transmitter *msg_trans;
  size_t nenv_vars;
  struct cdbc_environment_variable *env_vars;
  size_t nenv_vars_data;
  struct cdbc_environment_variable_data *env_vars_data;
};

__declspec(dllexport) int cdbc_dbc_from_memory_byte_count(
    char *str, struct cdbc_network *net, struct cdbc_result *res,
    size_t *byte_count);
__declspec(dllexport) int cdbc_dbc_from_memory(char *str,
                                               struct cdbc_network *net,
                                               struct cdbc_result *res);
__declspec(dllexport) const char *cdbc_strerror(int code);

#ifdef __cplusplus
}
#endif
