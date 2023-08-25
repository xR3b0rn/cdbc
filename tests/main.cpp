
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
  cdbc_network net{ 0 };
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
    char dbc[] =
      "VERSION \"\"\n"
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
      " SG_MUL_VAL_\n" ;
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

TEST_CASE("BU_", "[BU_]") {
  cdbc_result res;
  cdbc_network net{ 0 };
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_: asdf";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(strcmp(net.nodes[0], "asdf") == 0);
    free(net.membase);
  }
}

TEST_CASE("VAL_TABLE_", "[VAL_TABLE_]") {
  cdbc_result res;
  cdbc_network net{ 0 };
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name;";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(strcmp(net.val_tables[0].name, "val_table_name") == 0);
    REQUIRE(net.val_tables[0].valdescs == NULL);
    free(net.membase);
  }
  SECTION("2") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name 40 \"meaning\";";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(strcmp(net.val_tables[0].name, "val_table_name") == 0);
    REQUIRE(net.val_tables[0].valdescs->value == 40);
    REQUIRE(strcmp(net.val_tables[0].valdescs->desc, "meaning") == 0);
    REQUIRE(net.val_tables[0].valdescs->next == NULL);
    free(net.membase);
  }
  SECTION("3") {
    char dbc[] = "VERSION \"\"\nNS_:\nBS_:\nBU_:\nVAL_TABLE_ val_table_name 40 \"meaning\" 41 \"second meaning\";";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == 0);
    REQUIRE(strcmp(net.val_tables[0].name, "val_table_name") == 0);
    REQUIRE(net.val_tables[0].valdescs->value == 40);
    REQUIRE(strcmp(net.val_tables[0].valdescs[0].desc, "meaning") == 0);
    REQUIRE(net.val_tables[0].valdescs->next != NULL);
    REQUIRE(net.val_tables[0].valdescs->next->value == 41);
    REQUIRE(strcmp(net.val_tables[0].valdescs->next->desc, "second meaning") == 0);
    REQUIRE(net.val_tables[0].valdescs->next->next == NULL);
    free(net.membase);
  }
}

