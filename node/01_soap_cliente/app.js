const express = require("express");
const soap = require("soap");

const app = express();
const PORT = 3000;

const wsdlUrl = "https://www.dataaccess.com/webservicesserver/NumberConversion.wso?WSDL";

app.get("/soap", async (req, res) => {
  const numero = req.query.n;

  if (!numero) {
    return res.send("Falta el parametro n en la URL. Ejemplo: /soap?n=10");
  }

  try {
    const client = await soap.createClientAsync(wsdlUrl);

    const [result] = await client.NumberToWordsAsync({
      ubiNum: numero
    });

    res.send(result.NumberToWordsResult);
  } catch (error) {
    res.status(500).send("Error al consumir el servicio SOAP: " + error.message);
  }
});

app.listen(PORT, () => {
  console.log(`Servidor Node SOAP ejecutandose en http://localhost:${PORT}`);
  console.log(`Prueba: http://localhost:${PORT}/soap?n=10`);
});