/**
 * @file cdbc.h
 * @brief Header file for CDBC network definitions and parser.
 *
 * This file contains structures, enums, and function prototypes for parsing and
 * handling DBC files.
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CDBC_DEF_ARR(TYPE)                                                     \
  struct TYPE##_array {                                                        \
    size_t cap;                                                                \
    size_t size;                                                               \
    struct TYPE *data;                                                         \
  }

#define CDBC_ARR_INIT(ARR)                                                     \
  (ARR).cap = 0;                                                               \
  (ARR).size = 0;                                                              \
  (ARR).data = NULL;

#define CDBC_ARR_RESERVE(ARR, NEW_SIZE)                                        \
  if ((ARR).cap < (NEW_SIZE)) {                                                \
    void *tmp = realloc((ARR).data, sizeof(*((ARR).data)) * (NEW_SIZE));       \
    if (tmp) {                                                                 \
      memcpy(tmp, (ARR).data, sizeof(*((ARR).data)) * (ARR).size);             \
      free((ARR).data);                                                        \
      (ARR).data = tmp;                                                        \
    }                                                                          \
  }

#define CDBC_ARR_GROW(ARR)                                                     \
  CDBC_ARR_RESERVE((ARR),                                                      \
                   (((ARR).cap <= 1) ? 2 : ((ARR).cap + ((ARR).cap >> 2))));

#define CDBC_ARR_RESIZE(ARR, NEW_SIZE)                                         \
  CDBC_ARR_RESERVE(ARR, NEW_SIZE);                                             \
  (ARR).size = NEW_SIZE;

#define CDBC_ARR_GET(ARR, I) (ARR).data[(I)]

#define CDBC_ARR_LAST(ARR) CDBC_ARR_GET(ARR, ((ARR).size - 1))

#define CDBC_ARR_PUSH(ARR, ELEM)                                               \
  if ((ARR).cap == (ARR).size) {                                               \
    CDBC_ARR_GROW(ARR);                                                        \
  }                                                                            \
  (ARR).data[(ARR).size++] = ELEM;

/**
 * @enum cdbc_token_type
 * @brief Token types used by the CDBC parser.
 *
 * This enumeration lists the various token types recognized by the CDBC parser.
 * These tokens include basic symbols, numeric values, identifiers, and special
 * tokens used to represent both language constructs and error conditions.
 */
enum cdbc_token_type {
  cdbc_OK = 0,     /**< Operation successful */
  cdbc_EOI,        /**< End of input */
  cdbc_TAB,        /**< Tab character */
  cdbc_INTEGER,    /**< Integer value */
  cdbc_DECIMAL,    /**< Decimal value */
  cdbc_IDENT,      /**< Identifier */
  cdbc_COLON,      /**< Colon ':' character */
  cdbc_COMMA,      /**< Comma ',' character */
  cdbc_OR,         /**< Logical OR operator */
  cdbc_AT,         /**< At '@' symbol */
  cdbc_BO,         /**< Beginning of an object */
  cdbc_BC,         /**< Beginning of a component */
  cdbc_SBO,        /**< Start bracket for object */
  cdbc_SBC,        /**< Start bracket for component */
  cdbc_CBO,        /**< Closing bracket for object */
  cdbc_CBC,        /**< Closing bracket for component */
  cdbc_PLUS,       /**< Plus '+' operator */
  cdbc_MINUS,      /**< Minus '-' operator */
  cdbc_SEMICOLON,  /**< Semicolon ';' */
  cdbc_QUOTED_STR, /**< Quoted string */

  cdbc_SIGTYPE_VALTYPE_, /**< Signal type / value type indicator */
  cdbc_BA_DEF_DEF_REL_,  /**< BA definition: default relation */
  cdbc_BA_DEF_SGTYPE_,   /**< BA definition: signal group type */
  cdbc_SIG_TYPE_REF_,    /**< Signal type reference */
  cdbc_ENVVAR_DATA_,     /**< Environment variable data */
  cdbc_SIG_VALTYPE_,     /**< Signal value type */
  cdbc_SG_MUL_VAL_,      /**< Signal group multiple values */
  cdbc_BA_DEF_DEF_,      /**< BA definition: default */
  cdbc_BA_DEF_REL_,      /**< BA definition: relation */
  cdbc_SGTYPE_VAL_,      /**< Signal group type value */
  cdbc_VAL_TABLE_,       /**< Value table */
  cdbc_BA_SGTYPE_,       /**< BA signal group type */
  cdbc_SIG_GROUP_,       /**< Signal group */
  cdbc_BU_SG_REL_,       /**< BU signal group relation */
  cdbc_BU_EV_REL_,       /**< BU environment variable relation */
  cdbc_BU_BO_REL_,       /**< BU BO relation */
  cdbc_BO_TX_BU_,        /**< BO TX BU association */
  cdbc_NS_DESC_,         /**< Network (NS) description */
  cdbc_CAT_DEF_,         /**< Category definition */
  cdbc_EV_DATA_,         /**< Event data */
  cdbc_BA_REL_,          /**< BA relation */
  cdbc_SGTYPE_,          /**< Signal group type */
  cdbc_BA_DEF_,          /**< BA definition */
  cdbc_FILTER,           /**< Filter token */
  cdbc_DEF_,             /**< Default token */
  cdbc_VAL_,             /**< Value token */
  cdbc_CAT_,             /**< Category token */
  cdbc_BA_,              /**< BA token */
  cdbc_BO_,              /**< BO token */
  cdbc_CM_,              /**< CM token */
  cdbc_SG_,              /**< SG token */
  cdbc_BS_,              /**< BS token */
  cdbc_VERSION,          /**< Version token */
  cdbc_NS_,              /**< NS token */
  cdbc_BU_,              /**< BU token */
  cdbc_EV_,              /**< EV token */

  cdbc_DUMMY_NODE, /**< Pseudo token for error handling only */
  cdbc_MISSING_QUOTE,
  cdbc_BYTE_ORDER_EXPECTED,
};

/**
 * @enum cdbc_new_symbol
 * @brief New symbols introduced in the CDBC format.
 *
 * This enumeration defines the new symbols that can be used in the CDBC format.
 * Each symbol corresponds to a specific feature or data structure within the
 * CDBC specification.
 */
enum cdbc_new_symbol {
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

struct cdbc_string {
  size_t len;
  const char *data;
};

CDBC_DEF_ARR(cdbc_string);

/**
 * @brief Structure representing bit timing settings.
 */
struct cdbc_bit_timing {
  int valid;       /**< Indicates if the bit timing is valid. */
  size_t baudrate; /**< Baud rate value. */
  size_t btr1;     /**< BTR1 register value. */
  size_t btr2;     /**< BTR2 register value. */
};

/**
 * @brief Structure representing a value encoding description.
 */
struct cdbc_value_encoding_description {
  uint64_t value;          /**< Encoded value. */
  struct cdbc_string desc; /**< Description of the encoding. */
};

CDBC_DEF_ARR(cdbc_value_encoding_description);

/**
 * @brief Structure representing a table of value encodings.
 */
struct cdbc_value_table {
  struct cdbc_string name; /**< Name of the value table. */
  struct cdbc_value_encoding_description_array valdescs;
};

CDBC_DEF_ARR(cdbc_value_table);

/**
 * @brief Enumeration of byte orders.
 */
enum cdbc_byte_order {
  cdbc_BigEndian,    /**< Big endian byte order. */
  cdbc_LittleEndian, /**< Little endian byte order. */
};

/**
 * @brief Enumeration of value types.
 */
enum cdbc_value_type {
  cdbc_Unsigned, /**< Unsigned value type. */
  cdbc_Signed,   /**< Signed value type. */
};

/**
 * @brief Structure representing a node.
 */
/**
 * @brief Structure representing a signal.
 */
struct cdbc_signal {
  struct cdbc_string name;         /**< Name of the signal. */
  char mux_indicator;              /**< Multiplexer indicator flag. */
  uint64_t mux_switch_value;       /**< Multiplexer switch value. */
  uint64_t start_bit;              /**< Start bit position of the signal. */
  uint64_t bit_size;               /**< Bit size of the signal. */
  enum cdbc_byte_order byte_order; /**< Byte order of the signal. */
  enum cdbc_value_type value_type; /**< Value type of the signal. */
  double factor;           /**< Scaling factor applied to the signal value. */
  double offset;           /**< Offset applied to the scaled value. */
  double minimum;          /**< Minimum valid value. */
  double maximum;          /**< Maximum valid value. */
  struct cdbc_string unit; /**< Unit of the signal. */
  struct cdbc_string_array receivers; /**< Linked list of receiver nodes. */
};

CDBC_DEF_ARR(cdbc_signal);

/**
 * @brief Structure representing a message.
 */
struct cdbc_message {
  uint32_t id;                    /**< Message identifier. */
  struct cdbc_string name;        /**< Name of the message. */
  uint8_t message_size;           /**< Size of the message in bytes. */
  struct cdbc_string transmitter; /**< Transmitter node information. */
  struct cdbc_signal_array sigs;
};

CDBC_DEF_ARR(cdbc_message);

/**
 * @brief Structure representing message transmitter information.
 */
struct cdbc_message_transmitter {
  uint32_t message_id;
  struct cdbc_string_array transmitters;
};

CDBC_DEF_ARR(cdbc_message_transmitter);

/**
 * @brief Enumeration of environment variable types.
 */
enum cdbc_env_var_type {
  cdbc_env_var_type_integer, /**< Integer environment variable. */
  cdbc_env_var_type_float,   /**< Floating point environment variable. */
  cdbc_env_var_type_string,  /**< String environment variable. */
};

/**
 * @brief Enumeration of environment variable access types.
 */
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

/**
 * @brief Structure representing an environment variable.
 */
struct cdbc_environment_variable {
  struct cdbc_string name;
  enum cdbc_env_var_type type;
  double minimum;
  double maximum;
  struct cdbc_string unit;
  double init_val;
  uint32_t id;
  enum cdbc_env_var_access_type access_type;
  struct cdbc_string_array access_nodes;
};

CDBC_DEF_ARR(cdbc_environment_variable);

/**
 * @brief Structure representing environment variable data.
 */
struct cdbc_environment_variable_data {
  struct cdbc_string name;
  uint64_t size;
};

CDBC_DEF_ARR(cdbc_environment_variable_data);

/**
 * @brief Structure representing a signal group type.
 */
struct cdbc_sgtype {
  struct cdbc_string name;
  uint64_t bit_size;
  enum cdbc_byte_order byte_order;
  enum cdbc_value_type value_type;
  double factor;
  double offset;
  double minimum;
  double maximum;
  struct cdbc_string unit;
  double default_value;
  struct cdbc_string value_table_name;
};

CDBC_DEF_ARR(cdbc_sgtype);

/**
 * @brief Enumeration of comment types.
 */
enum cdbc_comment_kind {
  cdbc_comment_kind_network, /**< Comment that applies to the network. */
  cdbc_comment_kind_node,    /**< Comment for a specific node. */
  cdbc_comment_kind_message, /**< Comment for a message. */
  cdbc_comment_kind_signal,  /**< Comment for a signal. */
  cdbc_comment_kind_env_var, /**< Comment for an environment variable. */
};

/**
 * @brief Structure representing a comment.
 */
struct cdbc_comment {
  enum cdbc_comment_kind kind; /**< Type of comment. */
  union {
    struct {
      struct cdbc_string comment; /**< Network comment text. */
    } network;
    struct {
      struct cdbc_string node_name; /**< Name of the node for the comment. */
      struct cdbc_string comment;   /**< Node comment text. */
    } node;
    struct {
      uint32_t message_id; /**< Message ID for which the comment applies. */
      struct cdbc_string comment; /**< Message comment text. */
    } message;
    struct {
      uint32_t message_id;            /**< Message ID of the signal. */
      struct cdbc_string signal_name; /**< Name of the signal. */
      struct cdbc_string comment;     /**< Signal comment text. */
    } signal;
    struct {
      struct cdbc_string env_var_name; /**< Environment variable name. */
      struct cdbc_string comment; /**< Environment variable comment text. */
    } env_var;
  };
};

CDBC_DEF_ARR(cdbc_comment);

/**
 * @brief Enumeration of object types.
 */
enum cdbc_object_type {
  cdbc_object_type_none, /**< No object type. */
  cdbc_object_type_BU_,  /**< Node (BU_) object type. */
  cdbc_object_type_BO_,  /**< Message (BO_) object type. */
  cdbc_object_type_SG_,  /**< Signal (SG_) object type. */
  cdbc_object_type_EV_,  /**< Environment variable (EV_) object type. */
};

/**
 * @brief Enumeration of attribute definition value types.
 */
enum cdbc_value_type_variant_kind {
  cdbc_value_type_variant_kind_int,    /**< Integer type. */
  cdbc_value_type_variant_kind_hex,    /**< Hexadecimal type. */
  cdbc_value_type_variant_kind_float,  /**< Floating point type. */
  cdbc_value_type_variant_kind_string, /**< String type. */
  cdbc_value_type_variant_kind_enum,   /**< Enumerated type. */
};

/**
 * @brief Structure representing an enum value within a value type definition.
 */
struct cdbc_value_type_enum {
  struct cdbc_string value; /**< Enum value as a string. */
};

CDBC_DEF_ARR(cdbc_value_type_enum);

/**
 * @brief Variant for attribute definitions.
 */
struct cdbc_value_type_variant {
  enum cdbc_value_type_variant_kind kind; /**< Choice of value type. */
  union {
    struct {
      int64_t minimum; /**< Minimum integer value. */
      int64_t maximum; /**< Maximum integer value. */
    } Int;
    struct {
      int64_t minimum; /**< Minimum hexadecimal value. */
      int64_t maximum; /**< Maximum hexadecimal value. */
    } Hex;
    struct {
      double minimum; /**< Minimum float value. */
      double maximum; /**< Maximum float value. */
    } Float;
    struct {
      struct cdbc_value_type_enum_array
          enums; /**< Linked list of enum values. */
    } Enum;
  };
};

/**
 * @brief Structure representing an attribute definition.
 */
struct cdbc_attribute_definition {
  enum cdbc_object_type
      object_type;         /**< Object type to which the attribute applies. */
  struct cdbc_string name; /**< Name of the attribute. */
  struct cdbc_value_type_variant
      value_type; /**< Attribute value type information. */
};

CDBC_DEF_ARR(cdbc_attribute_definition);

/**
 * @brief Enumeration of attribute value types.
 */
enum cdbc_attribute_value_kind {
  cdbc_attribute_value_kind_int,    /**< Integer attribute value. */
  cdbc_attribute_value_kind_float,  /**< Floating point attribute value. */
  cdbc_attribute_value_kind_string, /**< String attribute value. */
};

/**
 * @brief Variant for attribute values.
 */
struct cdbc_attribute_value_variant {
  enum cdbc_attribute_value_kind kind; /**< Choice of attribute value type. */
  union {
    int64_t Int;               /**< Integer value. */
    double Float;              /**< Floating point value. */
    struct cdbc_string String; /**< String value. */
  };
};

/**
 * @brief Structure representing a default attribute value.
 */
struct cdbc_attribute_default {
  struct cdbc_string name;                   /**< Name of the attribute. */
  struct cdbc_attribute_value_variant value; /**< Default value. */
};

CDBC_DEF_ARR(cdbc_attribute_default);

/**
 * @brief Enumeration of attribute types.
 */
enum cdbc_attribute_ent_kind {
  cdbc_attribute_ent_kind_network, /**< Network-level attribute. */
  cdbc_attribute_ent_kind_node,    /**< Node-level attribute. */
  cdbc_attribute_ent_kind_message, /**< Message-level attribute. */
  cdbc_attribute_ent_kind_signal,  /**< Signal-level attribute. */
  cdbc_attribute_ent_kind_env_var, /**< Environment variable attribute. */
};

/**
 * @brief Structure representing an attribute entry.
 */
struct cdbc_attribute_ent {
  struct cdbc_string name;           /**< Name of the attribute. */
  enum cdbc_attribute_ent_kind kind; /**< Type of attribute. */
  union {
    struct {
      struct cdbc_attribute_value_variant
          value; /**< Value for network attribute. */
    } network;
    struct {
      struct cdbc_string name; /**< Node attribute name. */
      struct cdbc_attribute_value_variant
          value; /**< Value for node attribute. */
    } node;
    struct {
      uint32_t id; /**< Message ID for the attribute. */
      struct cdbc_attribute_value_variant
          value; /**< Value for message attribute. */
    } message;
    struct {
      uint32_t id;             /**< Message ID for the signal attribute. */
      struct cdbc_string name; /**< Signal name. */
      struct cdbc_attribute_value_variant
          value; /**< Value for signal attribute. */
    } signal;
    struct {
      struct cdbc_string name; /**< Environment variable attribute name. */
      struct cdbc_attribute_value_variant
          value; /**< Value for environment variable attribute. */
    } env_var;
  };
};

CDBC_DEF_ARR(cdbc_attribute_ent);

/**
 * @brief Enumeration of value description types.
 */
enum cdbc_value_description_kind {
  cdbc_value_description_kind_signal,  /**< Value description for signals. */
  cdbc_value_description_kind_env_var, /**< Value description for environment
                                          variables. */
};

/**
 * @brief Structure representing a value description.
 */
struct cdbc_value_description {
  enum cdbc_value_description_kind kind; /**< Type of value description. */
  union {
    struct {
      uint32_t id;             /**< Message ID for the signal. */
      struct cdbc_string name; /**< Signal name. */
      struct cdbc_value_encoding_description_array
          descs; /**< Linked list of encoding descriptions. */
    } signal;
    struct {
      struct cdbc_string name; /**< Environment variable name. */
      size_t num_descs;
      struct cdbc_value_encoding_description_array
          descs; /**< Linked list of encoding descriptions. */
    } env_var;
  };
};

CDBC_DEF_ARR(cdbc_value_description);

/**
 * @brief Structure representing a signal group.
 */
struct cdbc_sig_group {
  uint32_t msg_id;         /**< Message ID associated with this group. */
  struct cdbc_string name; /**< Name of the signal group. */
  uint64_t reps;           /**< Number of repetitions. */
  struct cdbc_string_array
      signal_names; /**< Linked list of signal names in the group. */
};

CDBC_DEF_ARR(cdbc_sig_group);

/**
 * @brief Structure representing a signal value type entry.
 */
struct cdbc_sig_valtype {
  uint32_t msg_id;             /**< Message ID for the signal. */
  struct cdbc_string sig_name; /**< Signal name. */
  uint64_t value;              /**< Value associated with the signal. */
};

CDBC_DEF_ARR(cdbc_sig_valtype);

/**
 * @brief Structure representing a range.
 */
struct cdbc_range {
  uint32_t from; /**< Range start. */
  uint32_t to;   /**< Range end. */
};

CDBC_DEF_ARR(cdbc_range);

/**
 * @brief Structure representing a signal multiplexer value.
 */
struct cdbc_signal_multiplexer_value {
  uint32_t msg_id;             /**< Message ID to which the signal belongs. */
  struct cdbc_string sig_name; /**< Signal name. */
  struct cdbc_string switch_name; /**< Name of the multiplexer switch. */
  struct cdbc_range_array ranges; /**< Linked list of valid ranges. */
};

CDBC_DEF_ARR(cdbc_signal_multiplexer_value);

/**
 * @brief Structure representing the result of a parse operation.
 */
struct cdbc_result {
  int res;       /**< Result code (0 for success, non-zero for error). */
  size_t lineno; /**< Line number where the result applies. */
  size_t colno;  /**< Column number where the result applies. */
  char errstr[256];
};

/**
 * @brief Structure representing the entire network.
 */
struct cdbc_network {
  struct cdbc_string version;
  int32_t new_symbols;
  struct cdbc_bit_timing bit_timing;
  struct cdbc_string_array bu_nodes;
  struct cdbc_value_table_array value_tables;
  struct cdbc_message_array msgs;
  struct cdbc_message_transmitter_array msg_trans;
  struct cdbc_environment_variable_array env_vars;
  struct cdbc_environment_variable_data_array env_vars_data;
  struct cdbc_sgtype_array sgtypes;
  struct cdbc_comment_array comments;
  struct cdbc_attribute_definition_array attr_definitions;
  struct cdbc_attribute_default_array attr_defaults;
  struct cdbc_attribute_ent_array attr_ents;
  struct cdbc_value_description_array val_descs;
  struct cdbc_sig_group_array sig_groups;
  struct cdbc_sig_valtype_array sig_valtypes;
  struct cdbc_signal_multiplexer_value_array sig_mux_vals;
};

struct cdbc_network_callbacks;

/**
 * @brief Parses DBC data from a memory buffer.
 *
 * @param str Pointer to a null-terminated string containing DBC data.
 * @param net Pointer to the network structure to populate.
 * @param res Pointer to the result structure to store parse details.
 * @return int 0 on success, non-zero error code on failure.
 */
int cdbc_dbc_from_memory(const char *str, void *data,
                         struct cdbc_network_callbacks *cbs,
                         struct cdbc_result *res);

/**
 * @brief Frees resources allocated for the network.
 *
 * @param net Pointer to the network structure to free.
 */
void cdbc_dbc_free(struct cdbc_network *net);

/**
 * @brief Returns an error message corresponding to a given error code.
 *
 * @param code Error code.
 * @return const char* Pointer to a null-terminated error message string.
 */
const char *cdbc_tokstr(int code);

struct cdbc_network_callbacks {
  void (*on_string)(void *string_ctx, struct cdbc_string str);
  void (*on_init_network)(void *network_ctx);
  void (*on_network_before_version)(void *network_ctx, void **version_ctx);
  void (*on_network_before_ns)(void *network_ctx, void **ns_ctx);
  void (*on_network_before_bs)(void *network_ctx, void **bs_ctx);
  void (*on_network_before_bu)(void *network_ctx, void **bu_ctx);
  void (*on_network_before_val_table)(void *network_ctx, void **val_table_ctx);
  void (*on_network_before_bo)(void *network_ctx, void **bo_ctx);
  void (*on_network_before_bo_tx_bu)(void *network_ctx, void **bo_tx_bu_ctx);
  void (*on_network_before_ev)(void *network_ctx, void **ev_ctx);
  void (*on_network_before_envvar_data)(void *network_ctx,
                                        void **envvar_data_ctx);
  void (*on_network_before_sgtype)(void *network_ctx, void **sgtype_ctx);
  void (*on_network_before_cm)(void *network_ctx, void **cm_ctx);
  void (*on_network_before_ba_def)(void *idata, void **odata);
  void (*on_network_before_ba_def_def_rel)(void *idata, void **odata);
  void (*on_network_before_ba)(void *idata, void **odata);
  void (*on_network_before_val)(void *idata, void **odata);
  void (*on_network_before_sig_group)(void *idata, void **odata);
  void (*on_network_before_sig_valtype)(void *idata, void **odata);
  void (*on_network_before_sg_mul_val)(void *idata, void **odata);
  void (*on_version)(void *version_ctx, struct cdbc_string version);

  void (*on_bu_before_node)(void *bu_ctx, void **node_ctx);
  void (*on_val_table_before_value_encoding_description)(
      void *val_table_ctx, void **value_encoding_description_ctx);
  void (*on_bo_before_sg)(void *bo_ctx, void **sg_ctx);
  void (*on_sg_before_receiver)(void *sg_ctx, void **receiver_ctx);
  void (*on_bo_tx_bu_before_transmitter)(void *bo_tx_bu_ctx,
                                         void **transmitter_ctx);
  void (*on_ev_before_access_node)(void *ev_ctx, void **access_node_ctx);
  void (*on_ba_def_before_value_type_variant)(void *ba_def_ctx,
                                              void **value_type_variant_ctx);

  void (*on_value_type_variant_enum_before_enum)(void *value_type_variant_ctx,
                                                 void **enum_ctx);

  void (*on_ba_def_def_rel_before_attribute_value)(void *ba_def_def_rel_ctx,
                                                   void **attribute_value_ctx);
  void (*on_ba_before_network_attribute_value)(
      void *ba_ctx, void **network_attribute_value_ctx);
  void (*on_ba_before_node_attribute_value)(void *ba_ctx,
                                            void **node_attribute_value_ctx);
  void (*on_ba_before_message_attribute_value)(
      void *ba_ctx, void **message_attribute_value_ctx);
  void (*on_ba_before_signal_attribute_value)(
      void *ba_ctx, void **signal_attribute_value_ctx);
  void (*on_ba_before_env_var_attribute_value)(
      void *ba_ctx, void **env_var_attribute_value_ctx);
  void (*on_val_before_value_encoding_description)(
      void *val_ctx, void **value_encoding_description_ctx);
  void (*on_sig_group_before_signal_name)(void *sig_group_ctx,
                                          void **signal_name_ctx);
  void (*on_sg_mul_val_before_range)(void *sg_mul_val_ctx, void **range_ctx);

  void (*on_ns)(void *ns_ctx, enum cdbc_new_symbol ns);
  void (*on_bs)(void *bs_ctx, int valid, size_t baudrate, size_t btr1,
                size_t btr2);
  void (*on_val_table)(void *val_table_ctx, struct cdbc_string name);
  void (*on_value_encoding_description)(void *value_encoding_description_ctx,
                                        uint64_t value,
                                        struct cdbc_string desc);
  void (*on_bo)(void *bo_ctx, uint32_t id, struct cdbc_string name,
                uint8_t size, struct cdbc_string node);
  void (*on_sg)(void *sg_ctx, struct cdbc_string name, char mux_indicator,
                uint64_t mux_switch_value, uint64_t start_bit,
                uint64_t bit_size, enum cdbc_byte_order byte_order,
                enum cdbc_value_type value_type, double factor, double offset,
                double minimum, double maximum, struct cdbc_string unit);
  void (*on_bo_tx_bu)(void *bo_tx_bu_ctx, uint32_t message_id);
  void (*on_ev)(void *ev_ctx, struct cdbc_string name,
                enum cdbc_env_var_type type, double minimum, double maximum,
                struct cdbc_string unit, double init_val);
  void (*on_envvar_data)(void *envvar_data_ctxx, struct cdbc_string name,
                         uint64_t size);
  void (*on_sgtype)(void *sgtype_ctx, struct cdbc_string name,
                    uint64_t bit_size, enum cdbc_byte_order byte_order,
                    enum cdbc_value_type value_type, double factor,
                    double offset, double minimum, double maximum,
                    double default_value, struct cdbc_string unit,
                    struct cdbc_string table_name);
  void (*on_cm_network)(void *cm_ctx, struct cdbc_string comment);
  void (*on_cm_node)(void *cm_ctx, struct cdbc_string name,
                     struct cdbc_string comment);
  void (*on_cm_message)(void *cm_ctx, uint32_t id, struct cdbc_string comment);
  void (*on_cm_signal)(void *cm_ctx, uint32_t id, struct cdbc_string name,
                       struct cdbc_string comment);
  void (*on_cm_env_var)(void *cm_ctx, struct cdbc_string name,
                        struct cdbc_string comment);
  void (*on_ba_def)(void *ba_def_ctx, enum cdbc_object_type object_type,
                    struct cdbc_string name);
  void (*on_value_type_variant_int)(void *value_type_variant_ctx,
                                    int64_t minimum, int64_t maximum);
  void (*on_value_type_variant_hex)(void *value_type_variant_ctx,
                                    int64_t minimum, int64_t maximum);
  void (*on_value_type_variant_float)(void *value_type_variant_ctx,
                                      double minimum, double maximum);
  void (*on_value_type_variant_string)(void *value_type_variant_ctx);
  void (*on_value_type_variant_enum_enum)(void *value_type_variant_ctx,
                                          struct cdbc_string enum_);
  void (*on_attribute_value_int)(void *attribute_value_ctx, int64_t value);
  void (*on_attribute_value_float)(void *attribute_value_ctx, double value);
  void (*on_attribute_value_string)(void *attribute_value_ctx,
                                    struct cdbc_string value);
  void (*on_ba_def_def_rel)(void *ba_def_def_rel_ctx, struct cdbc_string name);
  void (*on_ba_network)(void *ba_network_ctx, struct cdbc_string name);
  void (*on_ba_node)(void *ba_node_ctx, struct cdbc_string name,
                     struct cdbc_string node_name);
  void (*on_ba_message)(void *ba_message_ctx, struct cdbc_string name,
                        uint32_t id);
  void (*on_ba_signal)(void *ba_signal_ctx, struct cdbc_string name,
                       uint32_t id, struct cdbc_string signal_name);
  void (*on_ba_env_var)(void *ba_env_var_ctx, struct cdbc_string name,
                        struct cdbc_string env_var_name);
  void (*on_val_signal)(void *val_signal_ctx, uint32_t id,
                        struct cdbc_string name);
  void (*on_val_env_var)(void *val_env_var_ctx, struct cdbc_string name);
  void (*on_sig_group)(void *sig_group_ctx, uint32_t id,
                       struct cdbc_string name, uint64_t reps);
  void (*on_sig_valtype)(void *sig_valtype_ctx, uint32_t id,
                         struct cdbc_string sig_name, uint64_t value);
  void (*on_range)(void *range_ctx, uint32_t from, uint32_t to);
  void (*on_sg_mul_val)(void *sg_mul_val_ctx, uint32_t id,
                        struct cdbc_string sig_name,
                        struct cdbc_string switch_name);
};

#ifdef __cplusplus
}
#endif
