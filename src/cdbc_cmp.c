#include <string.h>

#include <cdbc/cdbc.h>

static int cdbc_cmp_version(const struct cdbc_version *lhs,
                            const struct cdbc_version *rhs) {
  return strcmp(lhs->str, rhs->str) != 0;
}

static int cdbc_cmp_bit_timing(const struct cdbc_bit_timing *lhs,
                               const struct cdbc_bit_timing *rhs) {
  return memcmp(lhs, rhs, sizeof(struct cdbc_bit_timing)) != 0;
}

static int cdbc_cmp_node(const struct cdbc_node *lhs,
                         const struct cdbc_node *rhs) {
  return strcmp(lhs->name, rhs->name) != 0;
}

static int cdbc_cmp_value_encoding_description(
    const struct cdbc_value_encoding_description *lhs,
    const struct cdbc_value_encoding_description *rhs) {
  if (lhs->value != rhs->value) {
    return 0;
  }
  if (strcmp(lhs->desc, rhs->desc) != 0) {
    return 0;
  }
  return 1;
}

static int cdbc_cmp_val_table(const struct cdbc_value_table *lhs,
                              const struct cdbc_value_table *rhs) {
  if (strcmp(lhs->name, rhs->name) != 0) {
    return 0;
  }
  if (lhs->num_valdescs != rhs->num_valdescs) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_valdescs; i++) {
    if (!cdbc_cmp_value_encoding_description(&lhs->valdescs[i],
                                             &rhs->valdescs[i])) {
      return 0;
    }
  }
  return 1;
}

static int cdbc_cmp_sig(const struct cdbc_signal *lhs,
                        const struct cdbc_signal *rhs) {
  if (strcmp(lhs->name, rhs->name)) {
    return 0;
  }
  if (lhs->bit_size != rhs->bit_size) {
    return 0;
  }
  if (lhs->byte_order != rhs->byte_order) {
    return 0;
  }
  if (lhs->factor != rhs->factor) {
    return 0;
  }
  if (lhs->maximum != rhs->maximum) {
    return 0;
  }
  if (lhs->minimum != rhs->minimum) {
    return 0;
  }
  if (lhs->mux_indicator != rhs->mux_indicator) {
    return 0;
  }
  if (lhs->mux_switch_value != rhs->mux_switch_value) {
    return 0;
  }
  if (lhs->num_receivers != rhs->num_receivers) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_receivers; i++) {
    if (!cdbc_cmp_node(&lhs->receivers[i], &rhs->receivers[i])) {
      return 0;
    }
  }
  if (lhs->offset != rhs->offset) {
    return 0;
  }
  if (lhs->start_bit != rhs->start_bit) {
    return 0;
  }
  if (strcmp(lhs->unit, rhs->unit) != 0) {
    return 0;
  }
  if (lhs->value_type != rhs->value_type) {
    return 0;
  }
  return 1;
}

static int cdbc_cmp_msg(const struct cdbc_message *lhs,
                        const struct cdbc_message *rhs) {
  if (lhs->message_size != rhs->message_size) {
    return 0;
  }
  if (lhs->id != rhs->id) {
    return 0;
  }
  if (strcmp(lhs->name, rhs->name) != 0) {
    return 0;
  }
  if (lhs->num_sigs != rhs->num_sigs) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_sigs; i++) {
    if (!cdbc_cmp_sig(&lhs->sigs[i], &rhs->sigs[i])) {
      return 0;
    }
  }
  if (!cdbc_cmp_node(&lhs->transmitter, &rhs->transmitter)) {
    return 0;
  }
  return 1;
}

static int cdbc_cmp_msg_trans(const struct cdbc_message_transmitter *lhs,
                              const struct cdbc_message_transmitter *rhs) {
  if (lhs->message_id != rhs->message_id) {
    return 0;
  }
  if (lhs->num_transmitters != rhs->num_transmitters) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_transmitters; i++) {
    if (!cdbc_cmp_node(&lhs->transmitters[i], &rhs->transmitters[i])) {
      return 0;
    }
  }
  return 1;
}

static int cdbc_cmp_env_var(const struct cdbc_environment_variable *lhs,
                            const struct cdbc_environment_variable *rhs) {
  if (strcmp(lhs->name, rhs->name) != 0) {
    return 0;
  }
  if (lhs->type != rhs->type) {
    return 0;
  }
  if (lhs->minimum != rhs->minimum) {
    return 0;
  }
  if (lhs->maximum != rhs->maximum) {
    return 0;
  }
  if (strcmp(lhs->unit, rhs->unit) != 0) {
    return 0;
  }
  if (lhs->init_val != rhs->init_val) {
    return 0;
  }
  if (lhs->id != rhs->id) {
    return 0;
  }
  if (lhs->num_access_nodes != rhs->num_access_nodes) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_access_nodes; i++) {
    if (!cdbc_cmp_node(&lhs->access_nodes[i], &rhs->access_nodes[i])) {
      return 0;
    }
  }
  return 1;
}

static int
cdbc_cmp_env_var_data(const struct cdbc_environment_variable_data *lhs,
                      const struct cdbc_environment_variable_data *rhs) {
  if (strcmp(lhs->name, rhs->name) != 0) {
    return 0;
  }
  if (lhs->size != rhs->size) {
    return 0;
  }
  return 1;
}

static int cdbc_cmp_sgtype(const struct cdbc_sgtype *lhs,
                           const struct cdbc_sgtype *rhs) {
  if (strcmp(lhs->name, rhs->name) != 0) {
    return 0;
  }
  if (lhs->bit_size != rhs->bit_size) {
    return 0;
  }
  if (lhs->byte_order != rhs->byte_order) {
    return 0;
  }
  if (lhs->value_type != rhs->value_type) {
    return 0;
  }
  if (lhs->factor != rhs->factor) {
    return 0;
  }
  if (lhs->offset != rhs->offset) {
    return 0;
  }
  if (lhs->minimum != rhs->minimum) {
    return 0;
  }
  if (lhs->maximum != rhs->maximum) {
    return 0;
  }
  if (strcmp(lhs->unit, rhs->unit) != 0) {
    return 0;
  }
  if (lhs->default_value != rhs->default_value) {
    return 0;
  }
  if (strcmp(lhs->value_table_name, rhs->value_table_name) != 0) {
    return 0;
  }
  return 1;
}

static int cdbc_cmp_comment(const struct cdbc_comment *lhs,
                            const struct cdbc_comment *rhs) {
  if (lhs->choice != rhs->choice) {
    return 0;
  }
  switch (lhs->choice) {
  case cdbc_comment_type_network:
    if (strcmp(lhs->network.comment, rhs->network.comment) != 0) {
      return 0;
    }
    break;
  case cdbc_comment_type_node:
    if (strcmp(lhs->node.node_name, rhs->node.node_name) != 0) {
      return 0;
    }
    if (strcmp(lhs->node.comment, rhs->node.comment) != 0) {
      return 0;
    }
    break;
  case cdbc_comment_type_message:
    if (lhs->message.message_id != rhs->message.message_id) {
      return 0;
    }
    if (strcmp(lhs->message.comment, rhs->message.comment) != 0) {
      return 0;
    }
    break;
  case cdbc_comment_type_signal:
    if (lhs->signal.message_id != rhs->signal.message_id) {
      return 0;
    }
    if (strcmp(lhs->signal.signal_name, rhs->signal.signal_name) != 0) {
      return 0;
    }
    if (strcmp(lhs->signal.comment, rhs->signal.comment) != 0) {
      return 0;
    }
    break;
  case cdbc_comment_type_env_var:
    if (strcmp(lhs->env_var.env_var_name, rhs->env_var.env_var_name) != 0) {
      return 0;
    }
    if (strcmp(lhs->env_var.comment, rhs->env_var.comment) != 0) {
      return 0;
    }
    break;
  }
  return 1;
}

static int cdbc_cmp_value_type_enum(const struct cdbc_value_type_enum *lhs,
                                    const struct cdbc_value_type_enum *rhs) {
  if (strcmp(lhs->value, rhs->value) != 0) {
    return 0;
  }
  return 1;
}

static int
cdbc_cmp_value_type_variant(const struct cdbc_value_type_variant *lhs,
                            const struct cdbc_value_type_variant *rhs) {
  if (lhs->choice != rhs->choice) {
    return 0;
  }
  switch (lhs->choice) {
  case cdbc_attribute_definition_value_type_int:
    if (lhs->Int.minimum != rhs->Int.minimum) {
      return 0;
    }
    if (lhs->Int.maximum != rhs->Int.maximum) {
      return 0;
    }
    break;
  case cdbc_attribute_definition_value_type_hex:
    if (lhs->Hex.minimum != rhs->Hex.minimum) {
      return 0;
    }
    if (lhs->Hex.maximum != rhs->Hex.maximum) {
      return 0;
    }
    break;
  case cdbc_attribute_definition_value_type_float:
    if (lhs->Float.minimum != rhs->Float.minimum) {
      return 0;
    }
    if (lhs->Float.maximum != rhs->Float.maximum) {
      return 0;
    }
    break;
  case cdbc_attribute_definition_value_type_string:
    break;
  case cdbc_attribute_definition_value_type_enum:
    if (lhs->Enum.num_enums != rhs->Enum.num_enums) {
      return 0;
    }
    for (size_t i = 0; i < lhs->Enum.num_enums; i++) {
      if (!cdbc_cmp_value_type_enum(&lhs->Enum.enums[i], &rhs->Enum.enums[i])) {
        return 0;
      }
    }
    break;
  }

  return 1;
}

static int
cdbc_cmp_attr_definition(const struct cdbc_attribute_definition *lhs,
                         const struct cdbc_attribute_definition *rhs) {
  if (lhs->object_type != rhs->object_type) {
    return 0;
  }
  if (strcmp(lhs->name, rhs->name) != 0) {
    return 0;
  }
  if (!cdbc_cmp_value_type_variant(&lhs->value_type, &rhs->value_type)) {
    return 0;
  }
  return 1;
}

static int cdbc_cmp_attribute_value_variant(
    const struct cdbc_attribute_value_variant *lhs,
    const struct cdbc_attribute_value_variant *rhs) {
  if (lhs->choice != rhs->choice) {
    return 0;
  }
  switch (lhs->choice) {
  case cdbc_attribute_value_type_int:
    if (lhs->i64 != rhs->i64) {
      return 0;
    }
    break;
  case cdbc_attribute_value_type_float:
    if (lhs->d != rhs->d) {
      return 0;
    }
    break;
  case cdbc_attribute_value_type_string:
    if (strcmp(lhs->str, rhs->str)) {
      return 0;
    }
    break;
  }
  return 1;
}

static int cdbc_cmp_attr_default(const struct cdbc_attribute_default *lhs,
                                 const struct cdbc_attribute_default *rhs) {
  if (strcmp(lhs->name, rhs->name) != 0) {
    return 0;
  }
  if (!cdbc_cmp_attribute_value_variant(&lhs->value, &rhs->value)) {
    return 0;
  }
  return 1;
}

static int
cdbc_cmp_attribute_varinat(const struct cdbc_attribute_variant *lhs,
                           const struct cdbc_attribute_variant *rhs) {
  if (strcmp(lhs->name, rhs->name) != 0) {
    return 0;
  }
  if (lhs->choice != rhs->choice) {
    return 0;
  }
  switch (lhs->choice) {
  case cdbc_attribute_type_network:
    if (!cdbc_cmp_attribute_value_variant(&lhs->network.value,
                                          &rhs->network.value)) {
      return 0;
    }
    break;
  case cdbc_attribute_type_node:
    if (strcmp(lhs->node.name, rhs->node.name) != 0) {
      return 0;
    }
    if (!cdbc_cmp_attribute_value_variant(&lhs->node.value, &rhs->node.value)) {
      return 0;
    }
    break;
  case cdbc_attribute_type_msg:
    if (lhs->msg.id != rhs->msg.id) {
      return 0;
    }
    if (!cdbc_cmp_attribute_value_variant(&lhs->msg.value, &rhs->msg.value)) {
      return 0;
    }
    break;
  case cdbc_attribute_type_sig:
    if (lhs->sig.id != rhs->sig.id) {
      return 0;
    }
    if (strcmp(lhs->sig.name, rhs->sig.name) != 0) {
      return 0;
    }
    if (!cdbc_cmp_attribute_value_variant(&lhs->sig.value, &rhs->sig.value)) {
      return 0;
    }
    break;
  case cdbc_attribute_type_env_var:
    if (strcmp(lhs->env_var.name, rhs->env_var.name) != 0) {
      return 0;
    }
    if (!cdbc_cmp_attribute_value_variant(&lhs->env_var.value,
                                          &rhs->env_var.value)) {
      return 0;
    }
    break;
  }
  return 1;
}

static int cdbc_cmp_attr_ent(const struct cdbc_attribute_ent *lhs,
                             const struct cdbc_attribute_ent *rhs) {
  if (!cdbc_cmp_attribute_varinat(&lhs->attr, &rhs->attr)) {
    return 0;
  }
  return 1;
}
static int cdbc_cmp_val_desc(const struct cdbc_value_description *lhs,
                             const struct cdbc_value_description *rhs) {
  if (lhs->choice != rhs->choice) {
    return 0;
  }
  switch (lhs->choice) {
  case cdbc_value_description_type_signal:
    if (lhs->sig.id != rhs->sig.id) {
      return 0;
    }
    if (strcmp(lhs->sig.name, rhs->sig.name) != 0) {
      return 0;
    }
    if (lhs->sig.num_descs != rhs->sig.num_descs) {
      return 0;
    }
    for (size_t i = 0; i < lhs->sig.num_descs; i++) {
      if (!cdbc_cmp_value_encoding_description(&lhs->sig.descs[i],
                                               &lhs->sig.descs[i])) {
        return 0;
      }
    }
    break;
  case cdbc_value_description_type_env_var:
    if (strcmp(lhs->env_var.name, rhs->env_var.name) != 0) {
      return 0;
    }
    if (lhs->env_var.num_descs != rhs->env_var.num_descs) {
      return 0;
    }
    for (size_t i = 0; i < lhs->sig.num_descs; i++) {
      if (!cdbc_cmp_value_encoding_description(&lhs->env_var.descs[i],
                                               &lhs->env_var.descs[i])) {
        return 0;
      }
    }
    break;
  }
  return 1;
}

static int cdbc_cmp_sig_group(const struct cdbc_sig_group *lhs,
                              const struct cdbc_sig_group *rhs) {
  if (lhs->msg_id != rhs->msg_id) {
    return 0;
  }
  if (strcmp(lhs->name, rhs->name) != 0) {
    return 0;
  }
  if (lhs->reps != rhs->reps) {
    return 0;
  }
  if (lhs->num_signal_names != rhs->num_signal_names) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_signal_names; i++) {
    if (strcmp(lhs->signal_names[i].name, rhs->signal_names[i].name) != 0) {
      return 0;
    }
  }
  return 1;
}

static int cdbc_cmp_sig_valtype(const struct cdbc_sig_valtype *lhs,
                                const struct cdbc_sig_valtype *rhs) {
  if (lhs->msg_id != rhs->msg_id) {
    return 0;
  }
  if (strcmp(lhs->sig_name, rhs->sig_name) != 0) {
    return 0;
  }
  if (lhs->value != rhs->value) {
    return 0;
  }
  return 1;
}

static int cdbc_cmp_range(const struct cdbc_range *lhs,
                          const struct cdbc_range *rhs) {
  if (lhs->from != rhs->from) {
    return 0;
  }
  if (lhs->to != rhs->to) {
    return 0;
  }
  return 1;
}

static int
cdbc_cmp_sig_mux_val(const struct cdbc_signal_multiplexer_value *lhs,
                     const struct cdbc_signal_multiplexer_value *rhs) {
  if (lhs->msg_id != rhs->msg_id) {
    return 0;
  }
  if (strcmp(lhs->sig_name, rhs->sig_name) != 0) {
    return 0;
  }
  if (strcmp(lhs->switch_name, rhs->switch_name) != 0) {
    return 0;
  }
  if (lhs->num_ranges != rhs->num_ranges) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_ranges; i++) {
    if (!cdbc_cmp_range(&lhs->ranges[i], &rhs->ranges[i])) {
      return 0;
    }
  }
  return 1;
}

int cdbc_cmp_network(const struct cdbc_network *lhs,
                     const struct cdbc_network *rhs) {
  if (!cdbc_cmp_version(&lhs->version, &rhs->version)) {
    return 0;
  }
  if (lhs->new_symbols != rhs->new_symbols) {
    return 0;
  }
  if (!cdbc_cmp_bit_timing(&lhs->bit_timing, &rhs->bit_timing)) {
    return 0;
  }
  if (lhs->num_bu_nodes != rhs->num_bu_nodes) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_bu_nodes; i++) {
    if (!cdbc_cmp_node(&lhs->bu_nodes[i], &rhs->bu_nodes[i])) {
      return 0;
    }
  }
  if (lhs->num_val_tables != rhs->num_val_tables) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_val_tables; i++) {
    if (!cdbc_cmp_val_table(&lhs->val_tables[i], &rhs->val_tables[i])) {
      return 0;
    }
  }
  if (lhs->num_msgs != rhs->num_msgs) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_msgs; i++) {
    if (!cdbc_cmp_msg(&lhs->msgs[i], &rhs->msgs[i])) {
      return 0;
    }
  }
  if (lhs->num_msg_trans != rhs->num_msg_trans) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_msg_trans; i++) {
    if (!cdbc_cmp_msg_trans(&lhs->msg_trans[i], &rhs->msg_trans[i])) {
      return 0;
    }
  }
  if (lhs->num_env_vars != rhs->num_env_vars) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_env_vars; i++) {
    if (!cdbc_cmp_env_var(&lhs->env_vars[i], &rhs->env_vars[i])) {
      return 0;
    }
  }
  if (lhs->num_env_vars_data != rhs->num_env_vars_data) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_env_vars_data; i++) {
    if (!cdbc_cmp_env_var_data(&lhs->env_vars_data[i],
                               &rhs->env_vars_data[i])) {
      return 0;
    }
  }
  if (lhs->num_sgtypes != rhs->num_sgtypes) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_sgtypes; i++) {
    if (!cdbc_cmp_sgtype(&lhs->sgtypes[i], &rhs->sgtypes[i])) {
      return 0;
    }
  }
  if (lhs->num_comments != rhs->num_comments) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_comments; i++) {
    if (!cdbc_cmp_comment(&lhs->comments[i], &rhs->comments[i])) {
      return 0;
    }
  }
  if (lhs->num_attr_definitions != rhs->num_attr_definitions) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_attr_definitions; i++) {
    if (!cdbc_cmp_attr_definition(&lhs->attr_definitions[i],
                                  &rhs->attr_definitions[i])) {
      return 0;
    }
  }
  if (lhs->num_attr_defaults != rhs->num_attr_defaults) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_attr_defaults; i++) {
    if (!cdbc_cmp_attr_default(&lhs->attr_defaults[i],
                               &rhs->attr_defaults[i])) {
      return 0;
    }
  }
  if (lhs->num_attr_ents != rhs->num_attr_ents) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_attr_ents; i++) {
    if (!cdbc_cmp_attr_ent(&lhs->attr_ents[i], &rhs->attr_ents[i])) {
      return 0;
    }
  }
  if (lhs->num_val_descs != rhs->num_val_descs) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_val_descs; i++) {
    if (!cdbc_cmp_val_desc(&lhs->val_descs[i], &rhs->val_descs[i])) {
      return 0;
    }
  }
  if (lhs->num_sig_groups != rhs->num_sig_groups) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_sig_groups; i++) {
    if (!cdbc_cmp_sig_group(&lhs->sig_groups[i], &rhs->sig_groups[i])) {
      return 0;
    }
  }
  if (lhs->num_sig_valtypes != rhs->num_sig_valtypes) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_sig_valtypes; i++) {
    if (!cdbc_cmp_sig_valtype(&lhs->sig_valtypes[i], &rhs->sig_valtypes[i])) {
      return 0;
    }
  }
  if (lhs->num_sig_mux_vals != rhs->num_sig_mux_vals) {
    return 0;
  }
  for (size_t i = 0; i < lhs->num_sig_mux_vals; i++) {
    if (!cdbc_cmp_sig_mux_val(&lhs->sig_mux_vals[i], &rhs->sig_mux_vals[i])) {
      return 0;
    }
  }
  return 1;
}
