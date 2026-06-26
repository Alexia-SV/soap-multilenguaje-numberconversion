import com.sun.net.httpserver.HttpServer;
import com.sun.net.httpserver.HttpExchange;

import java.io.OutputStream;
import java.io.IOException;
import java.net.InetSocketAddress;
import java.net.URI;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Map;

public class ServidorNumeroEspanol {
    private static final int PORT = 8083;

    public static void main(String[] args) throws Exception {
        HttpServer server = HttpServer.create(new InetSocketAddress(PORT), 0);

        server.createContext("/numero", exchange -> {
            String numeroTexto = getQueryParam(exchange.getRequestURI(), "n");

            if (numeroTexto == null || numeroTexto.isBlank()) {
                send(exchange, "Falta el parametro n en la URL. Ejemplo: /numero?n=10");
                return;
            }

            try {
                int numero = Integer.parseInt(numeroTexto);

                if (numero < 0 || numero > 999) {
                    send(exchange, "Ingresa un numero entre 0 y 999.");
                    return;
                }

                String resultado = numeroALetras(numero);
                send(exchange, resultado);
            } catch (NumberFormatException e) {
                send(exchange, "Ingresa un numero entero valido. Ejemplo: /numero?n=10");
            }
        });

        server.start();

        System.out.println("Servidor Java web en espanol ejecutandose en http://localhost:" + PORT);
        System.out.println("Prueba: http://localhost:" + PORT + "/numero?n=10");
    }

    private static String numeroALetras(int numero) {
        if (numero == 0) {
            return "cero";
        }

        if (numero < 30) {
            String[] especiales = {
                    "", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve",
                    "diez", "once", "doce", "trece", "catorce", "quince", "dieciseis",
                    "diecisiete", "dieciocho", "diecinueve", "veinte", "veintiuno",
                    "veintidos", "veintitres", "veinticuatro", "veinticinco", "veintiseis",
                    "veintisiete", "veintiocho", "veintinueve"
            };

            return especiales[numero];
        }

        if (numero < 100) {
            String[] decenas = {
                    "", "", "", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa"
            };

            int d = numero / 10;
            int u = numero % 10;

            if (u == 0) {
                return decenas[d];
            }

            return decenas[d] + " y " + numeroALetras(u);
        }

        if (numero == 100) {
            return "cien";
        }

        if (numero < 200) {
            return "ciento " + numeroALetras(numero - 100);
        }

        if (numero < 1000) {
            String[] centenas = {
                    "", "", "doscientos", "trescientos", "cuatrocientos", "quinientos",
                    "seiscientos", "setecientos", "ochocientos", "novecientos"
            };

            int c = numero / 100;
            int resto = numero % 100;

            if (resto == 0) {
                return centenas[c];
            }

            return centenas[c] + " " + numeroALetras(resto);
        }

        return "numero fuera de rango";
    }

    private static String getQueryParam(URI uri, String key) {
        String query = uri.getQuery();

        if (query == null || query.isBlank()) {
            return null;
        }

        Map<String, String> params = new HashMap<>();

        for (String pair : query.split("&")) {
            String[] parts = pair.split("=");

            if (parts.length == 2) {
                params.put(parts[0], parts[1]);
            }
        }

        return params.get(key);
    }

    private static void send(HttpExchange exchange, String response) {
        try {
            byte[] bytes = response.getBytes(StandardCharsets.UTF_8);

            exchange.getResponseHeaders().set("Content-Type", "text/plain; charset=utf-8");
            exchange.sendResponseHeaders(200, bytes.length);

            try (OutputStream os = exchange.getResponseBody()) {
                os.write(bytes);
            }
        } catch (IOException e) {
            e.printStackTrace();
        }
    }
}