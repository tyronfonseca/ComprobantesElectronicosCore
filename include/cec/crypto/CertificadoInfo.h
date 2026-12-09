#pragma once
#include <string>

namespace cec::crypto {

struct CertificadoInfo {
    std::string sujeto;             // Titular, legible, en UTF-8 y con el atributo más específico primero: "CN=NOMBRE PEÑA, O=EMPRESA, C=CR"
    std::string emisor;             // Emisor, en el mismo formato
    std::string emisorDn;           // Emisor en RFC 4514 con los atributos que no tienen nombre corto como OID y valor DER en
                                    // hexadecimal ("CN=CA SINPE,O=BCCR,C=CR,2.5.4.5=#130c..."): el X509IssuerName de la firma
    std::string serialNumber;       // Número de serie decimal
    std::string validoDesde;        // ISO 8601 UTC: "2026-10-21T19:44:37Z"
    std::string validoHasta;        // ISO 8601 UTC
    std::string digestSha256Hex;    // Hash SHA-256 en formato Hexadecimal
    std::string digestSha256Base64; // Hash SHA-256 en formato Base64
    std::string certificadoBase64;  // Certificado X.509 DER codificado en Base64
    std::string alias;              // friendlyName del PKCS#12 (alias de la llave en un keystore); vacío si no tiene
    bool esValido = false;          // Vigente: la fecha actual está entre validoDesde y validoHasta
};

} // namespace cec::crypto

