#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <sstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

std::string numeroALetras(int numero);
std::string extraerParametro(const std::string& request, const std::string& key);
void responder(SOCKET client, const std::string& body);

int main() {
    const int port = 8104;
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(port);

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, 5);

    std::cout << "Servidor C++ web en espanol ejecutandose en http://localhost:" << port << "\n";
    std::cout << "Prueba: http://localhost:" << port << "/numero?n=10\n";

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        char buffer[4096] = {};
        recv(client, buffer, sizeof(buffer) - 1, 0);
        std::string numeroTexto = extraerParametro(std::string(buffer), "n");

        try {
            int numero = std::stoi(numeroTexto);
            if (numero < 0 || numero > 999) responder(client, "Ingresa un numero entre 0 y 999.");
            else responder(client, numeroALetras(numero));
        } catch (...) {
            responder(client, "Ingresa un numero entero valido. Ejemplo: /numero?n=10");
        }

        closesocket(client);
    }
}

std::string numeroALetras(int numero) {
    if (numero == 0) return "cero";
    std::string especiales[] = {"", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve",
        "diez", "once", "doce", "trece", "catorce", "quince", "dieciseis",
        "diecisiete", "dieciocho", "diecinueve", "veinte", "veintiuno",
        "veintidos", "veintitres", "veinticuatro", "veinticinco", "veintiseis",
        "veintisiete", "veintiocho", "veintinueve"};
    if (numero < 30) return especiales[numero];
    if (numero < 100) {
        std::string decenas[] = {"", "", "", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa"};
        int d = numero / 10;
        int u = numero % 10;
        if (u == 0) return decenas[d];
        return decenas[d] + " y " + numeroALetras(u);
    }
    if (numero == 100) return "cien";
    if (numero < 200) return "ciento " + numeroALetras(numero - 100);
    std::string centenas[] = {"", "", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos"};
    int c = numero / 100;
    int resto = numero % 100;
    if (resto == 0) return centenas[c];
    return centenas[c] + " " + numeroALetras(resto);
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
