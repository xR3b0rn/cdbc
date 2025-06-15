#include <cstring>

#include <gtest/gtest.h>

#include <cdbc/cdbc.h>

// TEST(BO_SG_, BO_SG_) {
//   cdbc_result res;
//   cdbc_network net;
//   {
//     const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
//                       "BO_ 1234 asdf : 8 trans\n";
//     EXPECT_EQ(cdbc_dbc_from_memory(dbc, &net, &res), cdbc_OK);
//     EXPECT_EQ(net.msgs->id, 1234);
//     EXPECT_STREQ(net.msgs->name, "asdf");
//     EXPECT_EQ(net.msgs->message_size, 8);
//     EXPECT_STREQ(net.msgs->transmitter.name, "trans");
//     cdbc_dbc_free(&net);
//   }
//   {
//     const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
//                       "BO_ 1234 asdf : 8 trans\n"
//                       " SG_ sig0:5|10@1-(1,0)[-1|1]\"m/s\"a,b,c,d"
//                       " SG_ sig1 M : 5|10@1+ (1,0) [-1|1] \"m/s\" a, b, c,d"
//                       " SG_ sig2 m4:5|10@0-(1,0)[-1|1]\"m/s\"a, b, c,d";
//     EXPECT_EQ(cdbc_dbc_from_memory(dbc, &net, &res), cdbc_OK);
//     EXPECT_NE(net.msgs->sigs, nullptr);
//     EXPECT_NE(net.msgs->sigs->next, nullptr);
//     EXPECT_NE(net.msgs->sigs->next->next, nullptr);
//     EXPECT_EQ(net.msgs->sigs->next->next->next, nullptr);
//     cdbc_signal *sig0 = net.msgs->sigs;
//     cdbc_signal *sig1 = net.msgs->sigs->next;
//     cdbc_signal *sig2 = net.msgs->sigs->next->next;
//     EXPECT_STREQ(sig0->name, "sig0");
//     EXPECT_EQ(sig0->mux_indicator, '\0');
//     EXPECT_EQ(sig0->start_bit, 5);
//     EXPECT_EQ(sig0->bit_size, 10);
//     EXPECT_EQ(sig0->byte_order, cdbc_LittleEndian);
//     EXPECT_EQ(sig0->value_type, cdbc_Signed);
//     EXPECT_EQ(sig0->factor, 1.);
//     EXPECT_EQ(sig0->offset, 0.);
//     EXPECT_EQ(sig0->minimum, -1.);
//     EXPECT_EQ(sig0->maximum, 1.);
//     EXPECT_STREQ(sig0->unit, "m/s");
//     cdbc_node *recv0 = &sig0->receivers->node;
//     cdbc_node *recv1 = &sig0->receivers->next->node;
//     cdbc_node *recv2 = &sig0->receivers->next->next->node;
//     cdbc_node *recv3 = &sig0->receivers->next->next->next->node;
//     EXPECT_STREQ(recv0->name, "a");
//     EXPECT_STREQ(recv1->name, "b");
//     EXPECT_STREQ(recv2->name, "c");
//     EXPECT_STREQ(recv3->name, "d");
//     EXPECT_EQ(sig1->mux_indicator, 'M');
//     EXPECT_EQ(sig1->value_type, cdbc_Unsigned);
//     EXPECT_EQ(sig2->mux_indicator, 'm');
//     EXPECT_EQ(sig2->mux_switch_value, 4);
//     EXPECT_EQ(sig2->byte_order, cdbc_BigEndian);
//     cdbc_dbc_free(&net);
//   }
//   {
//     const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
//                       "BO_ 1234 asdf1 : 8 trans\n"
//                       "BO_ 4321 asdf2 : 8 trans\n";
//     EXPECT_EQ(cdbc_dbc_from_memory(dbc, &net, &res), cdbc_OK);
//     EXPECT_EQ(net.msgs->id, 1234);
//     EXPECT_STREQ(net.msgs->name, "asdf1");
//     EXPECT_EQ(net.msgs->message_size, 8);
//     EXPECT_STREQ(net.msgs->transmitter.name, "trans");
//     EXPECT_EQ(net.msgs->next->id, 4321);
//     EXPECT_STREQ(net.msgs->next->name, "asdf2");
//     EXPECT_EQ(net.msgs->next->message_size, 8);
//     EXPECT_STREQ(net.msgs->next->transmitter.name, "trans");
//     cdbc_dbc_free(&net);
//   }
// }
//
// TEST(BO_TX_BU_, BO_TX_BU_) {
//   cdbc_result res;
//   cdbc_network net;
//   {
//     const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
//                       "BO_TX_BU_ 1234 : a b c d;\n";
//     EXPECT_EQ(cdbc_dbc_from_memory(dbc, &net, &res), cdbc_OK);
//     EXPECT_NE(net.msg_trans, nullptr);
//     EXPECT_EQ(net.msg_trans->message_id, 1234);
//     EXPECT_STREQ(net.msg_trans->transmitters->node.name, "a");
//     EXPECT_STREQ(net.msg_trans->transmitters->next->node.name, "b");
//     EXPECT_STREQ(net.msg_trans->transmitters->next->next->node.name, "c");
//     EXPECT_STREQ(net.msg_trans->transmitters->next->next->next->node.name,
//     "d"); cdbc_dbc_free(&net);
//   }
// }
//
// TEST(EV_, EV_) {
//   cdbc_result res;
//   cdbc_network net;
//   {
//     const char *dbc =
//         "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
//         "EV_ evname : 1 [5|10] \"m/s\" 8.8 1234 DUMMY_NODE_VECTOR8001 "
//         " a, b, c, d; \n ";
//     EXPECT_EQ(cdbc_dbc_from_memory(dbc, &net, &res), cdbc_OK);
//     EXPECT_NE(net.env_vars, nullptr);
//     EXPECT_STREQ("evname", net.env_vars->name);
//     EXPECT_EQ(net.env_vars->type, cdbc_env_var_type_float);
//     EXPECT_EQ(net.env_vars->minimum, 5.);
//     EXPECT_EQ(net.env_vars->maximum, 10.);
//     EXPECT_STREQ("m/s", net.env_vars->unit);
//     EXPECT_EQ(net.env_vars->init_val, 8.8);
//     EXPECT_EQ(net.env_vars->id, 1234);
//     EXPECT_EQ(net.env_vars->access_type,
//               cdbc_env_var_access_type_DUMMY_NODE_VECTOR8001);
//     EXPECT_STREQ(net.env_vars->access_nodes.node.name, "a");
//     EXPECT_STREQ(net.env_vars->access_nodes.next->node.name, "b");
//     EXPECT_STREQ(net.env_vars->access_nodes.next->next->node.name, "c");
//     EXPECT_STREQ(net.env_vars->access_nodes.next->next->next->node.name,
//     "d"); cdbc_dbc_free(&net);
//   }
// }
//
// TEST(ENVVAR_DATA_, ENVVAR_DATA_) {
//   cdbc_result res;
//   cdbc_network net;
//   {
//     const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
//                       "ENVVAR_DATA_ evname : 1234;\n";
//     EXPECT_EQ(cdbc_dbc_from_memory(dbc, &net, &res), cdbc_OK);
//     EXPECT_NE(net.env_vars_data, nullptr);
//     EXPECT_STREQ(net.env_vars_data->name, "evname");
//     EXPECT_EQ(net.env_vars_data->size, 1234);
//     cdbc_dbc_free(&net);
//   }
// }
//
// TEST(SGTYPE_, SGTYPE_) {
//   cdbc_result res;
//   cdbc_network net;
//   {
//     const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
//                       "SGTYPE_ EngineTemp : 16@1- (1,-40) [-40|215] \"°C\" "
//                       "-40, TempValueTable;\n";
//     EXPECT_EQ(cdbc_dbc_from_memory(dbc, &net, &res), cdbc_OK);
//     EXPECT_STREQ(net.sgtypes->name, "EngineTemp");
//     EXPECT_EQ(net.sgtypes->bit_size, 16);
//     EXPECT_EQ(net.sgtypes->byte_order, cdbc_LittleEndian);
//     EXPECT_EQ(net.sgtypes->value_type, cdbc_Signed);
//     EXPECT_EQ(net.sgtypes->factor, 1.);
//     EXPECT_EQ(net.sgtypes->offset, -40.);
//     EXPECT_EQ(net.sgtypes->minimum, -40.);
//     EXPECT_EQ(net.sgtypes->maximum, 215.);
//     EXPECT_STREQ(net.sgtypes->unit, "°C");
//     EXPECT_EQ(net.sgtypes->default_value, -40.);
//     EXPECT_STREQ(net.sgtypes->value_table_name, "TempValueTable");
//     cdbc_dbc_free(&net);
//   }
// }
