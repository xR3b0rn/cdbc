#include <string.h>

#include <cdbc/cdbc.h>

/**
 * The entire default AST builder: one dispatch function with one case per
 * event kind. "Enter" events allocate/append the corresponding node in the
 * network and return a pointer to it for the parser to use as the ctx for
 * that node's own nested events; leaf events just copy their payload in.
 */
static void *on_event(void *ctx, const struct cdbc_event *ev) {
  switch (ev->kind) {
  case cdbc_event_init: {
    struct cdbc_network *net = ctx;
    memset(net, 0, sizeof(*net));
    return net;
  }
  case cdbc_event_version: {
    struct cdbc_network *net = ctx;
    net->version = ev->string;
    return NULL;
  }
  case cdbc_event_ns: {
    struct cdbc_network *net = ctx;
    net->new_symbols |= ev->new_symbol;
    return NULL;
  }
  case cdbc_event_bs: {
    struct cdbc_network *net = ctx;
    net->bit_timing = ev->bit_timing;
    return NULL;
  }
  case cdbc_event_bu: {
    struct cdbc_network *net = ctx;
    CDBC_ARR_PUSH(net->bu_nodes, ev->string);
    return NULL;
  }
  case cdbc_event_val_table: {
    struct cdbc_network *net = ctx;
    struct cdbc_value_table vt = {.name = ev->string};
    CDBC_ARR_PUSH(net->value_tables, vt);
    return &CDBC_ARR_LAST(net->value_tables);
  }
  case cdbc_event_val_table_value_encoding_description: {
    struct cdbc_value_table *vt = ctx;
    CDBC_ARR_PUSH(vt->valdescs, ev->value_encoding_description);
    return NULL;
  }
  case cdbc_event_bo: {
    struct cdbc_network *net = ctx;
    struct cdbc_message msg = {.id = ev->bo.id,
                               .name = ev->bo.name,
                               .message_size = ev->bo.message_size,
                               .transmitter = ev->bo.transmitter};
    CDBC_ARR_PUSH(net->msgs, msg);
    return &CDBC_ARR_LAST(net->msgs);
  }
  case cdbc_event_sg: {
    struct cdbc_message *msg = ctx;
    struct cdbc_signal sig = {.name = ev->sg.name,
                              .mux_indicator = ev->sg.mux_indicator,
                              .mux_switch_value = ev->sg.mux_switch_value,
                              .is_multiplexor = ev->sg.is_multiplexor,
                              .start_bit = ev->sg.start_bit,
                              .bit_size = ev->sg.bit_size,
                              .byte_order = ev->sg.byte_order,
                              .value_type = ev->sg.value_type,
                              .factor = ev->sg.factor,
                              .offset = ev->sg.offset,
                              .minimum = ev->sg.minimum,
                              .maximum = ev->sg.maximum,
                              .unit = ev->sg.unit};
    CDBC_ARR_PUSH(msg->sigs, sig);
    return &CDBC_ARR_LAST(msg->sigs);
  }
  case cdbc_event_receiver: {
    struct cdbc_signal *sig = ctx;
    CDBC_ARR_PUSH(sig->receivers, ev->string);
    return NULL;
  }
  case cdbc_event_bo_tx_bu: {
    struct cdbc_network *net = ctx;
    struct cdbc_message_transmitter mt = {.message_id = ev->message_id};
    CDBC_ARR_PUSH(net->msg_trans, mt);
    return &CDBC_ARR_LAST(net->msg_trans);
  }
  case cdbc_event_transmitter: {
    struct cdbc_message_transmitter *mt = ctx;
    CDBC_ARR_PUSH(mt->transmitters, ev->string);
    return NULL;
  }
  case cdbc_event_ev: {
    struct cdbc_network *net = ctx;
    struct cdbc_environment_variable var = {.name = ev->ev.name,
                                            .type = ev->ev.type,
                                            .minimum = ev->ev.minimum,
                                            .maximum = ev->ev.maximum,
                                            .unit = ev->ev.unit,
                                            .init_val = ev->ev.init_val,
                                            .id = ev->ev.id,
                                            .access_type = ev->ev.access_type};
    CDBC_ARR_PUSH(net->env_vars, var);
    return &CDBC_ARR_LAST(net->env_vars);
  }
  case cdbc_event_access_node: {
    struct cdbc_environment_variable *var = ctx;
    CDBC_ARR_PUSH(var->access_nodes, ev->string);
    return NULL;
  }
  case cdbc_event_envvar_data: {
    struct cdbc_network *net = ctx;
    CDBC_ARR_PUSH(net->env_vars_data, ev->envvar_data);
    return NULL;
  }
  case cdbc_event_sgtype: {
    struct cdbc_network *net = ctx;
    CDBC_ARR_PUSH(net->sgtypes, ev->sgtype);
    return NULL;
  }
  case cdbc_event_cm: {
    struct cdbc_network *net = ctx;
    CDBC_ARR_PUSH(net->comments, ev->cm);
    return NULL;
  }
  case cdbc_event_ba_def: {
    struct cdbc_network *net = ctx;
    struct cdbc_attribute_definition def = {.object_type = ev->ba_def.object_type,
                                            .name = ev->ba_def.name};
    CDBC_ARR_PUSH(net->attr_definitions, def);
    return &CDBC_ARR_LAST(net->attr_definitions).value_type;
  }
  case cdbc_event_ba_def_rel: {
    struct cdbc_network *net = ctx;
    struct cdbc_attribute_relation_definition def = {
        .relation_kind = ev->ba_def_rel.relation_kind,
        .name = ev->ba_def_rel.name};
    CDBC_ARR_PUSH(net->attr_relation_definitions, def);
    return &CDBC_ARR_LAST(net->attr_relation_definitions).value_type;
  }
  case cdbc_event_value_type_variant_int: {
    struct cdbc_value_type_variant *vtv = ctx;
    *vtv = (struct cdbc_value_type_variant){
        .kind = cdbc_value_type_variant_kind_int,
        .Int = {.minimum = ev->int_range.minimum,
                .maximum = ev->int_range.maximum}};
    return NULL;
  }
  case cdbc_event_value_type_variant_hex: {
    struct cdbc_value_type_variant *vtv = ctx;
    *vtv = (struct cdbc_value_type_variant){
        .kind = cdbc_value_type_variant_kind_hex,
        .Hex = {.minimum = ev->int_range.minimum,
                .maximum = ev->int_range.maximum}};
    return NULL;
  }
  case cdbc_event_value_type_variant_float: {
    struct cdbc_value_type_variant *vtv = ctx;
    *vtv = (struct cdbc_value_type_variant){
        .kind = cdbc_value_type_variant_kind_float,
        .Float = {.minimum = ev->float_range.minimum,
                  .maximum = ev->float_range.maximum}};
    return NULL;
  }
  case cdbc_event_value_type_variant_string: {
    struct cdbc_value_type_variant *vtv = ctx;
    *vtv = (struct cdbc_value_type_variant){
        .kind = cdbc_value_type_variant_kind_string};
    return NULL;
  }
  case cdbc_event_value_type_variant_enum: {
    struct cdbc_value_type_variant *vtv = ctx;
    *vtv = (struct cdbc_value_type_variant){
        .kind = cdbc_value_type_variant_kind_enum};
    return vtv;
  }
  case cdbc_event_value_type_enum_value: {
    struct cdbc_value_type_variant *vtv = ctx;
    struct cdbc_value_type_enum enum_ = {.value = ev->string};
    CDBC_ARR_PUSH(vtv->Enum.enums, enum_);
    return NULL;
  }
  case cdbc_event_attribute_default: {
    struct cdbc_network *net = ctx;
    CDBC_ARR_PUSH(net->attr_defaults, ev->attribute_default);
    return NULL;
  }
  case cdbc_event_ba: {
    struct cdbc_network *net = ctx;
    CDBC_ARR_PUSH(net->attr_ents, ev->ba);
    return NULL;
  }
  case cdbc_event_ba_rel: {
    struct cdbc_network *net = ctx;
    CDBC_ARR_PUSH(net->attr_relation_ents, ev->ba_rel);
    return NULL;
  }
  case cdbc_event_val: {
    struct cdbc_network *net = ctx;
    struct cdbc_value_description desc = {.kind = ev->val.kind};
    if (desc.kind == cdbc_value_description_kind_signal) {
      desc.signal.id = ev->val.signal.id;
      desc.signal.name = ev->val.signal.name;
    } else {
      desc.env_var.name = ev->val.env_var.name;
    }
    CDBC_ARR_PUSH(net->val_descs, desc);
    return &CDBC_ARR_LAST(net->val_descs);
  }
  case cdbc_event_val_value_encoding_description: {
    struct cdbc_value_description *desc = ctx;
    if (desc->kind == cdbc_value_description_kind_signal) {
      CDBC_ARR_PUSH(desc->signal.descs, ev->value_encoding_description);
    } else {
      CDBC_ARR_PUSH(desc->env_var.descs, ev->value_encoding_description);
    }
    return NULL;
  }
  case cdbc_event_sig_group: {
    struct cdbc_network *net = ctx;
    struct cdbc_sig_group group = {.msg_id = ev->sig_group.id,
                                   .name = ev->sig_group.name,
                                   .reps = ev->sig_group.reps};
    CDBC_ARR_PUSH(net->sig_groups, group);
    return &CDBC_ARR_LAST(net->sig_groups);
  }
  case cdbc_event_signal_name: {
    struct cdbc_sig_group *group = ctx;
    CDBC_ARR_PUSH(group->signal_names, ev->string);
    return NULL;
  }
  case cdbc_event_sig_valtype: {
    struct cdbc_network *net = ctx;
    CDBC_ARR_PUSH(net->sig_valtypes, ev->sig_valtype);
    return NULL;
  }
  case cdbc_event_sg_mul_val: {
    struct cdbc_network *net = ctx;
    struct cdbc_signal_multiplexer_value val = {
        .msg_id = ev->sg_mul_val.id,
        .sig_name = ev->sg_mul_val.sig_name,
        .switch_name = ev->sg_mul_val.switch_name};
    CDBC_ARR_PUSH(net->sig_mux_vals, val);
    return &CDBC_ARR_LAST(net->sig_mux_vals);
  }
  case cdbc_event_range: {
    struct cdbc_signal_multiplexer_value *val = ctx;
    CDBC_ARR_PUSH(val->ranges, ev->range);
    return NULL;
  }
  }
  return NULL;
}

void cdbc_init_default_ast_callbacks(struct cdbc_callbacks *cbs) {
  cbs->on_event = on_event;
}
