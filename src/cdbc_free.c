#include <cdbc/cdbc.h>

static void free_value_table(struct cdbc_value_table *val_table) {
  CDBC_ARR_FREE(val_table->valdescs);
}

static void free_msg(struct cdbc_message *msg) {
  for (size_t i = 0; i < msg->sigs.size; i++) {
    CDBC_ARR_FREE(CDBC_ARR_GET(msg->sigs, i).receivers);
  }
  CDBC_ARR_FREE(msg->sigs);
}

static void free_msg_trans(struct cdbc_message_transmitter *msg_trans) {
  CDBC_ARR_FREE(msg_trans->transmitters);
}

static void free_env_var(struct cdbc_environment_variable *env_var) {
  CDBC_ARR_FREE(env_var->access_nodes);
}

static void free_value_type_variant(struct cdbc_value_type_variant *vtv) {
  if (vtv->kind == cdbc_value_type_variant_kind_enum) {
    CDBC_ARR_FREE(vtv->Enum.enums);
  }
}

static void
free_attribute_definition(struct cdbc_attribute_definition *attr_def) {
  free_value_type_variant(&attr_def->value_type);
}

static void free_attribute_relation_definition(
    struct cdbc_attribute_relation_definition *attr_def) {
  free_value_type_variant(&attr_def->value_type);
}

static void free_value_description(struct cdbc_value_description *val_desc) {
  switch (val_desc->kind) {
  case cdbc_value_description_kind_signal:
    CDBC_ARR_FREE(val_desc->signal.descs);
    break;
  case cdbc_value_description_kind_env_var:
    CDBC_ARR_FREE(val_desc->env_var.descs);
    break;
  }
}

static void free_sig_group(struct cdbc_sig_group *sig_group) {
  CDBC_ARR_FREE(sig_group->signal_names);
}

static void free_signal_multiplexer_value(
    struct cdbc_signal_multiplexer_value *sig_mux_val) {
  CDBC_ARR_FREE(sig_mux_val->ranges);
}

void cdbc_dbc_free(struct cdbc_network *net) {
  CDBC_ARR_FREE(net->bu_nodes);

  for (size_t i = 0; i < net->value_tables.size; i++) {
    free_value_table(&CDBC_ARR_GET(net->value_tables, i));
  }
  CDBC_ARR_FREE(net->value_tables);

  for (size_t i = 0; i < net->msgs.size; i++) {
    free_msg(&CDBC_ARR_GET(net->msgs, i));
  }
  CDBC_ARR_FREE(net->msgs);

  for (size_t i = 0; i < net->msg_trans.size; i++) {
    free_msg_trans(&CDBC_ARR_GET(net->msg_trans, i));
  }
  CDBC_ARR_FREE(net->msg_trans);

  for (size_t i = 0; i < net->env_vars.size; i++) {
    free_env_var(&CDBC_ARR_GET(net->env_vars, i));
  }
  CDBC_ARR_FREE(net->env_vars);

  CDBC_ARR_FREE(net->env_vars_data);
  CDBC_ARR_FREE(net->sgtypes);
  CDBC_ARR_FREE(net->comments);

  for (size_t i = 0; i < net->attr_definitions.size; i++) {
    free_attribute_definition(&CDBC_ARR_GET(net->attr_definitions, i));
  }
  CDBC_ARR_FREE(net->attr_definitions);

  CDBC_ARR_FREE(net->attr_defaults);
  CDBC_ARR_FREE(net->attr_ents);

  for (size_t i = 0; i < net->attr_relation_definitions.size; i++) {
    free_attribute_relation_definition(
        &CDBC_ARR_GET(net->attr_relation_definitions, i));
  }
  CDBC_ARR_FREE(net->attr_relation_definitions);

  CDBC_ARR_FREE(net->attr_relation_ents);

  for (size_t i = 0; i < net->val_descs.size; i++) {
    free_value_description(&CDBC_ARR_GET(net->val_descs, i));
  }
  CDBC_ARR_FREE(net->val_descs);

  for (size_t i = 0; i < net->sig_groups.size; i++) {
    free_sig_group(&CDBC_ARR_GET(net->sig_groups, i));
  }
  CDBC_ARR_FREE(net->sig_groups);

  CDBC_ARR_FREE(net->sig_valtypes);

  for (size_t i = 0; i < net->sig_mux_vals.size; i++) {
    free_signal_multiplexer_value(&CDBC_ARR_GET(net->sig_mux_vals, i));
  }
  CDBC_ARR_FREE(net->sig_mux_vals);
}
