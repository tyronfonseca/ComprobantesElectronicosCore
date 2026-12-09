#include "../support/TablaReglas.h"

/*
 * Información de referencia (Notas 9 y 10 del Anexo 1) y los límites del cálculo. Cada caso cambia un solo dato de
 * un comprobante válido (ver support/TablaReglas.h).
 */

using namespace cec::parsing;
using fixtures::CasoRegla;

namespace {

const char* kClaveReferenciada = "50601092615580000000100100001010000000030137313731";

InformacionReferenciaInput referencia(const std::string& tipo = "01", const std::string& numero = kClaveReferenciada,
                                      const std::string& codigo = "02") {
    return InformacionReferenciaInput{tipo, "", numero, "2026-09-01T13:48:02-06:00", codigo, "", "Ajuste de montos acordado"};
}

InformacionReferenciaInput& R(ComprobanteRequestDTO& r, size_t i = 0) { return r.informacionReferencia.at(i); }

std::vector<CasoRegla> casosReferencias() {
    return {
        // Presencia
        {"NC sin referencias", "nc", [](auto& r) { r.informacionReferencia.clear(); }, "RULE_REFERENCIA_REQUIRED", "informacionReferencia"},
        {"ND sin referencias", "nd", [](auto& r) { r.informacionReferencia.clear(); }, "RULE_REFERENCIA_REQUIRED"},
        {"FEC sin referencias", "fec", [](auto& r) { r.informacionReferencia.clear(); }, "RULE_FEC_REFERENCIA_REQUIRED"},
        {"REP sin referencias", "rep", [](auto& r) { r.informacionReferencia.clear(); }, "RULE_REP_REFERENCIA_REQUIRED"},
        {"once referencias", "nc", [](auto& r) { r.informacionReferencia.assign(11, referencia()); }, "RULE_REFERENCIA_MAX_EXCEEDED"},
        {"FE con exoneración 11 sin referencia", "fe_completa", [](auto& r) { r.detalleServicio[0].exoneracion->tipoDocumentoEX1 = "11"; }, "RULE_FE_EXONERACION_11_REFERENCIA_REQUIRED"},
        {"FEC con emisor extranjero sin la referencia 16", "fec", [](auto& r) { r.emisor.identificacion = {"05", "US123456"}; r.emisor.ubicacion.reset(); r.emisor.otrasSenasExtranjero = "100 Main Street, Springfield"; }, "RULE_FEC_EXTRANJERO_REF_16_REQUIRED"},
        {"FE con receptor extranjero sin referencia", "fe_servicios", [](auto& r) {
            r.condicionVenta = "12";
            r.receptor->identificacion = {"05", "US998877665"};
            r.receptor->ubicacion.reset();
            r.receptor->otrasSenasExtranjero = "100 Tech Blvd, Silicon Valley";
        }, "RULE_FE_RECEPTOR_EXTRANJERO_REFERENCIA_REQUIRED"},

        // Tipo de documento
        {"tipo de documento fuera de la nota 10", "nc", [](auto& r) { R(r).tipoDocIR = "55"; }, "RULE_REF_TIPO_DOC_INVALID", "informacionReferencia[0].tipoDocIR"},
        {"tipo de documento 02 en un REP", "rep", [](auto& r) { R(r).tipoDocIR = "02"; }, "RULE_REP_REF_TIPO_INVALID", "informacionReferencia[0].tipoDocIR"},
        {"tipo 99 sin descripción", "nc", [](auto& r) { R(r).tipoDocIR = "99"; }, "RULE_REF_TIPO_DOC_OTRO_LENGTH", "informacionReferencia[0].tipoDocRefOTRO"},
        {"tipo 99 con descripción de 4 caracteres", "nc", [](auto& r) { R(r).tipoDocIR = "99"; R(r).tipoDocRefOTRO = "abcd"; }, "RULE_REF_TIPO_DOC_OTRO_LENGTH"},
        {"tipo 16 fuera de la FEC", "nc", [](auto& r) { R(r).tipoDocIR = "16"; }, "RULE_REF_TIPO_16_SOLO_FEC"},
        {"tipo 09 fuera de notas", "fe_servicios", [](auto& r) { r.informacionReferencia = {referencia("09")}; }, "RULE_REF_TIPO_09_SOLO_NOTAS"},
        {"tipo 19 fuera del XSD es advertencia", "nc", [](auto& r) { R(r).tipoDocIR = "19"; }, "RULE_REF_TIPO_DOC_FUERA_DEL_XSD", "informacionReferencia[0].tipoDocIR", true},

        // Código de referencia
        {"código de referencia fuera de la nota 9", "nc", [](auto& r) { R(r).codigo = "55"; }, "RULE_REF_CODIGO_INVALID", "informacionReferencia[0].codigo"},
        {"código de referencia vacío", "nc", [](auto& r) { R(r).codigo.clear(); }, "RULE_REF_CODIGO_INVALID"},
        {"código 99 sin descripción", "nc", [](auto& r) { R(r).codigo = "99"; }, "RULE_REF_CODIGO_OTRO_LENGTH", "informacionReferencia[0].codigoReferenciaOTRO"},
        {"código 12 en una ND", "nd", [](auto& r) { R(r).codigo = "12"; }, "RULE_REF_CODIGO_12_ONLY_NC"},
        {"código 17 fuera del REP", "nc", [](auto& r) { R(r).codigo = "17"; }, "RULE_REF_CODIGO_17_ONLY_REP"},
        {"código 14 fuera del XSD es advertencia", "nc", [](auto& r) { R(r).codigo = "14"; }, "RULE_REF_CODIGO_FUERA_DEL_XSD", "informacionReferencia[0].codigo", true},

        // Número, fecha y razón
        {"número de referencia vacío", "nc", [](auto& r) { R(r).numero.clear(); }, "RULE_REF_NUMERO_LENGTH", "informacionReferencia[0].numero"},
        {"número de referencia de 51 caracteres", "fec", [](auto& r) { R(r).numero = std::string(51, '1'); }, "RULE_REF_NUMERO_LENGTH"},
        {"número que debía ser una clave", "nc", [](auto& r) { R(r).numero = "ABC-123"; }, "RULE_REF_NUMERO_CLAVE_INVALIDA"},
        {"clave de referencia con 49 dígitos", "nc", [](auto& r) { R(r).numero.pop_back(); }, "RULE_REF_NUMERO_CLAVE_INVALIDA"},
        {"fecha de referencia vacía", "nc", [](auto& r) { R(r).fechaEmisionIR = ""; }, "RULE_REF_FECHA_EMPTY", "informacionReferencia[0].fechaEmisionIR"},
        {"fecha de referencia con formato inválido", "nc", [](auto& r) { R(r).fechaEmisionIR = "01/09/2026"; }, "RULE_REF_FECHA_FORMAT"},
        {"fecha de referencia de hace más de 10 años", "nc", [](auto& r) { R(r).fechaEmisionIR = "2016-09-30T10:00:00-06:00"; }, "RULE_REF_FECHA_ANTIGUEDAD"},
        {"razón de 2 caracteres", "nc", [](auto& r) { R(r).razon = "ab"; }, "RULE_REF_RAZON_LENGTH", "informacionReferencia[0].razon"},
        {"razón de 181 caracteres", "nc", [](auto& r) { R(r).razon = std::string(181, 'a'); }, "RULE_REF_RAZON_LENGTH"},
    };
}

CEC_TABLA_REGLAS(ReglasReferenciasTabla, casosReferencias);

} // namespace

TEST(ReglasReferenciasValidas, LaFacturacionDeMesVencidoNoExigeNumeroCodigoNiRazon) {
    // Con TipoDocIR 13 (Facturación mes vencido) Numero, Codigo y Razon son opcionales.
    auto req = fixtures::request("fe_servicios");
    InformacionReferenciaInput ref;
    ref.tipoDocIR = "13";
    ref.fechaEmisionIR = "2026-08-31T00:00:00-06:00";
    req.informacionReferencia = {ref};
    const auto res = fixtures::procesar(req);
    for (const char* codigo : {"RULE_REF_NUMERO_LENGTH", "RULE_REF_CODIGO_INVALID", "RULE_REF_RAZON_LENGTH"}) {
        EXPECT_FALSE(fixtures::tiene(res, codigo)) << codigo << "\n" << fixtures::diagnosticos(res);
    }
}

TEST(ReglasReferenciasValidas, LaFechaDeReferenciaAExactamenteDiezAnosEsValida) {
    auto req = fixtures::request("nc"); // fechaEmision 2026-10-01
    req.informacionReferencia[0].fechaEmisionIR = "2016-10-01T00:00:00-06:00";
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_REF_FECHA_ANTIGUEDAD"));
    req.informacionReferencia[0].fechaEmisionIR = "2016-09-30T23:59:59-06:00";
    EXPECT_TRUE(fixtures::tiene(fixtures::procesar(req), "RULE_REF_FECHA_ANTIGUEDAD"));
}

TEST(ReglasReferenciasValidas, ElReciboDePagoSoloAceptaLosTiposDelAnexo) {
    auto req = fixtures::request("rep");
    for (const char* tipo : {"01", "04", "07", "08", "10", "20"}) {
        req.informacionReferencia[0].tipoDocIR = tipo;
        EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_REP_REF_TIPO_INVALID")) << tipo;
    }
    for (const char* tipo : {"02", "03", "05", "06", "09", "13", "16", "99"}) {
        req.informacionReferencia[0].tipoDocIR = tipo;
        EXPECT_TRUE(fixtures::tiene(fixtures::procesar(req), "RULE_REP_REF_TIPO_INVALID")) << tipo;
    }
}

// ── Límites del cálculo: el desbordamiento es un diagnóstico, no una excepción ───────────────────

TEST(CalculoLimites, UnaLineaQueDesbordaEsUnDiagnostico) {
    auto req = fixtures::request("fe_servicios");
    req.detalleServicio[0].cantidad = "9999999999999";
    req.detalleServicio[0].precioUnitario = "9999999999999";
    cec::service::ComprobanteResult res;
    ASSERT_NO_THROW(res = fixtures::procesar(req));
    EXPECT_FALSE(res.isSuccess);
    EXPECT_TRUE(fixtures::tiene(res, "CALC_OVERFLOW_LINEA")) << fixtures::diagnosticos(res);
    EXPECT_TRUE(res.xml.empty());
}

TEST(CalculoLimites, LosOtrosCargosQueDesbordanSonUnDiagnostico) {
    auto req = fixtures::request("fe_servicios");
    OtrosCargosInput c;
    c.tipoDocumentoOC = "01";
    c.detalle = "Contribución";
    c.montoCargo = "60000000000000"; // 6 x 10^13; dos de ellos superan el máximo de 9,2 x 10^13
    req.otrosCargos = {c, c};
    cec::service::ComprobanteResult res;
    ASSERT_NO_THROW(res = fixtures::procesar(req));
    EXPECT_FALSE(res.isSuccess);
    EXPECT_TRUE(fixtures::tiene(res, "CALC_OVERFLOW_OTROS_CARGOS")) << fixtures::diagnosticos(res);
}

TEST(CalculoLimites, ElMontoMaximoRepresentableSeAcepta) {
    auto req = fixtures::request("fe_servicios");
    req.detalleServicio[0].cantidad = "1";
    req.detalleServicio[0].precioUnitario = "9000000000000"; // 9 billones: cabe, con su IVA del 13 %
    req.detalleServicio[0].descuentos.clear();
    req.detalleServicio[0].exoneracion.reset();
    const auto res = fixtures::procesar(req);
    EXPECT_TRUE(res.isSuccess) << fixtures::diagnosticos(res);
}
