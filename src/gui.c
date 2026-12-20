#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>
#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif
#define PORT 6380
#define SERVER_IP "127.0.0.1"
#define BUFFER_SIZE 8192
#define ID_KEY 101
#define ID_VALUE 102
#define ID_CONNECT 103
#define ID_SET 104
#define ID_GET 105
#define ID_DEL 106
#define ID_EXISTS 107
#define ID_COUNT 108
#define ID_KEYS 109
#define ID_PING 110
#define ID_HELP 111
#define ID_OUTPUT 112
#define ID_STATUS 113
#define ID_PREFIX 114
#define ID_FUZZY 115
#define ID_SORT 116
static SOCKET clientSocket = INVALID_SOCKET;
static HWND hKey, hValue, hOutput, hStatus;
static HWND hConnect;
static void AppendOutput(const char *message)
{
int length = GetWindowTextLengthA(hOutput);
SendMessageA(hOutput, EM_SETSEL, (WPARAM)length, (LPARAM)length);
SendMessageA(hOutput, EM_REPLACESEL, FALSE, (LPARAM)message);
SendMessageA(hOutput, EM_SCROLLCARET, 0, 0);
}
static int SendAll(SOCKET sock, const char *data, int length)
{
int sent = 0;
while (sent < length)
{
int result = send(sock, data + sent, length - sent, 0);
if (result == SOCKET_ERROR || result == 0)
return 0;
sent += result;
}
return 1;
}
static int ReceiveResponse(char *response, int responseSize)
{
char buffer[1024];
int total = 0;
memset(response, 0, (size_t)responseSize);
while (total < responseSize - 1)
{
int received = recv(clientSocket, buffer, (int)sizeof(buffer), 0);
if (received <= 0)
return 0;
for (int i = 0; i < received && total < responseSize - 1; ++i)
response[total++] = buffer[i];
response[total] = '\0';
char *marker = strstr(response, "\nEND\n");
if (marker != NULL)
{
*marker = '\0';
return 1;
}
if (strcmp(response, "END\n") == 0)
{
response[0] = '\0';
return 1;
}
}
response[responseSize - 1] = '\0';
return 0;
}
static void SetStatus(const char *message)
{
SetWindowTextA(hStatus, message);
}
static void ConnectToServer(void)
{
if (clientSocket != INVALID_SOCKET)
{
AppendOutput("Already connected.\r\n");
return;
}
WSADATA wsaData;
if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
{
AppendOutput("ERROR: Winsock initialization failed.\r\n");
return;
}
clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
if (clientSocket == INVALID_SOCKET)
{
AppendOutput("ERROR: Could not create socket.\r\n");
WSACleanup();
return;
}
struct sockaddr_in serverAddress;
memset(&serverAddress, 0, sizeof(serverAddress));
serverAddress.sin_family = AF_INET;
serverAddress.sin_port = htons(PORT);
serverAddress.sin_addr.s_addr = inet_addr(SERVER_IP);
if (connect(clientSocket, (struct sockaddr *)&serverAddress,
(int)sizeof(serverAddress)) == SOCKET_ERROR)
{
AppendOutput("ERROR: Cannot connect to server.\r\n");
AppendOutput("Start the MINI server first.\r\n");
closesocket(clientSocket);
clientSocket = INVALID_SOCKET;
WSACleanup();
return;
}
char response[BUFFER_SIZE];
if (!ReceiveResponse(response, (int)sizeof(response)))
{
AppendOutput("ERROR: Could not receive server welcome message.\r\n");
closesocket(clientSocket);
clientSocket = INVALID_SOCKET;
WSACleanup();
return;
}
SetStatus("Connected to 127.0.0.1:6380");
SetWindowTextA(hConnect, "Disconnect");
AppendOutput("Connected successfully!\r\n");
AppendOutput(response);
AppendOutput("\r\n");
}
static void DisconnectFromServer(void)
{
if (clientSocket != INVALID_SOCKET)
{
shutdown(clientSocket, SD_BOTH);
closesocket(clientSocket);
clientSocket = INVALID_SOCKET;
WSACleanup();
}
SetStatus("Disconnected");
if (hConnect != NULL)
SetWindowTextA(hConnect, "Connect");
}
static void ExecuteCommand(const char *command)
{
if (clientSocket == INVALID_SOCKET)
{
AppendOutput("ERROR: Connect to the server first.\r\n");
return;
}
char sendBuffer[1024];
char response[BUFFER_SIZE];
snprintf(sendBuffer, sizeof(sendBuffer), "%s\n", command);
if (!SendAll(clientSocket, sendBuffer, (int)strlen(sendBuffer)))
{
AppendOutput("ERROR: Failed to send command.\r\n");
DisconnectFromServer();
return;
}
if (!ReceiveResponse(response, (int)sizeof(response)))
{
AppendOutput("ERROR: Connection lost or response too large.\r\n");
DisconnectFromServer();
return;
}
AppendOutput(">> ");
AppendOutput(command);
AppendOutput("\r\n");
AppendOutput(response);
AppendOutput("\r\n\r\n");
if (_stricmp(command, "QUIT") == 0)
DisconnectFromServer();
}
static void ExecuteKeyCommand(const char *operation)
{
char key[256];
char value[512];
char command[1024];
GetWindowTextA(hKey, key, (int)sizeof(key));
GetWindowTextA(hValue, value, (int)sizeof(value));
if (key[0] == '\0')
{
AppendOutput("Please enter a key / prefix first.\r\n");
return;
}
if (_stricmp(operation, "SET") == 0)
{
if (value[0] == '\0')
{
AppendOutput("Please enter a value for SET.\r\n");
return;
}
snprintf(command, sizeof(command), "SET %s %s", key, value);
}
else
snprintf(command, sizeof(command), "%s %s", operation, key);
ExecuteCommand(command);
}
static void CreateControls(HWND hwnd)
{
HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
CreateWindowA("STATIC", "MINI", WS_CHILD | WS_VISIBLE | SS_CENTER,
20, 15, 560, 40, hwnd, NULL, NULL, NULL);
CreateWindowA("STATIC", "Server:", WS_CHILD | WS_VISIBLE,
25, 70, 65, 25, hwnd, NULL, NULL, NULL);
hStatus = CreateWindowA("STATIC", "Disconnected", WS_CHILD | WS_VISIBLE,
95, 70, 300, 25, hwnd, (HMENU)ID_STATUS, NULL, NULL);
hConnect = CreateWindowA("BUTTON", "Connect", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
440, 65, 120, 32, hwnd, (HMENU)ID_CONNECT, NULL, NULL);
CreateWindowA("STATIC", "Key / Prefix:", WS_CHILD | WS_VISIBLE,
25, 120, 90, 25, hwnd, NULL, NULL, NULL);
hKey = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
120, 115, 440, 30, hwnd, (HMENU)ID_KEY, NULL, NULL);
CreateWindowA("STATIC", "Value:", WS_CHILD | WS_VISIBLE,
25, 165, 60, 25, hwnd, NULL, NULL, NULL);
hValue = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
120, 160, 440, 30, hwnd, (HMENU)ID_VALUE, NULL, NULL);
CreateWindowA("BUTTON", "SET", WS_CHILD | WS_VISIBLE,
25, 215, 120, 35, hwnd, (HMENU)ID_SET, NULL, NULL);
CreateWindowA("BUTTON", "GET", WS_CHILD | WS_VISIBLE,
165, 215, 120, 35, hwnd, (HMENU)ID_GET, NULL, NULL);
CreateWindowA("BUTTON", "DELETE", WS_CHILD | WS_VISIBLE,
305, 215, 120, 35, hwnd, (HMENU)ID_DEL, NULL, NULL);
CreateWindowA("BUTTON", "EXISTS", WS_CHILD | WS_VISIBLE,
445, 215, 115, 35, hwnd, (HMENU)ID_EXISTS, NULL, NULL);
CreateWindowA("BUTTON", "COUNT", WS_CHILD | WS_VISIBLE,
25, 260, 120, 35, hwnd, (HMENU)ID_COUNT, NULL, NULL);
CreateWindowA("BUTTON", "KEYS", WS_CHILD | WS_VISIBLE,
165, 260, 120, 35, hwnd, (HMENU)ID_KEYS, NULL, NULL);
CreateWindowA("BUTTON", "PING", WS_CHILD | WS_VISIBLE,
305, 260, 120, 35, hwnd, (HMENU)ID_PING, NULL, NULL);
CreateWindowA("BUTTON", "HELP", WS_CHILD | WS_VISIBLE,
445, 260, 115, 35, hwnd, (HMENU)ID_HELP, NULL, NULL);
CreateWindowA("BUTTON", "PREFIX SEARCH", WS_CHILD | WS_VISIBLE,
25, 305, 170, 35, hwnd, (HMENU)ID_PREFIX, NULL, NULL);
CreateWindowA("BUTTON", "FUZZY SEARCH", WS_CHILD | WS_VISIBLE,
205, 305, 170, 35, hwnd, (HMENU)ID_FUZZY, NULL, NULL);
CreateWindowA("BUTTON", "SORT (MERGE)", WS_CHILD | WS_VISIBLE,
385, 305, 175, 35, hwnd, (HMENU)ID_SORT, NULL, NULL);
CreateWindowA("STATIC", "Server Response / Output:", WS_CHILD | WS_VISIBLE,
25, 355, 300, 25, hwnd, NULL, NULL, NULL);
hOutput = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER |
ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
25, 380, 535, 235, hwnd, (HMENU)ID_OUTPUT, NULL, NULL);
HWND controls[] = { hStatus, hConnect, hKey, hValue, hOutput };
for (int i = 0; i < 5; ++i)
SendMessageA(controls[i], WM_SETFONT, (WPARAM)font, TRUE);
}
static LRESULT CALLBACK WindowProcedure(HWND hwnd, UINT message,
WPARAM wParam, LPARAM lParam)
{
(void)lParam;
switch (message)
{
case WM_CREATE:
CreateControls(hwnd);
return 0;
case WM_COMMAND:
switch (LOWORD(wParam))
{
case ID_CONNECT:
if (clientSocket == INVALID_SOCKET) ConnectToServer();
else DisconnectFromServer();
return 0;
case ID_SET: ExecuteKeyCommand("SET"); return 0;
case ID_GET: ExecuteKeyCommand("GET"); return 0;
case ID_DEL: ExecuteKeyCommand("DEL"); return 0;
case ID_EXISTS: ExecuteKeyCommand("EXISTS"); return 0;
case ID_PREFIX: ExecuteKeyCommand("PREFIX"); return 0;
case ID_FUZZY: ExecuteKeyCommand("FUZZY"); return 0;
case ID_SORT: ExecuteCommand("SORT"); return 0;
case ID_COUNT: ExecuteCommand("COUNT"); return 0;
case ID_KEYS: ExecuteCommand("KEYS"); return 0;
case ID_PING: ExecuteCommand("PING"); return 0;
case ID_HELP: ExecuteCommand("HELP"); return 0;
}
break;
case WM_DESTROY:
DisconnectFromServer();
PostQuitMessage(0);
return 0;
}
return DefWindowProcA(hwnd, message, wParam, lParam);
}
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
LPSTR lpCmdLine, int nCmdShow)
{
(void)hPrevInstance;
(void)lpCmdLine;
const char CLASS_NAME[] = "MiniGUIWindow";
WNDCLASSA wc;
memset(&wc, 0, sizeof(wc));
wc.lpfnWndProc = WindowProcedure;
wc.hInstance = hInstance;
wc.lpszClassName = CLASS_NAME;
wc.hCursor = LoadCursor(NULL, IDC_ARROW);
wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
if (!RegisterClassA(&wc))
return 1;
HWND hwnd = CreateWindowA(CLASS_NAME, "MINI - Database Manager",
WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
CW_USEDEFAULT, CW_USEDEFAULT, 610, 680,
NULL, NULL, hInstance, NULL);
if (hwnd == NULL)
return 1;
ShowWindow(hwnd, nCmdShow);
UpdateWindow(hwnd);
MSG msg;
while (GetMessageA(&msg, NULL, 0, 0) > 0)
{
TranslateMessage(&msg);
DispatchMessageA(&msg);
}
return (int)msg.wParam;
}