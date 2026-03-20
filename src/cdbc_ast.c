#include <cdbc/cdbc.h>

#define DEFCTX(TYPE, DATA) TYPE *ctx = (TYPE *)DATA

static void on_before_network(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  CDBC_ARR_INIT(ctx->bu_nodes);
  CDBC_ARR_INIT(ctx->value_tables);
  CDBC_ARR_INIT(ctx->msgs);
  CDBC_ARR_INIT(ctx->msg_trans);
  CDBC_ARR_INIT(ctx->env_vars);
  *odata = idata;
}

static void on_network_before_version(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  *odata = &ctx->version;
}

static void on_version(void *data, struct cdbc_string version) {
  DEFCTX(struct cdbc_string, data);
  *ctx = version;
}

static void on_network_before_ns(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  *odata = &ctx->new_symbols;
}

static void on_ns(void *data, enum cdbc_new_symbol ns) {
  DEFCTX(uint32_t, data);
  *ctx |= ns;
}

static void on_network_before_bs(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  *odata = &ctx->bit_timing;
}

static void on_bs(void *data, int valid, size_t baudrate, size_t btr1,
                  size_t btr2) {
  DEFCTX(struct cdbc_bit_timing, data);
  ctx->valid = valid;
  ctx->baudrate = baudrate;
  ctx->btr1 = btr1;
  ctx->btr2 = btr2;
}

static void on_network_before_bu(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  *odata = &ctx->bu_nodes;
}

static void on_bu_before_node(void *idata, void **odata) {
  DEFCTX(struct cdbc_string_array, idata);
  struct cdbc_string str;
  CDBC_ARR_PUSH(*ctx, str);
  *odata = &CDBC_ARR_LAST(*ctx);
}

static void on_node(void *data, struct cdbc_string node) {
  DEFCTX(struct cdbc_string, data);
  *ctx = node;
}

static void on_val_table(void *data, struct cdbc_string name) {
  DEFCTX(struct cdbc_value_table, data);
  ctx->name = name;
}
static void on_network_before_val_table(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  struct cdbc_value_table vt;
  CDBC_ARR_PUSH(ctx->value_tables, vt);
  *odata = &CDBC_ARR_LAST(ctx->value_tables);
}

static void on_val_table_before_value_encoding_description(void *idata,
                                                           void **odata) {
  DEFCTX(struct cdbc_value_table, idata);
  struct cdbc_value_encoding_description vd;
  CDBC_ARR_PUSH(ctx->valdescs, vd);
  *odata = &CDBC_ARR_LAST(ctx->valdescs);
}

static void on_value_encoding_description(void *data, uint64_t value,
                                          struct cdbc_string desc) {
  DEFCTX(struct cdbc_value_encoding_description, data);
  ctx->value = value;
  ctx->desc = desc;
}

static void on_network_before_bo(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  struct cdbc_message msg;
  CDBC_ARR_INIT(msg.sigs);
  CDBC_ARR_PUSH(ctx->msgs, msg);
  *odata = &CDBC_ARR_LAST(ctx->msgs);
}

static void on_bo(void *data, uint32_t id, struct cdbc_string name,
                  uint8_t size, struct cdbc_string transmitter) {
  DEFCTX(struct cdbc_message, data);
  ctx->id = id;
  ctx->name = name;
  ctx->message_size = size;
  ctx->transmitter = transmitter;
}

static void on_bo_before_signal(void *idata, void **odata) {
  DEFCTX(struct cdbc_message, idata);
  struct cdbc_signal sig;
  CDBC_ARR_INIT(sig.receivers);
  CDBC_ARR_PUSH(ctx->sigs, sig);
  *odata = &CDBC_ARR_LAST(ctx->sigs);
}

static void on_sg(void *data, struct cdbc_string name, char mux_indicator,
                  uint64_t mux_switch_value, uint64_t start_bit,
                  uint64_t bit_size, enum cdbc_byte_order byte_order,
                  enum cdbc_value_type value_type, double factor, double offset,
                  double minimum, double maximum, struct cdbc_string unit) {
  DEFCTX(struct cdbc_signal, data);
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

static void on_sg_before_receiver(void *idata, void **odata) {
  DEFCTX(struct cdbc_signal, idata);
  struct cdbc_string recv;
  CDBC_ARR_PUSH(ctx->receivers, recv);
  *odata = &CDBC_ARR_LAST(ctx->receivers);
}

static void on_network_before_bo_tx_bu(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  struct cdbc_message_transmitter mt;
  CDBC_ARR_INIT(mt.transmitters);
  CDBC_ARR_PUSH(ctx->msg_trans, mt);
  *odata = &CDBC_ARR_LAST(ctx->msg_trans);
}

static void on_bo_tx_bu(void *data, uint32_t message_id) {
  DEFCTX(struct cdbc_message_transmitter, data);
  ctx->message_id = message_id;
}

static void on_bo_tx_bu_before_transmitter(void *idata, void **odata) {
  DEFCTX(struct cdbc_message_transmitter, idata);
  struct cdbc_string trans;
  CDBC_ARR_PUSH(ctx->transmitters, trans);
  *odata = &CDBC_ARR_LAST(ctx->transmitters);
}

static void on_network_before_ev(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  struct cdbc_environment_variable ev;
  CDBC_ARR_INIT(ev.access_nodes);
  CDBC_ARR_PUSH(ctx->env_vars, ev);
  *odata = &CDBC_ARR_LAST(ctx->env_vars);
}

static void on_ev(void *data, struct cdbc_string name,
                  enum cdbc_env_var_type type, double minimum, double maximum,
                  struct cdbc_string unit, double init_val) {
  DEFCTX(struct cdbc_environment_variable, data);
  ctx->name = name;
  ctx->type = type;
  ctx->minimum = minimum;
  ctx->maximum = maximum;
  ctx->unit = unit;
  ctx->init_val = init_val;
}

static void on_ev_before_access_node(void *idata, void **odata) {
  DEFCTX(struct cdbc_environment_variable, idata);
  struct cdbc_string node;
  CDBC_ARR_PUSH(ctx->access_nodes, node);
  *odata = &CDBC_ARR_LAST(ctx->access_nodes);
}

static void on_network_before_envvar_data(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  struct cdbc_environment_variable_data ed;
  CDBC_ARR_PUSH(ctx->env_vars_data, ed);
  *odata = &CDBC_ARR_LAST(ctx->env_vars_data);
}

static void on_envvar_data(void *data, struct cdbc_string name, uint64_t size) {
  DEFCTX(struct cdbc_environment_variable_data, data);
  ctx->name = name;
  ctx->size = size;
}

static void on_network_before_sgtype(void *idata, void **odata) {
  DEFCTX(struct cdbc_network, idata);
  struct cdbc_sgtype st;
  CDBC_ARR_PUSH(ctx->sgtypes, st);
  *odata = &CDBC_ARR_LAST(ctx->sgtypes);
}

static void on_sgtype(void *data, struct cdbc_string name, uint64_t bit_size,
                      enum cdbc_byte_order byte_order,
                      enum cdbc_value_type value_type, double factor,
                      double offset, double minimum, double maximum,
                      double default_value, struct cdbc_string unit,
                      struct cdbc_string table_name) {
  DEFCTX(struct cdbc_sgtype, data);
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
