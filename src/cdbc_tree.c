#include <cdbc/cdbc.h>

#define DEFCTX(TYPE, DATA) TYPE *ctx = (TYPE *)DATA

static void init_network(void *network_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  memset(ctx, 0, sizeof(*ctx));
}

static void *network_get_version_ctx(void *network_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  return &ctx->version;
}

static void *network_get_ns_ctx(void *network_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  return &ctx->new_symbols;
}

static void *network_get_bs_ctx(void *network_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  return &ctx->bit_timing;
}

static void *network_get_bu_ctx(void *network_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  return &ctx->bu_nodes;
}

static void *network_new_val_table_ctx(void *network_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_value_table vt;
  CDBC_ARR_PUSH(ctx->value_tables, vt);
  return &CDBC_ARR_LAST(ctx->value_tables);
}

static void *network_new_bo_ctx(void *network_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_message msg;
  CDBC_ARR_INIT(msg.sigs);
  CDBC_ARR_PUSH(ctx->msgs, msg);
  return &CDBC_ARR_LAST(ctx->msgs);
}

static void *network_new_bo_tx_bu_ctx(void *network_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_message_transmitter mt;
  CDBC_ARR_INIT(mt.transmitters);
  CDBC_ARR_PUSH(ctx->msg_trans, mt);
  return &CDBC_ARR_LAST(ctx->msg_trans);
}

static void *network_new_ev_ctx(void *network_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_environment_variable ev;
  CDBC_ARR_INIT(ev.access_nodes);
  CDBC_ARR_PUSH(ctx->env_vars, ev);
  return &CDBC_ARR_LAST(ctx->env_vars);
}

static void on_network_before_envvar_data(void *network_ctx,
                                          void **envvar_data_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_environment_variable_data ed;
  CDBC_ARR_PUSH(ctx->env_vars_data, ed);
  *envvar_data_ctx = &CDBC_ARR_LAST(ctx->env_vars_data);
}

static void on_network_before_sgtype(void *network_ctx, void **sgtype_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_sgtype st;
  CDBC_ARR_PUSH(ctx->sgtypes, st);
  *sgtype_ctx = &CDBC_ARR_LAST(ctx->sgtypes);
}

static void on_network_before_cm(void *network_ctx, void **cm_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_comment cm;
  CDBC_ARR_PUSH(ctx->comments, cm);
  *cm_ctx = &CDBC_ARR_LAST(ctx->comments);
}

static void on_network_before_ba_def(void *network_ctx, void **ba_def_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_attribute_definition attr_def;
  CDBC_ARR_PUSH(ctx->attr_definitions, attr_def);
  *ba_def_ctx = &CDBC_ARR_LAST(ctx->attr_definitions);
}

static void on_network_before_ba_def_def_rel(void *network_ctx,
                                             void **ba_def_def_rel_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_attribute_default attr_def;
  CDBC_ARR_PUSH(ctx->attr_defaults, attr_def);
  *ba_def_def_rel_ctx = &CDBC_ARR_LAST(ctx->attr_defaults);
}

static void on_network_before_ba(void *network_ctx, void **ba_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_attribute_ent ent;
  CDBC_ARR_PUSH(ctx->attr_ents, ent);
  *ba_ctx = &CDBC_ARR_LAST(ctx->attr_ents);
}

static void on_network_before_val(void *network_ctx, void **val_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_value_description desc;
  CDBC_ARR_PUSH(ctx->val_descs, desc);
  *val_ctx = &CDBC_ARR_LAST(ctx->val_descs);
}

static void on_network_before_sig_group(void *network_ctx,
                                        void **sig_group_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_sig_group group;
  CDBC_ARR_PUSH(ctx->sig_groups, group);
  *sig_group_ctx = &CDBC_ARR_LAST(ctx->sig_groups);
}

static void on_network_before_sig_valtype(void *network_ctx,
                                          void **sig_valtype_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_sig_valtype type;
  CDBC_ARR_PUSH(ctx->sig_valtypes, type);
  *sig_valtype_ctx = &CDBC_ARR_LAST(ctx->sig_valtypes);
}

static void on_network_before_sg_mul_val(void *network_ctx,
                                         void **sg_mul_val_ctx) {
  DEFCTX(struct cdbc_network, network_ctx);
  struct cdbc_signal_multiplexer_value val;
  CDBC_ARR_PUSH(ctx->sig_mux_vals, val);
  *sg_mul_val_ctx = &CDBC_ARR_LAST(ctx->sig_mux_vals);
}

static void on_bu_before_node(void *bu_ctx, void **node_ctx) {
  DEFCTX(struct cdbc_string_array, bu_ctx);
  struct cdbc_string str;
  CDBC_ARR_PUSH(*ctx, str);
  *node_ctx = &CDBC_ARR_LAST(*ctx);
}

static void on_val_table_before_value_encoding_description(
    void *val_table_ctx, void **value_encoding_description_ctx) {
  DEFCTX(struct cdbc_value_table, val_table_ctx);
  struct cdbc_value_encoding_description vd;
  CDBC_ARR_PUSH(ctx->valdescs, vd);
  *value_encoding_description_ctx = &CDBC_ARR_LAST(ctx->valdescs);
}

static void on_bo_before_sg(void *bo_ctx, void **signal_ctx) {
  DEFCTX(struct cdbc_message, bo_ctx);
  struct cdbc_signal sig;
  CDBC_ARR_INIT(sig.receivers);
  CDBC_ARR_PUSH(ctx->sigs, sig);
  *signal_ctx = &CDBC_ARR_LAST(ctx->sigs);
}

static void on_sg_before_receiver(void *signal_ctx, void **receiver_ctx) {
  DEFCTX(struct cdbc_signal, signal_ctx);
  struct cdbc_string recv;
  CDBC_ARR_PUSH(ctx->receivers, recv);
  *receiver_ctx = &CDBC_ARR_LAST(ctx->receivers);
}

static void on_bo_tx_bu_before_transmitter(void *bo_tx_bu_ctx,
                                           void **transmitter_ctx) {
  DEFCTX(struct cdbc_message_transmitter, bo_tx_bu_ctx);
  struct cdbc_string trans;
  CDBC_ARR_PUSH(ctx->transmitters, trans);
  *transmitter_ctx = &CDBC_ARR_LAST(ctx->transmitters);
}

static void on_ev_before_access_node(void *ev_ctx, void **access_node_ctx) {
  DEFCTX(struct cdbc_environment_variable, ev_ctx);
  struct cdbc_string node;
  CDBC_ARR_PUSH(ctx->access_nodes, node);
  *access_node_ctx = &CDBC_ARR_LAST(ctx->access_nodes);
}

static void on_ba_def_before_value_type_variant(void *ba_def_ctx,
                                                void **value_type_variant_ctx) {
  DEFCTX(struct cdbc_attribute_definition, ba_def_ctx);
  *value_type_variant_ctx = &ctx->value_type;
}

static void on_value_type_variant_enum_before_enum(void *value_type_variant_ctx,
                                                   void **enum_ctx) {
  DEFCTX(struct cdbc_value_type_variant, value_type_variant_ctx);
  ctx->kind = cdbc_value_type_variant_kind_enum;
  struct cdbc_value_type_enum enum_;
  CDBC_ARR_PUSH(ctx->Enum.enums, enum_);
  *enum_ctx = &CDBC_ARR_LAST(ctx->Enum.enums);
}

static void
on_ba_def_def_rel_before_attribute_value(void *ba_def_def_rel_ctx,
                                         void **attribute_value_ctx) {
  DEFCTX(struct cdbc_attribute_default, ba_def_def_rel_ctx);
  *attribute_value_ctx = &ctx->value;
}

static void on_ba_before_network_attribute_value(void *ba_ctx,
                                                 void **attribute_value_ctx) {
  DEFCTX(struct cdbc_attribute_ent, ba_ctx);
  ctx->kind = cdbc_attribute_ent_kind_network;
  *attribute_value_ctx = &ctx->network;
}

static void on_ba_before_node_attribute_value(void *ba_ctx,
                                              void **attribute_value_ctx) {
  DEFCTX(struct cdbc_attribute_ent, ba_ctx);
  ctx->kind = cdbc_attribute_ent_kind_node;
  *attribute_value_ctx = &ctx->node;
}

static void on_ba_before_message_attribute_value(void *ba_ctx,
                                                 void **attribute_value_ctx) {
  DEFCTX(struct cdbc_attribute_ent, ba_ctx);
  ctx->kind = cdbc_attribute_ent_kind_message;
  *attribute_value_ctx = &ctx->message;
}
static void on_ba_before_signal_attribute_value(void *ba_ctx,
                                                void **attribute_value_ctx) {
  DEFCTX(struct cdbc_attribute_ent, ba_ctx);
  ctx->kind = cdbc_attribute_ent_kind_signal;
  *attribute_value_ctx = &ctx->signal;
}

static void on_ba_before_env_var_attribute_value(void *ba_ctx,
                                                 void **attribute_value_ctx) {
  DEFCTX(struct cdbc_attribute_ent, ba_ctx);
  ctx->kind = cdbc_attribute_ent_kind_env_var;
  *attribute_value_ctx = &ctx->env_var;
}

static void
on_val_before_value_encoding_description(void *val_ctx,
                                         void **encoding_description_ctx) {
  DEFCTX(struct cdbc_value_table, val_ctx);
  struct cdbc_value_encoding_description desc;
  CDBC_ARR_PUSH(ctx->valdescs, desc);
  *encoding_description_ctx = &CDBC_ARR_LAST(ctx->valdescs);
}

static void on_sig_group_before_signal_name(void *sig_group_ctx,
                                            void **signal_name_ctx) {
  DEFCTX(struct cdbc_sig_group, sig_group_ctx);
  struct cdbc_string name;
  CDBC_ARR_PUSH(ctx->signal_names, name);
  *signal_name_ctx = &CDBC_ARR_LAST(ctx->signal_names);
}

static void on_sg_mul_val_before_range(void *sg_mul_val_ctx, void **range_ctx) {
  DEFCTX(struct cdbc_signal_multiplexer_value, sg_mul_val_ctx);
  struct cdbc_range range;
  CDBC_ARR_PUSH(ctx->ranges, range);
  *range_ctx = &CDBC_ARR_LAST(ctx->ranges);
}

static void cb_string(void *string_ctx, struct cdbc_string str) {
  DEFCTX(struct cdbc_string, string_ctx);
  *ctx = str;
}

static void cb_version(void *version_ctx, const struct cdbc_string *version) {
  DEFCTX(struct cdbc_string, version_ctx);
  *ctx = *version;
}

static void ns_cb(void *ns_ctx, enum cdbc_new_symbol ns) {
  DEFCTX(uint32_t, ns_ctx);
  *ctx |= ns;
}

static void bs_init(void *bs_ctx) {
  DEFCTX(struct cdbc_bit_timing, bs_ctx);
  memset(ctx, 0, sizeof(*ctx));
}

static void bs_cb(void *bs_ctx, int valid, size_t baudrate, size_t btr1,
                  size_t btr2) {
  DEFCTX(struct cdbc_bit_timing, bs_ctx);
  ctx->valid = valid;
  ctx->baudrate = baudrate;
  ctx->btr1 = btr1;
  ctx->btr2 = btr2;
}

static void on_node(void *node_ctx, struct cdbc_string node) {
  DEFCTX(struct cdbc_string, node_ctx);
  *ctx = node;
}

static void on_val_table(void *val_table_ctx, struct cdbc_string name) {
  DEFCTX(struct cdbc_value_table, val_table_ctx);
  ctx->name = name;
}

static void on_value_encoding_description(void *value_encoding_description_ctx,
                                          uint64_t value,
                                          struct cdbc_string desc) {
  DEFCTX(struct cdbc_value_encoding_description,
         value_encoding_description_ctx);
  ctx->value = value;
  ctx->desc = desc;
}

static void on_bo(void *bo_ctx, uint32_t id, struct cdbc_string name,
                  uint8_t size, struct cdbc_string transmitter) {
  DEFCTX(struct cdbc_message, bo_ctx);
  ctx->id = id;
  ctx->name = name;
  ctx->message_size = size;
  ctx->transmitter = transmitter;
}

static void on_sg(void *signal_ctx, struct cdbc_string name, char mux_indicator,
                  uint64_t mux_switch_value, uint64_t start_bit,
                  uint64_t bit_size, enum cdbc_byte_order byte_order,
                  enum cdbc_value_type value_type, double factor, double offset,
                  double minimum, double maximum, struct cdbc_string unit) {
  DEFCTX(struct cdbc_signal, signal_ctx);
  ctx->name = name;
  ctx->mux_indicator = mux_indicator;
  ctx->mux_switch_value = mux_switch_value;
  ctx->start_bit = start_bit;
  ctx->bit_size = bit_size;
  ctx->byte_order = byte_order;
  ctx->value_type = value_type;
  ctx->factor = factor;
  ctx->offset = offset;
  ctx->minimum = minimum;
  ctx->maximum = maximum;
  ctx->unit = unit;
}

static void on_bo_tx_bu(void *bo_tx_bu_ctx, uint32_t message_id) {
  DEFCTX(struct cdbc_message_transmitter, bo_tx_bu_ctx);
  ctx->message_id = message_id;
}

static void on_ev(void *ev_ctx, struct cdbc_string name,
                  enum cdbc_env_var_type type, double minimum, double maximum,
                  struct cdbc_string unit, double init_val) {
  DEFCTX(struct cdbc_environment_variable, ev_ctx);
  ctx->name = name;
  ctx->type = type;
  ctx->minimum = minimum;
  ctx->maximum = maximum;
  ctx->unit = unit;
  ctx->init_val = init_val;
}

static void on_envvar_data(void *envvar_data_ctx, struct cdbc_string name,
                           uint64_t size) {
  DEFCTX(struct cdbc_environment_variable_data, envvar_data_ctx);
  ctx->name = name;
  ctx->size = size;
}

static void on_sgtype(void *sgtype_ctx, struct cdbc_string name,
                      uint64_t bit_size, enum cdbc_byte_order byte_order,
                      enum cdbc_value_type value_type, double factor,
                      double offset, double minimum, double maximum,
                      double default_value, struct cdbc_string unit,
                      struct cdbc_string table_name) {
  DEFCTX(struct cdbc_sgtype, sgtype_ctx);
  ctx->name = name;
  ctx->bit_size = bit_size;
  ctx->byte_order = byte_order;
  ctx->value_type = value_type;
  ctx->factor = factor;
  ctx->offset = offset;
  ctx->minimum = minimum;
  ctx->maximum = maximum;
  ctx->default_value = default_value;
  ctx->unit = unit;
  ctx->value_table_name = table_name;
}

static void on_cm_network(void *cm_ctx, struct cdbc_string comment) {
  DEFCTX(struct cdbc_comment, cm_ctx);
  ctx->kind = cdbc_comment_kind_network;
  ctx->network.comment = comment;
}

static void on_cm_node(void *cm_ctx, struct cdbc_string name,
                       struct cdbc_string comment) {
  DEFCTX(struct cdbc_comment, cm_ctx);
  ctx->kind = cdbc_comment_kind_node;
  ctx->node.node_name = name;
  ctx->node.comment = comment;
}

static void on_cm_message(void *cm_ctx, uint32_t id,
                          struct cdbc_string comment) {
  DEFCTX(struct cdbc_comment, cm_ctx);
  ctx->kind = cdbc_comment_kind_message;
  ctx->message.message_id = id;
  ctx->message.comment = comment;
}

static void on_cm_signal(void *cm_ctx, uint32_t id, struct cdbc_string name,
                         struct cdbc_string comment) {
  DEFCTX(struct cdbc_comment, cm_ctx);
  ctx->kind = cdbc_comment_kind_signal;
  ctx->signal.message_id = id;
  ctx->signal.signal_name = name;
  ctx->signal.comment = comment;
}

static void on_cm_env_var(void *cm_ctx, struct cdbc_string name,
                          struct cdbc_string comment) {
  DEFCTX(struct cdbc_comment, cm_ctx);
  ctx->kind = cdbc_comment_kind_env_var;
  ctx->env_var.env_var_name = name;
  ctx->env_var.comment = comment;
}

static void on_ba_def(void *ba_def_ctx, enum cdbc_object_type object_type,
                      struct cdbc_string name) {
  DEFCTX(struct cdbc_attribute_definition, ba_def_ctx);
  ctx->object_type = object_type;
  ctx->name = name;
}

static void on_value_type_variant_int(void *value_type_variant_ctx,
                                      int64_t minimum, int64_t maximum) {
  DEFCTX(struct cdbc_value_type_variant, value_type_variant_ctx);
  ctx->kind = cdbc_value_type_variant_kind_int;
  ctx->Int.minimum = minimum;
  ctx->Int.maximum = maximum;
}

static void on_value_type_variant_hex(void *value_type_variant_ctx,
                                      int64_t minimum, int64_t maximum) {
  DEFCTX(struct cdbc_value_type_variant, value_type_variant_ctx);
  ctx->kind = cdbc_value_type_variant_kind_hex;
  ctx->Hex.minimum = minimum;
  ctx->Hex.maximum = maximum;
}

static void on_value_type_variant_float(void *value_type_variant_ctx,
                                        double minimum, double maximum) {
  DEFCTX(struct cdbc_value_type_variant, value_type_variant_ctx);
  ctx->kind = cdbc_value_type_variant_kind_float;
  ctx->Float.minimum = minimum;
  ctx->Float.maximum = maximum;
}

static void on_value_type_variant_string(void *value_type_variant_ctx) {
  DEFCTX(struct cdbc_value_type_variant, value_type_variant_ctx);
  ctx->kind = cdbc_value_type_variant_kind_string;
}

static void on_value_type_variant_enum_enum(void *enum_ctx,
                                            struct cdbc_string enum_) {
  DEFCTX(struct cdbc_value_type_enum, enum_ctx);
  ctx->value = enum_;
}

static void on_attribute_value_int(void *attribute_value_ctx, int64_t value) {
  DEFCTX(struct cdbc_attribute_value_variant, attribute_value_ctx);
  ctx->kind = cdbc_attribute_value_kind_int;
  ctx->Int = value;
}

static void on_attribute_value_float(void *attribute_value_ctx, double value) {
  DEFCTX(struct cdbc_attribute_value_variant, attribute_value_ctx);
  ctx->kind = cdbc_attribute_value_kind_float;
  ctx->Float = value;
}

static void on_attribute_value_string(void *attribute_value_ctx,
                                      struct cdbc_string value) {
  DEFCTX(struct cdbc_attribute_value_variant, attribute_value_ctx);
  ctx->kind = cdbc_attribute_value_kind_string;
  ctx->String = value;
}

static void on_ba_def_def_rel(void *ba_def_def_rel_ctx,
                              struct cdbc_string name) {
  DEFCTX(struct cdbc_attribute_default, ba_def_def_rel_ctx);
  ctx->name = name;
}

static void on_ba_network(void *ba_network_ctx, struct cdbc_string name) {
  DEFCTX(struct cdbc_attribute_ent, ba_network_ctx);
  ctx->kind = cdbc_attribute_ent_kind_network;
  ctx->name = name;
}

static void on_ba_node(void *ba_node_ctx, struct cdbc_string name,
                       struct cdbc_string node_name) {
  DEFCTX(struct cdbc_attribute_ent, ba_node_ctx);
  ctx->kind = cdbc_attribute_ent_kind_node;
  ctx->name = name;
  ctx->node.name = name;
}

static void on_ba_message(void *ba_message_ctx, struct cdbc_string name,
                          uint32_t id) {
  DEFCTX(struct cdbc_attribute_ent, ba_message_ctx);
  ctx->kind = cdbc_attribute_ent_kind_message;
  ctx->name = name;
  ctx->message.id = id;
}

static void on_ba_signal(void *ba_signal_ctx, struct cdbc_string name,
                         uint32_t id, struct cdbc_string signal_name) {
  DEFCTX(struct cdbc_attribute_ent, ba_signal_ctx);
  ctx->kind = cdbc_attribute_ent_kind_signal;
  ctx->name = name;
  ctx->signal.id = id;
  ctx->signal.name = signal_name;
}

static void on_ba_env_var(void *ba_env_var_ctx, struct cdbc_string name,
                          struct cdbc_string env_var_name) {
  DEFCTX(struct cdbc_attribute_ent, ba_env_var_ctx);
  ctx->kind = cdbc_attribute_ent_kind_env_var;
  ctx->name = name;
  ctx->env_var.name = env_var_name;
}

static void on_val_signal(void *val_signal_ctx, uint32_t id,
                          struct cdbc_string name) {
  DEFCTX(struct cdbc_value_description, val_signal_ctx);
  ctx->kind = cdbc_value_description_kind_signal;
  ctx->signal.id = id;
  ctx->signal.name = name;
}

static void on_val_env_var(void *val_env_var_ctx, struct cdbc_string name) {
  DEFCTX(struct cdbc_value_description, val_env_var_ctx);
  ctx->kind = cdbc_value_description_kind_env_var;
  ctx->env_var.name = name;
}

static void on_sig_group(void *sig_group_ctx, uint32_t id,
                         struct cdbc_string name, uint64_t reps) {
  DEFCTX(struct cdbc_sig_group, sig_group_ctx);
  ctx->msg_id = id;
  ctx->name = name;
  ctx->reps = reps;
}

static void on_sig_valtype(void *sig_valtype_ctx, uint32_t id,
                           struct cdbc_string sig_name, uint64_t value) {
  DEFCTX(struct cdbc_sig_valtype, sig_valtype_ctx);
  ctx->msg_id = id;
  ctx->sig_name = sig_name;
  ctx->value = value;
}

static void on_range(void *range_ctx, uint32_t from, uint32_t to) {
  DEFCTX(struct cdbc_range, range_ctx);
  ctx->from = from;
  ctx->to = to;
}

static void on_sg_mul_val(void *sg_mul_val_ctx, uint32_t id,
                          struct cdbc_string sig_name,
                          struct cdbc_string switch_name) {
  DEFCTX(struct cdbc_signal_multiplexer_value, sg_mul_val_ctx);
  ctx->msg_id = id;
  ctx->sig_name = sig_name;
  ctx->switch_name = switch_name;
}

void cdbc_init_default_ast_callbacks(struct cdbc_callbacks *cbs) {
  struct cdbc_callbacks tmp = {
      .network =
          {
              .init = init_network,
              .get_version_ctx = network_get_version_ctx,
              .get_ns_ctx = network_get_ns_ctx,
              .get_bs_ctx = network_get_bs_ctx,
          },
      .version =
          {
              .cb = cb_version,
          },
      .ns =
          {
              .cb = ns_cb,
          },
      .bs = {
          .cb = bs_cb,
      }};
  *cbs = tmp;
}
