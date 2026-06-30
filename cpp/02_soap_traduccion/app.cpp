#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <winhttp.h>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "winhttp.lib")

std::string httpRequest(const std::wstring& method, const std::wstring& host, const std::wstring& path, const std::string& body, const std::wstring& headers, bool secure);
std::string consumirSoap(const std::string& numero);
std::string traducirAEspanol(const std::string& texto);
std::string extraerResultado(const std::string& xml);
std::string extraerTraduccion(const std::string& json);
std::string urlEncode(const std::string& value);
std::string extraerParametro(const std::string& request, const std::string& key);
void responder(SOCKET client, const std::string& body);

int main() {
    const int port = 8103;
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(port);

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, 5);

    std::cout << "Servidor C++ SOAP con traduccion ejecutandose en http://localhost:" << port << "\n";
    std::cout << "Prueba: http://localhost:" << port << "/soap-trad?n=10\n";

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        char buffer[4096] = {};
        recv(client, buffer, sizeof(buffer) - 1, 0);
        std::string numero = extraerParametro(std::string(buffer), "n");

        if (numero.empty()) {
            responder(client, "Falta el parametro n en la URL. Ejemplo: /soap-trad?n=10");
        } else {
            std::string ingles = consumirSoap(numero);
            responder(client, traducirAEspanol(ingles));
        }

        closesocket(client);
    }
}

std::string consumirSoap(const std::string& numero) {
    std::string soapBody =
        "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
        "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">"
        "<soap:Body>"
        "<NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\">"
        "<ubiNum>" + numero + "</ubiNum>"
        "</NumberToWords>"
        "</soap:Body>"
        "</soap:Envelope>";

    std::string xml = httpRequest(
        L"POST",
        L"www.dataaccess.com",
        L"/webservicesserver/NumberConversion.wso",
        soapBody,
        L"Content-Type: text/xml; charset=utf-8\r\nSOAPAction: http://www.dataaccess.com/webservicesserver/NumberToWords\r\n",
        true
    );

    return extraerResultado(xml);
}

std::string traducirAEspanol(const std::string& texto) {
    std::string path = "/get?q=" + urlEncode(texto) + "&langpair=en|es";
    std::wstring wpath(path.begin(), path.end());
    std::string json = httpRequest(L"GET", L"api.mymemory.translated.net", wpath, "", L"", true);
    return extraerTraduccion(json);
}

std::string httpRequest(const std::wstring& method, const std::wstring& host, const std::wstring& path, const std::string& body, const std::wstring& headers, bool secure) {
    HINTERNET session = WinHttpOpen(L"CPlusPlusHTTP/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    HINTERNET connect = WinHttpConnect(session, host.c_str(), secure ? INTERNET_DEFAULT_HTTPS_PORT : INTERNET_DEFAULT_HTTP_PORT, 0);
    HINTERNET request = WinHttpOpenRequest(connect, method.c_str(), path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);

    BOOL ok = WinHttpSendRequest(request, headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headers.c_str(), headers.empty() ? 0 : (DWORD)-1, body.empty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID)body.c_str(), (DWORD)body.size(), (DWORD)body.size(), 0);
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
    return response;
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

std::string extraerTraduccion(const std::string& json) {
    std::string key = "\"translatedText\":\"";
    size_t start = json.find(key);
    if (start == std::string::npos) return "No se pudo leer la traduccion";
    start += key.size();
    size_t end = json.find("\"", start);
    if (end == std::string::npos) return "No se pudo leer la traduccion";
    return json.substr(start, end - start);
}

std::string urlEncode(const std::string& value) {
    std::ostringstream escaped;
    escaped.fill('0');
    escaped << std::hex;
    for (unsigned char c : value) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') escaped << c;
        else if (c == ' ') escaped << "%20";
        else escaped << '%' << std::setw(2) << int(c);
    }
    return escaped.str();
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
