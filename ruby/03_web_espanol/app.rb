require "sinatra"

set :port, 8098
set :bind, "0.0.0.0"

get "/numero" do
  numero_texto = params["n"]

  if numero_texto.nil? || numero_texto.strip.empty?
    return "Falta el parametro n en la URL. Ejemplo: /numero?n=10"
  end

  begin
    numero = Integer(numero_texto)
  rescue
    return "Ingresa un numero entero valido. Ejemplo: /numero?n=10"
  end

  if numero < 0 || numero > 999
    return "Ingresa un numero entre 0 y 999."
  end

  numero_a_letras(numero)
end

def numero_a_letras(numero)
  return "cero" if numero == 0

  especiales = [
    "", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve",
    "diez", "once", "doce", "trece", "catorce", "quince", "dieciseis",
    "diecisiete", "dieciocho", "diecinueve", "veinte", "veintiuno",
    "veintidos", "veintitres", "veinticuatro", "veinticinco", "veintiseis",
    "veintisiete", "veintiocho", "veintinueve"
  ]

  return especiales[numero] if numero < 30

  if numero < 100
    decenas = ["", "", "", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa"]
    d = numero / 10
    u = numero % 10
    return decenas[d] if u == 0
    return "#{decenas[d]} y #{numero_a_letras(u)}"
  end

  return "cien" if numero == 100
  return "ciento #{numero_a_letras(numero - 100)}" if numero < 200

  centenas = ["", "", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos"]
  c = numero / 100
  resto = numero % 100

  return centenas[c] if resto == 0
  "#{centenas[c]} #{numero_a_letras(resto)}"
end
