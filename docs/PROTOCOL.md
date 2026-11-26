## 1. Activity 1: OSland Secure Resource-Request Service (`bankersalgo.c`)

### Transport & Certificate Verification
Minimum TLS Version: Both `runServer()` and `runClient()` enforce TLS 1.2 or higher using `SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION)`.
Server Verification: The client enables `SSL_VERIFY_PEER` (validating the server's certificate against `cert.pem`) and `SSL_set1_host(ssl, host)` (verifying the certificate's hostname matches the target hosts). Without both checks, a client could connect to the server using a valid certificate issued for a different domain.
