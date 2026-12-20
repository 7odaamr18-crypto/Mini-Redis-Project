/*
 * Mini Redis - educational TCP key/value store.
 * Copyright (c) 2026
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <ws2tcpip.h>
  typedef SOCKET socket_t;
  #define CLOSE_SOCKET(s) closesocket(s)
  #define SOCKET_ERROR_CODE WSAGetLastError()
#else
  #include <errno.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <sys/types.h>
  #include <unistd.h>
  typedef int socket_t;
  #define INVALID_SOCKET (-1)
  #define SOCKET_ERROR (-1)
  #define CLOSE_SOCKET(s) close(s)
  #define SOCKET_ERROR_CODE errno
#endif

#define HASH_SIZE 127
#define KEY_MAX 100
#define VALUE_MAX 500
#define LINE_MAX 700
#define DEFAULT_PORT 6380

typedef struct Entry {
    char key[KEY_MAX];
    char value[VALUE_MAX];
    struct Entry *next;
} Entry;

static Entry *table[HASH_SIZE];
static size_t item_count;

static unsigned int hash_key(const char *key) {
    unsigned long hash = 5381;
    unsigned char ch;
    while ((ch = (unsigned char)*key++) != '\0')
        hash = ((hash << 5) + hash) + ch;
    return (unsigned int)(hash % HASH_SIZE);
}

static Entry *find_entry(const char *key) {
    Entry *node = table[hash_key(key)];
    while (node) {
        if (strcmp(node->key, key) == 0) return node;
        node = node->next;
    }
    return NULL;
}

static int valid_key(const char *key) {
    size_t n = strlen(key);
    return n > 0 && n < KEY_MAX && strpbrk(key, " \t\r\n") == NULL;
}

static void set_value(const char *key, const char *value) {
    Entry *node = find_entry(key);
    if (node) {
        snprintf(node->value, sizeof node->value, "%s", value);
        return;
    }
    node = (Entry *)calloc(1, sizeof *node);
    if (!node) return;
    snprintf(node->key, sizeof node->key, "%s", key);
    snprintf(node->value, sizeof node->value, "%s", value);
    unsigned int slot = hash_key(key);
    node->next = table[slot];
    table[slot] = node;
    item_count++;
}

static int delete_key(const char *key) {
    unsigned int slot = hash_key(key);
    Entry **link = &table[slot];
    while (*link) {
        if (strcmp((*link)->key, key) == 0) {
            Entry *old = *link;
            *link = old->next;
            free(old);
            item_count--;
            return 1;
        }
        link = &(*link)->next;
    }
    return 0;
}

static void free_database(void) {
    for (size_t i = 0; i < HASH_SIZE; ++i) {
        Entry *node = table[i];
        while (node) {
            Entry *next = node->next;
            free(node);
            node = next;
        }
        table[i] = NULL;
    }
    item_count = 0;
}

static void uppercase(char *s) {
    for (; *s; ++s) *s = (char)toupper((unsigned char)*s);
}

static void trim(char *s) {
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r' ||
                 s[n - 1] == ' ' || s[n - 1] == '\t')) s[--n] = '\0';
    char *start = s;
    while (*start == ' ' || *start == '\t') start++;
    if (start != s) memmove(s, start, strlen(start) + 1);
}

/* Returns 1 when the client should remain connected, 0 for QUIT. */
static int execute_command(char *line, char *out, size_t out_size) {
    char *cursor = line;
    while (*cursor == ' ' || *cursor == '\t') cursor++;
    char *command = cursor;
    while (*cursor && *cursor != ' ' && *cursor != '\t') cursor++;
    if (*cursor) *cursor++ = '\0';
    while (*cursor == ' ' || *cursor == '\t') cursor++;
    uppercase(command);

    if (strcmp(command, "PING") == 0) {
        snprintf(out, out_size, "PONG");
    } else if (strcmp(command, "HELP") == 0) {
        snprintf(out, out_size, "Commands: SET key value | GET key | DEL key | EXISTS key | COUNT | KEYS | PREFIX text | PING | HELP | QUIT");
    } else if (strcmp(command, "QUIT") == 0) {
        snprintf(out, out_size, "BYE");
        return 0;
    } else if (strcmp(command, "COUNT") == 0) {
        snprintf(out, out_size, "%zu", item_count);
    } else if (strcmp(command, "SET") == 0) {
        char *key = cursor;
        while (*cursor && *cursor != ' ' && *cursor != '\t') cursor++;
        if (!*cursor) {
            snprintf(out, out_size, "ERR usage: SET key value");
        } else {
            *cursor++ = '\0';
            while (*cursor == ' ' || *cursor == '\t') cursor++;
            if (!valid_key(key) || !*cursor) snprintf(out, out_size, "ERR invalid key or empty value");
            else {
                set_value(key, cursor);
                snprintf(out, out_size, "OK");
            }
        }
    } else if (strcmp(command, "GET") == 0 || strcmp(command, "DEL") == 0 ||
               strcmp(command, "EXISTS") == 0) {
        char *key = cursor;
        while (*cursor && *cursor != ' ' && *cursor != '\t') cursor++;
        *cursor = '\0';
        if (!valid_key(key)) snprintf(out, out_size, "ERR usage: %s key", command);
        else if (strcmp(command, "GET") == 0) {
            Entry *node = find_entry(key);
            snprintf(out, out_size, "%s", node ? node->value : "(nil)");
        } else if (strcmp(command, "DEL") == 0) {
            snprintf(out, out_size, "%s", delete_key(key) ? "1" : "0");
        } else {
            snprintf(out, out_size, "%s", find_entry(key) ? "1" : "0");
        }
    } else if (strcmp(command, "KEYS") == 0 || strcmp(command, "PREFIX") == 0) {
        int prefix_mode = strcmp(command, "PREFIX") == 0;
        char *prefix = cursor;
        if (prefix_mode) {
            while (*cursor && *cursor != ' ' && *cursor != '\t') cursor++;
            *cursor = '\0';
            if (!*prefix) {
                snprintf(out, out_size, "ERR usage: PREFIX text");
                return 1;
            }
        }
        size_t used = 0;
        size_t prefix_len = prefix_mode ? strlen(prefix) : 0;
        out[0] = '\0';
        for (size_t i = 0; i < HASH_SIZE; ++i) {
            for (Entry *node = table[i]; node; node = node->next) {
                if (!prefix_mode || strncmp(node->key, prefix, prefix_len) == 0) {
                    int written = snprintf(out + used, out_size - used,
                                           "%s%s", used ? ", " : "", node->key);
                    if (written < 0 || (size_t)written >= out_size - used) {
                        snprintf(out, out_size, "ERR result too large");
                        return 1;
                    }
                    used += (size_t)written;
                }
            }
        }
        if (!used) snprintf(out, out_size, "(empty)");
    } else {
        snprintf(out, out_size, "ERR unknown command; type HELP");
    }
    return 1;
}

static int send_all(socket_t sock, const char *data, size_t length) {
    while (length) {
#ifdef _WIN32
        int sent = send(sock, data, (int)length, 0);
#else
        ssize_t sent = send(sock, data, length, 0);
#endif
        if (sent <= 0) return 0;
        data += sent;
        length -= (size_t)sent;
    }
    return 1;
}

static int receive_line(socket_t sock, char *buffer, size_t capacity) {
    size_t used = 0;
    while (used + 1 < capacity) {
        char ch;
#ifdef _WIN32
        int got = recv(sock, &ch, 1, 0);
#else
        ssize_t got = recv(sock, &ch, 1, 0);
#endif
        if (got <= 0) return got == 0 && used ? (int)used : -1;
        if (ch == '\n') break;
        if (ch != '\r') buffer[used++] = ch;
    }
    buffer[used] = '\0';
    return (int)used;
}

static int start_server(unsigned short port) {
    socket_t server = INVALID_SOCKET;
    struct sockaddr_in address;
#ifdef _WIN32
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        fprintf(stderr, "Winsock initialization failed.\n");
        return 1;
    }
#endif
    server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        fprintf(stderr, "Could not create socket (%d).\n", SOCKET_ERROR_CODE);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);
    if (bind(server, (struct sockaddr *)&address, sizeof address) == SOCKET_ERROR ||
        listen(server, 8) == SOCKET_ERROR) {
        fprintf(stderr, "Could not bind/listen on port %u (%d).\n", port, SOCKET_ERROR_CODE);
        CLOSE_SOCKET(server);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    printf("Mini Redis server listening on port %u. Press Ctrl+C to stop.\n", port);
    for (;;) {
        socket_t client = accept(server, NULL, NULL);
        if (client == INVALID_SOCKET) continue;
        printf("Client connected.\n");
        char line[LINE_MAX], response[LINE_MAX];
        while (receive_line(client, line, sizeof line) >= 0) {
            int keep = execute_command(line, response, sizeof response);
            if (!send_all(client, response, strlen(response)) ||
                !send_all(client, "\n", 1) || !keep) break;
        }
        CLOSE_SOCKET(client);
        printf("Client disconnected.\n");
    }
    CLOSE_SOCKET(server);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

static int start_client(const char *host, unsigned short port) {
#ifdef _WIN32
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;
#endif
    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        fprintf(stderr, "Could not create socket.\n");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    struct sockaddr_in address;
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &address.sin_addr) != 1 ||
        connect(sock, (struct sockaddr *)&address, sizeof address) == SOCKET_ERROR) {
        fprintf(stderr, "Could not connect to %s:%u.\n", host, port);
        CLOSE_SOCKET(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    printf("Connected to Mini Redis at %s:%u. Type HELP for commands.\n", host, port);
    char line[LINE_MAX], response[LINE_MAX];
    for (;;) {
        printf("mini> ");
        if (!fgets(line, sizeof line, stdin)) break;
        trim(line);
        if (!*line) continue;
        if (!send_all(sock, line, strlen(line)) || !send_all(sock, "\n", 1)) break;
        if (receive_line(sock, response, sizeof response) < 0) break;
        printf("%s\n", response);
        if (strcmp(response, "BYE") == 0) break;
    }
    CLOSE_SOCKET(sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

int main(int argc, char **argv) {
    unsigned long port = DEFAULT_PORT;
    const char *port_env = getenv("MINI_REDIS_PORT");
    if (port_env && *port_env) {
        char *end = NULL;
        unsigned long parsed = strtoul(port_env, &end, 10);
        if (!end || *end || parsed == 0 || parsed > 65535) {
            fprintf(stderr, "Invalid MINI_REDIS_PORT value.\n");
            return 1;
        }
        port = parsed;
    }
    if (argc < 2 || (strcmp(argv[1], "server") != 0 && strcmp(argv[1], "client") != 0)) {
        fprintf(stderr, "Usage: %s server | client [IPv4-address]\n", argv[0]);
        return 1;
    }
    int result = strcmp(argv[1], "server") == 0
        ? start_server((unsigned short)port)
        : start_client(argc > 2 ? argv[2] : "127.0.0.1", (unsigned short)port);
    free_database();
    return result;
}
