use actix_web::{web, App, HttpResponse, HttpServer, Responder};
use std::collections::HashMap;

fn numero_a_letras(numero: i32) -> String {
    if numero == 0 {
        return "cero".to_string();
    }

    if numero < 30 {
        let especiales = [
            "", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve",
            "diez", "once", "doce", "trece", "catorce", "quince", "dieciseis",
            "diecisiete", "dieciocho", "diecinueve", "veinte", "veintiuno",
            "veintidos", "veintitres", "veinticuatro", "veinticinco", "veintiseis",
            "veintisiete", "veintiocho", "veintinueve",
        ];

        return especiales[numero as usize].to_string();
    }

    if numero < 100 {
        let decenas = [
            "", "", "", "treinta", "cuarenta", "cincuenta",
            "sesenta", "setenta", "ochenta", "noventa",
        ];

        let d = numero / 10;
        let u = numero % 10;

        if u == 0 {
            return decenas[d as usize].to_string();
        }

        return format!("{} y {}", decenas[d as usize], numero_a_letras(u));
    }

    if numero == 100 {
        return "cien".to_string();
    }

    if numero < 200 {
        return format!("ciento {}", numero_a_letras(numero - 100));
    }

    if numero < 1000 {
        let centenas = [
            "", "", "doscientos", "trescientos", "cuatrocientos", "quinientos",
            "seiscientos", "setecientos", "ochocientos", "novecientos",
        ];

        let c = numero / 100;
        let resto = numero % 100;

        if resto == 0 {
            return centenas[c as usize].to_string();
        }

        return format!("{} {}", centenas[c as usize], numero_a_letras(resto));
    }

    "numero fuera de rango".to_string()
}

async fn numero(query: web::Query<HashMap<String, String>>) -> impl Responder {
    let numero_texto = match query.get("n") {
        Some(valor) => valor,
        None => {
            return HttpResponse::Ok().body("Falta el parametro n en la URL. Ejemplo: /numero?n=10");
        }
    };

    let numero_parseado = numero_texto.parse::<i32>();

    match numero_parseado {
        Ok(valor) => {
            if valor < 0 || valor > 999 {
                return HttpResponse::Ok().body("Ingresa un numero entre 0 y 999.");
            }

            HttpResponse::Ok().body(numero_a_letras(valor))
        }
        Err(_) => HttpResponse::Ok().body("Ingresa un numero entero valido. Ejemplo: /numero?n=10"),
    }
}

#[actix_web::main]
async fn main() -> std::io::Result<()> {
    println!("Servidor Rust web en espanol ejecutandose en http://localhost:8095");
    println!("Prueba: http://localhost:8095/numero?n=10");

    HttpServer::new(|| App::new().route("/numero", web::get().to(numero)))
        .bind(("127.0.0.1", 8095))?
        .run()
        .await
}