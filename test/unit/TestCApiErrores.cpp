#include <gtest/gtest.h>
#include <cstring>
#include <string>
#include <vector>
#include "../support/CertificadoPrueba.h"
#include "cec/c_api/cec_c_api.h"

/*
 * ABI de C: argumentos nulos, límites de tamaño, accesores fuera de rango, conversión de todos los structs de
 * entrada y consulta de la división territorial y los catálogos.
 */

namespace {

const uint8_t* bytes(const std::string& s) { return reinterpret_cast<const uint8_t*>(s.data()); }

const char* kClave = "50601102600310112345600100001010000000001112345678";

struct Liberar {
    cec_result* r = nullptr;
    ~Liberar() { cec_result_free(r); }
};

std::string diagnosticos(const cec_result* res) {
    size_t total = 0;
    cec_result_total_diagnosticos(res, &total);
    std::string out;
    for (size_t i = 0; i < total; ++i) {
        const char* codigo = nullptr;
        const char* ruta = nullptr;
        cec_result_diagnostico(res, i, nullptr, &codigo, &ruta, nullptr);
        out += std::string(codigo) + " @ " + ruta + "\n";
    }
    return out;
}

std::string datos(const cec_result* res) {
    const uint8_t* d = nullptr;
    size_t len = 0;
    EXPECT_EQ(cec_result_data(res, &d, &len), CEC_STATUS_OK);
    return std::string(reinterpret_cast<const char*>(d), len);
}

} // namespace

// ── Argumentos nulos y límites ─────────────────────────────────────────────────────────────────

TEST(CApiErrores, TodasLasFuncionesConResultadoRechazanUnPunteroDeSalidaNulo) {
    const uint8_t b = 'x';
    cec_request_c req{};
    cec_mensaje_receptor_c mr{};
    EXPECT_EQ(cec_build(&req, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_build_json(&b, 1, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_calcular(&req, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_calcular_json(&b, 1, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_sign_xml(&b, 1, &b, 1, "pin", nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_preparar_firma(&b, 1, &b, 1, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_completar_firma(&b, 1, "AAAA", nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_leer_certificado(&b, 1, "pin", nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_mensaje_receptor_json(&b, 1, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_leer_comprobante_xml(&b, 1, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_mensaje_receptor(&mr, nullptr), CEC_STATUS_ERR_NULL_POINTER);
}

TEST(CApiErrores, LosDatosDeEntradaNulosSeRechazanYLaSalidaQuedaEnNulo) {
    const uint8_t b = 'x';
    for (int caso = 0; caso < 9; ++caso) {
        cec_result* res = reinterpret_cast<cec_result*>(0x1); // debe quedar en nulo
        cec_status st = CEC_STATUS_OK;
        switch (caso) {
            case 0: st = cec_build(nullptr, &res); break;
            case 1: st = cec_build_json(nullptr, 1, &res); break;
            case 2: st = cec_calcular(nullptr, &res); break;
            case 3: st = cec_calcular_json(nullptr, 1, &res); break;
            case 4: st = cec_sign_xml(nullptr, 1, &b, 1, "pin", &res); break;
            case 5: st = cec_preparar_firma(&b, 1, nullptr, 1, &res); break;
            case 6: st = cec_completar_firma(&b, 1, nullptr, &res); break;
            case 7: st = cec_leer_certificado(&b, 1, nullptr, &res); break;
            case 8: st = cec_mensaje_receptor(nullptr, &res); break;
        }
        EXPECT_EQ(st, CEC_STATUS_ERR_NULL_POINTER) << caso;
        EXPECT_EQ(res, nullptr) << caso;
    }
    cec_result* res = nullptr;
    EXPECT_EQ(cec_sign_xml(&b, 1, nullptr, 1, "pin", &res), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_sign_xml(&b, 1, &b, 1, nullptr, &res), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_mensaje_receptor_json(nullptr, 1, &res), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_leer_comprobante_xml(nullptr, 1, &res), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_preparar_firma(nullptr, 1, &b, 1, &res), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_completar_firma(nullptr, 1, "AAAA", &res), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_leer_certificado(nullptr, 1, "pin", &res), CEC_STATUS_ERR_NULL_POINTER);
}

TEST(CApiErrores, LosTamanosCeroOExcesivosSeRechazan) {
    const std::string b = "x";
    const size_t diezMiB = 10 * 1024 * 1024;
    cec_result* res = nullptr;
    EXPECT_EQ(cec_build_json(bytes(b), 0, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_build_json(bytes(b), diezMiB + 1, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_calcular_json(bytes(b), 0, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_calcular_json(bytes(b), diezMiB + 1, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_sign_xml(bytes(b), 0, bytes(b), 1, "pin", &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_sign_xml(bytes(b), 1, bytes(b), 0, "pin", &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_sign_xml(bytes(b), diezMiB + 1, bytes(b), 1, "pin", &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_sign_xml(bytes(b), 1, bytes(b), diezMiB + 1, "pin", &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_preparar_firma(bytes(b), 0, bytes(b), 1, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_preparar_firma(bytes(b), 1, bytes(b), 0, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_preparar_firma(bytes(b), 1, bytes(b), 1024 * 1024 + 1, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_completar_firma(bytes(b), 0, "AAAA", &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_leer_certificado(bytes(b), 0, "pin", &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_leer_certificado(bytes(b), diezMiB + 1, "pin", &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_mensaje_receptor_json(bytes(b), 0, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_mensaje_receptor_json(bytes(b), 1024 * 1024 + 1, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_leer_comprobante_xml(bytes(b), 0, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(cec_leer_comprobante_xml(bytes(b), diezMiB + 1, &res), CEC_STATUS_ERR_SIZE_LIMIT);
    EXPECT_EQ(res, nullptr);
}

TEST(CApiErrores, LosAccesoresRechazanPunterosNulos) {
    Liberar r;
    ASSERT_EQ(cec_build_json(bytes(std::string("{}")), 2, &r.r), CEC_STATUS_OK);
    const uint8_t* d = nullptr;
    size_t len = 0;
    int32_t ok = 0;
    cec_resumen_totales_c t{};
    cec_certificado_c cert{};
    cec_comprobante_recibido_c rec{};
    const char* texto = nullptr;

    EXPECT_EQ(cec_result_is_success(nullptr, &ok), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_is_success(r.r, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_xml(nullptr, &d, &len), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_xml(r.r, nullptr, &len), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_xml(r.r, &d, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_data(nullptr, &d, &len), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_data(r.r, nullptr, &len), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_totales(nullptr, &t), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_totales(r.r, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_certificado(nullptr, &cert), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_certificado(r.r, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_comprobante_recibido(nullptr, &rec), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_comprobante_recibido(r.r, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_plazo_confirmacion(nullptr, &texto), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_plazo_confirmacion(r.r, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_signed_info(nullptr, &d, &len), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_signed_info(r.r, nullptr, &len), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_diagnostico(nullptr, 0, nullptr, nullptr, nullptr, nullptr), CEC_STATUS_ERR_NULL_POINTER);
    size_t total = 0;
    EXPECT_EQ(cec_result_total_diagnosticos(nullptr, &total), CEC_STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(cec_result_total_diagnosticos(r.r, nullptr), CEC_STATUS_ERR_NULL_POINTER);
}

TEST(CApiErrores, LosAccesoresDeOtrosResultadosDevuelvenFueraDeRango) {
    Liberar r;
    ASSERT_EQ(cec_build_json(bytes(std::string("{}")), 2, &r.r), CEC_STATUS_OK);
    cec_certificado_c cert{};
    cec_comprobante_recibido_c rec{};
    const char* texto = nullptr;
    const uint8_t* d = nullptr;
    size_t len = 0;
    EXPECT_EQ(cec_result_certificado(r.r, &cert), CEC_STATUS_ERR_OUT_OF_RANGE);
    EXPECT_EQ(cec_result_comprobante_recibido(r.r, &rec), CEC_STATUS_ERR_OUT_OF_RANGE);
    EXPECT_EQ(cec_result_plazo_confirmacion(r.r, &texto), CEC_STATUS_ERR_OUT_OF_RANGE);
    EXPECT_EQ(cec_result_signed_info(r.r, &d, &len), CEC_STATUS_ERR_OUT_OF_RANGE);

    // Sin XML el accesor devuelve OK con puntero nulo y longitud cero.
    ASSERT_EQ(cec_result_xml(r.r, &d, &len), CEC_STATUS_OK);
    EXPECT_EQ(d, nullptr);
    EXPECT_EQ(len, 0u);
}

TEST(CApiErrores, UnJsonMalFormadoEsUnDiagnosticoEnTodasLasEntradasJson) {
    const std::string malo = "{no es json";
    Liberar a, b, c;
    ASSERT_EQ(cec_build_json(bytes(malo), malo.size(), &a.r), CEC_STATUS_OK);
    ASSERT_EQ(cec_calcular_json(bytes(malo), malo.size(), &b.r), CEC_STATUS_OK);
    ASSERT_EQ(cec_mensaje_receptor_json(bytes(malo), malo.size(), &c.r), CEC_STATUS_OK);
    for (const cec_result* r : {a.r, b.r, c.r}) {
        int32_t ok = 1;
        ASSERT_EQ(cec_result_is_success(r, &ok), CEC_STATUS_OK);
        EXPECT_EQ(ok, 0);
        const char* codigo = nullptr;
        const char* ruta = nullptr;
        ASSERT_EQ(cec_result_diagnostico(r, 0, nullptr, &codigo, &ruta, nullptr), CEC_STATUS_OK);
        EXPECT_STREQ(codigo, "JSON_DECODE_ERROR");
        EXPECT_STREQ(ruta, "$");
    }
}

TEST(CApiErrores, UnMensajeReceptorJsonQueNoEsUnObjetoOTieneTiposIncorrectosEsUnDiagnostico) {
    for (const char* json : {"[1,2]", "\"texto\"", R"({"clave": true})", R"({"mensaje": ["1"]})"}) {
        const std::string s = json;
        Liberar r;
        ASSERT_EQ(cec_mensaje_receptor_json(bytes(s), s.size(), &r.r), CEC_STATUS_OK) << json;
        EXPECT_NE(diagnosticos(r.r).find("JSON_DECODE_ERROR"), std::string::npos) << json << "\n" << diagnosticos(r.r);
    }
}

TEST(CApiErrores, ElMensajeReceptorAceptaUnMontoNumericoEnteroYUnoNuloEsVacio) {
    const std::string json = R"({"clave": null, "montoTotalImpuesto": 13000, "totalFactura": 113000})";
    Liberar r;
    ASSERT_EQ(cec_mensaje_receptor_json(bytes(json), json.size(), &r.r), CEC_STATUS_OK);
    int32_t ok = 1;
    ASSERT_EQ(cec_result_is_success(r.r, &ok), CEC_STATUS_OK);
    EXPECT_EQ(ok, 0); // faltan datos obligatorios, pero el JSON se leyó
    EXPECT_EQ(diagnosticos(r.r).find("JSON_DECODE_ERROR"), std::string::npos) << diagnosticos(r.r);
}

TEST(CApiErrores, LeerUnXmlMalFormadoNoTraeComprobante) {
    const std::string xml = "<a><b></a>";
    Liberar r;
    ASSERT_EQ(cec_leer_comprobante_xml(bytes(xml), xml.size(), &r.r), CEC_STATUS_OK);
    int32_t ok = 1;
    ASSERT_EQ(cec_result_is_success(r.r, &ok), CEC_STATUS_OK);
    EXPECT_EQ(ok, 0);
    cec_comprobante_recibido_c rec{};
    EXPECT_EQ(cec_result_comprobante_recibido(r.r, &rec), CEC_STATUS_ERR_OUT_OF_RANGE);
}

// ── Certificados y firma ───────────────────────────────────────────────────────────────────────

TEST(CApiErrores, LeerUnCertificadoConPinIncorrectoOBytesInvalidosEsUnDiagnostico) {
    const auto p12 = fixtures::generarP12Prueba("1234");
    Liberar mal;
    ASSERT_EQ(cec_leer_certificado(p12.data(), p12.size(), "9999", &mal.r), CEC_STATUS_OK);
    int32_t ok = 1;
    ASSERT_EQ(cec_result_is_success(mal.r, &ok), CEC_STATUS_OK);
    EXPECT_EQ(ok, 0);
    cec_certificado_c cert{};
    EXPECT_EQ(cec_result_certificado(mal.r, &cert), CEC_STATUS_ERR_OUT_OF_RANGE);

    const std::string basura = "esto no es un PKCS#12";
    Liberar b;
    ASSERT_EQ(cec_leer_certificado(bytes(basura), basura.size(), "1234", &b.r), CEC_STATUS_OK);
    ASSERT_EQ(cec_result_is_success(b.r, &ok), CEC_STATUS_OK);
    EXPECT_EQ(ok, 0);
    EXPECT_FALSE(diagnosticos(b.r).empty());
}

TEST(CApiErrores, LeerUnCertificadoValidoEntregaSusDatos) {
    const auto p12 = fixtures::generarP12Prueba("1234", "EMPRESA PRUEBA S.A.");
    Liberar r;
    ASSERT_EQ(cec_leer_certificado(p12.data(), p12.size(), "1234", &r.r), CEC_STATUS_OK);
    cec_certificado_c cert{};
    ASSERT_EQ(cec_result_certificado(r.r, &cert), CEC_STATUS_OK) << diagnosticos(r.r);
    EXPECT_NE(std::string(cert.sujeto).find("CN=EMPRESA PRUEBA S.A."), std::string::npos) << cert.sujeto;
    EXPECT_EQ(std::strlen(cert.sha256Hex), 64u);
    EXPECT_GT(std::strlen(cert.certificadoBase64), 100u);
    EXPECT_EQ(cert.vigente, 1);
    EXPECT_EQ(std::string(cert.validoDesde).back(), 'Z');
}

TEST(CApiErrores, LaFirmaEnDosPasosConXmlInvalidoEsUnDiagnostico) {
    const std::string xml = "<no-es-un-comprobante/>";
    const auto p12 = fixtures::generarP12Prueba("1234");
    Liberar cert;
    ASSERT_EQ(cec_leer_certificado(p12.data(), p12.size(), "1234", &cert.r), CEC_STATUS_OK);

    Liberar prep;
    const std::vector<uint8_t> der(8, 0x30); // no es un X.509
    ASSERT_EQ(cec_preparar_firma(bytes(xml), xml.size(), der.data(), der.size(), &prep.r), CEC_STATUS_OK);
    int32_t ok = 1;
    ASSERT_EQ(cec_result_is_success(prep.r, &ok), CEC_STATUS_OK);
    EXPECT_EQ(ok, 0);
    const uint8_t* si = nullptr;
    size_t len = 0;
    EXPECT_EQ(cec_result_signed_info(prep.r, &si, &len), CEC_STATUS_ERR_OUT_OF_RANGE);

    Liberar comp;
    ASSERT_EQ(cec_completar_firma(bytes(xml), xml.size(), "AAAA", &comp.r), CEC_STATUS_OK);
    ASSERT_EQ(cec_result_is_success(comp.r, &ok), CEC_STATUS_OK);
    EXPECT_EQ(ok, 0);

    const std::string malformado = "<a><b></a>";
    Liberar sign;
    ASSERT_EQ(cec_sign_xml(bytes(malformado), malformado.size(), p12.data(), p12.size(), "1234", &sign.r), CEC_STATUS_OK);
    ASSERT_EQ(cec_result_is_success(sign.r, &ok), CEC_STATUS_OK);
    EXPECT_EQ(ok, 0);
}

// ── Conversión de todos los structs de entrada ─────────────────────────────────────────────────

namespace {

// Nota de crédito con todos los nodos opcionales que el ABI de C permite informar.
struct RequestCompleto {
    cec_ubicacion_c ubicacion{"1", "01", "01", "Carmen", "Avenida 2, calle 5"};
    cec_telefono_c telefono{"506", "22223333"};
    const char* correos[2] = {"facturacion@example.com", "contabilidad@example.com"};
    cec_identificacion_c idReceptor{"02", "3101987654"};
    cec_receptor_c receptor{"CLIENTE EJEMPLO S.A.", &idReceptor, "CLIENTE", &ubicacion, nullptr, &telefono, "pagos@example.com"};
    cec_codigo_comercial_c codigos[2] = {{"01", "SKU-1"}, {"04", "INT-77"}};
    cec_descuento_c descuento{"500", "01", nullptr, nullptr};
    cec_impuesto_c iva{"01", nullptr, "08", nullptr, nullptr, nullptr, nullptr};
    cec_exoneracion_c exoneracion{"01", nullptr, "AL-00012345-99", 1, 2, "03", nullptr, "2026-01-15T00:00:00-06:00", "13"};
    const char* vins[2] = {"1HGBH41JXMN109186", "2HGBH41JXMN109187"};
    cec_linea_c linea{};
    cec_otro_cargo_c otroCargo{"04", nullptr, &idReceptor, "TERCERO EJEMPLO S.A.", "Cargo de terceros", nullptr, "1000"};
    cec_medio_pago_c medio{"01", nullptr, nullptr};
    cec_referencia_c referencia{"01", nullptr, kClave, "2026-09-01T13:48:02-06:00", "02", nullptr, "Ajuste de montos acordado"};
    cec_request_c req{};

    RequestCompleto() {
        linea.numeroLinea = 1;
        linea.codigoCABYS = "8314100000200";
        linea.codigosComerciales = codigos;
        linea.numCodigosComerciales = 2;
        linea.cantidad = "2";
        linea.unidadMedida = "Sp";
        linea.tipoTransaccion = "01";
        linea.detalle = "Desarrollo de software a la medida";
        linea.numerosVINoSerie = vins;
        linea.numNumerosVINoSerie = 2;
        linea.precioUnitario = "50000";
        linea.descuentos = &descuento;
        linea.numDescuentos = 1;
        linea.impuestos = &iva;
        linea.numImpuestos = 1;
        linea.exoneracion = &exoneracion;

        req.tipoDocumento = "03";
        req.clave = "50601102600310112345600100001030000000001112345678";
        req.proveedorSistemas = "3101123456";
        req.codigoActividadEmisor = "6201.0";
        req.codigoActividadReceptor = "4711.0";
        req.numeroConsecutivo = "00100001030000000001";
        req.fechaEmision = "2026-10-01T10:00:00-06:00";
        req.emisor.nombre = "SOFTWARE EJEMPLO S.A.";
        req.emisor.identificacion = {"02", "3101123456"};
        req.emisor.nombreComercial = "SOFTWARE EJEMPLO";
        req.emisor.ubicacion = &ubicacion;
        req.emisor.telefono = &telefono;
        req.emisor.correoElectronico = correos;
        req.emisor.numCorreoElectronico = 2;
        req.receptor = &receptor;
        req.condicionVenta = "02";
        req.plazoCredito = 30;
        req.detalleServicio = &linea;
        req.numDetalleServicio = 1;
        req.otrosCargos = &otroCargo;
        req.numOtrosCargos = 1;
        req.codigoMoneda = "USD";
        req.tipoCambio = "520.25";
        req.mediosPago = &medio;
        req.numMediosPago = 1;
        req.informacionReferencia = &referencia;
        req.numInformacionReferencia = 1;
    }
};

} // namespace

TEST(CApiConversion, TodosLosCamposLleganAlNucleo) {
    RequestCompleto f;
    Liberar r;
    ASSERT_EQ(cec_calcular(&f.req, &r.r), CEC_STATUS_OK);
    const std::string json = datos(r.r);
    for (const char* esperado : {"\"NumeroLinea\":1", "SKU-1", "INT-77", "1HGBH41JXMN109186", "2HGBH41JXMN109187",
                                 "AL-00012345-99", "TERCERO EJEMPLO S.A.", "Cargo de terceros", "520.25"}) {
        EXPECT_NE(json.find(esperado), std::string::npos) << esperado << "\n" << json;
    }
    cec_resumen_totales_c t{};
    ASSERT_EQ(cec_result_totales(r.r, &t), CEC_STATUS_OK);
    EXPECT_EQ(t.totalDescuentos, 50000000LL); // 500.00000
    EXPECT_EQ(t.totalOtrosCargos, 100000000LL); // 1000.00000
    EXPECT_EQ(t.totalVenta, 10000000000LL);    // 2 x 50000
}

TEST(CApiConversion, LasListasVaciasYLosPunterosNulosSonValoresNoInformados) {
    RequestCompleto f;
    f.req.emisor.correoElectronico = nullptr;
    f.req.emisor.numCorreoElectronico = 0;
    f.req.receptor = nullptr;
    f.req.otrosCargos = nullptr;
    f.req.numOtrosCargos = 0;
    f.req.informacionReferencia = nullptr;
    f.req.numInformacionReferencia = 0;
    f.linea.exoneracion = nullptr;
    f.linea.descuentos = nullptr;
    f.linea.numDescuentos = 0;
    Liberar r;
    ASSERT_EQ(cec_calcular(&f.req, &r.r), CEC_STATUS_OK);
    const std::string d = diagnosticos(r.r);
    // Una nota de crédito sin referencias no es válida; el motor lo dice con la ruta del request.
    EXPECT_NE(d.find("RULE_REFERENCIA_REQUIRED @ informacionReferencia"), std::string::npos) << d;
    EXPECT_EQ(d.find("otrosCargos"), std::string::npos) << d;
}

TEST(CApiConversion, ElSurtidoSeConvierteConSusDescuentosEImpuestos) {
    cec_ubicacion_c ubicacion{"1", "01", "01", nullptr, "Avenida 2, calle 5"};
    cec_identificacion_c idReceptor{"02", "3101987654"};
    cec_receptor_c receptor{"CLIENTE EJEMPLO S.A.", &idReceptor, nullptr, nullptr, nullptr, nullptr, "pagos@example.com"};
    const char* correos[1] = {"facturacion@example.com"};
    cec_codigo_comercial_c codigo{"01", "SURT-1"};
    cec_descuento_c descuento{"100", "01", nullptr, nullptr};
    cec_impuesto_c iva{"01", nullptr, "08", nullptr, nullptr, nullptr, nullptr};
    cec_linea_surtido_c partes[2] = {};
    for (auto& p : partes) {
        p.codigoCABYS = "4321100000100";
        p.codigosComerciales = &codigo;
        p.numCodigosComerciales = 1;
        p.cantidad = "1";
        p.unidadMedida = "Unid";
        p.detalle = "Componente del surtido";
        p.precioUnitario = "1000";
        p.descuentos = &descuento;
        p.numDescuentos = 1;
        p.impuestos = &iva;
        p.numImpuestos = 1;
    }
    cec_linea_c linea{};
    linea.numeroLinea = CEC_SIN_VALOR;
    linea.codigoCABYS = "4321100000100";
    linea.cantidad = "1";
    linea.unidadMedida = "Unid";
    linea.detalle = "Surtido de componentes";
    linea.detalleSurtido = partes;
    linea.numDetalleSurtido = 2;
    linea.precioUnitario = "2000";
    linea.impuestos = &iva;
    linea.numImpuestos = 1;
    cec_medio_pago_c medio{"01", nullptr, nullptr};
    cec_request_c req{};
    req.tipoDocumento = "01";
    req.clave = kClave;
    req.proveedorSistemas = "3101123456";
    req.codigoActividadEmisor = "6201.0";
    req.numeroConsecutivo = "00100001010000000001";
    req.fechaEmision = "2026-10-01T10:00:00-06:00";
    req.emisor.nombre = "SOFTWARE EJEMPLO S.A.";
    req.emisor.identificacion = {"02", "3101123456"};
    req.emisor.ubicacion = &ubicacion;
    req.emisor.correoElectronico = correos;
    req.emisor.numCorreoElectronico = 1;
    req.receptor = &receptor;
    req.condicionVenta = "01";
    req.plazoCredito = CEC_SIN_VALOR;
    req.detalleServicio = &linea;
    req.numDetalleServicio = 1;
    req.codigoMoneda = "CRC";
    req.mediosPago = &medio;
    req.numMediosPago = 1;

    Liberar r;
    ASSERT_EQ(cec_calcular(&req, &r.r), CEC_STATUS_OK);
    const std::string json = datos(r.r);
    EXPECT_NE(json.find("Componente del surtido"), std::string::npos) << json;
    EXPECT_NE(json.find("SURT-1"), std::string::npos) << json;
}

TEST(CApiConversion, LosDatosDelImpuestoEspecificoSeConvierten) {
    RequestCompleto f;
    cec_datos_impuesto_especifico_c esp{"1", "10", nullptr, nullptr, nullptr};
    cec_impuesto_c imp{"03", nullptr, nullptr, nullptr, nullptr, &esp, "12.5"};
    f.linea.impuestos = &imp;
    Liberar r;
    ASSERT_EQ(cec_calcular(&f.req, &r.r), CEC_STATUS_OK);
    // No importa el resultado de las reglas: lo que se comprueba es que el struct llega al motor y no revienta.
    EXPECT_FALSE(datos(r.r).empty());
}

// ── División territorial y catálogos ───────────────────────────────────────────────────────────

TEST(CApiDivisionTerritorial, RecorreLaJerarquiaCompleta) {
    ASSERT_EQ(cec_dta_total_provincias(), 7u);
    uint8_t codigo = 0;
    const char* nombre = nullptr;
    uint32_t hijos = 0;
    ASSERT_EQ(cec_dta_provincia_por_indice(0, &codigo, &nombre, &hijos), 1);
    EXPECT_EQ(codigo, 1);
    EXPECT_STREQ(nombre, "San José");
    EXPECT_EQ(hijos, cec_dta_total_cantones(1));
    EXPECT_EQ(cec_dta_provincia_por_indice(7, &codigo, &nombre, &hijos), 0);

    ASSERT_GT(cec_dta_total_cantones(1), 0u);
    ASSERT_EQ(cec_dta_canton_por_indice(1, 0, &codigo, &nombre, &hijos), 1);
    EXPECT_EQ(codigo, 1);
    EXPECT_EQ(hijos, cec_dta_total_distritos(1, 1));
    EXPECT_EQ(cec_dta_canton_por_indice(1, 100000, &codigo, &nombre, &hijos), 0);

    ASSERT_GT(cec_dta_total_distritos(1, 1), 0u);
    ASSERT_EQ(cec_dta_distrito_por_indice(1, 1, 0, &codigo, &nombre, &hijos), 1);
    EXPECT_EQ(codigo, 1);
    EXPECT_EQ(hijos, cec_dta_total_barrios(1, 1, 1));
    EXPECT_EQ(cec_dta_distrito_por_indice(1, 1, 100000, &codigo, &nombre, &hijos), 0);

    ASSERT_GT(cec_dta_total_barrios(1, 1, 1), 0u);
    ASSERT_EQ(cec_dta_barrio_por_indice(1, 1, 1, 0, &codigo, &nombre), 1);
    EXPECT_GT(codigo, 0);
    EXPECT_GT(std::strlen(nombre), 0u);
    EXPECT_EQ(cec_dta_barrio_por_indice(1, 1, 1, 100000, &codigo, &nombre), 0);
    EXPECT_EQ(cec_dta_barrio_por_indice(9, 9, 9, 0, &codigo, &nombre), 0);
}

TEST(CApiDivisionTerritorial, LasSalidasOpcionalesPuedenSerNulas) {
    EXPECT_EQ(cec_dta_provincia_por_indice(0, nullptr, nullptr, nullptr), 1);
    EXPECT_EQ(cec_dta_canton_por_indice(1, 0, nullptr, nullptr, nullptr), 1);
    EXPECT_EQ(cec_dta_distrito_por_indice(1, 1, 0, nullptr, nullptr, nullptr), 1);
    EXPECT_EQ(cec_dta_barrio_por_indice(1, 1, 1, 0, nullptr, nullptr), 1);
}

TEST(CApiDivisionTerritorial, ValidaCodigosYDevuelveNombres) {
    EXPECT_EQ(cec_dta_validar_provincia(1), 1);
    EXPECT_EQ(cec_dta_validar_provincia(0), 0);
    EXPECT_EQ(cec_dta_validar_provincia(8), 0);
    EXPECT_EQ(cec_dta_validar_canton(1, 1), 1);
    EXPECT_EQ(cec_dta_validar_canton(1, 99), 0);
    EXPECT_EQ(cec_dta_validar_distrito(1, 1, 1), 1);
    EXPECT_EQ(cec_dta_validar_distrito(1, 1, 99), 0);
    EXPECT_EQ(cec_dta_validar_ubicacion(1, 1, 1), 1);
    EXPECT_EQ(cec_dta_validar_ubicacion(1, 1, 99), 0);

    uint8_t barrio = 0;
    ASSERT_EQ(cec_dta_barrio_por_indice(1, 1, 1, 0, &barrio, nullptr), 1);
    EXPECT_EQ(cec_dta_validar_barrio(1, 1, 1, barrio), 1);
    EXPECT_EQ(cec_dta_validar_barrio(1, 1, 1, 250), 0);

    EXPECT_STREQ(cec_dta_nombre_provincia(1), "San José");
    EXPECT_GT(std::strlen(cec_dta_nombre_canton(1, 1)), 0u);
    EXPECT_GT(std::strlen(cec_dta_nombre_distrito(1, 1, 1)), 0u);
    EXPECT_GT(std::strlen(cec_dta_nombre_barrio(1, 1, 1, barrio)), 0u);
    EXPECT_STREQ(cec_dta_nombre_provincia(99), "");
    EXPECT_STREQ(cec_dta_nombre_canton(1, 99), "");
    EXPECT_STREQ(cec_dta_nombre_distrito(1, 1, 99), "");
    EXPECT_STREQ(cec_dta_nombre_barrio(1, 1, 1, 250), "");
    EXPECT_EQ(cec_dta_total_cantones(99), 0u);
    EXPECT_EQ(cec_dta_total_distritos(1, 99), 0u);
    EXPECT_EQ(cec_dta_total_barrios(1, 1, 99), 0u);
}

TEST(CApiCatalogos, ConsultaPorNombreEIndice) {
    const uint32_t nombres = cec_catalogo_total_nombres();
    ASSERT_GT(nombres, 0u);
    for (uint32_t i = 0; i < nombres; ++i) {
        const char* nombre = cec_catalogo_nombre_por_indice(i);
        ASSERT_GT(std::strlen(nombre), 0u) << i;
        const uint32_t total = cec_catalogo_total_elementos(nombre);
        EXPECT_GT(total, 0u) << nombre;
        const char* codigo = nullptr;
        const char* descripcion = nullptr;
        EXPECT_EQ(cec_catalogo_elemento_por_indice(nombre, 0, &codigo, &descripcion), 1) << nombre;
        EXPECT_EQ(cec_catalogo_elemento_por_indice(nombre, total, &codigo, &descripcion), 0) << nombre;
    }
    EXPECT_EQ(cec_catalogo_total_elementos("no_existe"), 0u);
    const char* codigo = nullptr;
    const char* descripcion = nullptr;
    EXPECT_EQ(cec_catalogo_elemento_por_indice("no_existe", 0, &codigo, &descripcion), 0);
    EXPECT_EQ(cec_catalogo_total_elementos(nullptr), 0u);
    EXPECT_STREQ(cec_catalogo_nombre_por_indice(nombres), "");
    EXPECT_EQ(cec_catalogo_elemento_por_indice(nullptr, 0, &codigo, &descripcion), 0);
}

TEST(CApiCatalogos, MonedasUnidadesYFormasFarmaceuticas) {
    ASSERT_EQ(cec_catalogo_total_monedas(), 168u);
    ASSERT_EQ(cec_catalogo_total_unidades_medida(), 101u);
    ASSERT_EQ(cec_catalogo_total_formas_farmaceuticas(), 229u);
    const char* codigo = nullptr;
    const char* simbolo = nullptr;
    const char* descripcion = nullptr;
    EXPECT_EQ(cec_catalogo_moneda_por_indice(0, &codigo, &simbolo, &descripcion), 1);
    EXPECT_EQ(cec_catalogo_unidad_medida_por_indice(0, &codigo, &simbolo, &descripcion), 1);
    EXPECT_EQ(cec_catalogo_forma_farmaceutica_por_indice(0, &codigo, &descripcion), 1);
    EXPECT_EQ(cec_catalogo_moneda_por_indice(0, nullptr, nullptr, nullptr), 1);
    EXPECT_EQ(cec_catalogo_unidad_medida_por_indice(0, nullptr, nullptr, nullptr), 1);
    EXPECT_EQ(cec_catalogo_forma_farmaceutica_por_indice(0, nullptr, nullptr), 1);
    EXPECT_EQ(cec_catalogo_moneda_por_indice(168, &codigo, &simbolo, &descripcion), 0);
    EXPECT_EQ(cec_catalogo_unidad_medida_por_indice(101, &codigo, &simbolo, &descripcion), 0);
    EXPECT_EQ(cec_catalogo_forma_farmaceutica_por_indice(229, &codigo, &descripcion), 0);
}
