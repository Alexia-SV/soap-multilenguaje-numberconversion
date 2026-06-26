package main

import (
	"fmt"
	"net/http"
	"strconv"
)

const port = ":8092"

func main() {
	http.HandleFunc("/numero", func(w http.ResponseWriter, r *http.Request) {
		numeroTexto := r.URL.Query().Get("n")

		if numeroTexto == "" {
			fmt.Fprint(w, "Falta el parametro n en la URL. Ejemplo: /numero?n=10")
			return
		}

		numero, err := strconv.Atoi(numeroTexto)
		if err != nil {
			fmt.Fprint(w, "Ingresa un numero entero valido. Ejemplo: /numero?n=10")
			return
		}

		if numero < 0 || numero > 999 {
			fmt.Fprint(w, "Ingresa un numero entre 0 y 999.")
			return
		}

		fmt.Fprint(w, numeroALetras(numero))
	})

	fmt.Println("Servidor Golang web en espanol ejecutandose en http://localhost" + port)
	fmt.Println("Prueba: http://localhost" + port + "/numero?n=10")

	http.ListenAndServe(port, nil)
}

func numeroALetras(numero int) string {
	if numero == 0 {
		return "cero"
	}

	if numero < 30 {
		especiales := []string{
			"", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve",
			"diez", "once", "doce", "trece", "catorce", "quince", "dieciseis",
			"diecisiete", "dieciocho", "diecinueve", "veinte", "veintiuno",
			"veintidos", "veintitres", "veinticuatro", "veinticinco", "veintiseis",
			"veintisiete", "veintiocho", "veintinueve",
		}

		return especiales[numero]
	}

	if numero < 100 {
		decenas := []string{
			"", "", "", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa",
		}

		d := numero / 10
		u := numero % 10

		if u == 0 {
			return decenas[d]
		}

		return decenas[d] + " y " + numeroALetras(u)
	}

	if numero == 100 {
		return "cien"
	}

	if numero < 200 {
		return "ciento " + numeroALetras(numero-100)
	}

	if numero < 1000 {
		centenas := []string{
			"", "", "doscientos", "trescientos", "cuatrocientos", "quinientos",
			"seiscientos", "setecientos", "ochocientos", "novecientos",
		}

		c := numero / 100
		resto := numero % 100

		if resto == 0 {
			return centenas[c]
		}

		return centenas[c] + " " + numeroALetras(resto)
	}

	return "numero fuera de rango"
}