package main

import (
	"bytes"
	"encoding/json"
	"encoding/xml"
	"fmt"
	"io"
	"net/http"
	"net/url"
)

const port = ":8091"

type NumberToWordsResponse struct {
	XMLName xml.Name `xml:"Envelope"`
	Body    struct {
		NumberToWordsResponse struct {
			NumberToWordsResult string `xml:"NumberToWordsResult"`
		} `xml:"NumberToWordsResponse"`
	} `xml:"Body"`
}

type TraduccionResponse struct {
	ResponseData struct {
		TranslatedText string `json:"translatedText"`
	} `json:"responseData"`
}

func main() {
	http.HandleFunc("/soap-trad", func(w http.ResponseWriter, r *http.Request) {
		numero := r.URL.Query().Get("n")

		if numero == "" {
			fmt.Fprint(w, "Falta el parametro n en la URL. Ejemplo: /soap-trad?n=10")
			return
		}

		textoIngles, err := consumirSOAP(numero)
		if err != nil {
			fmt.Fprint(w, "Error al consumir el servicio SOAP: "+err.Error())
			return
		}

		textoEspanol, err := traducirAEspanol(textoIngles)
		if err != nil {
			fmt.Fprint(w, "Error al traducir el resultado: "+err.Error())
			return
		}

		fmt.Fprint(w, textoEspanol)
	})

	fmt.Println("Servidor Golang SOAP con traduccion ejecutandose en http://localhost" + port)
	fmt.Println("Prueba: http://localhost" + port + "/soap-trad?n=10")

	http.ListenAndServe(port, nil)
}

func consumirSOAP(numero string) (string, error) {
	soapBody := `<?xml version="1.0" encoding="utf-8"?>
<soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
  <soap:Body>
    <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
      <ubiNum>` + numero + `</ubiNum>
    </NumberToWords>
  </soap:Body>
</soap:Envelope>`

	req, err := http.NewRequest(
		"POST",
		"https://www.dataaccess.com/webservicesserver/NumberConversion.wso",
		bytes.NewBuffer([]byte(soapBody)),
	)
	if err != nil {
		return "", err
	}

	req.Header.Set("Content-Type", "text/xml; charset=utf-8")
	req.Header.Set("SOAPAction", "http://www.dataaccess.com/webservicesserver/NumberToWords")

	client := &http.Client{}
	resp, err := client.Do(req)
	if err != nil {
		return "", err
	}
	defer resp.Body.Close()

	bodyBytes, err := io.ReadAll(resp.Body)
	if err != nil {
		return "", err
	}

	var soapResponse NumberToWordsResponse
	err = xml.Unmarshal(bodyBytes, &soapResponse)
	if err != nil {
		return "", err
	}

	return soapResponse.Body.NumberToWordsResponse.NumberToWordsResult, nil
}

func traducirAEspanol(texto string) (string, error) {
	traduccionURL := "https://api.mymemory.translated.net/get?q=" +
		url.QueryEscape(texto) +
		"&langpair=en|es"

	resp, err := http.Get(traduccionURL)
	if err != nil {
		return "", err
	}
	defer resp.Body.Close()

	bodyBytes, err := io.ReadAll(resp.Body)
	if err != nil {
		return "", err
	}

	var traduccion TraduccionResponse
	err = json.Unmarshal(bodyBytes, &traduccion)
	if err != nil {
		return "", err
	}

	return traduccion.ResponseData.TranslatedText, nil
}