## 1. Activity 1: OSland Secure Resource-Request Service (`bankersalgo.c`)

### Transport & Certificate Verification
- Minimum TLS Version: Both `runServer()` and `runClient()` enforce TLS 1.2 or higher using `SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION)`.
- Server Verification: The client enables `SSL_VERIFY_PEER` (validating the server's certificate against `cert.pem`) and `SSL_set1_host(ssl, host)` (verifying the certificate's hostname matches the target hosts). Without both checks, a client could connect to the server using a valid certificate issued for a different domain.

### Buffer Limits
- Delimiter & Size: Messages are distiguished by ('\n') ASCII strings stored in a 512 byte buffer, allowing for a max one sentence limit of **512 character** plus the terminator (`'\0'`).
- Input Santisation: `tlsReadLine()` reads one byte at a time and immediately rejects any message containing embeddeded null bytes (`'\0'`) or returns (`'\r'`) and for any lines exceeding 511 byte.s

### Message Structure/Sequence
- Once the TLS handshake completes, the client and server exchange four messages in this order:
  1. Client -> Server: `AUTH <client_id> <osland_token>\n`
  2. Server -> Client: `AUTH OK\n`
  3. Client -> Server: `REQUEST <pid> <r0> <r1> <r2>\n`
  4. Server -> Client: `DECISION <GRANTED|DENIED>; available=[<a0>,<a1>,<a2>]\n`
 
### Errors and Responses
If a client sends invalid input or fails authentication then `serveClient()` responds with an error line and closes the connection made: 
- Malformed `AUTH` syntax or invalid ID characters (`validId()`): `ERROR malformed authentication\n`
- Mismatched `OSLAND_CLIENT_ID` or `OSLAND_TOKEN`: `ERROR authentication failed\n`
- Malformed `REQUEST` syntax (`parseRequest()`): `ERROR malformed request\n`




## 2. Activity 2: Summer Ball Ticket (`summer_ball_gate.py`)

### Config Channels
- Parameters: Recieved from the SHA-256 digest (`PERSONAL`) of the stripped `STUDENT_ID`:
  1. `EVENT`: `"su-ball-2027-" + PERSONAL.hex()[:4]`
  2. `STEP`: `10 + PERSONAL[0] % 21` (10–30 second TOTP interval)
  3. `DIGITS`: `6 + PERSONAL[1] % 3` (6–8 digit OTP length)

- The `BOX_OFFICE` uses TLS whereas `HUB` uses plain TCP + HMAC since the Wallet sends a one time secret `order_code` to `BOX_OFFICE` and receives a cryptographic `secret` seed in return.
    - If intercepted, an attacker could steal the ticket or generate valid TOTP codes, so **confidentiality** via TLS 1.2+ is mandatory.
    - On the other hand, Gate-to-Hub sync messages only contain non-secret ticket IDs (`T-0001`). The Hub does not need encryption, it only needs **authenticity and integrity** (proving a real gate sent the list and nobody altered it), which HMAC-SHA256 provides over plain TCP.


### --
- Offline Ticket Verification: A ticket is formatted as `urlsafe_b64(canonical_json) + "." + urlsafe_b64(ed25519_sig)`.
    - Sorting the JSON keys (`event`, `id`, `name`) guarantees identical byte output before signing. Scanners hold `PUBLIC_KEY` and verify the signature mathematically without needing internet access.
- Ticket Downloading (Wallet -> Box Office): With TLS 1.2+, the Wallet sends `{"order_code": "<code>"}`. The Box Office checks SHA-256 hash of the code, marks it as redeemed adn then returns `{"ticket": "<signed_ticket>", "secret": "<urlsafe_b64_secret>"}`—or `{"error": "order code already used"}` / `{"error": "unknown order code"}` if invalid.
- QR Code: `Wallet.show()` combines the signed ticket with a live RFC 6238 TOTP code (`<signed_ticket>.<totp_code>`), keeping `self.secret` private inside the Wallet.
