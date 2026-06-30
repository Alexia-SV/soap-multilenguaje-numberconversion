use strict;
use warnings;
use IO::Socket::INET;

my $port = 8101;
my $server = IO::Socket::INET->new(
    LocalAddr => '127.0.0.1',
    LocalPort => $port,
    Proto     => 'tcp',
    Listen    => 5,
    Reuse     => 1
) or die "No se pudo iniciar el servidor: $!\n";

print "Servidor Perl web en espanol ejecutandose en http://localhost:$port\n";
print "Prueba: http://localhost:$port/numero?n=10\n";

while (my $client = $server->accept()) {
    my $request = <$client>;
    my $numero = extraer_parametro($request, 'n');
    my $body;

    if (!defined $numero || $numero !~ /^\d+$/) {
        $body = "Ingresa un numero entero valido. Ejemplo: /numero?n=10";
    } elsif ($numero < 0 || $numero > 999) {
        $body = "Ingresa un numero entre 0 y 999.";
    } else {
        $body = numero_a_letras(int($numero));
    }

    responder($client, $body);
    close $client;
}

sub numero_a_letras {
    my ($numero) = @_;
    return "cero" if $numero == 0;

    my @especiales = ("", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve",
        "diez", "once", "doce", "trece", "catorce", "quince", "dieciseis",
        "diecisiete", "dieciocho", "diecinueve", "veinte", "veintiuno",
        "veintidos", "veintitres", "veinticuatro", "veinticinco", "veintiseis",
        "veintisiete", "veintiocho", "veintinueve");
    return $especiales[$numero] if $numero < 30;

    if ($numero < 100) {
        my @decenas = ("", "", "", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa");
        my $d = int($numero / 10);
        my $u = $numero % 10;
        return $decenas[$d] if $u == 0;
        return $decenas[$d] . " y " . numero_a_letras($u);
    }

    return "cien" if $numero == 100;
    return "ciento " . numero_a_letras($numero - 100) if $numero < 200;

    my @centenas = ("", "", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos");
    my $c = int($numero / 100);
    my $resto = $numero % 100;
    return $centenas[$c] if $resto == 0;
    return $centenas[$c] . " " . numero_a_letras($resto);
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
