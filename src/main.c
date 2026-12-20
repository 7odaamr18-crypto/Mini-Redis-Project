#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>
#include <process.h>
#include <stdint.h>
#include <ctype.h>
#define PORT 6380
#define HASH_SIZE 101
#define BUFFER_SIZE 4096
#define MAX_KEY 100
#define MAX_VALUE 500
typedef struct KeyValue
{
char key[MAX_KEY];
char value[MAX_VALUE];
struct KeyValue* next;
} KeyValue;
KeyValue* database[HASH_SIZE] = { 0 };
int database_size = 0;
HANDLE database_mutex;
unsigned int hash_function(const char* key)
{
unsigned long hash = 5381;
int c;
while ((c = *key++))
{
hash = ((hash << 5) + hash) + c;
}
return (unsigned int)(hash % HASH_SIZE);
}
KeyValue* find_key(const char* key)
{
unsigned int index = hash_function(key);
KeyValue* current = database[index];
while (current != NULL)
{
if (strcmp(current->key, key) == 0)
{
return current;
}
current = current->next;
}
return NULL;
}
void set_value(const char* key, const char* value)
{
WaitForSingleObject(
database_mutex,
INFINITE
);
KeyValue* existing =
find_key(key);
if (existing != NULL)
{
strcpy_s(
existing->value,
MAX_VALUE,
value
);
ReleaseMutex(
database_mutex
);
return;
}
KeyValue* new_item =
(KeyValue*)malloc(
sizeof(KeyValue)
);
if (new_item == NULL)
{
ReleaseMutex(
database_mutex
);
return;
}
strcpy_s(
new_item->key,
MAX_KEY,
key
);
strcpy_s(
new_item->value,
MAX_VALUE,
value
);
unsigned int index =
hash_function(key);
new_item->next =
database[index];
database[index] =
new_item;
database_size++;
ReleaseMutex(
database_mutex
);
}
void get_value(
const char* key,
char* response,
int response_size
)
{
WaitForSingleObject(
database_mutex,
INFINITE
);
KeyValue* item =
find_key(key);
if (item == NULL)
{
strcpy_s(
response,
response_size,
"(nil)"
);
}
else
{
strcpy_s(
response,
response_size,
item->value
);
}
ReleaseMutex(
database_mutex
);
}
int delete_value(const char* key)
{
WaitForSingleObject(
database_mutex,
INFINITE
);
unsigned int index =
hash_function(key);
KeyValue* current =
database[index];
KeyValue* previous = NULL;
while (current != NULL)
{
if (strcmp(
current->key,
key
) == 0)
{
if (previous == NULL)
{
database[index] =
current->next;
}
else
{
previous->next =
current->next;
}
free(current);
database_size--;
ReleaseMutex(
database_mutex
);
return 1;
}
previous = current;
current =
current->next;
}
ReleaseMutex(
database_mutex
);
return 0;
}
int exists_key(const char* key)
{
WaitForSingleObject(
database_mutex,
INFINITE
);
KeyValue* item =
find_key(key);
int result =
(item != NULL);
ReleaseMutex(
database_mutex
);
return result;
}
int get_count()
{
WaitForSingleObject(
database_mutex,
INFINITE
);
int count =
database_size;
ReleaseMutex(
database_mutex
);
return count;
}
void get_keys(
char* response,
int response_size
)
{
WaitForSingleObject(
database_mutex,
INFINITE
);
response[0] = '\0';
for (int i = 0;
i < HASH_SIZE;
i++)
{
KeyValue* current =
database[i];
while (current != NULL)
{
if (strlen(response) +
strlen(current->key) + 2
< (size_t)response_size)
{
strcat_s(
response,
response_size,
current->key
);
strcat_s(
response,
response_size,
"\n"
);
}
current =
current->next;
}
}
if (response[0] == '\0')
{
strcpy_s(
response,
response_size,
"(empty)\n"
);
}
ReleaseMutex(
database_mutex
);
}
static int char_equal_ignore_case(char a, char b)
{
return tolower((unsigned char)a) == tolower((unsigned char)b);
}
static int starts_with_ignore_case(const char *text, const char *prefix)
{
while (*prefix)
{
if (!*text || !char_equal_ignore_case(*text, *prefix))
return 0;
++text;
++prefix;
}
return 1;
}
static int levenshtein_distance(const char *a, const char *b)
{
int previous[MAX_KEY];
int current[MAX_KEY];
size_t a_len = strlen(a);
size_t b_len = strlen(b);
if (a_len >= MAX_KEY) a_len = MAX_KEY - 1;
if (b_len >= MAX_KEY) b_len = MAX_KEY - 1;
for (size_t j = 0; j <= b_len; ++j)
previous[j] = (int)j;
for (size_t i = 1; i <= a_len; ++i)
{
current[0] = (int)i;
for (size_t j = 1; j <= b_len; ++j)
{
int cost = char_equal_ignore_case(a[i - 1], b[j - 1]) ? 0 : 1;
int deletion = previous[j] + 1;
int insertion = current[j - 1] + 1;
int substitution = previous[j - 1] + cost;
int best = deletion < insertion ? deletion : insertion;
current[j] = best < substitution ? best : substitution;
}
for (size_t j = 0; j <= b_len; ++j)
previous[j] = current[j];
}
return previous[b_len];
}
static void append_response(char *response, int response_size, const char *line)
{
size_t used = strlen(response);
if (used >= (size_t)response_size - 1)
return;
snprintf(response + used, (size_t)response_size - used, "%s", line);
}
static void prefix_search(const char *prefix, char *response, int response_size)
{
int matches = 0;
response[0] = '\0';
WaitForSingleObject(database_mutex, INFINITE);
for (int i = 0; i < HASH_SIZE; ++i)
{
for (KeyValue *item = database[i]; item != NULL; item = item->next)
{
if (starts_with_ignore_case(item->key, prefix))
{
char line[MAX_KEY + 4];
snprintf(line, sizeof(line), "%s\n", item->key);
append_response(response, response_size, line);
++matches;
}
}
}
ReleaseMutex(database_mutex);
if (matches == 0)
snprintf(response, (size_t)response_size, "No keys found with prefix: %s", prefix);
}
static void fuzzy_search(const char *query, char *response, int response_size)
{
char best_key[MAX_KEY] = "";
int best_distance = 0x7fffffff;
WaitForSingleObject(database_mutex, INFINITE);
for (int i = 0; i < HASH_SIZE; ++i)
{
for (KeyValue *item = database[i]; item != NULL; item = item->next)
{
int distance = levenshtein_distance(query, item->key);
if (distance < best_distance)
{
best_distance = distance;
snprintf(best_key, sizeof(best_key), "%s", item->key);
}
}
}
ReleaseMutex(database_mutex);
if (best_key[0] == '\0')
snprintf(response, (size_t)response_size, "Database is empty.");
else
snprintf(response, (size_t)response_size,
"Closest key: %s (Levenshtein distance: %d)",
best_key, best_distance);
}
static void merge_keys(char **keys, char **temp, int left, int right)
{
if (left >= right)
return;
int middle = left + (right - left) / 2;
merge_keys(keys, temp, left, middle);
merge_keys(keys, temp, middle + 1, right);
int i = left;
int j = middle + 1;
int k = left;
while (i <= middle && j <= right)
{
if (_stricmp(keys[i], keys[j]) <= 0)
temp[k++] = keys[i++];
else
temp[k++] = keys[j++];
}
while (i <= middle) temp[k++] = keys[i++];
while (j <= right) temp[k++] = keys[j++];
for (i = left; i <= right; ++i)
keys[i] = temp[i];
}
static void sort_keys_merge(char *response, int response_size)
{
int count;
response[0] = '\0';
WaitForSingleObject(database_mutex, INFINITE);
count = database_size;
if (count <= 0)
{
ReleaseMutex(database_mutex);
snprintf(response, (size_t)response_size, "(empty)");
return;
}
char **keys = (char **)malloc((size_t)count * sizeof(char *));
char **temp = (char **)malloc((size_t)count * sizeof(char *));
if (keys == NULL || temp == NULL)
{
free(keys);
free(temp);
ReleaseMutex(database_mutex);
snprintf(response, (size_t)response_size, "ERROR: Not enough memory to sort keys.");
return;
}
int index = 0;
for (int i = 0; i < HASH_SIZE; ++i)
{
for (KeyValue *item = database[i]; item != NULL && index < count; item = item->next)
{
keys[index] = (char *)malloc(strlen(item->key) + 1);
if (keys[index] == NULL)
{
for (int j = 0; j < index; ++j) free(keys[j]);
free(keys);
free(temp);
ReleaseMutex(database_mutex);
snprintf(response, (size_t)response_size, "ERROR: Not enough memory to sort keys.");
return;
}
strcpy(keys[index], item->key);
++index;
}
}
ReleaseMutex(database_mutex);
if (index > 1)
merge_keys(keys, temp, 0, index - 1);
for (int i = 0; i < index; ++i)
{
char line[MAX_KEY + 2];
snprintf(line, sizeof(line), "%s\n", keys[i]);
append_response(response, response_size, line);
free(keys[i]);
}
free(keys);
free(temp);
}
void get_help(
char* response,
int response_size
)
{
strcpy_s(
response,
response_size,
"Available commands:\n"
"SET key value\n"
"GET key\n"
"DEL key\n"
"EXISTS key\n"
"KEYS\n"
"COUNT\n"
"PREFIX prefix\n"
"FUZZY key\n"
"SORT\n"
"PING\n"
"HELP\n"
"QUIT"
);
}
int send_all(
SOCKET socket,
const char* data,
int length
)
{
int total = 0;
while (total < length)
{
int sent =
send(
socket,
data + total,
length - total,
0
);
if (sent == SOCKET_ERROR)
{
return 0;
}
total += sent;
}
return 1;
}
int receive_line(
SOCKET socket,
char* buffer,
int size
)
{
int position = 0;
while (position < size - 1)
{
char c;
int received =
recv(
socket,
&c,
1,
0
);
if (received <= 0)
{
return 0;
}
if (c == '\n')
{
break;
}
if (c != '\r')
{
buffer[position++] =
c;
}
}
buffer[position] = '\0';
return 1;
}
int receive_response(
SOCKET socket,
char* buffer,
int size
)
{
int position = 0;
while (position < size - 1)
{
char c;
int received =
recv(
socket,
&c,
1,
0
);
if (received <= 0)
{
return 0;
}
buffer[position++] = c;
if (position >= 5)
{
if (buffer[position - 5] == '\n' &&
buffer[position - 4] == 'E' &&
buffer[position - 3] == 'N' &&
buffer[position - 2] == 'D' &&
buffer[position - 1] == '\n')
{
buffer[position - 5] =
'\0';
return 1;
}
}
}
buffer[position] = '\0';
return 1;
}
void process_command(
char* command,
char* response,
int response_size
)
{
char operation[50] = "";
char key[MAX_KEY] = "";
char value[MAX_VALUE] = "";
int parts =
sscanf_s(
command,
"%49s %99s %499[^\n]",
operation,
(unsigned)_countof(operation),
key,
(unsigned)_countof(key),
value,
(unsigned)_countof(value)
);
if (_stricmp(
operation,
"PING"
) == 0)
{
strcpy_s(
response,
response_size,
"PONG"
);
}
else if (_stricmp(
operation,
"SET"
) == 0)
{
if (parts < 3)
{
strcpy_s(
response,
response_size,
"ERROR: Usage SET key value"
);
return;
}
set_value(
key,
value
);
strcpy_s(
response,
response_size,
"OK"
);
}
else if (_stricmp(
operation,
"GET"
) == 0)
{
if (parts < 2)
{
strcpy_s(
response,
response_size,
"ERROR: Usage GET key"
);
return;
}
get_value(
key,
response,
response_size
);
}
else if (_stricmp(
operation,
"DEL"
) == 0)
{
if (parts < 2)
{
strcpy_s(
response,
response_size,
"ERROR: Usage DEL key"
);
return;
}
if (delete_value(key))
{
strcpy_s(
response,
response_size,
"1"
);
}
else
{
strcpy_s(
response,
response_size,
"0"
);
}
}
else if (_stricmp(
operation,
"EXISTS"
) == 0)
{
if (parts < 2)
{
strcpy_s(
response,
response_size,
"ERROR: Usage EXISTS key"
);
return;
}
if (exists_key(key))
{
strcpy_s(
response,
response_size,
"1"
);
}
else
{
strcpy_s(
response,
response_size,
"0"
);
}
}
else if (_stricmp(
operation,
"COUNT"
) == 0)
{
sprintf_s(
response,
response_size,
"%d",
get_count()
);
}
else if (_stricmp(
operation,
"KEYS"
) == 0)
{
get_keys(
response,
response_size
);
}
else if (_stricmp(operation, "PREFIX") == 0)
{
if (parts < 2)
{
strcpy_s(response, response_size, "ERROR: Usage PREFIX prefix");
return;
}
prefix_search(key, response, response_size);
}
else if (_stricmp(operation, "FUZZY") == 0)
{
if (parts < 2)
{
strcpy_s(response, response_size, "ERROR: Usage FUZZY key");
return;
}
fuzzy_search(key, response, response_size);
}
else if (_stricmp(operation, "SORT") == 0)
{
sort_keys_merge(response, response_size);
}
else if (_stricmp(
operation,
"HELP"
) == 0)
{
get_help(
response,
response_size
);
}
else if (_stricmp(
operation,
"QUIT"
) == 0)
{
strcpy_s(
response,
response_size,
"BYE"
);
}
else
{
strcpy_s(
response,
response_size,
"ERROR: Unknown command"
);
}
}
unsigned __stdcall client_thread(
void* argument
)
{
SOCKET client_socket =
(SOCKET)(uintptr_t)argument;
char buffer[BUFFER_SIZE];
char response[BUFFER_SIZE];
char final_response[BUFFER_SIZE + 20];
printf(
"\nNew client connected.\n"
);
send_all(
client_socket,
"Welcome to MINI!\nEND\n",
(int)strlen(
"Welcome to MINI!\nEND\n"
)
);
while (1)
{
memset(
buffer,
0,
sizeof(buffer)
);
memset(
response,
0,
sizeof(response)
);
if (!receive_line(
client_socket,
buffer,
sizeof(buffer)))
{
break;
}
printf(
"Command: %s\n",
buffer
);
process_command(
buffer,
response,
sizeof(response)
);
sprintf_s(
final_response,
sizeof(final_response),
"%s\nEND\n",
response
);
if (!send_all(
client_socket,
final_response,
(int)strlen(
final_response
)
))
{
break;
}
if (_stricmp(
buffer,
"QUIT"
) == 0)
{
break;
}
}
closesocket(
client_socket
);
printf(
"Client disconnected.\n"
);
return 0;
}
void run_server()
{
WSADATA wsa_data;
if (WSAStartup(
MAKEWORD(2, 2),
&wsa_data
) != 0)
{
printf(
"WSAStartup failed.\n"
);
return;
}
database_mutex =
CreateMutex(
NULL,
FALSE,
NULL
);
SOCKET server_socket =
socket(
AF_INET,
SOCK_STREAM,
0
);
if (server_socket ==
INVALID_SOCKET)
{
printf(
"Socket creation failed.\n"
);
WSACleanup();
return;
}
int option = 1;
setsockopt(
server_socket,
SOL_SOCKET,
SO_REUSEADDR,
(char*)&option,
sizeof(option)
);
struct sockaddr_in server_address;
memset(
&server_address,
0,
sizeof(server_address)
);
server_address.sin_family =
AF_INET;
server_address.sin_addr.s_addr =
htonl(INADDR_ANY);
server_address.sin_port =
htons(PORT);
if (bind(
server_socket,
(struct sockaddr*)&server_address,
sizeof(server_address)
) == SOCKET_ERROR)
{
printf(
"\nBind failed.\n"
);
closesocket(
server_socket
);
CloseHandle(
database_mutex
);
WSACleanup();
return;
}
if (listen(
server_socket,
SOMAXCONN
) == SOCKET_ERROR)
{
printf(
"Listen failed.\n"
);
closesocket(
server_socket
);
CloseHandle(
database_mutex
);
WSACleanup();
return;
}
printf(
"\n=================================\n"
);
printf(
" MINI SERVER\n"
);
printf(
"=================================\n"
);
printf(
"Server started successfully.\n"
);
printf(
"Port: %d\n",
PORT
);
printf(
"Waiting for clients...\n"
);
printf(
"=================================\n"
);
while (1)
{
struct sockaddr_in client_address;
int client_size =
sizeof(client_address);
SOCKET client_socket =
accept(
server_socket,
(struct sockaddr*)&client_address,
&client_size
);
if (client_socket ==
INVALID_SOCKET)
{
printf(
"Accept failed.\n"
);
continue;
}
uintptr_t thread =
_beginthreadex(
NULL,
0,
client_thread,
(void*)(uintptr_t)client_socket,
0,
NULL
);
if (thread == 0)
{
printf(
"Could not create client thread.\n"
);
closesocket(
client_socket
);
}
else
{
CloseHandle(
(HANDLE)thread
);
}
}
}
void run_client()
{
WSADATA wsa_data;
if (WSAStartup(
MAKEWORD(2, 2),
&wsa_data
) != 0)
{
printf(
"WSAStartup failed.\n"
);
return;
}
SOCKET client_socket =
socket(
AF_INET,
SOCK_STREAM,
0
);
if (client_socket ==
INVALID_SOCKET)
{
printf(
"Socket creation failed.\n"
);
WSACleanup();
return;
}
struct sockaddr_in server_address;
memset(
&server_address,
0,
sizeof(server_address)
);
server_address.sin_family =
AF_INET;
server_address.sin_addr.s_addr = inet_addr("127.0.0.1");
if (server_address.sin_addr.s_addr == INADDR_NONE)
{
printf("Invalid server address.\n");
closesocket(client_socket);
WSACleanup();
return;
}
server_address.sin_port =
htons(6380);
printf(
"\nConnecting to Mini-Redis server...\n"
);
if (connect(
client_socket,
(struct sockaddr*)&server_address,
sizeof(server_address)
) == SOCKET_ERROR)
{
printf(
"\nERROR: Could not connect to server.\n"
);
printf(
"Make sure the Server is running first.\n"
);
closesocket(
client_socket
);
WSACleanup();
return;
}
printf(
"Connected successfully!\n"
);
char welcome[BUFFER_SIZE];
if (!receive_response(
client_socket,
welcome,
sizeof(welcome)
))
{
printf(
"Could not receive welcome message.\n"
);
closesocket(
client_socket
);
WSACleanup();
return;
}
printf(
"%s\n",
welcome
);
printf(
"Type HELP to see commands.\n"
);
char buffer[BUFFER_SIZE];
char response[BUFFER_SIZE];
while (1)
{
printf(
"\n> "
);
if (fgets(
buffer,
sizeof(buffer),
stdin
) == NULL)
{
break;
}
buffer[strcspn(
buffer,
"\r\n"
)] = '\0';
if (strlen(buffer) == 0)
{
continue;
}
char send_buffer[BUFFER_SIZE];
sprintf_s(
send_buffer,
sizeof(send_buffer),
"%s\n",
buffer
);
if (!send_all(
client_socket,
send_buffer,
(int)strlen(
send_buffer
)
))
{
printf(
"Connection lost.\n"
);
break;
}
memset(
response,
0,
sizeof(response)
);
if (!receive_response(
client_socket,
response,
sizeof(response)
))
{
printf(
"Connection lost.\n"
);
break;
}
printf(
"%s\n",
response
);
if (_stricmp(
buffer,
"QUIT"
) == 0)
{
break;
}
}
closesocket(
client_socket
);
WSACleanup();
printf(
"\nClient stopped.\n"
);
}
int main(int argc, char *argv[])
{
if (argc > 1 && _stricmp(argv[1], "server") == 0)
{
run_server();
return 0;
}
printf(
"\n============================================\n"
);
printf(
" KHALED SHREEF PROJECT\n"
);
printf(
" MINI\n"
);
printf(
"============================================\n"
);
printf(
"\n1. Start Server\n"
);
printf(
"2. Start Client\n"
);
printf(
"\nChoose: "
);
int choice;
scanf_s(
"%d",
&choice
);
getchar();
if (choice == 1)
{
run_server();
}
else if (choice == 2)
{
run_client();
}
else
{
printf(
"Invalid choice.\n"
);
}
return 0;
}