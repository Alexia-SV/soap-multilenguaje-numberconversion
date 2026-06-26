import com.sun.net.httpserver.HttpServer;
import com.sun.net.httpserver.HttpExchange;

import java.io.OutputStream;
import java.io.InputStream;
import java.io.IOException;
import java.net.InetSocketAddress;
import java.net.URI;
import java.net.URL;
import java.net.HttpURLConnection;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Map;

public class ServidorSoapTraduccion {
    private static final int PORT = 8082;
    private static final String SOAP_URL = "https://www.dataaccess.com/webservicesserver/NumberConversion.wso";

    public static void main(String[] args) throws Exception {
        HttpServer server = HttpServer.create(new InetSocketAddress(PORT), 0);

        server.createContext("/soap-trad", exchange -> {
            String numero = getQueryParam(exchange.getRequestURI(), "n");

            if (numero == null || numero.isBlank()) {
                send(exchange, "Falta el parametro n en la URL. Ejemplo: /soap-trad?n=10");
                return;
            }

            try {
                String textoIngles = convertirConSoap(numero);
                String textoEspanol = traducirAEspanol(textoIngles);
                send(exchange, textoEspanol);
            } catch (Exception e) {
                send(exchange, "Error al consumir o traducir el servicio SOAP: " + e.getMessage());
            }
        });

        server.start();

        System.out.println("Servidor Java SOAP con traduccion ejecutandose en http://localhost:" + PORT);
        System.out.println("Prueba: http://localhost:" + PORT + "/soap-trad?n=10");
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

    private static String traducirAEspanol(String texto) throws Exception {
        String textoCodificado = URLEncoder.encode(texto, StandardCharsets.UTF_8);
        String urlTraductor = "https://api.mymemory.translated.net/get?q=" + textoCodificado + "&langpair=en|es";

        URL url = new URL(urlTraductor);
        HttpURLConnection connection = (HttpURLConnection) url.openConnection();
        connection.setRequestMethod("GET");

        InputStream inputStream = connection.getInputStream();
        String response = new String(inputStream.readAllBytes(), StandardCharsets.UTF_8);

        return extraerTraduccion(response);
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

    private static String extraerTraduccion(String json) {
        String clave = "\"translatedText\":\"";
        int start = json.indexOf(clave);

        if (start == -1) {
            return "No se pudo leer la traduccion";
        }

        start += clave.length();
        int end = json.indexOf("\"", start);

        if (end == -1) {
            return "No se pudo leer la traduccion";
        }

        return json.substring(start, end)
                .replace("\\u00e1", "á")
                .replace("\\u00e9", "é")
                .replace("\\u00ed", "í")
                .replace("\\u00f3", "ó")
                .replace("\\u00fa", "ú")
                .replace("\\u00f1", "ñ");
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