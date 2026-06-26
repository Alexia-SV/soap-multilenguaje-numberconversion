const express = require("express");
const writtenNumber = require("written-number");

const app = express();
const PORT = 3002;

writtenNumber.defaults.lang = "es";

app.get("/numero", (req, res) => {
  const numero = req.query.n;

  if (!numero) {
    return res.send("Falta el parametro n en la URL. Ejemplo: /numero?n=10");
  }

  const numeroEntero = Number(numero);

  if (!Number.isInteger(numeroEntero) || numeroEntero < 0) {
    return res.send("Ingresa un numero entero positivo. Ejemplo: /numero?n=10");
  }

  try {
    const resultado = writtenNumber(numeroEntero, { lang: "es" });
    res.send(resultado);
  } catch (error) {
    res.status(500).send("Error al convertir el numero: " + error.message);
  }
});

app.listen(PORT, () => {
  console.log(`Servidor Node web en espanol ejecutandose en http://localhost:${PORT}`);
  console.log(`Prueba: http://localhost:${PORT}/numero?n=10`);
});