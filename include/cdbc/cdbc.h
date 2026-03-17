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
  uint64_t value;   /**< Encoded value. */
  const char *desc; /**< Description of the encoding. */
};

/**
 * @brief Structure representing a table of value encodings.
 */
struct cdbc_value_table {
  const char *name; /**< Name of the value table. */
  size_t num_valdescs;
  struct cdbc_value_encoding_description
      *valdescs; /**< Linked list of value encoding descriptions. */
};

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
struct cdbc_node {
  const char *name; /**< Name of the node. */
};

/**
 * @brief Structure representing a signal.
 */
struct cdbc_signal {
  const char *name;                /**< Name of the signal. */
  char mux_indicator;              /**< Multiplexer indicator flag. */
  uint64_t mux_switch_value;       /**< Multiplexer switch value. */
  uint64_t start_bit;              /**< Start bit position of the signal. */
  uint64_t bit_size;               /**< Bit size of the signal. */
  enum cdbc_byte_order byte_order; /**< Byte order of the signal. */
  enum cdbc_value_type value_type; /**< Value type of the signal. */
  double factor;    /**< Scaling factor applied to the signal value. */
  double offset;    /**< Offset applied to the scaled value. */
  double minimum;   /**< Minimum valid value. */
  double maximum;   /**< Maximum valid value. */
  const char *unit; /**< Unit of the signal. */
  size_t num_receivers;
  struct cdbc_node *receivers; /**< Linked list of receiver nodes. */
};

/**
 * @brief Structure representing a message.
 */
struct cdbc_message {
  uint32_t id;                  /**< Message identifier. */
  const char *name;             /**< Name of the message. */
  uint8_t message_size;         /**< Size of the message in bytes. */
  struct cdbc_node transmitter; /**< Transmitter node information. */
  size_t num_sigs;
  struct cdbc_signal *sigs; /**< Linked list of signals in the message. */
};

/**
 * @brief Structure representing message transmitter information.
 */
struct cdbc_message_transmitter {
  uint32_t message_id; /**< Message identifier. */
  size_t num_transmitters;
  struct cdbc_node *transmitters; /**< Linked list of transmitter nodes. */
};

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
  const char *name;            /**< Name of the environment variable. */
  enum cdbc_env_var_type type; /**< Data type of the variable. */
  double minimum;              /**< Minimum allowed value. */
  double maximum;              /**< Maximum allowed value. */
  const char *unit;            /**< Unit, if applicable. */
  double init_val;             /**< Initial value of the variable. */
  uint32_t id;                 /**< Unique identifier. */
  enum cdbc_env_var_access_type
      access_type; /**< Access type of the variable. */
  size_t num_access_nodes;
  struct cdbc_node
      *access_nodes; /**< Nodes that have access to this variable. */
};

/**
 * @brief Structure representing environment variable data.
 */
struct cdbc_environment_variable_data {
  const char *name; /**< Name of the environment variable data. */
  uint64_t size;    /**< Size of the data. */
};

/**
 * @brief Structure representing a signal group type.
 */
struct cdbc_sgtype {
  const char *name;                /**< Name of the signal group type. */
  uint64_t bit_size;               /**< Bit size of the group type. */
  enum cdbc_byte_order byte_order; /**< Byte order of the group. */
  enum cdbc_value_type value_type; /**< Value type of the group. */
  double factor;                   /**< Scaling factor for the values. */
  double offset;                   /**< Offset for the values. */
  double minimum;                  /**< Minimum valid value. */
  double maximum;                  /**< Maximum valid value. */
  const char *unit;                /**< Unit for the values. */
  double default_value;            /**< Default value. */
  const char *value_table_name;    /**< Name of the associated value table. */
};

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
enum cdbc_attribute_definition_value_type {
  cdbc_attribute_definition_value_type_int,    /**< Integer type. */
  cdbc_attribute_definition_value_type_hex,    /**< Hexadecimal type. */
  cdbc_attribute_definition_value_type_float,  /**< Floating point type. */
  cdbc_attribute_definition_value_type_string, /**< String type. */
  cdbc_attribute_definition_value_type_enum,   /**< Enumerated type. */
};

/**
 * @brief Structure representing an enum value within a value type definition.
 */
struct cdbc_value_type_enum {
  const char *value; /**< Enum value as a string. */
};

/**
 * @brief Variant for attribute definitions.
 */
struct cdbc_value_type_variant {
  enum cdbc_attribute_definition_value_type
      choice; /**< Choice of value type. */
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
      size_t num_enums;
      struct cdbc_value_type_enum *enums; /**< Linked list of enum values. */
    } Enum;
  };
};

/**
 * @brief Structure representing an attribute definition.
 */
struct cdbc_attribute_definition {
  enum cdbc_object_type
      object_type;  /**< Object type to which the attribute applies. */
  const char *name; /**< Name of the attribute. */
  struct cdbc_value_type_variant
      value_type; /**< Attribute value type information. */
};

/**
 * @brief Enumeration of attribute value types.
 */
enum cdbc_attribute_value_type {
  cdbc_attribute_value_type_int,    /**< Integer attribute value. */
  cdbc_attribute_value_type_float,  /**< Floating point attribute value. */
  cdbc_attribute_value_type_string, /**< String attribute value. */
};

/**
 * @brief Variant for attribute values.
 */
struct cdbc_attribute_value_variant {
  enum cdbc_attribute_value_type choice; /**< Choice of attribute value type. */
  union {
    int64_t i64;     /**< Integer value. */
    double d;        /**< Floating point value. */
    const char *str; /**< String value. */
  };
};

/**
 * @brief Structure representing a default attribute value.
 */
struct cdbc_attribute_default {
  const char *name;                          /**< Name of the attribute. */
  struct cdbc_attribute_value_variant value; /**< Default value. */
};

/**
 * @brief Enumeration of attribute types.
 */
enum cdbc_attribute_type {
  cdbc_attribute_type_network, /**< Network-level attribute. */
  cdbc_attribute_type_node,    /**< Node-level attribute. */
  cdbc_attribute_type_msg,     /**< Message-level attribute. */
  cdbc_attribute_type_sig,     /**< Signal-level attribute. */
  cdbc_attribute_type_env_var, /**< Environment variable attribute. */
};

/**
 * @brief Variant for attribute entries.
 */
struct cdbc_attribute_variant {
  const char *name;                /**< Name of the attribute. */
  enum cdbc_attribute_type choice; /**< Type of attribute. */
  union {
    struct {
      struct cdbc_attribute_value_variant
          value; /**< Value for network attribute. */
    } network;
    struct {
      const char *name; /**< Node attribute name. */
      struct cdbc_attribute_value_variant
          value; /**< Value for node attribute. */
    } node;
    struct {
      uint32_t id; /**< Message ID for the attribute. */
      struct cdbc_attribute_value_variant
          value; /**< Value for message attribute. */
    } msg;
    struct {
      uint32_t id;      /**< Message ID for the signal attribute. */
      const char *name; /**< Signal name. */
      struct cdbc_attribute_value_variant
          value; /**< Value for signal attribute. */
    } sig;
    struct {
      const char *name; /**< Environment variable attribute name. */
      struct cdbc_attribute_value_variant
          value; /**< Value for environment variable attribute. */
    } env_var;
  };
};

/**
 * @brief Structure representing an attribute entry.
 */
struct cdbc_attribute_ent {
  struct cdbc_attribute_variant attr; /**< Attribute variant. */
};

/**
 * @brief Enumeration of value description types.
 */
enum cdbc_value_description_type {
  cdbc_value_description_type_signal,  /**< Value description for signals. */
  cdbc_value_description_type_env_var, /**< Value description for environment
                                          variables. */
};

/**
 * @brief Structure representing a value description.
 */
struct cdbc_value_description {
  enum cdbc_value_description_type choice; /**< Type of value description. */
  union {
    struct {
      uint32_t id;      /**< Message ID for the signal. */
      const char *name; /**< Signal name. */
      size_t num_descs;
      struct cdbc_value_encoding_description
          *descs; /**< Linked list of encoding descriptions. */
    } sig;
    struct {
      const char *name; /**< Environment variable name. */
      size_t num_descs;
      struct cdbc_value_encoding_description
          *descs; /**< Linked list of encoding descriptions. */
    } env_var;
  };
};

/**
 * @brief Structure representing a signal name.
 */
struct cdbc_signal_name {
  const char *name; /**< Signal name. */
};

/**
 * @brief Structure representing a signal group.
 */
struct cdbc_sig_group {
  uint32_t msg_id;  /**< Message ID associated with this group. */
  const char *name; /**< Name of the signal group. */
  uint64_t reps;    /**< Number of repetitions. */
  size_t num_signal_names;
  struct cdbc_signal_name
      *signal_names; /**< Linked list of signal names in the group. */
};

/**
 * @brief Structure representing a signal value type entry.
 */
struct cdbc_sig_valtype {
  uint32_t msg_id;      /**< Message ID for the signal. */
  const char *sig_name; /**< Signal name. */
  uint64_t value;       /**< Value associated with the signal. */
};

/**
 * @brief Structure representing a range.
 */
struct cdbc_range {
  uint32_t from; /**< Range start. */
  uint32_t to;   /**< Range end. */
};

/**
 * @brief Structure representing a signal multiplexer value.
 */
struct cdbc_signal_multiplexer_value {
  uint32_t msg_id;         /**< Message ID to which the signal belongs. */
  const char *sig_name;    /**< Signal name. */
  const char *switch_name; /**< Name of the multiplexer switch. */
  size_t num_ranges;
  struct cdbc_range *ranges; /**< Linked list of valid ranges. */
};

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
 * @brief Structure representing bus nodes.
 */
struct cdbc_bu_nodes {
  size_t num_nodes;
  struct cdbc_node *nodes; /**< Linked list of bus nodes. */
};

/**
 * @brief Structure representing version information.
 */
struct cdbc_version {
  const char *str; /**< Version string. */
};

/**
 * @brief Structure representing the entire network.
 */
struct cdbc_network {
  struct cdbc_version version;       /**< Version information. */
  int32_t new_symbols;               /**< Indicator for new symbols. */
  struct cdbc_bit_timing bit_timing; /**< Bit timing configuration. */
  size_t num_bu_nodes;
  struct cdbc_node *bu_nodes; /**< Linked list of bus nodes. */
  size_t num_val_tables;
  struct cdbc_value_table *val_tables; /**< Linked list of value tables. */
  size_t num_msgs;
  struct cdbc_message *msgs; /**< Linked list of messages. */
  size_t num_msg_trans;
  struct cdbc_message_transmitter
      *msg_trans; /**< Linked list of message transmitters. */
  size_t num_env_vars;
  struct cdbc_environment_variable
      *env_vars; /**< Linked list of environment variables. */
  size_t num_env_vars_data;
  struct cdbc_environment_variable_data
      *env_vars_data; /**< Linked list of environment variable data. */
  size_t num_sgtypes;
  struct cdbc_sgtype *sgtypes; /**< Linked list of signal group types. */
  size_t num_comments;
  struct cdbc_comment *comments; /**< Linked list of comments. */
  size_t num_attr_definitions;
  struct cdbc_attribute_definition
      *attr_definitions; /**< Linked list of attribute definitions. */
  size_t num_attr_defaults;
  struct cdbc_attribute_default
      *attr_defaults; /**< Linked list of default attribute values. */
  size_t num_attr_ents;
  struct cdbc_attribute_ent
      *attr_ents; /**< Linked list of attribute entries. */
  size_t num_val_descs;
  struct cdbc_value_description
      *val_descs; /**< Linked list of value descriptions. */
  size_t num_sig_groups;
  struct cdbc_sig_group *sig_groups; /**< Linked list of signal groups. */
  size_t num_sig_valtypes;
  struct cdbc_sig_valtype
      *sig_valtypes; /**< Linked list of signal value type entries. */
  size_t num_sig_mux_vals;
  struct cdbc_signal_multiplexer_value
      *sig_mux_vals; /**< Linked list of signal multiplexer values. */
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
  void (*on_network_begin)(void *ctx);
  void (*on_version)(void *ctx, struct cdbc_string version);
  void (*on_ns_begin)(void *ctx);
  void (*on_ns)(void *ctx, enum cdbc_token_type type);
  void (*on_ns_end)(void *ctx);
  void (*on_bs)(void *ctx, int valid, size_t baudrate, size_t btr1,
                size_t btr2);
  void (*on_bu_begin)(void *ctx);
  void (*on_node)(void *ctx, struct cdbc_string node);
  void (*on_bu_end)(void *ctx);
  void (*on_val_table_begin)(void *ctx, struct cdbc_string ident);
  void (*on_value_encoding_description)(void *ctx, uint64_t value,
                                        struct cdbc_string desc);
  void (*on_val_table_end)(void *ctx);
  void (*on_bo_begin)(void *ctx, uint32_t id, struct cdbc_string name,
                      uint8_t size, struct cdbc_string node);
  void (*on_bo_end)(void *ctx);
  void (*on_sg_begin)(void *ctx, struct cdbc_string name, char mux_indicator,
                      uint64_t mux_switch_value, uint64_t start_bit,
                      uint64_t bit_size, enum cdbc_byte_order byte_order,
                      enum cdbc_value_type value_type, double factor,
                      double offset, double minimum, double maximum,
                      struct cdbc_string unit);
  void (*on_sg_receiver)(void *ctx, struct cdbc_string receiver);
  void (*on_sg_end)(void *ctx);
  void (*on_bo_tx_bu_begin)(void *ctx, uint32_t message_id);
  void (*on_bo_tx_bu_transmitter)(void *ctx, struct cdbc_string transmitter);
  void (*on_bo_tx_bu_end)(void *ctx);
  void (*on_ev_begin)(void *ctx, struct cdbc_string name,
                      enum cdbc_env_var_type type, double minimum,
                      double maximum, struct cdbc_string unit, double init_val);
  void (*on_ev_access_node)(void *ctx, struct cdbc_string access_node);
  void (*on_ev_end)(void *ctx);
  void (*on_envvar_data)(void *ctx, struct cdbc_string name, uint64_t size);
  void (*on_sgtype)(void *ctx, struct cdbc_string name, uint64_t bit_size,
                    enum cdbc_byte_order byte_order,
                    enum cdbc_value_type value_type, double factor,
                    double offset, double minimum, double maximum,
                    double default_value, struct cdbc_string unit,
                    struct cdbc_string table_name);
  void (*on_cm_network)(void *ctx, struct cdbc_string comment);
  void (*on_cm_node)(void *ctx, struct cdbc_string node,
                     struct cdbc_string comment);
  void (*on_cm_message)(void *ctx, uint32_t id, struct cdbc_string comment);
  void (*on_cm_signal)(void *ctx, uint32_t id, struct cdbc_string name,
                       struct cdbc_string comment);
  void (*on_cm_env_var)(void *ctx, struct cdbc_string name,
                        struct cdbc_string comment);
  void (*on_ba_def_begin)(void *ctx, enum cdbc_object_type object_type,
                          struct cdbc_string name);
  void (*on_value_type_variant_int)(void *ctx, int64_t minimum,
                                    int64_t maximum);
  void (*on_value_type_variant_hex)(void *ctx, int64_t minimum,
                                    int64_t maximum);
  void (*on_value_type_variant_float)(void *ctx, double minimum,
                                      double maximum);
  void (*on_value_type_variant_string)(void *ctx);
  void (*on_value_type_variant_enum_begin)(void *ctx);
  void (*on_value_type_variant_enum)(void *ctx, struct cdbc_string enum_);
  void (*on_value_type_variant_enum_end)(void *ctx);
  void (*on_attribute_value_int)(void *ctx, int64_t value);
  void (*on_attribute_value_double)(void *ctx, double value);
  void (*on_attribute_value_string)(void *ctx, struct cdbc_string value);
  void (*on_ba_def_end)(void *ctx);
  void (*on_ba_def_def_rel_begin)(void *ctx, struct cdbc_string name);
  void (*on_ba_def_def_rel_end)(void *ctx);
  void (*on_ba_begin_network)(void *ctx, struct cdbc_string name);
  void (*on_ba_end_network)(void *ctx);
  void (*on_ba_begin_node)(void *ctx, struct cdbc_string name,
                           struct cdbc_string node_name);
  void (*on_ba_end_node)(void *ctx);
  void (*on_ba_begin_message)(void *ctx, struct cdbc_string name, uint32_t id);
  void (*on_ba_end_message)(void *ctx);
  void (*on_ba_begin_signal)(void *ctx, struct cdbc_string name, uint32_t id,
                             struct cdbc_string sig_name);
  void (*on_ba_end_signal)(void *ctx);
  void (*on_ba_begin_env_var)(void *ctx, struct cdbc_string name,
                              struct cdbc_string env_var_name);
  void (*on_val_begin_signal)(void *ctx, uint32_t id, struct cdbc_string name);
  void (*on_val_end_signal)(void *ctx);
  void (*on_val_begin_env_var)(void *ctx, struct cdbc_string name);
  void (*on_val_end_env_var)(void *ctx);
  void (*on_ba_end_env_var)(void *ctx);
  void (*on_sig_group_begin)(void *ctx, uint32_t id, struct cdbc_string name,
                             uint64_t reps);
  void (*on_signal_name)(void *ctx, struct cdbc_string name);
  void (*on_sig_group_end)(void *ctx);
  void (*on_sig_valtype)(void *ctx, uint32_t id, struct cdbc_string sig_name,
                         uint64_t value);
  void (*on_range)(void *ctx, uint32_t from, uint32_t to);
  void (*on_network_end)(void *ctx);
};

#ifdef __cplusplus
}
#endif
