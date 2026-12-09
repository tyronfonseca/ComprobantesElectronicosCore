#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "cec/crypto/Pkcs12Signer.h"
#include "cec/domain/Diagnostics.h"

namespace cec::crypto {

/// Resultado de XadesSigner::prepararFirma.
struct FirmaPreparada {
    /// XML con <ds:Signature> completo salvo SignatureValue (vacío).
    std::string xml;
    /// SignedInfo canonicalizado (C14N): los bytes exactos que se firman con RSA-SHA256.
    std::string signedInfo;
};

class XadesSigner {
public:
    // Constantes oficiales de la Política de Firma de Costa Rica (Resolución DGT-R-48-2016 v4.2/v4.3/v4.4)
    // Política de firma de la versión 4.4 (Anexo 2): el PDF de la resolución general sobre disposiciones técnicas de los
    // comprobantes electrónicos. El hash es el SHA-256 de ese PDF en Base64 (se verificó contra el archivo publicado).
    static constexpr const char* HACIENDA_POLICY_URL = "https://cdn.comprobanteselectronicos.go.cr/xml-schemas/Resoluci%C3%B3n_General_sobre_disposiciones_t%C3%A9cnicas_comprobantes_electr%C3%B3nicos_para_efectos_tributarios.pdf";
    static constexpr const char* HACIENDA_POLICY_HASH = "DWxin1xWOeI8OuWQXazh4VjLWAaCLAA954em7DMh0h8=";

    /**
     * Firma un documento XML oficial de Hacienda utilizando el estándar XAdES-EPES Enveloped (RSA-SHA256).
     */
    static std::pair<std::string, domain::DiagnosticList> signXml(
        const std::string& xmlSinFirmar,
        const std::vector<uint8_t>& p12Bytes,
        const std::string& pin
    );

    static std::pair<std::string, domain::DiagnosticList> signXml(
        const std::string& xmlSinFirmar,
        const Pkcs12Signer& signer
    );

    /**
     * Firma en dos pasos, para cuando la llave privada no está en este proceso (keystore de un servidor, HSM).
     * Paso 1: arma la firma XAdES-EPES con el certificado público (digests del documento, KeyInfo y
     * SignedProperties) y devuelve el SignedInfo canonicalizado que se debe firmar con RSA-SHA256.
     */
    static std::pair<FirmaPreparada, domain::DiagnosticList> prepararFirma(
        const std::string& xmlSinFirmar,
        const CertificadoInfo& certificado
    );

    /**
     * Paso 2: inserta el SignatureValue (Base64) en el XML preparado. Con `verificar`, comprueba la firma
     * contra SignedInfo con la llave pública del certificado de KeyInfo antes de devolver el XML.
     */
    static std::pair<std::string, domain::DiagnosticList> completarFirma(
        const std::string& xmlPreparado,
        const std::string& signatureValueBase64,
        bool verificar = true
    );
};

} // namespace cec::crypto

