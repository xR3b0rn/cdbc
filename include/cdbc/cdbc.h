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

  cdbc_TOO_MANY_SIGNALS,          /**< Error: Too many signals */
  cdbc_TOO_MANY_MSG_TRANSMITTERS, /**< Error: Too many message transmitters */
  cdbc_TOO_MANY_SIG_RECEIVERS,    /**< Error: Too many signal receivers */
  cdbc_TOO_MANY_ENV_VAR_ACCESS_NODES, /**< Error: Too many environment variable
                                         access nodes */
  cdbc_TOO_MANY_ATTRIBUTE_DEFINITION_ENUMS /**< Error: Too many attribute
                                              definition enums */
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
  uint64_t value; /**< Encoded value. */
  char *desc;     /**< Description of the encoding. */
  struct cdbc_value_encoding_description
      *next; /**< Next encoding description in the list. */
};

/**
 * @brief Structure representing a table of value encodings.
 */
struct cdbc_value_table {
  char *name; /**< Name of the value table. */
  struct cdbc_value_encoding_description
      *valdescs; /**< Linked list of value encoding descriptions. */
  struct cdbc_value_table *next; /**< Next value table in the list. */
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
  char *name; /**< Name of the node. */
};

/**
 * @brief Structure representing a linked list of nodes.
 */
struct cdbc_nodes {
  struct cdbc_node node;   /**< Node information. */
  struct cdbc_nodes *next; /**< Next node in the list. */
};

/**
 * @brief Structure representing a signal.
 */
struct cdbc_signal {
  char *name;                      /**< Name of the signal. */
  char mux_indicator;              /**< Multiplexer indicator flag. */
  uint64_t mux_switch_value;       /**< Multiplexer switch value. */
  uint64_t start_bit;              /**< Start bit position of the signal. */
  uint64_t bit_size;               /**< Bit size of the signal. */
  enum cdbc_byte_order byte_order; /**< Byte order of the signal. */
  enum cdbc_value_type value_type; /**< Value type of the signal. */
  double factor;  /**< Scaling factor applied to the signal value. */
  double offset;  /**< Offset applied to the scaled value. */
  double minimum; /**< Minimum valid value. */
  double maximum; /**< Maximum valid value. */
  char *unit;     /**< Unit of the signal. */
  struct cdbc_nodes *receivers; /**< Linked list of receiver nodes. */
  struct cdbc_signal *next;     /**< Next signal in the list. */
};

/**
 * @brief Structure representing a message.
 */
struct cdbc_message {
  uint32_t id;                  /**< Message identifier. */
  char *name;                   /**< Name of the message. */
  uint8_t message_size;         /**< Size of the message in bytes. */
  struct cdbc_node transmitter; /**< Transmitter node information. */
  struct cdbc_signal *sigs;     /**< Linked list of signals in the message. */
  struct cdbc_message *next;    /**< Next message in the list. */
};

/**
 * @brief Structure representing message transmitter information.
 */
struct cdbc_message_transmitter {
  uint32_t message_id;             /**< Message identifier. */
  struct cdbc_nodes *transmitters; /**< Linked list of transmitter nodes. */
  struct cdbc_message_transmitter *next; /**< Next transmitter entry. */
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
  char *name;                  /**< Name of the environment variable. */
  enum cdbc_env_var_type type; /**< Data type of the variable. */
  double minimum;              /**< Minimum allowed value. */
  double maximum;              /**< Maximum allowed value. */
  char *unit;                  /**< Unit, if applicable. */
  double init_val;             /**< Initial value of the variable. */
  uint32_t id;                 /**< Unique identifier. */
  enum cdbc_env_var_access_type
      access_type; /**< Access type of the variable. */
  struct cdbc_nodes
      access_nodes; /**< Nodes that have access to this variable. */
  struct cdbc_environment_variable
      *next; /**< Next environment variable in the list. */
};

/**
 * @brief Structure representing environment variable data.
 */
struct cdbc_environment_variable_data {
  char *name;    /**< Name of the environment variable data. */
  uint64_t size; /**< Size of the data. */
  struct cdbc_environment_variable_data *next; /**< Next data entry. */
};

/**
 * @brief Structure representing a signal group type.
 */
struct cdbc_sgtype {
  char *name;                      /**< Name of the signal group type. */
  uint64_t bit_size;               /**< Bit size of the group type. */
  enum cdbc_byte_order byte_order; /**< Byte order of the group. */
  enum cdbc_value_type value_type; /**< Value type of the group. */
  double factor;                   /**< Scaling factor for the values. */
  double offset;                   /**< Offset for the values. */
  double minimum;                  /**< Minimum valid value. */
  double maximum;                  /**< Maximum valid value. */
  char *unit;                      /**< Unit for the values. */
  double default_value;            /**< Default value. */
  char *value_table_name;          /**< Name of the associated value table. */
  struct cdbc_sgtype *next;        /**< Next signal group type in the list. */
};

/**
 * @brief Enumeration of comment types.
 */
enum cdbc_comment_type {
  cdbc_comment_type_network, /**< Comment that applies to the network. */
  cdbc_comment_type_node,    /**< Comment for a specific node. */
  cdbc_comment_type_message, /**< Comment for a message. */
  cdbc_comment_type_signal,  /**< Comment for a signal. */
  cdbc_comment_type_env_var, /**< Comment for an environment variable. */
};

/**
 * @brief Structure representing a comment.
 */
struct cdbc_comment {
  enum cdbc_comment_type choice; /**< Type of comment. */
  union {
    struct {
      char *comment; /**< Network comment text. */
    } network;
    struct {
      char *node_name; /**< Name of the node for the comment. */
      char *comment;   /**< Node comment text. */
    } node;
    struct {
      uint32_t message_id; /**< Message ID for which the comment applies. */
      char *comment;       /**< Message comment text. */
    } message;
    struct {
      uint32_t message_id; /**< Message ID of the signal. */
      char *signal_name;   /**< Name of the signal. */
      char *comment;       /**< Signal comment text. */
    } signal;
    struct {
      char *env_var_name; /**< Environment variable name. */
      char *comment;      /**< Environment variable comment text. */
    } env_var;
  };
  struct cdbc_comment *next; /**< Next comment in the list. */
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
struct value_type_enum {
  char *value;                  /**< Enum value as a string. */
  struct value_type_enum *next; /**< Next enum value in the list. */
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
    struct value_type_enum *Enum; /**< Linked list of enum values. */
  };
};

/**
 * @brief Structure representing an attribute definition.
 */
struct cdbc_attribute_definition {
  enum cdbc_object_type
      object_type; /**< Object type to which the attribute applies. */
  char *name;      /**< Name of the attribute. */
  struct cdbc_value_type_variant
      value_type; /**< Attribute value type information. */
  struct cdbc_attribute_definition
      *next; /**< Next attribute definition in the list. */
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
    int64_t i64; /**< Integer value. */
    double d;    /**< Floating point value. */
    char *str;   /**< String value. */
  };
};

/**
 * @brief Structure representing a default attribute value.
 */
struct cdbc_attribute_default {
  char *name;                                /**< Name of the attribute. */
  struct cdbc_attribute_value_variant value; /**< Default value. */
  struct cdbc_attribute_default
      *next; /**< Next default attribute in the list. */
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
  char *name;                      /**< Name of the attribute. */
  enum cdbc_attribute_type choice; /**< Type of attribute. */
  union {
    struct {
      struct cdbc_attribute_value_variant
          value; /**< Value for network attribute. */
    } network;
    struct {
      char *name; /**< Node attribute name. */
      struct cdbc_attribute_value_variant
          value; /**< Value for node attribute. */
    } node;
    struct {
      uint32_t id; /**< Message ID for the attribute. */
      struct cdbc_attribute_value_variant
          value; /**< Value for message attribute. */
    } msg;
    struct {
      uint32_t id; /**< Message ID for the signal attribute. */
      char *name;  /**< Signal name. */
      struct cdbc_attribute_value_variant
          value; /**< Value for signal attribute. */
    } sig;
    struct {
      char *name; /**< Environment variable attribute name. */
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
  struct cdbc_attribute_ent *next;    /**< Next attribute entry in the list. */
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
      uint32_t id; /**< Message ID for the signal. */
      char *name;  /**< Signal name. */
      struct cdbc_value_encoding_description
          *desc; /**< Linked list of encoding descriptions. */
    } sig;
    struct {
      char *name; /**< Environment variable name. */
      struct cdbc_value_encoding_description
          *desc; /**< Linked list of encoding descriptions. */
    } env_var;
  };
  struct cdbc_value_description
      *next; /**< Next value description in the list. */
};

/**
 * @brief Structure representing a signal name.
 */
struct cdbc_signal_name {
  char *name;                    /**< Signal name. */
  struct cdbc_signal_name *next; /**< Next signal name in the list. */
};

/**
 * @brief Structure representing a signal group.
 */
struct cdbc_sig_group {
  uint32_t msg_id; /**< Message ID associated with this group. */
  char *name;      /**< Name of the signal group. */
  uint64_t reps;   /**< Number of repetitions. */
  struct cdbc_signal_name
      *signal_names;           /**< Linked list of signal names in the group. */
  struct cdbc_sig_group *next; /**< Next signal group in the list. */
};

/**
 * @brief Structure representing a signal value type entry.
 */
struct cdbc_sig_valtype {
  uint32_t msg_id;               /**< Message ID for the signal. */
  char *sig_name;                /**< Signal name. */
  uint64_t value;                /**< Value associated with the signal. */
  struct cdbc_sig_valtype *next; /**< Next signal value type entry. */
};

/**
 * @brief Structure representing a range.
 */
struct cdbc_range {
  uint32_t from;           /**< Range start. */
  uint32_t to;             /**< Range end. */
  struct cdbc_range *next; /**< Next range in the list. */
};

/**
 * @brief Structure representing a signal multiplexer value.
 */
struct cdbc_signal_multiplexer_value {
  uint32_t msg_id;           /**< Message ID to which the signal belongs. */
  char *sig_name;            /**< Signal name. */
  char *switch_name;         /**< Name of the multiplexer switch. */
  struct cdbc_range *ranges; /**< Linked list of valid ranges. */
  struct cdbc_signal_multiplexer_value
      *next; /**< Next multiplexer value entry. */
};

/**
 * @brief Structure representing the result of a parse operation.
 */
struct cdbc_result {
  int res;       /**< Result code (0 for success, non-zero for error). */
  size_t lineno; /**< Line number where the result applies. */
  size_t colno;  /**< Column number where the result applies. */
};

/**
 * @brief Structure representing bus nodes.
 */
struct cdbc_bu_nodes {
  struct cdbc_nodes *nodes; /**< Linked list of bus nodes. */
};

/**
 * @brief Structure representing version information.
 */
struct cdbc_version {
  char *version; /**< Version string. */
};

/**
 * @brief Structure representing the entire network.
 */
struct cdbc_network {
  struct cdbc_version version;         /**< Version information. */
  int32_t new_symbols;                 /**< Indicator for new symbols. */
  struct cdbc_bit_timing bit_timing;   /**< Bit timing configuration. */
  struct cdbc_bu_nodes bu_nodes;       /**< Bus nodes. */
  struct cdbc_value_table *val_tables; /**< Linked list of value tables. */
  struct cdbc_message *msgs;           /**< Linked list of messages. */
  struct cdbc_message_transmitter
      *msg_trans; /**< Linked list of message transmitters. */
  struct cdbc_environment_variable
      *env_vars; /**< Linked list of environment variables. */
  struct cdbc_environment_variable_data
      *env_vars_data;          /**< Linked list of environment variable data. */
  struct cdbc_sgtype *sgtypes; /**< Linked list of signal group types. */
  struct cdbc_comment *comments; /**< Linked list of comments. */
  struct cdbc_attribute_definition
      *attr_definitions; /**< Linked list of attribute definitions. */
  struct cdbc_attribute_default
      *attr_defaults; /**< Linked list of default attribute values. */
  struct cdbc_attribute_ent
      *attr_ents; /**< Linked list of attribute entries. */
  struct cdbc_value_description
      *val_descs;                    /**< Linked list of value descriptions. */
  struct cdbc_sig_group *sig_groups; /**< Linked list of signal groups. */
  struct cdbc_sig_valtype
      *sig_valtypes; /**< Linked list of signal value type entries. */
  struct cdbc_signal_multiplexer_value
      *sig_mux_vals; /**< Linked list of signal multiplexer values. */
};

/**
 * @brief Parses DBC data from a memory buffer.
 *
 * @param str Pointer to a null-terminated string containing DBC data.
 * @param net Pointer to the network structure to populate.
 * @param res Pointer to the result structure to store parse details.
 * @return int 0 on success, non-zero error code on failure.
 */
int cdbc_dbc_from_memory(const char *str, struct cdbc_network *net,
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
const char *cdbc_strerror(int code);

#ifdef __cplusplus
}
#endif
