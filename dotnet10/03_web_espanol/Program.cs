var builder = WebApplication.CreateBuilder(args);
var app = builder.Build();

app.MapGet("/numero", (string? n) =>
{
    if (string.IsNullOrWhiteSpace(n) || !int.TryParse(n, out var numero))
    {
        return Results.Text("Ingresa un numero entero valido. Ejemplo: /numero?n=10");
    }

    if (numero < 0 || numero > 999)
    {
        return Results.Text("Ingresa un numero entre 0 y 999.");
    }

    return Results.Text(NumeroALetras(numero));
});

app.Run("http://localhost:8107");

static string NumeroALetras(int numero)
{
    if (numero == 0) return "cero";

    string[] especiales =
    {
        "", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve",
        "diez", "once", "doce", "trece", "catorce", "quince", "dieciseis",
        "diecisiete", "dieciocho", "diecinueve", "veinte", "veintiuno",
        "veintidos", "veintitres", "veinticuatro", "veinticinco", "veintiseis",
        "veintisiete", "veintiocho", "veintinueve"
    };

    if (numero < 30) return especiales[numero];

    if (numero < 100)
    {
        string[] decenas = { "", "", "", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa" };
        var d = numero / 10;
        var u = numero % 10;
        return u == 0 ? decenas[d] : decenas[d] + " y " + NumeroALetras(u);
    }

    if (numero == 100) return "cien";
    if (numero < 200) return "ciento " + NumeroALetras(numero - 100);

    string[] centenas = { "", "", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos" };
    var c = numero / 100;
    var resto = numero % 100;
    return resto == 0 ? centenas[c] : centenas[c] + " " + NumeroALetras(resto);
}
