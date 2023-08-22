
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
    REQUIRE(std::strcmp(net.version.version, "1.0.0") == 0);
  }
  SECTION("2") {
    char dbc[] = "VERSION \"1.0.0\"\r\n";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(std::strcmp(net.version.version, "1.0.0") == 0);
  }
  SECTION("3") {
    char dbc[] = "VERSION \t \"1.0.0\"\r";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(std::strcmp(net.version.version, "1.0.0") == 0);
  }
  SECTION("3") {
    char dbc[] = "";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_VERSION);
  }
}

TEST_CASE("NS_", "[NS_]") {
  cdbc_result res;
  cdbc_network net{ 0 };
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:\r\n\tCM_";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(net.new_symbols.ns & cdbc_new_symbol_CM_);
    REQUIRE(!(net.new_symbols.ns & cdbc_new_symbol_BA_DEF_));
  }
  SECTION("1") {
    char dbc[] = "VERSION \"\"\nNS_:";
    REQUIRE(cdbc_dbc_from_memory(dbc, &net, &res) == cdbc_BS_);
    REQUIRE(net.new_symbols.ns == 0);
  }
}

