#include <string.h>

#include <cdbc/cdbc.h>

static int cdbc_cmp_string(const struct cdbc_string *lhs,
                           const struct cdbc_string *rhs) {
  return lhs->len == rhs->len &&
         (lhs->len == 0 || memcmp(lhs->data, rhs->data, lhs->len) == 0);
}

static int cdbc_cmp_string_array(const struct cdbc_string_array *lhs,
                                 const struct cdbc_string_array *rhs) {
  if (lhs->size != rhs->size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->size; i++) {
    if (!cdbc_cmp_string(&CDBC_ARR_GET(*lhs, i), &CDBC_ARR_GET(*rhs, i))) {
      return 0;
    }
  }
  return 1;
}

static int cdbc_cmp_bit_timing(const struct cdbc_bit_timing *lhs,
                               const struct cdbc_bit_timing *rhs) {
  return memcmp(lhs, rhs, sizeof(struct cdbc_bit_timing)) == 0;
}

static int cdbc_cmp_value_encoding_description(
    const struct cdbc_value_encoding_description *lhs,
    const struct cdbc_value_encoding_description *rhs) {
  return lhs->value == rhs->value && cdbc_cmp_string(&lhs->desc, &rhs->desc);
}

static int cdbc_cmp_value_encoding_description_array(
    const struct cdbc_value_encoding_description_array *lhs,
    const struct cdbc_value_encoding_description_array *rhs) {
  if (lhs->size != rhs->size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->size; i++) {
    if (!cdbc_cmp_value_encoding_description(&CDBC_ARR_GET(*lhs, i),
                                             &CDBC_ARR_GET(*rhs, i))) {
      return 0;
    }
  }
  return 1;
}

static int cdbc_cmp_val_table(const struct cdbc_value_table *lhs,
                              const struct cdbc_value_table *rhs) {
  return cdbc_cmp_string(&lhs->name, &rhs->name) &&
         cdbc_cmp_value_encoding_description_array(&lhs->valdescs,
                                                    &rhs->valdescs);
}

static int cdbc_cmp_sig(const struct cdbc_signal *lhs,
                        const struct cdbc_signal *rhs) {
  return cdbc_cmp_string(&lhs->name, &rhs->name) &&
         lhs->mux_indicator == rhs->mux_indicator &&
         lhs->mux_switch_value == rhs->mux_switch_value &&
         lhs->is_multiplexor == rhs->is_multiplexor &&
         lhs->start_bit == rhs->start_bit && lhs->bit_size == rhs->bit_size &&
         lhs->byte_order == rhs->byte_order &&
         lhs->value_type == rhs->value_type && lhs->factor == rhs->factor &&
         lhs->offset == rhs->offset && lhs->minimum == rhs->minimum &&
         lhs->maximum == rhs->maximum &&
         cdbc_cmp_string(&lhs->unit, &rhs->unit) &&
         cdbc_cmp_string_array(&lhs->receivers, &rhs->receivers);
}

static int cdbc_cmp_msg(const struct cdbc_message *lhs,
                        const struct cdbc_message *rhs) {
  if (lhs->id != rhs->id || lhs->message_size != rhs->message_size ||
      !cdbc_cmp_string(&lhs->name, &rhs->name) ||
      !cdbc_cmp_string(&lhs->transmitter, &rhs->transmitter) ||
      lhs->sigs.size != rhs->sigs.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->sigs.size; i++) {
    if (!cdbc_cmp_sig(&CDBC_ARR_GET(lhs->sigs, i),
                      &CDBC_ARR_GET(rhs->sigs, i))) {
      return 0;
    }
  }
  return 1;
}

static int cdbc_cmp_msg_trans(const struct cdbc_message_transmitter *lhs,
                              const struct cdbc_message_transmitter *rhs) {
  return lhs->message_id == rhs->message_id &&
         cdbc_cmp_string_array(&lhs->transmitters, &rhs->transmitters);
}

static int cdbc_cmp_env_var(const struct cdbc_environment_variable *lhs,
                            const struct cdbc_environment_variable *rhs) {
  return cdbc_cmp_string(&lhs->name, &rhs->name) && lhs->type == rhs->type &&
         lhs->minimum == rhs->minimum && lhs->maximum == rhs->maximum &&
         cdbc_cmp_string(&lhs->unit, &rhs->unit) &&
         lhs->init_val == rhs->init_val && lhs->id == rhs->id &&
         lhs->access_type == rhs->access_type &&
         cdbc_cmp_string_array(&lhs->access_nodes, &rhs->access_nodes);
}

static int
cdbc_cmp_env_var_data(const struct cdbc_environment_variable_data *lhs,
                      const struct cdbc_environment_variable_data *rhs) {
  return cdbc_cmp_string(&lhs->name, &rhs->name) && lhs->size == rhs->size;
}

static int cdbc_cmp_sgtype(const struct cdbc_sgtype *lhs,
                           const struct cdbc_sgtype *rhs) {
  return cdbc_cmp_string(&lhs->name, &rhs->name) &&
         lhs->bit_size == rhs->bit_size && lhs->byte_order == rhs->byte_order &&
         lhs->value_type == rhs->value_type && lhs->factor == rhs->factor &&
         lhs->offset == rhs->offset && lhs->minimum == rhs->minimum &&
         lhs->maximum == rhs->maximum &&
         cdbc_cmp_string(&lhs->unit, &rhs->unit) &&
         lhs->default_value == rhs->default_value &&
         cdbc_cmp_string(&lhs->value_table_name, &rhs->value_table_name);
}

static int cdbc_cmp_comment(const struct cdbc_comment *lhs,
                            const struct cdbc_comment *rhs) {
  if (lhs->kind != rhs->kind) {
    return 0;
  }
  switch (lhs->kind) {
  case cdbc_comment_kind_network:
    return cdbc_cmp_string(&lhs->network.comment, &rhs->network.comment);
  case cdbc_comment_kind_node:
    return cdbc_cmp_string(&lhs->node.node_name, &rhs->node.node_name) &&
           cdbc_cmp_string(&lhs->node.comment, &rhs->node.comment);
  case cdbc_comment_kind_message:
    return lhs->message.message_id == rhs->message.message_id &&
           cdbc_cmp_string(&lhs->message.comment, &rhs->message.comment);
  case cdbc_comment_kind_signal:
    return lhs->signal.message_id == rhs->signal.message_id &&
           cdbc_cmp_string(&lhs->signal.signal_name,
                            &rhs->signal.signal_name) &&
           cdbc_cmp_string(&lhs->signal.comment, &rhs->signal.comment);
  case cdbc_comment_kind_env_var:
    return cdbc_cmp_string(&lhs->env_var.env_var_name,
                            &rhs->env_var.env_var_name) &&
           cdbc_cmp_string(&lhs->env_var.comment, &rhs->env_var.comment);
  }
  return 0;
}

static int cdbc_cmp_value_type_enum(const struct cdbc_value_type_enum *lhs,
                                    const struct cdbc_value_type_enum *rhs) {
  return cdbc_cmp_string(&lhs->value, &rhs->value);
}

static int
cdbc_cmp_value_type_variant(const struct cdbc_value_type_variant *lhs,
                            const struct cdbc_value_type_variant *rhs) {
  if (lhs->kind != rhs->kind) {
    return 0;
  }
  switch (lhs->kind) {
  case cdbc_value_type_variant_kind_int:
    return lhs->Int.minimum == rhs->Int.minimum &&
           lhs->Int.maximum == rhs->Int.maximum;
  case cdbc_value_type_variant_kind_hex:
    return lhs->Hex.minimum == rhs->Hex.minimum &&
           lhs->Hex.maximum == rhs->Hex.maximum;
  case cdbc_value_type_variant_kind_float:
    return lhs->Float.minimum == rhs->Float.minimum &&
           lhs->Float.maximum == rhs->Float.maximum;
  case cdbc_value_type_variant_kind_string:
    return 1;
  case cdbc_value_type_variant_kind_enum:
    if (lhs->Enum.enums.size != rhs->Enum.enums.size) {
      return 0;
    }
    for (size_t i = 0; i < lhs->Enum.enums.size; i++) {
      if (!cdbc_cmp_value_type_enum(&CDBC_ARR_GET(lhs->Enum.enums, i),
                                    &CDBC_ARR_GET(rhs->Enum.enums, i))) {
        return 0;
      }
    }
    return 1;
  }
  return 0;
}

static int
cdbc_cmp_attr_definition(const struct cdbc_attribute_definition *lhs,
                         const struct cdbc_attribute_definition *rhs) {
  return lhs->object_type == rhs->object_type &&
         cdbc_cmp_string(&lhs->name, &rhs->name) &&
         cdbc_cmp_value_type_variant(&lhs->value_type, &rhs->value_type);
}

static int cdbc_cmp_attribute_value_variant(
    const struct cdbc_attribute_value_variant *lhs,
    const struct cdbc_attribute_value_variant *rhs) {
  if (lhs->kind != rhs->kind) {
    return 0;
  }
  switch (lhs->kind) {
  case cdbc_attribute_value_kind_int:
    return lhs->Int == rhs->Int;
  case cdbc_attribute_value_kind_float:
    return lhs->Float == rhs->Float;
  case cdbc_attribute_value_kind_string:
    return cdbc_cmp_string(&lhs->String, &rhs->String);
  }
  return 0;
}

static int cdbc_cmp_attr_default(const struct cdbc_attribute_default *lhs,
                                 const struct cdbc_attribute_default *rhs) {
  return cdbc_cmp_string(&lhs->name, &rhs->name) &&
         cdbc_cmp_attribute_value_variant(&lhs->value, &rhs->value);
}

static int cdbc_cmp_attr_ent(const struct cdbc_attribute_ent *lhs,
                             const struct cdbc_attribute_ent *rhs) {
  if (!cdbc_cmp_string(&lhs->name, &rhs->name) || lhs->kind != rhs->kind) {
    return 0;
  }
  switch (lhs->kind) {
  case cdbc_attribute_ent_kind_network:
    return cdbc_cmp_attribute_value_variant(&lhs->network.value,
                                            &rhs->network.value);
  case cdbc_attribute_ent_kind_node:
    return cdbc_cmp_string(&lhs->node.name, &rhs->node.name) &&
           cdbc_cmp_attribute_value_variant(&lhs->node.value,
                                            &rhs->node.value);
  case cdbc_attribute_ent_kind_message:
    return lhs->message.id == rhs->message.id &&
           cdbc_cmp_attribute_value_variant(&lhs->message.value,
                                            &rhs->message.value);
  case cdbc_attribute_ent_kind_signal:
    return lhs->signal.id == rhs->signal.id &&
           cdbc_cmp_string(&lhs->signal.name, &rhs->signal.name) &&
           cdbc_cmp_attribute_value_variant(&lhs->signal.value,
                                            &rhs->signal.value);
  case cdbc_attribute_ent_kind_env_var:
    return cdbc_cmp_string(&lhs->env_var.name, &rhs->env_var.name) &&
           cdbc_cmp_attribute_value_variant(&lhs->env_var.value,
                                            &rhs->env_var.value);
  }
  return 0;
}

static int cdbc_cmp_attr_relation_definition(
    const struct cdbc_attribute_relation_definition *lhs,
    const struct cdbc_attribute_relation_definition *rhs) {
  return lhs->relation_kind == rhs->relation_kind &&
         cdbc_cmp_string(&lhs->name, &rhs->name) &&
         cdbc_cmp_value_type_variant(&lhs->value_type, &rhs->value_type);
}

static int
cdbc_cmp_attr_relation_ent(const struct cdbc_attribute_relation_ent *lhs,
                           const struct cdbc_attribute_relation_ent *rhs) {
  if (!cdbc_cmp_string(&lhs->name, &rhs->name) ||
      lhs->relation_kind != rhs->relation_kind ||
      !cdbc_cmp_string(&lhs->node_name, &rhs->node_name)) {
    return 0;
  }
  switch (lhs->relation_kind) {
  case cdbc_attribute_relation_kind_BU_SG_REL_:
    return lhs->sg.msg_id == rhs->sg.msg_id &&
           cdbc_cmp_string(&lhs->sg.sig_name, &rhs->sg.sig_name) &&
           cdbc_cmp_attribute_value_variant(&lhs->sg.value, &rhs->sg.value);
  case cdbc_attribute_relation_kind_BU_BO_REL_:
    return lhs->bo.msg_id == rhs->bo.msg_id &&
           cdbc_cmp_attribute_value_variant(&lhs->bo.value, &rhs->bo.value);
  case cdbc_attribute_relation_kind_BU_EV_REL_:
    return cdbc_cmp_string(&lhs->ev.name, &rhs->ev.name) &&
           cdbc_cmp_attribute_value_variant(&lhs->ev.value, &rhs->ev.value);
  }
  return 0;
}

static int cdbc_cmp_val_desc(const struct cdbc_value_description *lhs,
                             const struct cdbc_value_description *rhs) {
  if (lhs->kind != rhs->kind) {
    return 0;
  }
  switch (lhs->kind) {
  case cdbc_value_description_kind_signal:
    return lhs->signal.id == rhs->signal.id &&
           cdbc_cmp_string(&lhs->signal.name, &rhs->signal.name) &&
           cdbc_cmp_value_encoding_description_array(&lhs->signal.descs,
                                                      &rhs->signal.descs);
  case cdbc_value_description_kind_env_var:
    return cdbc_cmp_string(&lhs->env_var.name, &rhs->env_var.name) &&
           cdbc_cmp_value_encoding_description_array(&lhs->env_var.descs,
                                                      &rhs->env_var.descs);
  }
  return 0;
}

static int cdbc_cmp_sig_group(const struct cdbc_sig_group *lhs,
                              const struct cdbc_sig_group *rhs) {
  return lhs->msg_id == rhs->msg_id && cdbc_cmp_string(&lhs->name, &rhs->name) &&
         lhs->reps == rhs->reps &&
         cdbc_cmp_string_array(&lhs->signal_names, &rhs->signal_names);
}

static int cdbc_cmp_sig_valtype(const struct cdbc_sig_valtype *lhs,
                                const struct cdbc_sig_valtype *rhs) {
  return lhs->msg_id == rhs->msg_id &&
         cdbc_cmp_string(&lhs->sig_name, &rhs->sig_name) &&
         lhs->value == rhs->value;
}

static int cdbc_cmp_range(const struct cdbc_range *lhs,
                          const struct cdbc_range *rhs) {
  return lhs->from == rhs->from && lhs->to == rhs->to;
}

static int
cdbc_cmp_sig_mux_val(const struct cdbc_signal_multiplexer_value *lhs,
                     const struct cdbc_signal_multiplexer_value *rhs) {
  if (lhs->msg_id != rhs->msg_id ||
      !cdbc_cmp_string(&lhs->sig_name, &rhs->sig_name) ||
      !cdbc_cmp_string(&lhs->switch_name, &rhs->switch_name) ||
      lhs->ranges.size != rhs->ranges.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->ranges.size; i++) {
    if (!cdbc_cmp_range(&CDBC_ARR_GET(lhs->ranges, i),
                        &CDBC_ARR_GET(rhs->ranges, i))) {
      return 0;
    }
  }
  return 1;
}

int cdbc_cmp_network(const struct cdbc_network *lhs,
                     const struct cdbc_network *rhs) {
  if (!cdbc_cmp_string(&lhs->version, &rhs->version) ||
      lhs->new_symbols != rhs->new_symbols ||
      !cdbc_cmp_bit_timing(&lhs->bit_timing, &rhs->bit_timing) ||
      !cdbc_cmp_string_array(&lhs->bu_nodes, &rhs->bu_nodes)) {
    return 0;
  }

  if (lhs->value_tables.size != rhs->value_tables.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->value_tables.size; i++) {
    if (!cdbc_cmp_val_table(&CDBC_ARR_GET(lhs->value_tables, i),
                            &CDBC_ARR_GET(rhs->value_tables, i))) {
      return 0;
    }
  }

  if (lhs->msgs.size != rhs->msgs.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->msgs.size; i++) {
    if (!cdbc_cmp_msg(&CDBC_ARR_GET(lhs->msgs, i),
                      &CDBC_ARR_GET(rhs->msgs, i))) {
      return 0;
    }
  }

  if (lhs->msg_trans.size != rhs->msg_trans.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->msg_trans.size; i++) {
    if (!cdbc_cmp_msg_trans(&CDBC_ARR_GET(lhs->msg_trans, i),
                            &CDBC_ARR_GET(rhs->msg_trans, i))) {
      return 0;
    }
  }

  if (lhs->env_vars.size != rhs->env_vars.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->env_vars.size; i++) {
    if (!cdbc_cmp_env_var(&CDBC_ARR_GET(lhs->env_vars, i),
                          &CDBC_ARR_GET(rhs->env_vars, i))) {
      return 0;
    }
  }

  if (lhs->env_vars_data.size != rhs->env_vars_data.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->env_vars_data.size; i++) {
    if (!cdbc_cmp_env_var_data(&CDBC_ARR_GET(lhs->env_vars_data, i),
                              &CDBC_ARR_GET(rhs->env_vars_data, i))) {
      return 0;
    }
  }

  if (lhs->sgtypes.size != rhs->sgtypes.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->sgtypes.size; i++) {
    if (!cdbc_cmp_sgtype(&CDBC_ARR_GET(lhs->sgtypes, i),
                        &CDBC_ARR_GET(rhs->sgtypes, i))) {
      return 0;
    }
  }

  if (lhs->comments.size != rhs->comments.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->comments.size; i++) {
    if (!cdbc_cmp_comment(&CDBC_ARR_GET(lhs->comments, i),
                         &CDBC_ARR_GET(rhs->comments, i))) {
      return 0;
    }
  }

  if (lhs->attr_definitions.size != rhs->attr_definitions.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->attr_definitions.size; i++) {
    if (!cdbc_cmp_attr_definition(&CDBC_ARR_GET(lhs->attr_definitions, i),
                                 &CDBC_ARR_GET(rhs->attr_definitions, i))) {
      return 0;
    }
  }

  if (lhs->attr_defaults.size != rhs->attr_defaults.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->attr_defaults.size; i++) {
    if (!cdbc_cmp_attr_default(&CDBC_ARR_GET(lhs->attr_defaults, i),
                              &CDBC_ARR_GET(rhs->attr_defaults, i))) {
      return 0;
    }
  }

  if (lhs->attr_ents.size != rhs->attr_ents.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->attr_ents.size; i++) {
    if (!cdbc_cmp_attr_ent(&CDBC_ARR_GET(lhs->attr_ents, i),
                          &CDBC_ARR_GET(rhs->attr_ents, i))) {
      return 0;
    }
  }

  if (lhs->attr_relation_definitions.size !=
      rhs->attr_relation_definitions.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->attr_relation_definitions.size; i++) {
    if (!cdbc_cmp_attr_relation_definition(
            &CDBC_ARR_GET(lhs->attr_relation_definitions, i),
            &CDBC_ARR_GET(rhs->attr_relation_definitions, i))) {
      return 0;
    }
  }

  if (lhs->attr_relation_ents.size != rhs->attr_relation_ents.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->attr_relation_ents.size; i++) {
    if (!cdbc_cmp_attr_relation_ent(
            &CDBC_ARR_GET(lhs->attr_relation_ents, i),
            &CDBC_ARR_GET(rhs->attr_relation_ents, i))) {
      return 0;
    }
  }

  if (lhs->val_descs.size != rhs->val_descs.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->val_descs.size; i++) {
    if (!cdbc_cmp_val_desc(&CDBC_ARR_GET(lhs->val_descs, i),
                          &CDBC_ARR_GET(rhs->val_descs, i))) {
      return 0;
    }
  }

  if (lhs->sig_groups.size != rhs->sig_groups.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->sig_groups.size; i++) {
    if (!cdbc_cmp_sig_group(&CDBC_ARR_GET(lhs->sig_groups, i),
                           &CDBC_ARR_GET(rhs->sig_groups, i))) {
      return 0;
    }
  }

  if (lhs->sig_valtypes.size != rhs->sig_valtypes.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->sig_valtypes.size; i++) {
    if (!cdbc_cmp_sig_valtype(&CDBC_ARR_GET(lhs->sig_valtypes, i),
                             &CDBC_ARR_GET(rhs->sig_valtypes, i))) {
      return 0;
    }
  }

  if (lhs->sig_mux_vals.size != rhs->sig_mux_vals.size) {
    return 0;
  }
  for (size_t i = 0; i < lhs->sig_mux_vals.size; i++) {
    if (!cdbc_cmp_sig_mux_val(&CDBC_ARR_GET(lhs->sig_mux_vals, i),
                             &CDBC_ARR_GET(rhs->sig_mux_vals, i))) {
      return 0;
    }
  }

  return 1;
}
