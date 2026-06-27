use actix_web::{web, App, HttpResponse, HttpServer, Responder};
use serde::Deserialize;
use std::collections::HashMap;

#[derive(Deserialize)]
struct TraduccionResponse {
    #[serde(rename = "responseData")]
    response_data: ResponseData,
}

#[derive(Deserialize)]
struct ResponseData {
    #[serde(rename = "translatedText")]
    translated_text: String,
}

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

async fn consumir_soap(numero: &str) -> Result<String, String> {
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
        .await
        .map_err(|e| e.to_string())?;

    let texto = response.text().await.map_err(|e| e.to_string())?;
    Ok(extraer_resultado(&texto))
}

async fn traducir_a_espanol(texto: &str) -> Result<String, String> {
    let client = reqwest::Client::new();

    let response = client
        .get("https://api.mymemory.translated.net/get")
        .query(&[("q", texto), ("langpair", "en|es")])
        .send()
        .await
        .map_err(|e| e.to_string())?;

    let traduccion = response
        .json::<TraduccionResponse>()
        .await
        .map_err(|e| e.to_string())?;

    Ok(traduccion.response_data.translated_text)
}

async fn soap_trad(query: web::Query<HashMap<String, String>>) -> impl Responder {
    let numero = match query.get("n") {
        Some(valor) => valor,
        None => {
            return HttpResponse::Ok()
                .body("Falta el parametro n en la URL. Ejemplo: /soap-trad?n=10");
        }
    };

    match consumir_soap(numero).await {
        Ok(texto_ingles) => match traducir_a_espanol(&texto_ingles).await {
            Ok(texto_espanol) => HttpResponse::Ok().body(texto_espanol),
            Err(error) => HttpResponse::Ok().body(format!("Error al traducir: {}", error)),
        },
        Err(error) => HttpResponse::Ok().body(format!("Error al consumir SOAP: {}", error)),
    }
}

#[actix_web::main]
async fn main() -> std::io::Result<()> {
    println!("Servidor Rust SOAP con traduccion ejecutandose en http://localhost:8094");
    println!("Prueba: http://localhost:8094/soap-trad?n=10");

    HttpServer::new(|| App::new().route("/soap-trad", web::get().to(soap_trad)))
        .bind(("127.0.0.1", 8094))?
        .run()
        .await
}