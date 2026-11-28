/*
 * OSland - Deadlock Avoidance and Secure Resource Service
 * STUDENT QUESTION VERSION
 *
 * Total: 50 marks
 *
 * Complete TODO 1 to TODO 6.
 * The TLS networking framework is supplied.
 *
 * ================ BUILD & RUN ================
 *
 * 1) Compile (inside the coursework devcontainer, or on any
 *    machine with gcc and the OpenSSL development files):
 *
 *        gcc -std=c11 -Wall -Wextra bankersalgo.c \
 *            -o bankersalgo -lssl -lcrypto
 *
 *    If the compiler reports "openssl/ssl.h: No such file
 *    or directory", install OpenSSL first
 *    (Linux: sudo apt install libssl-dev).
 *
 *    The empty skeleton gives a few "unused parameter"
 *    warnings - expected; they disappear as you complete
 *    the TODOs.
 *
 * 2) Create a self-signed certificate for localhost. The
 *    client verifies the hostname, so keep "localhost" if
 *    server and client run on the same machine:
 *
 *        openssl req -x509 -newkey rsa:2048 \
 *            -keyout key.pem -out cert.pem -days 365 \
 *            -nodes -subj "/CN=localhost" \
 *            -addext "subjectAltName=DNS:localhost"
 *
 * 3) Local mode (no network, no certificate needed):
 *
 *        ./bankersalgo
 *
 * 4) TLS server (one terminal):
 *
 *        export OSLAND_TOKEN=osland-coursework-2026
 *        export OSLAND_CLIENT_ID=student01
 *        ./bankersalgo server 8443 cert.pem key.pem
 *
 * 5) TLS client (second terminal, SAME OSLAND_TOKEN):
 *
 *        export OSLAND_TOKEN=osland-coursework-2026
 *        ./bankersalgo client localhost 8443 cert.pem \
 *            student01 1 1 0 2
 *
 *    Client arguments:
 *        client <host> <port> <cert> <client-id> \
 *               <pid> <r0> <r1> <r2>
 *
 *    OSLAND_TOKEN must be at least 16 characters and
 *    identical on server and client. The client ID must
 *    match OSLAND_CLIENT_ID set on the server.
 *
 *    The server prints extra detail on its own console;
 *    the client only receives AUTH OK / DECISION lines.
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/crypto.h>

#define P 5  /* number of processes */
#define R 3  /* number of resource types */

/* Starting data from the university starter file. */
int available[R] = {3, 3, 2};
int total[R] = {10, 5, 7};

int allocation[P][R] = {
    {0, 1, 0},
    {2, 0, 0},
    {3, 0, 2},
    {2, 1, 1},
    {0, 0, 2}
};

int maximum[P][R] = {
    {7, 5, 3},
    {3, 2, 2},
    {9, 0, 2},
    {2, 2, 2},
    {4, 3, 3}
};

int need[P][R];

/* =================================================
   TODO 1: NEED MATRIX CALCULATION (6 MARKS)
   =================================================

   Calculate:
       Need = Maximum - Allocation

   Requirements:
   - Use nested loops.
   - Calculate for every process and resource.
   - Do not modify Maximum or Allocation.
*/

void calculateNeed(void)
{
    /* TODO 1: Write your code here */
    for (int i = 0; i < P; i++) {
        // Loop through each resource type
        for (int j = 0; j < R; j++) {
            // Caluting the remaining resources needed
            // Resources are allocated from the maximum
            need[i][j] = maximum[i][j] - allocation[i][j];
        }
    }
}

/* =================================================
   TODO 2: SYSTEM STATE VALIDATION (6 MARKS)
   =================================================

   Check:
   1. Available resources are non-negative.
   2. Allocation does not exceed Maximum.
   3. Available + allocated = Total for each resource.

   Return 1 if valid, otherwise 0.
*/
// checking the current resource is valid
int validateState(void)
{   /* TODO 2: Write your code here */
    // Looping through each resources
    for (int j = 0; j < R; j++) {
        // Initialising number of resources to zero
        int used = 0;

        // Check if resources are available and if total resources are negative
        if (available[j] < 0 || total[j] < 0) {
            return 0; // Return 0 because the state is invalid
        }

        for (int i = 0; i < P; i++) {
            // Checking if maximum resources are negative or is greater than total resources
            if (maximum[i][j] < 0 || maximum[i][j] > total[j] ||
                // Checking if the resources are negative
                allocation[i][j] < 0 ||
                // Checking if the resources exceed the maximum is need
                allocation[i][j] > maximum[i][j]) {
                return 0;
            }
            // Add the resources to used count
            used += allocation[i][j];
        }

        if (used + available[j] != total[j]) {
            return 0;
        }
    }

    return 1; // Return 1 because all the validation have passed
}

/* =================================================
   TODO 3: BANKER'S SAFETY ALGORITHM (12 MARKS)
   =================================================

   Implement:
   1. Work = Available.
   2. Finish[i] = false.
   3. Find an unfinished process with Need <= Work.
   4. Add its Allocation to Work.
   5. Mark the process finished.
   6. Store its PID in safeSequence.
   7. Repeat until all processes finish or no
      further process can execute.

   Return 1 for SAFE, 0 for UNSAFE.
*/
int safetyAlgorithm(int safeSequence[P])
{   /* TODO 3: Write your code here */
    int work[R];
    int finished[P] = {0};
    int count = 0;

    calculateNeed();
    if (!validateState()) {
        return 0;
    }

    for (int j = 0; j < R; j++) {
        work[j] = available[j];
    }

    while (count < P) {
        int found = 0;

        for (int i = 0; i < P; i++) {
            if (finished[i]) {
                continue;
            }

            int canFinish = 1;
            for (int j = 0; j < R; j++) {
                if (need[i][j] > work[j]) {
                    canFinish = 0;
                    break;
                }
            }

            if (canFinish) {
                for (int j = 0; j < R; j++) {
                    work[j] += allocation[i][j];
                }
                finished[i] = 1;
                safeSequence[count] = i;
                count++;
                found = 1;
            }
        }

        if (!found) {
            return 0;
        }
    }

    return 1;
}

/* =================================================
   TODO 4: RESOURCE REQUEST ALGORITHM (12 MARKS)
   =================================================

   Requirements:
   1. Validate process ID.
   2. Check Request <= Need.
   3. Check Request <= Available.
   4. Temporarily allocate resources.
   5. Execute the safety algorithm.
   6. Grant request if safe.
   7. Roll back allocation if unsafe.
   8. Return 1 if granted, otherwise 0.
*/
int requestResources(int pid, int request[R])
{   /* TODO 4: Write your code here */
    int sequence[P];

    if (pid < 0 || pid >= P || !validateState()) {
        return 0;
    }

    calculateNeed();
    for (int j = 0; j < R; j++) {
        if (request[j] < 0 || request[j] > need[pid][j] ||
            request[j] > available[j]) {
            return 0;
        }
    }

    for (int j = 0; j < R; j++) {
        available[j] -= request[j];
        allocation[pid][j] += request[j];
    }

    if (safetyAlgorithm(sequence)) {
        printf("System remains SAFE.\nSafe sequence: ");
        for (int i = 0; i < P; i++) {
            printf("P%d ", sequence[i]);
        }
        printf("\n");
        return 1;
    }

    for (int j = 0; j < R; j++) {
        available[j] += request[j];
        allocation[pid][j] -= request[j];
    }
    calculateNeed();
    printf("Unsafe state detected. Allocation rolled back.\n");
    return 0;
}

/* =================================================
   TODO 5: RESOURCE RELEASE (7 MARKS)
   =================================================

   Requirements:
   1. Validate process ID.
   2. Validate release quantities.
   3. Ensure Release <= Allocation.
   4. Update Allocation and Available.
   5. Return 1 if successful, otherwise 0.
*/
int releaseResources(int pid, int release[R])
{   /* TODO 5: Write your code here */
    if (pid < 0 || pid >= P || !validateState()) {
        return 0;
    }

    for (int j = 0; j < R; j++) {
        if (release[j] < 0 || release[j] > allocation[pid][j]) {
            return 0;
        }
    }

    for (int j = 0; j < R; j++) {
        allocation[pid][j] -= release[j];
        available[j] += release[j];
    }

    calculateNeed();
    return 1;
}

/* =================================================
   TODO 6: OS STATE REPORTING (7 MARKS)
   =================================================

   Display:
   - Process ID
   - Allocation matrix
   - Maximum matrix
   - Need matrix
   - Available resources

   Format the output as a readable table.
*/
void displayState(void)
{   /* TODO 6: Write your code here */
    calculateNeed();

    printf("\nProcess   Allocation   Maximum      Need\n");
    for (int i = 0; i < P; i++) {
        printf("P%-8d %d %d %d        %d %d %d        %d %d %d\n",
               i,
               allocation[i][0], allocation[i][1], allocation[i][2],
               maximum[i][0], maximum[i][1], maximum[i][2],
               need[i][0], need[i][1], need[i][2]);
    }

    printf("\nAvailable: %d %d %d\n",
           available[0], available[1], available[2]);
    printf("Total:     %d %d %d\n",
           total[0], total[1], total[2]);
}

/* =================================================
   SUPPLIED OPERATING SYSTEM MENU
   ================================================= */
int localMenu(void)
{
    int choice, pid, numbers[R];
    int sequence[P];

    while (1) {
        printf("\n========== BANKER'S ALGORITHM ==========\n");
        printf("1. Display resource state\n");
        printf("2. Check safe or unsafe state\n");
        printf("3. Request resources\n");
        printf("4. Release resources\n");
        printf("5. Validate resource state\n");
        printf("6. Exit\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Input ended or invalid. Goodbye.\n");
            break;
        }

        switch (choice) {
            case 1:
                displayState();
                break;

            case 2:
                if (safetyAlgorithm(sequence)) {
                    printf("SAFE STATE\nSafe sequence: ");
                    for (int i = 0; i < P; i++) {
                        printf("P%d ", sequence[i]);
                    }
                    printf("\n");
                } else {
                    printf("UNSAFE STATE (or invalid resource data)\n");
                }
                break;

            case 3:
                printf("Enter process ID (0 to 4): ");
                if (scanf("%d", &pid) != 1) return 1;
                printf("Enter request for resources A B C (e.g. 1 0 2): ");
                for (int j = 0; j < R; j++) {
                    if (scanf("%d", &numbers[j]) != 1) return 1;
                }
                if (requestResources(pid, numbers)) {
                    printf("REQUEST GRANTED\n");
                } else {
                    printf("REQUEST DENIED\n");
                }
                break;

            case 4:
                printf("Enter process ID (0 to 4): ");
                if (scanf("%d", &pid) != 1) return 1;
                printf("Enter resources to release A B C (e.g. 1 0 0): ");
                for (int j = 0; j < R; j++) {
                    if (scanf("%d", &numbers[j]) != 1) return 1;
                }
                if (releaseResources(pid, numbers)) {
                    printf("RESOURCES RELEASED\n");
                } else {
                    printf("INVALID RELEASE\n");
                }
                break;

            case 5:
                printf(validateState() ? "STATE VALID\n" : "STATE INVALID\n");
                break;

            case 6:
                printf("Goodbye.\n");
                return 0;

            default:
                printf("Choose a number from 1 to 6.\n");
        }
    }
    return 0;
}

/* =================================================
   SUPPLIED SECURE NETWORKING COMPONENT
   ================================================= */
#define PORT 8443
#define LINE_SIZE 256
#define TOKEN_SIZE 64

const char *processTokens[P];

int validToken(const char *token)
{
    if (token == NULL || strlen(token) != TOKEN_SIZE) return 0;
    for (int i = 0; i < TOKEN_SIZE; i++) {
        if (!isxdigit((unsigned char)token[i])) return 0;
    }
    return 1;
}

/* Returns 1 only for a non-negative integer within the given limit. */
int readNumber(const char *text, int limit, int *value)
{
    if (text == NULL || *text == '\0') return 0;
    for (const char *p = text; *p; p++) {
        if (*p < '0' || *p > '9') return 0;
    }
    char *end;
    errno = 0;
    long number = strtol(text, &end, 10);
    if (errno != 0 || *end != '\0' || number < 0 || number > limit)
        return 0;
    *value = (int)number;
    return 1;
}

int loadTokens(void)
{
    int enabled = 0;
    for (int i = 0; i < P; i++) {
        char name[32];
        snprintf(name, sizeof(name), "BANKER_TOKEN_P%d", i);
        processTokens[i] = getenv(name);
        if (processTokens[i] == NULL) continue; /* Disabled process. */
        if (!validToken(processTokens[i])) {
            fprintf(stderr, "%s must be a 64-character hexadecimal token.\n", name);
            return 0;
        }
        for (int j = 0; j < i; j++) {
            if (processTokens[j] != NULL &&
                CRYPTO_memcmp(processTokens[j], processTokens[i], TOKEN_SIZE) == 0) {
                fprintf(stderr, "Each process needs a different token.\n");
                return 0;
            }
        }
        enabled++;
    }
    if (!enabled) fprintf(stderr, "Set at least one BANKER_TOKEN_P0 to P4.\n");
    return enabled > 0;
}

int authenticate(const char *token)
{
    int identity = -1;
    if (!validToken(token)) return -1;
    for (int i = 0; i < P; i++) {
        if (processTokens[i] != NULL &&
            CRYPTO_memcmp(processTokens[i], token, TOKEN_SIZE) == 0)
            identity = i;
    }
    return identity;
}

int setTimeouts(int fd)
{
    struct timeval timeout = {5, 0};
    return setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == 0 &&
           setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) == 0;
}


int receiveLine(SSL *ssl, char line[LINE_SIZE])
{
    struct timespec start, now;
    if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) return 0;
    for (int i = 0; i < LINE_SIZE - 1; i++) {
        if (clock_gettime(CLOCK_MONOTONIC, &now) != 0 ||
            now.tv_sec - start.tv_sec >= 5) return 0;
        unsigned char ch;
        if (SSL_read(ssl, &ch, 1) != 1) return 0;
        if (ch == '\n') {
            line[i] = '\0';
            return 1;
        }
        if ((ch < 32 && ch != '\t') || ch > 126) return -1;
        line[i] = (char)ch;
    }
    return -1;
}

int sendLine(SSL *ssl, const char *line)
{
    int length = (int)strlen(line);
    int sent = 0;
    while (sent < length) {
        int n = SSL_write(ssl, line + sent, length - sent);
        if (n <= 0) return 0;
        sent += n;
    }
    return 1;
}


void handleRequest(char line[LINE_SIZE], char reply[LINE_SIZE])
{
    char *fields[6];
    char *save = NULL;
    for (int i = 0; i < 6; i++) {
        fields[i] = strtok_r(i == 0 ? line : NULL, " \t", &save);
        if (fields[i] == NULL) {
            strcpy(reply, "ERROR MALFORMED\n");
            return;
        }
    }
    if (strtok_r(NULL, " \t", &save) != NULL || strcmp(fields[0], "REQUEST") != 0) {
        strcpy(reply, "ERROR MALFORMED\n");
        return;
    }
    int pid, request[R];
    if (!readNumber(fields[2], P - 1, &pid)) {
        strcpy(reply, "ERROR MALFORMED\n");
        return;
    }
    for (int j = 0; j < R; j++) {
        if (!readNumber(fields[j + 3], INT_MAX, &request[j])) {
            strcpy(reply, "ERROR MALFORMED\n");
            return;
        }
    }
    int identity = authenticate(fields[1]);
    if (identity < 0) {
        strcpy(reply, "ERROR AUTHENTICATION\n");
        return;
    }
    if (identity != pid) {
        strcpy(reply, "ERROR AUTHORISATION\n");
        return;
    }

    int granted = requestResources(pid, request);
    snprintf(reply, LINE_SIZE, "%s AVAILABLE %d %d %d\n",
             granted ? "GRANTED" : "DENIED", available[0], available[1], available[2]);
    printf("P%d requested %d %d %d: %s", pid, request[0], request[1], request[2], reply);
}

int runServer(void)
{
    if (!loadTokens()) return 1;
    SSL_CTX *ctx = SSL_CTX_new(TLS_server_method());
    if (ctx == NULL) return 1;
    if (!SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION) ||
        SSL_CTX_use_certificate_file(ctx, "server.crt", SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_use_PrivateKey_file(ctx, "server.key", SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_check_private_key(ctx) != 1) {
        fprintf(stderr, "TLS setup failed. Check server.crt and server.key.\n");
        ERR_print_errors_fp(stderr);
        SSL_CTX_free(ctx);
        return 1;
    }
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        perror("socket");
        SSL_CTX_free(ctx);
        return 1;
    }
    int reuse = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) != 0) {
        perror("setsockopt");
        close(listener);
        SSL_CTX_free(ctx);
        return 1;
    }
    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) != 0 ||
        listen(listener, 8) != 0) {
        perror("bind/listen");
        close(listener);
        SSL_CTX_free(ctx);
        return 1;
    }
    printf("TLS server listening on localhost:%d\n", PORT);
    printf("Initial available: %d %d %d\n", available[0], available[1], available[2]);
    for (;;) {
        int fd = accept(listener, NULL, NULL);
        if (fd < 0) {
            if (errno == EINTR) continue;
            perror("accept");
            break;
        }
        SSL *ssl = SSL_new(ctx);
        if (ssl == NULL || !setTimeouts(fd) || SSL_set_fd(ssl, fd) != 1) {
            fprintf(stderr, "Client setup failed.\n");
        } else if (SSL_accept(ssl) != 1) {
            fprintf(stderr, "TLS handshake failed or client disconnected.\n");
        } else {
            char line[LINE_SIZE], reply[LINE_SIZE];
            int result = receiveLine(ssl, line);
            if (result == 0) {
                printf("Client disconnected or timed out before a complete request.\n");
            } else {
                if (result < 0) strcpy(reply, "ERROR MALFORMED\n");
                else handleRequest(line, reply);
                if (strncmp(reply, "ERROR", 5) == 0) printf("Rejected: %s", reply);
                if (!sendLine(ssl, reply))
                    fprintf(stderr, "Client disconnected before response delivery.\n");
            }
            OPENSSL_cleanse(line, sizeof(line));
            SSL_shutdown(ssl);
        }
        SSL_free(ssl);
        close(fd);
    }
    close(listener);
    SSL_CTX_free(ctx);
    return 1;
}

int runClient(char *arguments[])
{
    int pid, request[R];
    const char *token = getenv("BANKER_TOKEN");
    if (!validToken(token)) {
        fprintf(stderr, "Set BANKER_TOKEN to a 64-character hexadecimal token.\n");
        return 1;
    }
    if (!readNumber(arguments[0], P - 1, &pid)) {
        fprintf(stderr, "Invalid process ID.\n");
        return 1;
    }
    for (int j = 0; j < R; j++) {
        if (!readNumber(arguments[j + 1], INT_MAX, &request[j])) {
            fprintf(stderr, "Resource counts must be non-negative integers.\n");
            return 1;
        }
    }
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (ctx == NULL) return 1;
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);
    if (!SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION) ||
        SSL_CTX_load_verify_locations(ctx, "server.crt", NULL) != 1) {
        fprintf(stderr, "Cannot load trusted server certificate.\n");
        SSL_CTX_free(ctx);
        return 1;
    }
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        SSL_CTX_free(ctx);
        return 1;
    }
    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (!setTimeouts(fd) || connect(fd, (struct sockaddr *)&address, sizeof(address)) != 0) {
        perror("connect/setup");
        close(fd);
        SSL_CTX_free(ctx);
        return 1;
    }
    SSL *ssl = SSL_new(ctx);
    int status = 1;
    if (ssl == NULL || SSL_set_fd(ssl, fd) != 1 ||
        SSL_set_tlsext_host_name(ssl, "localhost") != 1 ||
        SSL_set1_host(ssl, "localhost") != 1 || SSL_connect(ssl) != 1) {
        fprintf(stderr, "TLS connection or certificate verification failed.\n");
        ERR_print_errors_fp(stderr);
    } else {
        char line[LINE_SIZE], reply[LINE_SIZE];
        printf("Connected using %s (server certificate verified).\n", SSL_get_version(ssl));
        snprintf(line, sizeof(line), "REQUEST %s %d %d %d %d\n",
                 token, pid, request[0], request[1], request[2]);
        if (sendLine(ssl, line) && receiveLine(ssl, reply) == 1) {
            printf("Server: %s\n", reply);
            status = strncmp(reply, "GRANTED ", 8) == 0 ? 0 : 2;
        } else {
            fprintf(stderr, "No complete response. Allocation outcome may be unknown; do not retry blindly.\n");
        }
        OPENSSL_cleanse(line, sizeof(line));
        SSL_shutdown(ssl);
    }
    SSL_free(ssl);
    close(fd);
    SSL_CTX_free(ctx);
    return status;
}

/* =================================================
   MAIN FUNCTION
   ================================================= */
int main(int argc, char *argv[])
{
    signal(SIGPIPE, SIG_IGN);
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (argc == 1) return localMenu();
    if (argc == 2 && strcmp(argv[1], "server") == 0) return runServer();
    if (argc == 6 && strcmp(argv[1], "client") == 0) return runClient(&argv[2]);
    fprintf(stderr, "Usage: %s [server | client PID A B C]\n", argv[0]);
    return 1;
}
