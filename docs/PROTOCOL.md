## 1. Activity 1: OSland Secure Resource-Request Service (`bankersalgo.c`)

### Transport & Certificate Verification
Minimum TLS Version: Both `runServer()` and `runClient()` enforce TLS 1.2 or higher using `SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION)`.
