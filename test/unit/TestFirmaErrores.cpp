#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "../support/CertificadoPrueba.h"
#include "../support/Fixtures.h"
#include "cec/crypto/Base64.h"
#include "cec/crypto/Pkcs12Signer.h"
#include "cec/crypto/XadesSigner.h"
#include "pugixml.hpp"

/*
 * Rutas de error de la firma: certificados y contenedores PKCS#12 inválidos, XML que no se puede firmar, firma en dos
 * pasos mal usada. Nada de esto lanza: cada caso es un diagnóstico con código estable.
 */

using namespace cec;
using crypto::Base64;
using crypto::CertificadoInfo;
using crypto::Pkcs12Signer;
using crypto::XadesSigner;
using fixtures::generarP12Prueba;

namespace {

bool tiene(const domain::DiagnosticList& d, const std::string& codigo) {
    for (const auto& x : d.items()) if (x.code == codigo) return true;
    return false;
}

std::string xmlSinFirmar() {
    const auto res = service::ComprobanteService::process(fixtures::request("fe_servicios"), fixtures::motor());
    EXPECT_TRUE(res.isSuccess);
    return res.xml;
}

CertificadoInfo infoDe(const std::vector<uint8_t>& p12, const std::string& pin) {
    auto [signer, d] = Pkcs12Signer::loadFromBytes(p12, pin);
    EXPECT_FALSE(d.hasErrors());
    return signer.getCertificadoInfo();
}

} // namespace

// ── Base64 ───────────────────────────────────────────────────────────────────────────────────────

TEST(Base64Test, CodificaLosVectoresDeRfc4648) {
    struct { const char* texto; const char* esperado; } casos[] = {
        {"", ""}, {"f", "Zg=="}, {"fo", "Zm8="}, {"foo", "Zm9v"}, {"foob", "Zm9vYg=="}, {"fooba", "Zm9vYmE="}, {"foobar", "Zm9vYmFy"}};
    for (const auto& c : casos) EXPECT_EQ(Base64::encode(std::string(c.texto)), c.esperado) << c.texto;
}

TEST(Base64Test, DecodificaLosVectoresDeRfc4648) {
    struct { const char* b64; const char* esperado; } casos[] = {
        {"", ""}, {"Zg==", "f"}, {"Zm8=", "fo"}, {"Zm9v", "foo"}, {"Zm9vYg==", "foob"}, {"Zm9vYmE=", "fooba"}, {"Zm9vYmFy", "foobar"}};
    for (const auto& c : casos) {
        const auto d = Base64::decode(c.b64);
        EXPECT_EQ(std::string(d.begin(), d.end()), c.esperado) << c.b64;
    }
}

TEST(Base64Test, IdaYVueltaDeTodosLosBytes) {
    std::vector<uint8_t> todos(256);
    for (int i = 0; i < 256; ++i) todos[i] = static_cast<uint8_t>(i);
    for (size_t n : {0u, 1u, 2u, 3u, 4u, 5u, 255u, 256u}) {
        std::vector<uint8_t> parte(todos.begin(), todos.begin() + n);
        EXPECT_EQ(Base64::decode(Base64::encode(parte)), parte) << n;
    }
}

TEST(Base64Test, IgnoraEspaciosYSaltosDeLinea) {
    const auto d = Base64::decode("Zm9v\r\nYmFy\t \n");
    EXPECT_EQ(std::string(d.begin(), d.end()), "foobar");
}

TEST(Base64Test, ElRellenoTerminaLaLectura) {
    const auto d = Base64::decode("Zm9vYg==Zm9v"); // lo que sigue al relleno no se lee
    EXPECT_EQ(std::string(d.begin(), d.end()), "foob");
}

TEST(Base64Test, CaracterizacionLosCaracteresFueraDelAlfabetoSeOmiten) {
    // Comportamiento actual: no valida, solo descarta lo que no es del alfabeto. Una cadena sin ningún carácter válido da vacío.
    EXPECT_TRUE(Base64::decode("!!!").empty());
    const auto d = Base64::decode("Zm9v$YmFy");
    EXPECT_EQ(std::string(d.begin(), d.end()), "foobar");
}

// ── Resúmenes SHA-256 ────────────────────────────────────────────────────────────────────────────

TEST(DigestTest, VectoresConocidosDeSha256) {
    const std::string abc = "abc";
    EXPECT_EQ(Pkcs12Signer::computeDigestSha256Hex(reinterpret_cast<const uint8_t*>(abc.data()), abc.size()),
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    EXPECT_EQ(Pkcs12Signer::computeDigestSha256Hex(nullptr, 0),
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    EXPECT_EQ(Pkcs12Signer::computeDigestSha256Base64(abc), "ungWv48Bz+pBQUDeXa4iI7ADYaOWF3qctBD/YfIAFa0=");
    EXPECT_EQ(Pkcs12Signer::computeDigestSha256Base64(""), "47DEQpj8HBSa+/TImW+5JCeuQeRkm5NMpJWZG3hSuFU=");
}

TEST(DigestTest, ElDigestSiempreTiene32Bytes) {
    for (size_t n : {0u, 1u, 55u, 56u, 63u, 64u, 65u, 1000u}) {
        const std::string datos(n, 'x');
        EXPECT_EQ(Pkcs12Signer::computeDigestSha256(reinterpret_cast<const uint8_t*>(datos.data()), datos.size()).size(), 32u) << n;
    }
}

// ── Contenedor PKCS#12 ───────────────────────────────────────────────────────────────────────────

TEST(Pkcs12Errores, UnBufferVacio) {
    auto [signer, d] = Pkcs12Signer::loadFromBytes({}, "1234");
    EXPECT_TRUE(tiene(d, "CRYPTO_P12_EMPTY"));
    EXPECT_FALSE(signer.isLoaded());
}

TEST(Pkcs12Errores, UnArchivoQueNoEsPkcs12) {
    const std::string texto = "esto no es un contenedor PKCS#12";
    auto [signer, d] = Pkcs12Signer::loadFromBytes(std::vector<uint8_t>(texto.begin(), texto.end()), "1234");
    EXPECT_TRUE(tiene(d, "CRYPTO_P12_FORMAT"));
    EXPECT_FALSE(signer.isLoaded());
}

TEST(Pkcs12Errores, UnPkcs12Truncado) {
    auto p12 = generarP12Prueba("1234");
    p12.resize(p12.size() / 2);
    auto [signer, d] = Pkcs12Signer::loadFromBytes(p12, "1234");
    EXPECT_TRUE(d.hasErrors());
    EXPECT_FALSE(signer.isLoaded());
}

TEST(Pkcs12Errores, UnPkcs12ConBytesAlterados) {
    auto p12 = generarP12Prueba("1234");
    for (size_t i = p12.size() - 40; i < p12.size() - 20; ++i) p12[i] ^= 0xFF;
    auto [signer, d] = Pkcs12Signer::loadFromBytes(p12, "1234");
    EXPECT_TRUE(d.hasErrors());
    EXPECT_FALSE(signer.isLoaded());
}

TEST(Pkcs12Errores, ElPinIncorrectoOVacio) {
    const auto p12 = generarP12Prueba("1234");
    for (const char* pin : {"", "12345", "123", "1234 "}) {
        auto [signer, d] = Pkcs12Signer::loadFromBytes(p12, pin);
        EXPECT_TRUE(tiene(d, "CRYPTO_P12_AUTH_FAILED")) << "[" << pin << "]";
        EXPECT_FALSE(signer.isLoaded());
    }
}

TEST(Pkcs12Errores, ElMensajeDelPinNoLoRevela) {
    const auto p12 = generarP12Prueba("pin-secreto-123");
    auto [signer, d] = Pkcs12Signer::loadFromBytes(p12, "otro-pin-456");
    for (const auto& x : d.items()) {
        EXPECT_EQ(x.message.find("pin-secreto-123"), std::string::npos);
        EXPECT_EQ(x.message.find("otro-pin-456"), std::string::npos);
    }
}

TEST(Pkcs12Errores, DesdeBase64Vacio) {
    auto [signer, d] = Pkcs12Signer::loadFromBase64("", "1234");
    EXPECT_TRUE(tiene(d, "CRYPTO_P12_BASE64_INVALID"));
    auto [s2, d2] = Pkcs12Signer::loadFromBase64("!!!!", "1234");
    EXPECT_TRUE(tiene(d2, "CRYPTO_P12_BASE64_INVALID"));
}

TEST(Pkcs12Errores, DesdeBase64Valido) {
    const auto p12 = generarP12Prueba("1234", "TITULAR BASE64");
    auto [signer, d] = Pkcs12Signer::loadFromBase64(Base64::encode(p12), "1234");
    ASSERT_FALSE(d.hasErrors());
    EXPECT_TRUE(signer.isLoaded());
    EXPECT_NE(signer.getCertificadoInfo().sujeto.find("TITULAR BASE64"), std::string::npos);
}

TEST(Pkcs12Errores, FirmarSinLlaveCargadaEsUnDiagnostico) {
    Pkcs12Signer vacio;
    EXPECT_FALSE(vacio.isLoaded());
    const auto [firma, d] = vacio.signSha256Base64("<a/>");
    EXPECT_TRUE(firma.empty());
    EXPECT_TRUE(tiene(d, "CRYPTO_NO_KEY"));
    const std::string datos = "x";
    const auto [bytes, d2] = vacio.signSha256(reinterpret_cast<const uint8_t*>(datos.data()), datos.size());
    EXPECT_TRUE(bytes.empty());
    EXPECT_TRUE(tiene(d2, "CRYPTO_NO_KEY"));
}

TEST(Pkcs12Errores, MoverElFirmanteConservaLaLlave) {
    auto [original, d] = Pkcs12Signer::loadFromBytes(generarP12Prueba("1234"), "1234");
    ASSERT_TRUE(original.isLoaded());
    Pkcs12Signer movido(std::move(original));
    EXPECT_TRUE(movido.isLoaded());
    EXPECT_FALSE(original.isLoaded());  // NOLINT: se comprueba el estado tras mover

    Pkcs12Signer asignado;
    asignado = std::move(movido);
    EXPECT_TRUE(asignado.isLoaded());
    EXPECT_FALSE(movido.isLoaded());    // NOLINT
    EXPECT_TRUE(asignado.signSha256Base64("datos").second.empty());

    auto& mismo = asignado;
    asignado = std::move(mismo);        // auto-asignación: no debe liberar la llave
    EXPECT_TRUE(asignado.isLoaded());
}

TEST(Pkcs12Errores, LaFirmaDeUnMismoTextoEsDeterministaYVerificable) {
    auto [signer, d] = Pkcs12Signer::loadFromBytes(generarP12Prueba("1234"), "1234");
    ASSERT_TRUE(signer.isLoaded());
    const auto [f1, d1] = signer.signSha256Base64("<a>texto</a>");
    const auto [f2, d2] = signer.signSha256Base64("<a>texto</a>");
    EXPECT_EQ(f1, f2); // RSA PKCS#1 v1.5 es determinista
    EXPECT_FALSE(Pkcs12Signer::verificarSha256(signer.getCertificadoInfo().certificadoBase64, "<a>texto</a>", f1).hasErrors());
    EXPECT_TRUE(tiene(Pkcs12Signer::verificarSha256(signer.getCertificadoInfo().certificadoBase64, "<a>texto </a>", f1), "SIGN_VERIFY_FAILED"));
    EXPECT_EQ(Base64::decode(f1).size(), 256u); // RSA de 2048 bits
}

TEST(Pkcs12Errores, VerificarConEntradasInvalidas) {
    const auto info = infoDe(generarP12Prueba("1234"), "1234");
    EXPECT_TRUE(tiene(Pkcs12Signer::verificarSha256("", "x", "QUJD"), "CRYPTO_VERIFY_INPUT"));
    EXPECT_TRUE(tiene(Pkcs12Signer::verificarSha256(info.certificadoBase64, "x", ""), "CRYPTO_VERIFY_INPUT"));
    EXPECT_TRUE(tiene(Pkcs12Signer::verificarSha256("!!!", "x", "QUJD"), "CRYPTO_VERIFY_INPUT"));
    // Base64 válido que no es un certificado, o un certificado con una firma de otra longitud
    EXPECT_TRUE(tiene(Pkcs12Signer::verificarSha256("QUJD", "x", "QUJD"), "SIGN_VERIFY_FAILED"));
    EXPECT_TRUE(tiene(Pkcs12Signer::verificarSha256(info.certificadoBase64, "x", "QUJD"), "SIGN_VERIFY_FAILED"));
}

TEST(Pkcs12Errores, VerificarConElCertificadoDeOtroFirmante) {
    auto [a, da] = Pkcs12Signer::loadFromBytes(generarP12Prueba("1234", "FIRMANTE A"), "1234");
    auto [b, db] = Pkcs12Signer::loadFromBytes(generarP12Prueba("1234", "FIRMANTE B"), "1234");
    const auto firmaA = a.signSha256Base64("datos").first;
    EXPECT_FALSE(Pkcs12Signer::verificarSha256(a.getCertificadoInfo().certificadoBase64, "datos", firmaA).hasErrors());
    EXPECT_TRUE(tiene(Pkcs12Signer::verificarSha256(b.getCertificadoInfo().certificadoBase64, "datos", firmaA), "SIGN_VERIFY_FAILED"));
}

// ── Certificado X.509 DER ────────────────────────────────────────────────────────────────────────

TEST(CertificadoDerErrores, VacioYBasura) {
    EXPECT_TRUE(tiene(Pkcs12Signer::leerCertificadoDer({}).second, "CRYPTO_CERT_EMPTY"));
    EXPECT_TRUE(tiene(Pkcs12Signer::leerCertificadoDer({0x30, 0x03, 0x02, 0x01, 0x00}).second, "CRYPTO_CERT_FORMAT"));
    const std::string pem = "-----BEGIN CERTIFICATE-----\nMIIB\n-----END CERTIFICATE-----";
    EXPECT_TRUE(tiene(Pkcs12Signer::leerCertificadoDer(std::vector<uint8_t>(pem.begin(), pem.end())).second, "CRYPTO_CERT_FORMAT"));
}

TEST(CertificadoDerErrores, UnDerValidoDaLosMismosDatosQueElPkcs12) {
    const auto p12 = generarP12Prueba("1234", "TITULAR DER");
    const auto delP12 = infoDe(p12, "1234");
    const auto der = Base64::decode(delP12.certificadoBase64);
    const auto [info, d] = Pkcs12Signer::leerCertificadoDer(der);
    ASSERT_FALSE(d.hasErrors());
    EXPECT_EQ(info.sujeto, delP12.sujeto);
    EXPECT_EQ(info.emisor, delP12.emisor);
    EXPECT_EQ(info.emisorDn, delP12.emisorDn);
    EXPECT_EQ(info.serialNumber, delP12.serialNumber);
    EXPECT_EQ(info.validoDesde, delP12.validoDesde);
    EXPECT_EQ(info.validoHasta, delP12.validoHasta);
    EXPECT_EQ(info.digestSha256Hex, delP12.digestSha256Hex);
    EXPECT_EQ(info.digestSha256Base64, delP12.digestSha256Base64);
    EXPECT_EQ(info.esValido, delP12.esValido);
}

TEST(CertificadoDerErrores, ElDigestDelCertificadoEsElSha256DelDer) {
    const auto info = infoDe(generarP12Prueba("1234"), "1234");
    const auto der = Base64::decode(info.certificadoBase64);
    EXPECT_EQ(info.digestSha256Hex, Pkcs12Signer::computeDigestSha256Hex(der.data(), der.size()));
    EXPECT_EQ(info.digestSha256Hex.size(), 64u);
    EXPECT_EQ(Base64::decode(info.digestSha256Base64).size(), 32u);
}

// ── XAdES: firma de un XML ───────────────────────────────────────────────────────────────────────

TEST(XadesErrores, UnXmlQueNoSePuedeLeer) {
    const auto p12 = generarP12Prueba("1234");
    for (const char* xml : {"", "<a>", "texto plano", "<a></b>"}) {
        const auto [firmado, d] = XadesSigner::signXml(xml, p12, "1234");
        EXPECT_TRUE(firmado.empty()) << xml;
        EXPECT_TRUE(tiene(d, "SIGN_PARSE_ERROR")) << xml;
    }
}

TEST(XadesErrores, UnXmlSinElementoRaiz) {
    const auto [firmado, d] = XadesSigner::signXml("<?xml version=\"1.0\"?>", generarP12Prueba("1234"), "1234");
    EXPECT_TRUE(firmado.empty());
    EXPECT_TRUE(tiene(d, "SIGN_NO_ROOT") || tiene(d, "SIGN_PARSE_ERROR"));
}

TEST(XadesErrores, ElErrorDelPinSePropagaSinFirmar) {
    const auto [firmado, d] = XadesSigner::signXml(xmlSinFirmar(), generarP12Prueba("1234"), "mal-pin");
    EXPECT_TRUE(firmado.empty());
    EXPECT_TRUE(tiene(d, "CRYPTO_P12_AUTH_FAILED"));
}

TEST(XadesErrores, SinCertificadoNoSePuedePreparar) {
    const auto [prep, d] = XadesSigner::prepararFirma(xmlSinFirmar(), CertificadoInfo{});
    EXPECT_TRUE(prep.xml.empty());
    EXPECT_TRUE(tiene(d, "SIGN_CERT_MISSING"));
}

TEST(XadesErrores, UnCertificadoQueNoEsX509NoSePuedePreparar) {
    CertificadoInfo falso;
    falso.certificadoBase64 = Base64::encode(std::string("esto no es un certificado"));
    const auto [prep, d] = XadesSigner::prepararFirma(xmlSinFirmar(), falso);
    EXPECT_TRUE(prep.xml.empty());
    EXPECT_TRUE(tiene(d, "SIGN_CERT_INVALID") || d.hasErrors());
}

TEST(XadesErrores, PrepararUnXmlIlegible) {
    const auto info = infoDe(generarP12Prueba("1234"), "1234");
    const auto [prep, d] = XadesSigner::prepararFirma("<a>", info);
    EXPECT_TRUE(prep.xml.empty());
    EXPECT_TRUE(tiene(d, "SIGN_PARSE_ERROR"));
}

// ── XAdES: firma en dos pasos mal usada ──────────────────────────────────────────────────────────

TEST(XadesDosPasosErrores, CompletarUnXmlIlegible) {
    const auto [xml, d] = XadesSigner::completarFirma("<a>", "QUJD");
    EXPECT_TRUE(xml.empty());
    EXPECT_TRUE(tiene(d, "SIGN_PARSE_ERROR"));
}

TEST(XadesDosPasosErrores, CompletarUnXmlSinFirmaPreparada) {
    const auto [xml, d] = XadesSigner::completarFirma(xmlSinFirmar(), "QUJD");
    EXPECT_TRUE(xml.empty());
    EXPECT_TRUE(tiene(d, "SIGN_NOT_PREPARED"));
}

TEST(XadesDosPasosErrores, CompletarUnXmlYaFirmado) {
    const auto [firmado, df] = XadesSigner::signXml(xmlSinFirmar(), generarP12Prueba("1234"), "1234");
    ASSERT_FALSE(df.hasErrors());
    const auto [xml, d] = XadesSigner::completarFirma(firmado, "QUJD");
    EXPECT_TRUE(xml.empty());
    EXPECT_TRUE(tiene(d, "SIGN_ALREADY_SIGNED"));
}

TEST(XadesDosPasosErrores, CompletarSinValorDeFirma) {
    const auto info = infoDe(generarP12Prueba("1234"), "1234");
    const auto [prep, dp] = XadesSigner::prepararFirma(xmlSinFirmar(), info);
    ASSERT_FALSE(dp.hasErrors());
    EXPECT_TRUE(tiene(XadesSigner::completarFirma(prep.xml, "").second, "SIGN_VALUE_EMPTY"));
}

TEST(XadesDosPasosErrores, UnaFirmaQueNoCorrespondeSeRechazaPeroSePuedeInsertarSinVerificar) {
    const auto info = infoDe(generarP12Prueba("1234"), "1234");
    const auto [prep, dp] = XadesSigner::prepararFirma(xmlSinFirmar(), info);
    const auto [rechazado, d] = XadesSigner::completarFirma(prep.xml, "QUJDRA==");
    EXPECT_TRUE(rechazado.empty());
    EXPECT_TRUE(tiene(d, "SIGN_VERIFY_FAILED"));

    const auto [insertado, d2] = XadesSigner::completarFirma(prep.xml, "QUJDRA==", /*verificar=*/false);
    EXPECT_FALSE(d2.hasErrors());
    EXPECT_NE(insertado.find("<ds:SignatureValue>QUJDRA==</ds:SignatureValue>"), std::string::npos);
}

TEST(XadesDosPasosErrores, ElSignedInfoPreparadoEsElQueSeFirma) {
    auto [signer, d] = Pkcs12Signer::loadFromBytes(generarP12Prueba("1234"), "1234");
    ASSERT_TRUE(signer.isLoaded());
    const auto [prep, dp] = XadesSigner::prepararFirma(xmlSinFirmar(), signer.getCertificadoInfo());
    ASSERT_FALSE(dp.hasErrors());
    EXPECT_EQ(prep.signedInfo.rfind("<ds:SignedInfo ", 0), 0u);
    EXPECT_NE(prep.xml.find("<ds:SignatureValue/>"), std::string::npos);

    const auto firma = signer.signSha256Base64(prep.signedInfo).first;
    const auto [completo, dc] = XadesSigner::completarFirma(prep.xml, firma);
    ASSERT_FALSE(dc.hasErrors()) << (dc.empty() ? "" : dc.items()[0].message);
    EXPECT_NE(completo.find("<ds:SignatureValue>" + firma + "</ds:SignatureValue>"), std::string::npos);
}

TEST(XadesDosPasosErrores, ElMismoResultadoQueFirmarEnUnSoloPaso) {
    // Los mismos digests: salvo la hora de la firma, los dos caminos arman la misma estructura.
    auto [signer, d] = Pkcs12Signer::loadFromBytes(generarP12Prueba("1234"), "1234");
    const auto xml = xmlSinFirmar();
    const auto [directo, d1] = XadesSigner::signXml(xml, signer);
    const auto [prep, d2] = XadesSigner::prepararFirma(xml, signer.getCertificadoInfo());
    ASSERT_FALSE(d1.hasErrors());
    ASSERT_FALSE(d2.hasErrors());

    pugi::xml_document a, b;
    ASSERT_TRUE(a.load_string(directo.c_str()));
    ASSERT_TRUE(b.load_string(prep.xml.c_str()));
    const auto cuenta = [](pugi::xml_document& doc, const char* local) {
        return doc.select_nodes((std::string("//*[local-name()='") + local + "']").c_str()).size();
    };
    for (const char* nodo : {"Signature", "SignedInfo", "Reference", "KeyInfo", "X509Certificate", "SignedProperties", "SigPolicyId", "CertDigest"}) {
        EXPECT_EQ(cuenta(a, nodo), cuenta(b, nodo)) << nodo;
    }
}

TEST(XadesErrores, ElXmlOriginalNoSeAlteraAlFirmarlo) {
    const auto xml = xmlSinFirmar();
    const auto [firmado, d] = XadesSigner::signXml(xml, generarP12Prueba("1234"), "1234");
    ASSERT_FALSE(d.hasErrors());
    const auto inicio = firmado.find("<ds:Signature");
    const auto fin = firmado.find("</ds:Signature>") + std::string("</ds:Signature>").size();
    ASSERT_NE(inicio, std::string::npos);
    // Quitando el nodo de firma queda el documento original; el XML firmado se escribe sin formato, así que solo difiere
    // en el salto de línea final.
    auto sinFinal = [](std::string t) { while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back(); return t; };
    EXPECT_EQ(sinFinal(firmado.substr(0, inicio) + firmado.substr(fin)), sinFinal(xml));
}

TEST(XadesErrores, LaFirmaIncluyeLaHoraActualEnUtc) {
    const auto [firmado, d] = XadesSigner::signXml(xmlSinFirmar(), generarP12Prueba("1234"), "1234");
    const auto v = fixtures::valorXml(firmado, "xades:SigningTime");
    ASSERT_FALSE(v.empty());
    EXPECT_EQ(v.size(), 20u);   // AAAA-MM-DDThh:mm:ssZ
    EXPECT_EQ(v.back(), 'Z');
    EXPECT_EQ(v[10], 'T');
}
