use strict;
use warnings;
use IO::Socket::INET;
use HTTP::Tiny;

my $port = 8099;
my $server = IO::Socket::INET->new(
    LocalAddr => '127.0.0.1',
    LocalPort => $port,
    Proto     => 'tcp',
    Listen    => 5,
    Reuse     => 1
) or die "No se pudo iniciar el servidor: $!\n";

print "Servidor Perl SOAP ejecutandose en http://localhost:$port\n";
print "Prueba: http://localhost:$port/soap?n=10\n";

while (my $client = $server->accept()) {
    my $request = <$client>;
    my $numero = extraer_parametro($request, 'n');
    my $body;

    if (!$numero) {
        $body = "Falta el parametro n en la URL. Ejemplo: /soap?n=10";
    } else {
        $body = consumir_soap($numero);
    }

    responder($client, $body);
    close $client;
}

sub consumir_soap {
    my ($numero) = @_;
    my $soap_body = qq{<?xml version="1.0" encoding="utf-8"?>
<soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
  <soap:Body>
    <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
      <ubiNum>$numero</ubiNum>
    </NumberToWords>
  </soap:Body>
</soap:Envelope>};

    my $http = HTTP::Tiny->new;
    my $response = $http->post(
        'https://www.dataaccess.com/webservicesserver/NumberConversion.wso',
        {
            headers => {
                'Content-Type' => 'text/xml; charset=utf-8',
                'SOAPAction'   => 'http://www.dataaccess.com/webservicesserver/NumberToWords'
            },
            content => $soap_body
        }
    );

    return "Error al consumir SOAP: $response->{reason}" unless $response->{success};
    return extraer_resultado($response->{content});
}

sub extraer_resultado {
    my ($xml) = @_;
    return $1 if $xml =~ m{<m:NumberToWordsResult>(.*?)</m:NumberToWordsResult>}s;
    return "No se pudo leer NumberToWordsResult";
}

sub extraer_parametro {
    my ($request, $key) = @_;
    return undef unless defined $request;
    return $1 if $request =~ /\?$key=([^&\s]+)/;
    return undef;
}

sub responder {
    my ($client, $body) = @_;
    print $client "HTTP/1.1 200 OK\r\n";
    print $client "Content-Type: text/plain; charset=utf-8\r\n";
    print $client "Content-Length: " . length($body) . "\r\n";
    print $client "Connection: close\r\n\r\n";
    print $client $body;
}
