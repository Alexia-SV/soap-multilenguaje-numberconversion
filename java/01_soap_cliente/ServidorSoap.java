import com.sun.net.httpserver.HttpServer;
import com.sun.net.httpserver.HttpExchange;

import java.io.OutputStream;
import java.io.InputStream;
import java.io.IOException;
import java.net.InetSocketAddress;
import java.net.URI;
import java.net.URL;
import java.net.HttpURLConnection;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Map;

public class ServidorSoap {
    private static final int PORT = 8081;
    private static final String SOAP_URL = "https://www.dataaccess.com/webservicesserver/NumberConversion.wso";

    public static void main(String[] args) throws Exception {
        HttpServer server = HttpServer.create(new InetSocketAddress(PORT), 0);

        server.createContext("/soap", exchange -> {
            String numero = getQueryParam(exchange.getRequestURI(), "n");

            if (numero == null || numero.isBlank()) {
                send(exchange, "Falta el parametro n en la URL. Ejemplo: /soap?n=10");
                return;
            }

            try {
                String resultado = convertirConSoap(numero);
                send(exchange, resultado);
            } catch (Exception e) {
                send(exchange, "Error al consumir el servicio SOAP: " + e.getMessage());
            }
        });

        server.start();

        System.out.println("Servidor Java SOAP ejecutandose en http://localhost:" + PORT);
        System.out.println("Prueba: http://localhost:" + PORT + "/soap?n=10");
    }

    private static String convertirConSoap(String numero) throws Exception {
        String soapBody =
                "<?xml version=\"1.0\" encoding=\"utf-8\"?>" +
                "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">" +
                "<soap:Body>" +
                "<NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\">" +
                "<ubiNum>" + numero + "</ubiNum>" +
                "</NumberToWords>" +
                "</soap:Body>" +
                "</soap:Envelope>";

        URL url = new URL(SOAP_URL);
        HttpURLConnection connection = (HttpURLConnection) url.openConnection();

        connection.setRequestMethod("POST");
        connection.setRequestProperty("Content-Type", "text/xml; charset=utf-8");
        connection.setRequestProperty("SOAPAction", "http://www.dataaccess.com/webservicesserver/NumberToWords");
        connection.setDoOutput(true);

        try (OutputStream os = connection.getOutputStream()) {
            os.write(soapBody.getBytes(StandardCharsets.UTF_8));
        }

        InputStream inputStream = connection.getInputStream();
        String response = new String(inputStream.readAllBytes(), StandardCharsets.UTF_8);

        return extraerResultado(response);
    }

    private static String extraerResultado(String xml) {
        String inicio = "<m:NumberToWordsResult>";
        String fin = "</m:NumberToWordsResult>";

        int start = xml.indexOf(inicio);
        int end = xml.indexOf(fin);

        if (start == -1 || end == -1) {
            return "No se pudo leer NumberToWordsResult";
        }

        return xml.substring(start + inicio.length(), end).trim();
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