#define WIN32_LEAN_AND_MEAN
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "Ws2_32.lib")
#define PORT 5000
#define BUFFER_SIZE 8192
#define PATH_SIZE 4096
#define SERVICE_NAME "QuickServe"
#define WEBSITE_ROOT "C:\\Websites"
#define DEFAULT_PAGE "index.html"
SERVICE_STATUS serviceStatus;
SERVICE_STATUS_HANDLE statusHandle;
HANDLE stopEvent = NULL;
SOCKET server_fd = INVALID_SOCKET;
char websites_root[PATH_SIZE];
void ReportStatus(DWORD state, DWORD error, DWORD checkpoint){
    serviceStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    serviceStatus.dwCurrentState = state;
    serviceStatus.dwWin32ExitCode = error;
    serviceStatus.dwWaitHint = 3000;
    serviceStatus.dwCheckPoint = checkpoint;
    serviceStatus.dwControlsAccepted =
        state == SERVICE_RUNNING ? SERVICE_ACCEPT_STOP : 0;
    SetServiceStatus(statusHandle, &serviceStatus);
}
void WINAPI ServiceHandler(DWORD control){
    if (control == SERVICE_CONTROL_STOP){
        ReportStatus(SERVICE_STOP_PENDING, NO_ERROR, 1);
        if (stopEvent)
            SetEvent(stopEvent);
    }
}
int InitializeWebsitesDirectory(void){
    DWORD n = GetFullPathNameA(WEBSITE_ROOT,sizeof(websites_root),websites_root,NULL);
    if (n == 0 || n >= sizeof(websites_root))
        return 0;
    DWORD attr = GetFileAttributesA(websites_root);
    if (attr == INVALID_FILE_ATTRIBUTES ||
        !(attr & FILE_ATTRIBUTE_DIRECTORY) ||
        (attr & FILE_ATTRIBUTE_REPARSE_POINT))
        return 0;

    size_t len = strlen(websites_root);

    while (len > 3 && websites_root[len - 1] == '\\')
        websites_root[--len] = '\0';

    return 1;
}
int SendAll(SOCKET client, const char *data, int length)
{
    int total = 0;

    while (total < length)
    {
        int sent = send(client, data + total, length - total, 0);

        if (sent <= 0)
            return 0;

        total += sent;
    }

    return 1;
}
void SendError(SOCKET client, int status, const char *reason)
{
    char body[256];
    char response[512];

    int body_length = snprintf(
        body, sizeof(body),
        "%d %s\n", status, reason
    );

    int length = snprintf(
        response, sizeof(response),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: text/plain; charset=utf-8\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        status, reason, body_length, body
    );

    SendAll(client, response, length);
}
const char *GetMimeType(const char *path)
{
    const char *ext = strrchr(path, '.');

    if (!ext)
        return "application/octet-stream";

    if (!_stricmp(ext, ".html") || !_stricmp(ext, ".htm"))
        return "text/html; charset=utf-8";

    if (!_stricmp(ext, ".css"))
        return "text/css; charset=utf-8";

    if (!_stricmp(ext, ".js"))
        return "text/javascript; charset=utf-8";

    if (!_stricmp(ext, ".json"))
        return "application/json";

    if (!_stricmp(ext, ".txt"))
        return "text/plain; charset=utf-8";

    if (!_stricmp(ext, ".xml"))
        return "application/xml";

    if (!_stricmp(ext, ".svg"))
        return "image/svg+xml";

    if (!_stricmp(ext, ".png"))
        return "image/png";

    if (!_stricmp(ext, ".jpg") || !_stricmp(ext, ".jpeg"))
        return "image/jpeg";

    if (!_stricmp(ext, ".gif"))
        return "image/gif";

    if (!_stricmp(ext, ".webp"))
        return "image/webp";

    if (!_stricmp(ext, ".ico"))
        return "image/x-icon";

    if (!_stricmp(ext, ".pdf"))
        return "application/pdf";

    if (!_stricmp(ext, ".woff"))
        return "font/woff";

    if (!_stricmp(ext, ".woff2"))
        return "font/woff2";

    return "application/octet-stream";
}
int HexValue(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;

    return -1;
}

int DecodeURL(const char *src, char *dst, size_t capacity)
{
    size_t j = 0;

    for (size_t i = 0; src[i]; i++)
    {
        unsigned char c = (unsigned char)src[i];

        if (c == '%')
        {
            if (!src[i + 1] || !src[i + 2])
                return 0;

            int a = HexValue(src[i + 1]);
            int b = HexValue(src[i + 2]);

            if (a < 0 || b < 0)
                return 0;

            c = (unsigned char)((a << 4) | b);
            i += 2;
        }

        if (c == 0 || c < 32 || c == 127 ||
            c == '\\' || c == ':')
            return 0;

        if (j + 1 >= capacity)
            return 0;

        dst[j++] = (char)c;
    }

    dst[j] = '\0';

    return 1;
}
int ValidateURLPath(const char *path)
{
    if (!path || path[0] != '/')
        return 0;

    if (path[1] == '/')
        return 0;

    const char *p = path;

    while (*p)
    {
        while (*p == '/')
            p++;

        const char *start = p;

        while (*p && *p != '/')
            p++;

        size_t len = (size_t)(p - start);

        if (len == 2 && start[0] == '.' && start[1] == '.')
            return 0;
    }

    return 1;
}
int ResolvePath(const char *url, char *result, size_t result_size)
{
    char clean[BUFFER_SIZE];
    char decoded[BUFFER_SIZE];
    char relative[BUFFER_SIZE];
    char candidate[PATH_SIZE];
    char full[PATH_SIZE];

    snprintf(clean, sizeof(clean), "%s", url);

    char *query = strpbrk(clean, "?#");

    if (query)
        *query = '\0';

    if (!DecodeURL(clean, decoded, sizeof(decoded)))
        return 0;

    if (!ValidateURLPath(decoded))
        return 0;
    if (decoded[1] == '\0')
        return 0;

    snprintf(relative, sizeof(relative), "%s", decoded + 1);

    size_t rel_len = strlen(relative);

    int directory_url =
        rel_len > 0 && relative[rel_len - 1] == '/';
    for (char *p = relative; *p; p++)
    {
        if (*p == '/')
            *p = '\\';
    }

    if (snprintf(candidate, sizeof(candidate),
                 "%s\\%s", websites_root, relative)
        >= sizeof(candidate))
        return 0;

    DWORD n = GetFullPathNameA(
        candidate, sizeof(full), full, NULL
    );

    if (n == 0 || n >= sizeof(full))
        return 0;

    size_t root_len = strlen(websites_root);

    if (_strnicmp(full, websites_root, root_len) != 0 ||
        full[root_len] != '\\')
        return 0;

    char check[PATH_SIZE];

    strcpy(check, websites_root);

    const char *p = full + root_len + 1;

    while (*p)
    {
        const char *next = strchr(p, '\\');

        size_t part = next ? (size_t)(next - p) : strlen(p);

        size_t len = strlen(check);

        if (len + part + 2 >= sizeof(check))
            return 0;

        check[len] = '\\';
        memcpy(check + len + 1, p, part);
        check[len + part + 1] = '\0';

        DWORD attr = GetFileAttributesA(check);

        if (attr == INVALID_FILE_ATTRIBUTES ||
            (attr & FILE_ATTRIBUTE_REPARSE_POINT))
            return 0;

        if (!next)
            break;

        p = next + 1;
    }
    DWORD attr = GetFileAttributesA(full);

    if (attr == INVALID_FILE_ATTRIBUTES)
        return 0;

    if (attr & FILE_ATTRIBUTE_DIRECTORY)
    {
        size_t len = strlen(full);

        if (len + strlen(DEFAULT_PAGE) + 2 >= sizeof(full))
            return 0;

        if (len && full[len - 1] != '\\')
            strcat(full, "\\");

        strcat(full, DEFAULT_PAGE);
    }
    else if (directory_url)
    {
        return 0;
    }

    if (strlen(full) + 1 > result_size)
        return 0;

    strcpy(result, full);

    return 1;
}

void ServeFile(SOCKET client, const char *method, const char *url)
{
    int is_head = !_stricmp(method, "HEAD");

    if (_stricmp(method, "GET") &&
        _stricmp(method, "HEAD"))
    {
        SendError(client, 405, "Method Not Allowed");
        return;
    }

    char path[PATH_SIZE];

    if (!ResolvePath(url, path, sizeof(path)))
    {
        SendError(client, 404, "Not Found");
        return;
    }

    HANDLE file = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
        NULL
    );

    if (file == INVALID_HANDLE_VALUE)
    {
        SendError(client, 404, "Not Found");
        return;
    }

    BY_HANDLE_FILE_INFORMATION info;

    if (!GetFileInformationByHandle(file, &info) ||
        (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
        (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        CloseHandle(file);
        SendError(client, 403, "Forbidden");
        return;
    }

    LARGE_INTEGER file_size;

    if (!GetFileSizeEx(file, &file_size) ||
        file_size.QuadPart < 0)
    {
        CloseHandle(file);
        SendError(client, 500, "Internal Server Error");
        return;
    }

    char headers[1024];

    int header_len = snprintf(
        headers, sizeof(headers),

        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %llu\r\n"
        "Connection: close\r\n"
        "X-Content-Type-Options: nosniff\r\n"
        "\r\n",

        GetMimeType(path),
        (unsigned long long)file_size.QuadPart
    );

    if (header_len <= 0 ||
        header_len >= sizeof(headers) ||
        !SendAll(client, headers, header_len))
    {
        CloseHandle(file);
        return;
    }

    if (!is_head)
    {
        char data[16384];
        DWORD bytes_read;

        while (ReadFile(file, data, sizeof(data), &bytes_read, NULL)
               && bytes_read > 0)
        {
            if (!SendAll(client, data, (int)bytes_read))
                break;
        }
    }

    CloseHandle(file);
}
void HandleClient(SOCKET client)
{
    char buffer[BUFFER_SIZE];
    int used = 0;

    DWORD timeout = 5000;

    setsockopt(
        client, SOL_SOCKET, SO_RCVTIMEO,
        (const char *)&timeout, sizeof(timeout)
    );
    while (used < BUFFER_SIZE - 1)
    {
        int received = recv(
            client,
            buffer + used,
            BUFFER_SIZE - 1 - used,
            0
        );

        if (received <= 0)
            return;

        used += received;
        buffer[used] = '\0';

        if (strstr(buffer, "\r\n\r\n"))
            break;
    }

    if (!strstr(buffer, "\r\n\r\n"))
    {
        SendError(client, 431, "Request Header Fields Too Large");
        return;
    }

    char method[16];
    char url[BUFFER_SIZE];
    char version[16];

    if (sscanf(buffer, "%15s %8191s %15s",
               method, url, version) != 3)
    {
        SendError(client, 400, "Bad Request");
        return;
    }

    if (strcmp(version, "HTTP/1.1") &&
        strcmp(version, "HTTP/1.0"))
    {
        SendError(client, 400, "Bad Request");
        return;
    }

    ServeFile(client, method, url);
}

void WINAPI ServiceMain(DWORD argc, LPSTR *argv)
{
    (void)argc;
    (void)argv;

    statusHandle = RegisterServiceCtrlHandlerA(
        SERVICE_NAME,
        ServiceHandler
    );

    if (!statusHandle)
        return;

    memset(&serviceStatus, 0, sizeof(serviceStatus));

    ReportStatus(SERVICE_START_PENDING, NO_ERROR, 1);

    stopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

    if (!stopEvent)
    {
        ReportStatus(SERVICE_STOPPED, GetLastError(), 0);
        return;
    }

    if (!InitializeWebsitesDirectory())
    {
        ReportStatus(SERVICE_STOPPED, ERROR_PATH_NOT_FOUND, 0);
        CloseHandle(stopEvent);
        stopEvent = NULL;
        return;
    }

    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        ReportStatus(SERVICE_STOPPED,
                     ERROR_SERVICE_SPECIFIC_ERROR, 0);

        CloseHandle(stopEvent);
        stopEvent = NULL;
        return;
    }

    server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (server_fd == INVALID_SOCKET)
    {
        WSACleanup();
        CloseHandle(stopEvent);
        stopEvent = NULL;

        ReportStatus(SERVICE_STOPPED,
                     ERROR_SERVICE_SPECIFIC_ERROR, 0);
        return;
    }

    struct sockaddr_in address;

    memset(&address, 0, sizeof(address));

    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) == SOCKET_ERROR ||
        listen(server_fd, SOMAXCONN) == SOCKET_ERROR)
    {
        closesocket(server_fd);
        server_fd = INVALID_SOCKET;

        WSACleanup();
        CloseHandle(stopEvent);
        stopEvent = NULL;

        ReportStatus(SERVICE_STOPPED,
                     ERROR_SERVICE_SPECIFIC_ERROR, 0);
        return;
    }

    OutputDebugStringA("QuickServe HTTP Server started.\n");

    ReportStatus(SERVICE_RUNNING, NO_ERROR, 0);

    while (WaitForSingleObject(stopEvent, 0) == WAIT_TIMEOUT)
    {
        fd_set readfds;

        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);

        struct timeval timeout;

        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        int ready = select(0, &readfds, NULL, NULL, &timeout);

        if (ready == SOCKET_ERROR)
            break;

        if (ready == 0)
            continue;

        SOCKET client = accept(server_fd, NULL, NULL);

        if (client == INVALID_SOCKET)
            continue;

        HandleClient(client);

        shutdown(client, SD_SEND);
        closesocket(client);
    }

    if (server_fd != INVALID_SOCKET)
    {
        closesocket(server_fd);
        server_fd = INVALID_SOCKET;
    }

    WSACleanup();

    CloseHandle(stopEvent);
    stopEvent = NULL;

    OutputDebugStringA("QuickServe HTTP Server stopped.\n");

    ReportStatus(SERVICE_STOPPED, NO_ERROR, 0);
}
int main(void)
{
    SERVICE_TABLE_ENTRYA serviceTable[] =
    {
        { SERVICE_NAME, ServiceMain },
        { NULL, NULL }
    };

    if (!StartServiceCtrlDispatcherA(serviceTable))
    {
        printf("Service dispatcher failed: %lu\n", GetLastError());
        return 1;
    }

    return 0;
}