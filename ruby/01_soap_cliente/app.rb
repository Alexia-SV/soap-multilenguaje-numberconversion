require "sinatra"
require "savon"

set :port, 8096
set :bind, "0.0.0.0"

WSDL_URL = "https://www.dataaccess.com/webservicesserver/NumberConversion.wso?WSDL"

get "/soap" do
  numero = params["n"]

  if numero.nil? || numero.strip.empty?
    return "Falta el parametro n en la URL. Ejemplo: /soap?n=10"
  end

  begin
    client = Savon.client(wsdl: WSDL_URL)
    response = client.call(:number_to_words, message: { "ubiNum" => numero })
    resultado = response.body[:number_to_words_response][:number_to_words_result]
    resultado.to_s
  rescue => e
    "Error al consumir el servicio SOAP: #{e.message}"
  end
end