#include "CdbcTest.h"

class CM_ : public CdbcTest {};

TEST_F(CM_, Network) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "CM_ \"network comment\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.comments.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(net.comments, 0).kind, cdbc_comment_kind_network);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.comments, 0).network.comment),
            "network comment");
}

TEST_F(CM_, Node) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "CM_ BU_ ecu \"node comment\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.comments.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(net.comments, 0).kind, cdbc_comment_kind_node);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.comments, 0).node.node_name), "ecu");
  EXPECT_EQ(sv(CDBC_ARR_GET(net.comments, 0).node.comment), "node comment");
}

TEST_F(CM_, Message) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "CM_ BO_ 1234 \"message comment\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.comments.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(net.comments, 0).kind, cdbc_comment_kind_message);
  EXPECT_EQ(CDBC_ARR_GET(net.comments, 0).message.message_id, 1234);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.comments, 0).message.comment),
            "message comment");
}

TEST_F(CM_, Signal) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "CM_ SG_ 1234 sig \"signal comment\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.comments.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(net.comments, 0).kind, cdbc_comment_kind_signal);
  EXPECT_EQ(CDBC_ARR_GET(net.comments, 0).signal.message_id, 1234);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.comments, 0).signal.signal_name), "sig");
  EXPECT_EQ(sv(CDBC_ARR_GET(net.comments, 0).signal.comment),
            "signal comment");
}

TEST_F(CM_, EnvVar) {
  const char *dbc = "VERSION \"\"\nNS_:\nBS_:\nBU_:\n"
                    "CM_ EV_ evname \"env var comment\";\n";
  EXPECT_EQ(FromMemory(dbc), cdbc_OK);
  EXPECT_EQ(net.comments.size, 1);
  EXPECT_EQ(CDBC_ARR_GET(net.comments, 0).kind, cdbc_comment_kind_env_var);
  EXPECT_EQ(sv(CDBC_ARR_GET(net.comments, 0).env_var.env_var_name), "evname");
  EXPECT_EQ(sv(CDBC_ARR_GET(net.comments, 0).env_var.comment),
            "env var comment");
}
