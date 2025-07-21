#include <stdlib.h>

#include <cdbc/cdbc.h>

static void free_value_encoding_description(
    struct cdbc_value_encoding_description *valdesc) {
  free((void *)valdesc->desc);
}

static void free_value_table(struct cdbc_value_table *val_table) {
  free((void *)val_table->name);
  for (size_t i = 0; i < val_table->num_valdescs; i++) {
    free_value_encoding_description(&val_table->valdescs[i]);
  }
  free(val_table->valdescs);
}

static void free_node(struct cdbc_node *node) { free((void *)node->name); }

static void free_sig(struct cdbc_signal *sig) {
  free((void *)sig->name);
  free((void *)sig->unit);
  for (size_t i = 0; i < sig->num_receivers; i++) {
    free_node(&sig->receivers[i]);
  }
  free(sig->receivers);
}

static void free_msg(struct cdbc_message *msg) {
  free((void *)msg->name);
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

  free((void *)env_var->name);
  free((void *)env_var->unit);
  for (size_t i = 0; i < env_var->num_access_nodes; i++) {
    free_node(&env_var->access_nodes[i]);
  }
  free(env_var->access_nodes);
}

static void
free_env_vars_data(struct cdbc_environment_variable_data *env_vars_data) {
  free((void *)env_vars_data->name);
}

static void free_sgtype(struct cdbc_sgtype *sgtype) {
  free((void *)sgtype->name);
  free((void *)sgtype->unit);
  free((void *)sgtype->value_table_name);
}

static void free_comment(struct cdbc_comment *comment) {
  switch (comment->choice) {
  case cdbc_comment_type_network:
    free((void *)comment->network.comment);
    break;
  case cdbc_comment_type_node:
    free((void *)comment->node.node_name);
    free((void *)comment->node.comment);
    break;
  case cdbc_comment_type_message:
    free((void *)comment->message.comment);
    break;
  case cdbc_comment_type_signal:
    free((void *)comment->signal.signal_name);
    free((void *)comment->signal.comment);
    break;
  case cdbc_comment_type_env_var:
    free((void *)comment->env_var.env_var_name);
    free((void *)comment->env_var.comment);
    break;
  }
}

static void free_value_type_variant(struct cdbc_value_type_variant *vtv) {
  if (vtv) {
    if (vtv->choice == cdbc_attribute_definition_value_type_enum) {
      for (size_t i = 0; i < vtv->Enum.num_enums; i++) {
        free((void *)vtv->Enum.enums[i].value);
      }
      free(vtv->Enum.enums);
    }
  }
}

static void
free_attribute_definition(struct cdbc_attribute_definition *attr_def) {
  free((void *)attr_def->name);
  free_value_type_variant(&attr_def->value_type);
}

static void free_attribute_value_variant(
    struct cdbc_attribute_value_variant *attr_val_var) {
  if (attr_val_var->choice == cdbc_attribute_value_type_string) {
    free((void *)attr_val_var->str);
  }
}

static void free_attr_default(struct cdbc_attribute_default *attr_def) {
  free((void *)attr_def->name);
  free_attribute_value_variant(&attr_def->value);
}

static void free_attribute_variant(struct cdbc_attribute_variant *attr_var) {
  free((void *)attr_var->name);
  switch (attr_var->choice) {
  case cdbc_attribute_type_network:
    free_attribute_value_variant(&attr_var->network.value);
    break;
  case cdbc_attribute_type_node:
    free((void *)attr_var->node.name);
    free_attribute_value_variant(&attr_var->node.value);
    break;
  case cdbc_attribute_type_msg:
    free_attribute_value_variant(&attr_var->msg.value);
    break;
  case cdbc_attribute_type_sig:
    free((void *)attr_var->sig.name);
    free_attribute_value_variant(&attr_var->sig.value);
    break;
  case cdbc_attribute_type_env_var:
    free((void *)attr_var->env_var.name);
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
    free((void *)val_desc->sig.name);
    for (size_t i = 0; i < val_desc->sig.num_descs; i++) {
      free_value_encoding_description(&val_desc->sig.descs[i]);
    }
    free(val_desc->sig.descs);
    break;
  case cdbc_value_description_type_env_var:
    free((void *)val_desc->env_var.name);
    for (size_t i = 0; i < val_desc->env_var.num_descs; i++) {
      free_value_encoding_description(&val_desc->env_var.descs[i]);
    }
    free(val_desc->env_var.descs);
    break;
  }
}

static void free_signal_name(struct cdbc_signal_name *signal_name) {
  free((void *)signal_name->name);
}

static void free_sig_group(struct cdbc_sig_group *sig_group) {
  free((void *)sig_group->name);
  for (size_t i = 0; i < sig_group->num_signal_names; i++) {
    free_signal_name(&sig_group->signal_names[i]);
  }
  free(sig_group->signal_names);
}

static void free_sig_valtype(struct cdbc_sig_valtype *sig_valtype) {
  free((void *)sig_valtype->sig_name);
}

static void free_signal_multiplexer_value(
    struct cdbc_signal_multiplexer_value *sig_mux_val) {
  free((void *)sig_mux_val->sig_name);
  free((void *)sig_mux_val->switch_name);
  free((void *)sig_mux_val->ranges);
}

void cdbc_dbc_free(struct cdbc_network *net) {
  free((void *)net->version.str);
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
