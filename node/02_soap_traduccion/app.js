const express = require("express");
const soap = require("soap");
const { translate } = require("@vitalets/google-translate-api");

const app = express();
const PORT = 3001;

const wsdlUrl = "https://www.dataaccess.com/webservicesserver/NumberConversion.wso?WSDL";

app.get("/soap-trad", async (req, res) => {
  const numero = req.query.n;

  if (!numero) {
    return res.send("Falta el parametro n en la URL. Ejemplo: /soap-trad?n=10");
  }

  try {
    const client = await soap.createClientAsync(wsdlUrl);

    const [result] = await client.NumberToWordsAsync({
      ubiNum: numero
    });

    const textoIngles = result.NumberToWordsResult;
    const traduccion = await translate(textoIngles, { from: "en", to: "es" });

    res.send(traduccion.text);
  } catch (error) {
    res.status(500).send("Error al consumir o traducir el servicio SOAP: " + error.message);
  }
});

app.listen(PORT, () => {
  console.log(`Servidor Node SOAP con traduccion ejecutandose en http://localhost:${PORT}`);
  console.log(`Prueba: http://localhost:${PORT}/soap-trad?n=10`);
});