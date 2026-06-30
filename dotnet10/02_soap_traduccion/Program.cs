using System.Text.Json;
using System.Xml.Linq;

var builder = WebApplication.CreateBuilder(args);
var app = builder.Build();

app.MapGet("/soap-trad", async (string? n) =>
{
    if (string.IsNullOrWhiteSpace(n))
    {
        return Results.Text("Falta el parametro n en la URL. Ejemplo: /soap-trad?n=10");
    }

    try
    {
        var ingles = await ConsumirSoap(n);
        var espanol = await TraducirAEspanol(ingles);
        return Results.Text(espanol);
    }
    catch (Exception ex)
    {
        return Results.Text("Error al consumir o traducir el servicio SOAP: " + ex.Message);
    }
});

app.Run("http://localhost:8106");

static async Task<string> ConsumirSoap(string numero)
{
    var soapBody = $"""
<?xml version="1.0" encoding="utf-8"?>
<soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
  <soap:Body>
    <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
      <ubiNum>{numero}</ubiNum>
    </NumberToWords>
  </soap:Body>
</soap:Envelope>
""";

    using var client = new HttpClient();
    using var request = new HttpRequestMessage(HttpMethod.Post, "https://www.dataaccess.com/webservicesserver/NumberConversion.wso");
    request.Content = new StringContent(soapBody, System.Text.Encoding.UTF8, "text/xml");
    request.Headers.Add("SOAPAction", "http://www.dataaccess.com/webservicesserver/NumberToWords");

    var response = await client.SendAsync(request);
    response.EnsureSuccessStatusCode();

    var xml = await response.Content.ReadAsStringAsync();
    var doc = XDocument.Parse(xml);
    return doc.Descendants().First(x => x.Name.LocalName == "NumberToWordsResult").Value.Trim();
}

static async Task<string> TraducirAEspanol(string texto)
{
    using var client = new HttpClient();
    var url = "https://api.mymemory.translated.net/get?q=" + Uri.EscapeDataString(texto) + "&langpair=en|es";
    var json = await client.GetStringAsync(url);
    using var doc = JsonDocument.Parse(json);
    return doc.RootElement.GetProperty("responseData").GetProperty("translatedText").GetString() ?? "";
}
