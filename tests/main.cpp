
#include <catch2/catch_all.hpp>
#include <cdbc/cdbc.h>

#include <cstring>
#include <string>
#include <string_view>

TEST_CASE("VERSION", "[VERSION]") {
  cdbc_result res;
  cdbc_network net;
  SECTION("1") {
    char dbc[] = "VERSION \"1.0.0\"";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(std::strcmp(net.version, "1.0.0") == 0);
    free(net.membase);
  }
  SECTION("2") {
    char dbc[] = "VERSION \"1.0.0\"\r\n";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(std::strcmp(net.version, "1.0.0") == 0);
    free(net.membase);
  }
  SECTION("3") {
    char dbc[] = "VERSION \t \"1.0.0\"\r";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(std::strcmp(net.version, "1.0.0") == 0);
    free(net.membase);
  }
  SECTION("3") {
    char dbc[] = "";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_VERSION);
    free(net.membase);
  }
}

TEST_CASE("NS_", "[NS_]") {
  cdbc_result res;
  cdbc_network net{0};
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\r\n\tCM_";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_CM_);
    REQUIRE(!(net.new_symbols & cdbc_new_symbol_BA_DEF_));
    free(net.membase);
  }
  SECTION("2") {
    char dbc[] = "VERSION \"\"\nNS_:";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(net.new_symbols == 0);
    free(net.membase);
  }
  SECTION("3") {
    char dbc[] = "VERSION \"\"\n"
                 "NS_:\n"
                 " NS_DESC_\n"
                 " CM_\n"
                 " BA_DEF_\n"
                 " BA_\n"
                 " VAL_\n"
                 " CAT_DEF_\n"
                 " CAT_\n"
                 " FILTER\n"
                 " BA_DEF_DEF_\n"
                 " EV_DATA_\n"
                 " ENVVAR_DATA_\n"
                 " SGTYPE_\n"
                 " SGTYPE_VAL_\n"
                 " BA_DEF_SGTYPE_\n"
                 " BA_SGTYPE_\n"
                 " SIG_TYPE_REF_\n"
                 " VAL_TABLE_\n"
                 " SIG_GROUP_\n"
                 " SIG_VALTYPE_\n"
                 " SIGTYPE_VALTYPE_\n"
                 " BO_TX_BU_\n"
                 " BA_DEF_REL_\n"
                 " BA_REL_\n"
                 " BA_DEF_DEF_REL_\n"
                 " BU_SG_REL_\n"
                 " BU_EV_REL_\n"
                 " BU_BO_REL_\n"
                 " SG_MUL_VAL_\n";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_CM_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BA_DEF_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BA_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_VAL_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_CAT_DEF_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_CAT_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_FILTER);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BA_DEF_DEF_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_EV_DATA_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_ENVVAR_DATA_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_SGTYPE_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_SGTYPE_VAL_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BA_DEF_SGTYPE_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BA_SGTYPE_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_VAL_TABLE_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_SIG_GROUP_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_SIG_VALTYPE_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_SIGTYPE_VALTYPE_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BO_TX_BU_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BA_DEF_REL_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BA_REL_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BA_DEF_DEF_REL_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BU_SG_REL_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BU_EV_REL_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_BU_BO_REL_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_SG_MUL_VAL_);
    REQUIRE(net.new_symbols & cdbc_new_symbol_NS_DESC_);
    free(net.membase);
  }
}

TEST_CASE("Error", "[Error]") {
  cdbc_result res;
  cdbc_network net{0};
  SECTION("expect BS_") {
    char dbc[] = "VERSION \"\"\nNS_:\nBU_: asdf";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(res.lineno == 2);
    REQUIRE(res.colno == 0);
    free(net.membase);
  }
  SECTION("expect QUOTED_STR") {
    char dbc[] = "VERSION BS_ \"\"\nNS_:\nBU_: asdf";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_QUOTED_STR);
    REQUIRE(res.lineno == 0);
    REQUIRE(res.colno == 8);
    free(net.membase);
  }
  SECTION("unexpected BS_") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\nBS_";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == -cdbc_BS_);
    REQUIRE(res.lineno == 4);
    REQUIRE(res.colno == 0);
    free(net.membase);
  }
}

TEST_CASE("errorstr", "[errorstr]") {
  cdbc_result res;
  cdbc_network net{0};
  SECTION("1") {
    char dbc[] = "";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_VERSION);
    REQUIRE(res.lineno == 0);
    REQUIRE(res.colno == 0);
    const char *err = cdbc_strerror(cdbc_VERSION);
    REQUIRE(strcmp(err, "expected VERSION") == 0);
    free(net.membase);
  }
}

TEST_CASE("BU_", "[BU_]") {
  cdbc_result res;
  cdbc_network net{0};
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_: asdf";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(strcmp(net.nodes[0], "asdf") == 0);
    free(net.membase);
  }
}

TEST_CASE("VAL_TABLE_", "[VAL_TABLE_]") {
  cdbc_result res;
  cdbc_network net{0};
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name;";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(net.nval_tables == 1);
    REQUIRE(strcmp(net.val_tables[0].name, "val_table_name") == 0);
    REQUIRE(net.val_tables[0].valdescs == NULL);
    free(net.membase);
  }
  SECTION("2") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name 40 "
                 "\"meaning\";";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(net.nval_tables == 1);
    REQUIRE(strcmp(net.val_tables[0].name, "val_table_name") == 0);
    REQUIRE(net.val_tables[0].valdescs->value == 40);
    REQUIRE(strcmp(net.val_tables[0].valdescs->desc, "meaning") == 0);
    REQUIRE(net.val_tables[0].valdescs->next == NULL);
    free(net.membase);
  }
  SECTION("3") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name 40 "
                 "\"meaning\" 41 \"second meaning\";";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(net.nval_tables == 1);
    REQUIRE(strcmp(net.val_tables[0].name, "val_table_name") == 0);
    REQUIRE(net.val_tables[0].valdescs->value == 40);
    REQUIRE(strcmp(net.val_tables[0].valdescs[0].desc, "meaning") == 0);
    REQUIRE(net.val_tables[0].valdescs->next != NULL);
    REQUIRE(net.val_tables[0].valdescs->next->value == 41);
    REQUIRE(strcmp(net.val_tables[0].valdescs->next->desc, "second meaning") ==
            0);
    REQUIRE(net.val_tables[0].valdescs->next->next == NULL);
    free(net.membase);
  }
}

TEST_CASE("BO_ and SG_", "[BO_ and SG_]") {
  cdbc_result res;
  cdbc_network net{0};
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                 "BO_ 1234 asdf : 8 trans\n";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(net.nmsgs == 1);
    REQUIRE(net.msgs[0].id == 1234);
    REQUIRE(strcmp(net.msgs[0].name, "asdf") == 0);
    REQUIRE(net.msgs[0].message_size == 8);
    REQUIRE(strcmp(net.msgs[0].transmitter->name, "trans") == 0);
    REQUIRE(net.msgs[0].signals == NULL);
    free(net.membase);
  }
  SECTION("2") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                 "BO_ 1234 asdf : 8 trans\n"
                 " SG_ sig0:5|10@1-(1,0)[-1|1]\"m/s\"a,b,c,d"
                 " SG_ sig1 M : 5|10@1+ (1,0) [-1|1] \"m/s\" a, b, c,d"
                 " SG_ sig2 m4:5|10@0-(1,0)[-1|1]\"m/s\"a, b, c,d";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(net.nmsgs == 1);
    REQUIRE(net.msgs[0].signals != NULL);
    REQUIRE(net.msgs[0].signals->next != NULL);
    REQUIRE(net.msgs[0].signals->next->next != NULL);
    REQUIRE(net.msgs[0].signals->next->next->next == NULL);
    cdbc_signal *sig0 = net.msgs[0].signals;
    cdbc_signal *sig1 = sig0->next;
    cdbc_signal *sig2 = sig1->next;
    REQUIRE(strcmp(sig0->name, "sig0") == 0);
    REQUIRE(sig0->mux_indicator == '\0');
    REQUIRE(sig0->start_bit == 5);
    REQUIRE(sig0->bit_size == 10);
    REQUIRE(sig0->byte_order == cdbc_LittleEndian);
    REQUIRE(sig0->value_type == cdbc_Signed);
    REQUIRE(sig0->factor == 1.);
    REQUIRE(sig0->offset == 0.);
    REQUIRE(sig0->minimum == -1.);
    REQUIRE(sig0->maximum == 1.);
    REQUIRE(strcmp(sig0->unit, "m/s") == 0);
    REQUIRE(sig0->receivers != NULL);
    REQUIRE(sig0->receivers->next != NULL);
    REQUIRE(sig0->receivers->next->next != NULL);
    REQUIRE(sig0->receivers->next->next->next != NULL);
    cdbc_node *recv0 = sig0->receivers;
    cdbc_node *recv1 = recv0->next;
    cdbc_node *recv2 = recv1->next;
    cdbc_node *recv3 = recv2->next;
    REQUIRE(strcmp(recv0->name, "a") == 0);
    REQUIRE(strcmp(recv1->name, "b") == 0);
    REQUIRE(strcmp(recv2->name, "c") == 0);
    REQUIRE(strcmp(recv3->name, "d") == 0);
    REQUIRE(sig1->mux_indicator == 'M');
    REQUIRE(sig1->value_type == cdbc_Unsigned);
    REQUIRE(sig2->mux_indicator == 'm');
    REQUIRE(sig2->mux_switch_value == 4);
    REQUIRE(sig2->byte_order == cdbc_BigEndian);
    free(net.membase);
  }
  SECTION("3") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                 "BO_ 1234 asdf1 : 8 trans\n"
                 "BO_ 4321 asdf2 : 8 trans\n";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(net.nmsgs == 2);
    REQUIRE(net.msgs[0].id == 1234);
    REQUIRE(strcmp(net.msgs[0].name, "asdf1") == 0);
    REQUIRE(net.msgs[0].message_size == 8);
    REQUIRE(strcmp(net.msgs[0].transmitter->name, "trans") == 0);
    REQUIRE(net.msgs[0].signals == NULL);
    REQUIRE(net.msgs[1].id == 4321);
    REQUIRE(strcmp(net.msgs[1].name, "asdf2") == 0);
    REQUIRE(net.msgs[1].message_size == 8);
    REQUIRE(strcmp(net.msgs[1].transmitter->name, "trans") == 0);
    REQUIRE(net.msgs[1].signals == NULL);
    free(net.membase);
  }
}

TEST_CASE("BO_TX_BU_", "[BO_TX_BU_]") {
  cdbc_result res;
  cdbc_network net{0};
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                 "BO_TX_BU_ 1234 : a b c d;\n";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(net.nmsgs == 0);
    REQUIRE(net.nmsg_trans == 1);
    REQUIRE(net.msg_trans != NULL);
    REQUIRE(net.msg_trans->message_id == 1234);
    REQUIRE(net.msg_trans->transmitters != NULL);
    REQUIRE(net.msg_trans->transmitters->next != NULL);
    REQUIRE(net.msg_trans->transmitters->next->next != NULL);
    REQUIRE(net.msg_trans->transmitters->next->next->next != NULL);
    REQUIRE(net.msg_trans->transmitters->next->next->next->next == NULL);
    REQUIRE(strcmp(net.msg_trans->transmitters->name, "a") == 0);
    REQUIRE(strcmp(net.msg_trans->transmitters->next->name, "b") == 0);
    REQUIRE(strcmp(net.msg_trans->transmitters->next->next->name, "c") == 0);
    REQUIRE(strcmp(net.msg_trans->transmitters->next->next->next->name, "d") ==
            0);
    free(net.membase);
  }
}

TEST_CASE("EV_", "[EV_]") {
  cdbc_result res;
  cdbc_network net{0};
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                 "EV_ evname : 1 [5|10] \"m/s\" 8.8 1234 DUMMY_NODE_VECTOR8001 "
                 "a, b, c, d;\n";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(net.nenv_vars == 1);
    REQUIRE(net.env_vars != NULL);
    REQUIRE(strcmp("evname", net.env_vars->name) == 0);
    REQUIRE(net.env_vars->type == cdbc_env_var_type_float);
    REQUIRE(net.env_vars->minimum == 5.);
    REQUIRE(net.env_vars->maximum == 10.);
    REQUIRE(strcmp("m/s", net.env_vars->unit) == 0);
    REQUIRE(net.env_vars->init_val == 8.8);
    REQUIRE(net.env_vars->id == 1234);
    REQUIRE(net.env_vars->access_type == cdbc_env_var_access_type_DUMMY_NODE_VECTOR8001);
    REQUIRE(net.env_vars->access_node != NULL);
    REQUIRE(net.env_vars->access_node->next != NULL);
    REQUIRE(net.env_vars->access_node->next->next != NULL);
    REQUIRE(net.env_vars->access_node->next->next->next != NULL);
    REQUIRE(net.env_vars->access_node->next->next->next->next == NULL);
    REQUIRE(strcmp(net.env_vars->access_node->name, "a") == 0);
    REQUIRE(strcmp(net.env_vars->access_node->next->name, "b") == 0);
    REQUIRE(strcmp(net.env_vars->access_node->next->next->name, "c") == 0);
    REQUIRE(strcmp(net.env_vars->access_node->next->next->next->name, "d") ==
            0);
    free(net.membase);
  }
}

TEST_CASE("ENVVAR_DATA_", "[ENVVAR_DATA_]") {
  cdbc_result res;
  cdbc_network net{0};
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                 "ENVVAR_DATA_ evname : 1234;\n";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(net.nenv_vars_data == 1);
    REQUIRE(net.env_vars_data != NULL);
    REQUIRE(strcmp(net.env_vars_data->name, "evname") == 0);
    REQUIRE(net.env_vars_data->size == 1234);
    free(net.membase);
  }
}
