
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
#include <stdbool.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

#define P 5
#define R 3
#define BUFFER 512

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
    /* TODO 1: Fayaazs code for todo1 */
    for (int r= 0; r < P; r= r+ 1) //The first loop that starts r (for rows of the matrix) at 0 and + by 1 until less than P
    {
        for (int c= 0; c< R; c= c+ 1) //The nested loop that starts c(for column) at 0 and adds by 1 until less than R.
        {
            need[r][c]= maximum[r][c]- allocation[r][c]; //Need Matrix calculation= maximun[r][c]-allocation[r][c]. r and c in this context refer to the row and column of the matrix.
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
   TODO 2 BELOW:
*/

int validateState(void)
{
    for (int j = 0; j < R; j++) {
        /* Available pool cannot be negative / none available */
        if (available[j] < 0) {
            return 0;
        }

        int allocatedSum = 0;

        for (int i = 0; i < P; i++) {

            /* checks that each processes allocation of the current resource is within the maximum for it */
            if (allocation[i][j] < 0 || allocation[i][j] > maximum[i][j]) {
                return 0;
            }

            allocatedSum += allocation[i][j];
        }

        /* Check that all resources are checked  */
        if (available[j] + allocatedSum != total[j]) {
            return 0;
        }
    }

    return 1;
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
{
    /* TODO 3: Fayaazs todo3 code*/
    int work[R]; // an array called work with R elements 
    int finish[P]={0}; //array called finsih with elements P starting at 0 (false)
    int count = 0; //count starting at 0

    for (int j=0; j< R; j = j+1) //for loop where int j at 0 and increments by +1 until less than R
        work[j]= available[j]; //work is available

    while (count < P) //while count less than p:
    {
        int progress = 0; //progress starting at 0 (false)

        for (int i=0; i<P; i= i+1) //checks through processes, i, starting at 0 and + 1 until less than P. 
        {
            if (finish[i]) //if process i done,
                continue; //continue to next process

            int ok=1; //ok starts at 1 so is true, means process i can execute
            for (int j=0; j<R; j=j+1) //checks for process i throughh every resource.
            {
                if (need[i][j] > work[j]) // if need is greater than work for the resource,
                {
                    ok=0; //can't run so ok set to 0/false
                    break; //breaks loop and stops checking the resources
                }
            }
            if (ok) //if need less than work for resource, i can execute so ok = true
            {
                for (int j=0; j<R; j=j+1) //searches through resources again
                {
                    work[j]=work[j]+allocation[i][j]; //process finished so work added to allocation 
                }
                finish [i] = 1; //process finished so finish is set to true/1
                safeSequence[count] = i; //stores process id in safeSequence at count 
                progress = 1; //also set to true as finished a process so progress made
                count=count+1; //count increased by 1

                }
            }

            if (!progress) //if progress is false, this means no process could execute so in a unsafe state
            {
                return 0; //returns 0 as in a unsafe state
            }
        }
        return 1; //otherwise if processes finished returns 1 as in a safe state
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
{
    int sequence[P];

    if (pid < 0 || pid >= P || request == NULL || !validateState()) {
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

    calculateNeed();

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
{
    if (pid < 0 || pid >= P) {
    return 0;
    }

    /* validate so that partial resources arent released to the pool of available resources */
    for (int j = 0; j < R; j++) {
        
        if (release[j] < 0 || release[j] > allocation[pid][j]) {
            return 0;
        }
    }

    /* returning the released resources back to the available pool */
    for (int j = 0; j < R; j++) {     
        allocation[pid][j] -= release[j];
        available[j] += release[j];
    }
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
{
    /* Calculate the latest Need values before displaying them. */
    calculateNeed();

    printf("\n%-10s %-17s %-17s %-17s\n",
           "Process", "Allocation (A B C)", "Maximum (A B C)", "Need (A B C)");
    printf("----------------------------------------------------------------\n");

    /* Show each process and its three resource values. */
    for (int i = 0; i < P; i++) {
        printf("P%-9d %-2d %-2d %-11d %-2d %-2d %-11d %-2d %-2d %-2d\n",
               i,
               allocation[i][0], allocation[i][1], allocation[i][2],
               maximum[i][0], maximum[i][1], maximum[i][2],
               need[i][0], need[i][1], need[i][2]);
    }

    /* Show the resources left in the system and the total resources. */
    printf("\nAvailable (A B C): %d %d %d\n",
           available[0], available[1], available[2]);
    printf("Total     (A B C): %d %d %d\n",
           total[0], total[1], total[2]);
}

/* =================================================
   SUPPLIED OPERATING SYSTEM MENU
   ================================================= */

void localMenu(void)
{
    int choice, pid, values[R];
    int sequence[P];

    while (1)
    {
        printf("\n========== OSLAND ==========\n");
        printf("1. Display Resource State\n");
        printf("2. Run Safety Algorithm\n");
        printf("3. Request Resources\n");
        printf("4. Release Resources\n");
        printf("5. Validate State\n");
        printf("6. Exit\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1)
            break;

        switch (choice)
        {
            case 1:
                displayState();
                break;

            case 2:
                calculateNeed();

                if (safetyAlgorithm(sequence))
                {
                    printf("SAFE STATE\n");
                    printf("Safe Sequence: ");

                    for (int i = 0; i < P; i++)
                        printf("P%d ", sequence[i]);

                    printf("\n");
                }
                else
                    printf("UNSAFE STATE\n");

                break;

            case 3:
                printf("Enter Process ID: ");
                if (scanf("%d", &pid) != 1)
                    return;

                printf("Enter request for %d resources: ", R);

                for (int i = 0; i < R; i++)
                    if (scanf("%d", &values[i]) != 1)
                        return;

                if (requestResources(pid, values))
                    printf("REQUEST GRANTED\n");
                else
                    printf("REQUEST DENIED\n");

                break;

            case 4:
                printf("Enter Process ID: ");
                if (scanf("%d", &pid) != 1)
                    return;

                printf("Enter release for %d resources: ", R);

                for (int i = 0; i < R; i++)
                    if (scanf("%d", &values[i]) != 1)
                        return;

                if (releaseResources(pid, values))
                    printf("RESOURCES RELEASED\n");
                else
                    printf("INVALID RELEASE\n");

                break;

            case 5:
                if (validateState())
                    printf("STATE VALID\n");
                else
                    printf("STATE INVALID\n");
                break;

            case 6:
                return;

            default:
                printf("Invalid choice\n");
        }
    }
}

/* =================================================
   SUPPLIED SECURE NETWORKING COMPONENT
   ================================================= */

static int validId(const char *id)
{
    size_t n = strlen(id);

    if (n == 0 || n > 64)
        return 0;

    for (size_t i = 0; i < n; i++)
    {
        char c = id[i];

        if (!((c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') ||
              c == '_' || c == '-' || c == '.'))
            return 0;
    }

    return 1;
}

static int tlsReadLine(SSL *ssl, char *buf, size_t cap)
{
    size_t n = 0;

    while (n + 1 < cap)
    {
        char c;
        int k = SSL_read(ssl, &c, 1);

        if (k == 1)
        {
            if (c == '\n')
            {
                buf[n] = '\0';
                return 1;
            }

            if (c == '\0' || c == '\r')
                return 0;

            buf[n++] = c;
        }
        else
        {
            int e = SSL_get_error(ssl, k);

            if (e == SSL_ERROR_WANT_READ ||
                e == SSL_ERROR_WANT_WRITE)
                continue;

            return 0;
        }
    }

    return 0;
}

static int tlsWrite(SSL *ssl, const char *msg)
{
    size_t len = strlen(msg);
    size_t sent = 0;

    while (sent < len)
    {
        int k = SSL_write(ssl, msg + sent,
                          (int)(len - sent));

        if (k > 0)
            sent += (size_t)k;
        else
        {
            int e = SSL_get_error(ssl, k);

            if (e == SSL_ERROR_WANT_READ ||
                e == SSL_ERROR_WANT_WRITE)
                continue;

            return 0;
        }
    }

    return 1;
}

static int parseRequest(
    const char *line, int *pid, int req[R])
{
    char extra;

    return sscanf(line,
        "REQUEST %d %d %d %d %c",
        pid, &req[0], &req[1], &req[2],
        &extra) == 4;
}

static int createListener(const char *port)
{
    struct addrinfo hints, *list, *p;
    int fd = -1, yes = 1;

    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(NULL, port, &hints, &list) != 0)
        return -1;

    for (p = list; p; p = p->ai_next)
    {
        fd = socket(p->ai_family,
                    p->ai_socktype,
                    p->ai_protocol);

        if (fd < 0)
            continue;

        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR,
                   &yes, sizeof(yes));

        if (bind(fd, p->ai_addr,
                 p->ai_addrlen) == 0 &&
            listen(fd, 5) == 0)
            break;

        close(fd);
        fd = -1;
    }

    freeaddrinfo(list);
    return fd;
}

static void serveClient(
    int fd, SSL_CTX *ctx,
    const char *token, const char *allowedId)
{
    SSL *ssl = SSL_new(ctx);

    char line[BUFFER], id[65], receivedToken[257];
    char response[BUFFER], extra;

    int pid, req[R];

    if (!ssl)
    {
        close(fd);
        return;
    }

    SSL_set_fd(ssl, fd);

    if (SSL_accept(ssl) != 1)
        goto cleanup;

    if (!tlsReadLine(ssl, line, sizeof(line)))
        goto cleanup;

    if (sscanf(line, "AUTH %64s %256s %c",
               id, receivedToken, &extra) != 2 ||
        !validId(id))
    {
        tlsWrite(ssl, "ERROR malformed authentication\n");
        goto cleanup;
    }

    if (strcmp(id, allowedId) != 0 ||
        strcmp(receivedToken, token) != 0)
    {
        tlsWrite(ssl, "ERROR authentication failed\n");
        goto cleanup;
    }

    if (!tlsWrite(ssl, "AUTH OK\n"))
        goto cleanup;

    if (!tlsReadLine(ssl, line, sizeof(line)))
        goto cleanup;

    if (!parseRequest(line, &pid, req))
    {
        tlsWrite(ssl, "ERROR malformed request\n");
        goto cleanup;
    }

    /* Authenticated requests only reach this point. */
    int granted = requestResources(pid, req);

    snprintf(response, sizeof(response),
        "DECISION %s; available=[%d,%d,%d]\n",
        granted ? "GRANTED" : "DENIED",
        available[0], available[1], available[2]);

    tlsWrite(ssl, response);

cleanup:
    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(fd);
}

static int runServer(
    const char *port,
    const char *cert,
    const char *key)
{
    const char *token = getenv("OSLAND_TOKEN");
    const char *id = getenv("OSLAND_CLIENT_ID");

    if (!token || strlen(token) < 16 ||
        !id || !validId(id))
    {
        fprintf(stderr,
            "Set OSLAND_TOKEN (16+ characters) "
            "and OSLAND_CLIENT_ID.\n");
        return 1;
    }

    SSL_CTX *ctx = SSL_CTX_new(TLS_server_method());

    if (!ctx)
        return 1;

    SSL_CTX_set_min_proto_version(
        ctx, TLS1_2_VERSION);

    if (SSL_CTX_use_certificate_chain_file(
            ctx, cert) != 1 ||
        SSL_CTX_use_PrivateKey_file(
            ctx, key, SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_check_private_key(ctx) != 1)
    {
        ERR_print_errors_fp(stderr);
        SSL_CTX_free(ctx);
        return 1;
    }

    int server = createListener(port);

    if (server < 0)
    {
        SSL_CTX_free(ctx);
        return 1;
    }

    printf("TLS server listening on %s\n", port);

    while (1)
    {
        int client = accept(server, NULL, NULL);

        if (client < 0)
        {
            if (errno == EINTR)
                continue;

            break;
        }

        serveClient(client, ctx, token, id);
    }

    close(server);
    SSL_CTX_free(ctx);
    return 0;
}

static int runClient(
    const char *host, const char *port,
    const char *ca, const char *id,
    int pid, int req[R])
{
    const char *token = getenv("OSLAND_TOKEN");

    if (!token || strlen(token) < 16 ||
        !validId(id))
        return 1;

    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());

    if (!ctx)
        return 1;

    SSL_CTX_set_min_proto_version(
        ctx, TLS1_2_VERSION);

    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);

    if (SSL_CTX_load_verify_locations(
            ctx, ca, NULL) != 1)
    {
        SSL_CTX_free(ctx);
        return 1;
    }

    struct addrinfo hints, *list, *p;
    int fd = -1, result = 1;

    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host, port, &hints, &list) != 0)
    {
        SSL_CTX_free(ctx);
        return 1;
    }

    for (p = list; p; p = p->ai_next)
    {
        fd = socket(p->ai_family,
                    p->ai_socktype,
                    p->ai_protocol);

        if (fd >= 0 &&
            connect(fd, p->ai_addr, p->ai_addrlen) == 0)
            break;

        if (fd >= 0)
            close(fd);

        fd = -1;
    }

    freeaddrinfo(list);

    if (fd < 0)
    {
        SSL_CTX_free(ctx);
        return 1;
    }

    SSL *ssl = SSL_new(ctx);
    char line[BUFFER], message[BUFFER];

    if (!ssl)
        goto cleanup;

    SSL_set_fd(ssl, fd);

    if (SSL_set1_host(ssl, host) != 1 ||
        SSL_connect(ssl) != 1)
        goto cleanup;

    snprintf(message, sizeof(message),
             "AUTH %s %s\n", id, token);

    if (!tlsWrite(ssl, message) ||
        !tlsReadLine(ssl, line, sizeof(line)))
        goto cleanup;

    puts(line);

    if (strcmp(line, "AUTH OK") != 0)
        goto cleanup;

    snprintf(message, sizeof(message),
             "REQUEST %d %d %d %d\n",
             pid, req[0], req[1], req[2]);

    if (!tlsWrite(ssl, message) ||
        !tlsReadLine(ssl, line, sizeof(line)))
        goto cleanup;

    puts(line);
    result = 0;

cleanup:
    if (ssl)
    {
        SSL_shutdown(ssl);
        SSL_free(ssl);
    }

    close(fd);
    SSL_CTX_free(ctx);

    return result;
}

/* =================================================
   MAIN FUNCTION
   ================================================= */

int main(int argc, char *argv[])
{
    signal(SIGPIPE, SIG_IGN);

    if (argc == 1)
    {
        localMenu();
        return 0;
    }

    if (argc == 5 &&
        strcmp(argv[1], "server") == 0)
        return runServer(argv[2], argv[3], argv[4]);

    if (argc == 10 &&
        strcmp(argv[1], "client") == 0)
    {
        int values[4];
        char *end;

        for (int i = 0; i < 4; i++)
        {
            errno = 0;
            long n = strtol(argv[i + 6], &end, 10);

            if (errno || end == argv[i + 6] ||
                *end || n < 0 || n > INT_MAX)
            {
                fprintf(stderr, "Invalid numeric input\n");
                return 1;
            }

            values[i] = (int)n;
        }

        int req[R] = {
            values[1], values[2], values[3]
        };

        return runClient(
            argv[2], argv[3], argv[4], argv[5],
            values[0], req);
    }

    fprintf(stderr, "Invalid arguments\n");
    return 1;
}
