#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <winhttp.h>
#include <iostream>
#include <sstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "winhttp.lib")

std::string httpPostSoap(const std::string& numero);
std::string extraerResultado(const std::string& xml);
std::string extraerParametro(const std::string& request, const std::string& key);
void responder(SOCKET client, const std::string& body);

int main() {
    const int port = 8102;
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(port);

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, 5);

    std::cout << "Servidor C++ SOAP ejecutandose en http://localhost:" << port << "\n";
    std::cout << "Prueba: http://localhost:" << port << "/soap?n=10\n";

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        char buffer[4096] = {};
        recv(client, buffer, sizeof(buffer) - 1, 0);
        std::string request(buffer);
        std::string numero = extraerParametro(request, "n");

        if (numero.empty()) {
            responder(client, "Falta el parametro n en la URL. Ejemplo: /soap?n=10");
        } else {
            responder(client, httpPostSoap(numero));
        }

        closesocket(client);
    }

    closesocket(server);
    WSACleanup();
    return 0;
}

std::string httpPostSoap(const std::string& numero) {
    std::string soapBody =
        "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
        "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">"
        "<soap:Body>"
        "<NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\">"
        "<ubiNum>" + numero + "</ubiNum>"
        "</NumberToWords>"
        "</soap:Body>"
        "</soap:Envelope>";

    HINTERNET session = WinHttpOpen(L"CPlusPlusSOAP/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    HINTERNET connect = WinHttpConnect(session, L"www.dataaccess.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET request = WinHttpOpenRequest(connect, L"POST", L"/webservicesserver/NumberConversion.wso", nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);

    std::wstring headers = L"Content-Type: text/xml; charset=utf-8\r\nSOAPAction: http://www.dataaccess.com/webservicesserver/NumberToWords\r\n";
    BOOL ok = WinHttpSendRequest(request, headers.c_str(), (DWORD)-1, (LPVOID)soapBody.c_str(), (DWORD)soapBody.size(), (DWORD)soapBody.size(), 0);
    ok = ok && WinHttpReceiveResponse(request, nullptr);

    std::string response;
    if (ok) {
        DWORD available = 0;
        do {
            WinHttpQueryDataAvailable(request, &available);
            if (available == 0) break;
            std::string chunk(available, '\0');
            DWORD read = 0;
            WinHttpReadData(request, &chunk[0], available, &read);
            chunk.resize(read);
            response += chunk;
        } while (available > 0);
    }

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);

    if (response.empty()) return "Error al consumir el servicio SOAP";
    return extraerResultado(response);
}

std::string extraerResultado(const std::string& xml) {
    std::string inicio = "<m:NumberToWordsResult>";
    std::string fin = "</m:NumberToWordsResult>";
    size_t start = xml.find(inicio);
    size_t end = xml.find(fin);
    if (start == std::string::npos || end == std::string::npos) return "No se pudo leer NumberToWordsResult";
    start += inicio.size();
    return xml.substr(start, end - start);
}

std::string extraerParametro(const std::string& request, const std::string& key) {
    std::string marker = "?" + key + "=";
    size_t start = request.find(marker);
    if (start == std::string::npos) return "";
    start += marker.size();
    size_t end = request.find_first_of(" &", start);
    return request.substr(start, end - start);
}

void responder(SOCKET client, const std::string& body) {
    std::ostringstream oss;
    oss << "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\nContent-Length: "
        << body.size() << "\r\nConnection: close\r\n\r\n" << body;
    std::string response = oss.str();
    send(client, response.c_str(), (int)response.size(), 0);
}
