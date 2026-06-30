require "sinatra"
require "savon"
require "json"
require "net/http"
require "uri"

set :port, 8097
set :bind, "0.0.0.0"

WSDL_URL = "https://www.dataaccess.com/webservicesserver/NumberConversion.wso?WSDL"

get "/soap-trad" do
  numero = params["n"]

  if numero.nil? || numero.strip.empty?
    return "Falta el parametro n en la URL. Ejemplo: /soap-trad?n=10"
  end

  begin
    client = Savon.client(wsdl: WSDL_URL)
    response = client.call(:number_to_words, message: { "ubiNum" => numero })
    texto_ingles = response.body[:number_to_words_response][:number_to_words_result].to_s

    traducir_a_espanol(texto_ingles)
  rescue => e
    "Error al consumir o traducir el servicio SOAP: #{e.message}"
  end
end

def traducir_a_espanol(texto)
  uri = URI("https://api.mymemory.translated.net/get")
  uri.query = URI.encode_www_form({
    q: texto,
    langpair: "en|es"
  })

  respuesta = Net::HTTP.get(uri)
  datos = JSON.parse(respuesta)

  datos["responseData"]["translatedText"]
end
