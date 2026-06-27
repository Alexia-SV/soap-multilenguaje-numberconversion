use actix_web::{web, App, HttpResponse, HttpServer, Responder};
use std::collections::HashMap;

fn extraer_resultado(xml: &str) -> String {
    let inicio = "<m:NumberToWordsResult>";
    let fin = "</m:NumberToWordsResult>";

    if let Some(pos_inicio) = xml.find(inicio) {
        if let Some(pos_fin) = xml.find(fin) {
            let desde = pos_inicio + inicio.len();
            return xml[desde..pos_fin].trim().to_string();
        }
    }

    "No se pudo leer NumberToWordsResult".to_string()
}

async fn soap(query: web::Query<HashMap<String, String>>) -> impl Responder {
    let numero = match query.get("n") {
        Some(valor) => valor,
        None => {
            return HttpResponse::Ok().body("Falta el parametro n en la URL. Ejemplo: /soap?n=10");
        }
    };

    let soap_body = format!(
        r#"<?xml version="1.0" encoding="utf-8"?>
<soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
  <soap:Body>
    <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
      <ubiNum>{}</ubiNum>
    </NumberToWords>
  </soap:Body>
</soap:Envelope>"#,
        numero
    );

    let client = reqwest::Client::new();

    let response = client
        .post("https://www.dataaccess.com/webservicesserver/NumberConversion.wso")
        .header("Content-Type", "text/xml; charset=utf-8")
        .header(
            "SOAPAction",
            "http://www.dataaccess.com/webservicesserver/NumberToWords",
        )
        .body(soap_body)
        .send()
        .await;

    match response {
        Ok(resp) => match resp.text().await {
            Ok(texto) => HttpResponse::Ok().body(extraer_resultado(&texto)),
            Err(error) => HttpResponse::Ok().body(format!("Error al leer respuesta: {}", error)),
        },
        Err(error) => HttpResponse::Ok().body(format!("Error al consumir SOAP: {}", error)),
    }
}

#[actix_web::main]
async fn main() -> std::io::Result<()> {
    println!("Servidor Rust SOAP ejecutandose en http://localhost:8093");
    println!("Prueba: http://localhost:8093/soap?n=10");

    HttpServer::new(|| App::new().route("/soap", web::get().to(soap)))
        .bind(("127.0.0.1", 8093))?
        .run()
        .await
}