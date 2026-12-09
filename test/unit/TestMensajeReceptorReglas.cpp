#include <functional>
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "cec/mensaje/MensajeReceptor.h"

/*
 * Mensaje Receptor v4.4: una prueba por regla (RULE_MR_*) y por diagnóstico de la lectura del comprobante recibido
 * (MR_*). Cada caso parte de una aceptación válida y cambia un solo dato.
 */

namespace {

using cec::mensaje::MensajeReceptorRequest;
using cec::domain::DiagnosticSeverity;

const char* kClave = "50601102600310112345600100001010000000001112345678";

MensajeReceptorRequest aceptacion() {
    MensajeReceptorRequest r;
    r.clave = kClave;
    r.numeroCedulaEmisor = "3101123456";
    r.fechaEmisionDoc = "2026-10-05T09:00:00-06:00";
    r.mensaje = "1";
    r.montoTotalImpuesto = "13000";
    r.codigoActividad = "471100";
    r.condicionImpuesto = "01";
    r.montoTotalImpuestoAcreditar = "13000";
    r.totalFactura = "113000";
    r.numeroCedulaReceptor = "3101987654";
    r.numeroConsecutivoReceptor = "00100001050000000001";
    r.fechaEmisionComprobante = "2026-10-01T10:00:00-06:00";
    return r;
}

struct CasoMr {
    std::string nombre;
    std::function<void(MensajeReceptorRequest&)> muta;
    std::string codigo;
    std::string ruta;
};

const cec::domain::Diagnostic* buscar(const cec::domain::DiagnosticList& d, const std::string& codigo) {
    for (const auto& x : d.items()) if (x.code == codigo) return &x;
    return nullptr;
}

class ReglasMrTabla : public ::testing::TestWithParam<CasoMr> {};

TEST_P(ReglasMrTabla, ProduceElDiagnosticoEsperado) {
    const auto& c = GetParam();
    auto r = aceptacion();
    c.muta(r);
    const auto d = cec::mensaje::validar(r);
    const auto* x = buscar(d, c.codigo);
    ASSERT_NE(x, nullptr) << "Se esperaba " << c.codigo;
    if (!c.ruta.empty()) EXPECT_EQ(x->path, c.ruta);
    EXPECT_EQ(x->severity, DiagnosticSeverity::Error);
    EXPECT_FALSE(x->message.empty());
    EXPECT_FALSE(cec::mensaje::procesar(r).isSuccess); // un error de reglas no genera el mensaje
}

std::vector<CasoMr> casos() {
    return {
        {"clave de 49 dígitos", [](auto& r) { r.clave.pop_back(); }, "RULE_MR_CLAVE", "clave"},
        {"clave con una letra", [](auto& r) { r.clave[5] = 'X'; }, "RULE_MR_CLAVE", "clave"},
        {"clave de un tiquete", [](auto& r) { r.clave.replace(29, 2, "04"); }, "RULE_MR_TIPO_NO_CONFIRMABLE", "clave"},
        {"clave de una factura de compra", [](auto& r) { r.clave.replace(29, 2, "08"); }, "RULE_MR_TIPO_NO_CONFIRMABLE", "clave"},
        {"fecha del mensaje inválida", [](auto& r) { r.fechaEmisionDoc = "ayer"; }, "RULE_MR_FECHA", "fechaEmisionDoc"},
        {"fecha del mensaje sin zona horaria", [](auto& r) { r.fechaEmisionDoc = "2026-10-05T09:00:00"; }, "RULE_MR_FECHA"},
        {"fecha del mensaje anterior a la del comprobante", [](auto& r) { r.fechaEmisionDoc = "2026-09-30T09:00:00-06:00"; }, "RULE_MR_FECHA_ANTERIOR", "fechaEmisionDoc"},
        {"mensaje 4", [](auto& r) { r.mensaje = "4"; }, "RULE_MR_MENSAJE", "mensaje"},
        {"mensaje vacío", [](auto& r) { r.mensaje.clear(); }, "RULE_MR_MENSAJE"},
        {"consecutivo de 19 dígitos", [](auto& r) { r.numeroConsecutivoReceptor.pop_back(); }, "RULE_MR_CONSECUTIVO", "numeroConsecutivoReceptor"},
        {"consecutivo con letras", [](auto& r) { r.numeroConsecutivoReceptor[3] = 'A'; }, "RULE_MR_CONSECUTIVO"},
        {"actividad de 7 caracteres", [](auto& r) { r.codigoActividad = "4711001"; }, "RULE_MR_ACTIVIDAD", "codigoActividad"},
        {"total de la factura ausente", [](auto& r) { r.totalFactura.clear(); }, "RULE_MR_TOTAL_REQUERIDO", "totalFactura"},
        {"total con coma decimal", [](auto& r) { r.totalFactura = "113000,50"; }, "RULE_MR_MONTO_INVALIDO", "totalFactura"},
        {"total con 14 enteros", [](auto& r) { r.totalFactura = "11300000000000"; }, "RULE_MR_MONTO_INVALIDO"},
        {"total con 6 decimales", [](auto& r) { r.totalFactura = "113000.123456"; }, "RULE_MR_MONTO_INVALIDO"},
        {"impuesto mayor que el total", [](auto& r) { r.montoTotalImpuesto = "200000"; r.montoTotalImpuestoAcreditar = "200000"; }, "RULE_MR_IMPUESTO_MAYOR_TOTAL", "montoTotalImpuesto"},
        {"condición del impuesto 06", [](auto& r) { r.condicionImpuesto = "06"; }, "RULE_MR_CONDICION_INVALIDA", "condicionImpuesto"},
        {"condición del impuesto de un dígito", [](auto& r) { r.condicionImpuesto = "1"; }, "RULE_MR_CONDICION_INVALIDA"},
        {"condición del impuesto 00", [](auto& r) { r.condicionImpuesto = "00"; }, "RULE_MR_CONDICION_INVALIDA"},
        {"condición en una factura sin impuesto", [](auto& r) { r.montoTotalImpuesto = "0"; r.montoTotalImpuestoAcreditar.clear(); }, "RULE_MR_CONDICION_SIN_IMPUESTO", "condicionImpuesto"},
        {"monto a acreditar en una factura sin impuesto", [](auto& r) { r.montoTotalImpuesto.clear(); r.condicionImpuesto.clear(); }, "RULE_MR_CONDICION_SIN_IMPUESTO", "montoTotalImpuestoAcreditar"},
        {"crédito total sin monto a acreditar", [](auto& r) { r.montoTotalImpuestoAcreditar.clear(); }, "RULE_MR_ACREDITAR_REQUERIDO", "montoTotalImpuestoAcreditar"},
        {"crédito parcial sin monto a acreditar", [](auto& r) { r.condicionImpuesto = "02"; r.montoTotalImpuestoAcreditar.clear(); r.montoTotalDeGastoAplicable = "13000"; }, "RULE_MR_ACREDITAR_REQUERIDO"},
        {"proporcionalidad que no cuadra", [](auto& r) { r.condicionImpuesto = "05"; r.montoTotalImpuestoAcreditar = "5000"; r.montoTotalDeGastoAplicable = "5000"; }, "RULE_MR_MONTOS_IMPUESTO", "montoTotalDeGastoAplicable"},
        {"bienes de capital con crédito distinto del impuesto", [](auto& r) { r.condicionImpuesto = "03"; r.montoTotalImpuestoAcreditar = "100"; }, "RULE_MR_ACREDITAR_TOTAL"},
        {"gasto con crédito total", [](auto& r) { r.montoTotalDeGastoAplicable = "1"; }, "RULE_MR_GASTO_NO_APLICA", "montoTotalDeGastoAplicable"},
        {"gasto corriente sin gasto", [](auto& r) { r.condicionImpuesto = "04"; r.montoTotalImpuestoAcreditar.clear(); }, "RULE_MR_GASTO_REQUERIDO", "montoTotalDeGastoAplicable"},
        {"gasto corriente con otro monto", [](auto& r) { r.condicionImpuesto = "04"; r.montoTotalImpuestoAcreditar.clear(); r.montoTotalDeGastoAplicable = "12000"; }, "RULE_MR_GASTO_TOTAL", "montoTotalDeGastoAplicable"},
        {"actividad ausente con impuesto", [](auto& r) { r.codigoActividad.clear(); }, "RULE_MR_ACTIVIDAD_REQUERIDA", "codigoActividad"},
        {"rechazo con montos a acreditar", [](auto& r) { r.mensaje = "3"; r.numeroConsecutivoReceptor = "00100001070000000001"; }, "RULE_MR_RECHAZO_SIN_CONDICION"},
    };
}

INSTANTIATE_TEST_SUITE_P(Tabla, ReglasMrTabla, ::testing::ValuesIn(casos()),
    [](const ::testing::TestParamInfo<CasoMr>& info) {
        std::string n = "C" + std::to_string(info.index) + "_";
        for (unsigned char c : info.param.nombre) n += std::isalnum(c) ? static_cast<char>(c) : '_';
        return n.substr(0, 60);
    });

} // namespace

// ── Lo que sí es válido ──────────────────────────────────────────────────────────────────────────

TEST(ReglasMrValidas, UnaAceptacionCompletaNoTieneDiagnosticos) {
    const auto d = cec::mensaje::validar(aceptacion());
    EXPECT_TRUE(d.empty());
}

TEST(ReglasMrValidas, LasCincoCondicionesDelImpuestoConSusMontos) {
    struct Caso { const char* ci; const char* acreditar; const char* gasto; };
    for (const Caso c : {Caso{"01", "13000", ""}, Caso{"02", "6500", "6500"}, Caso{"03", "13000", ""},
                         Caso{"04", "", "13000"}, Caso{"05", "1000", "12000"}}) {
        auto r = aceptacion();
        r.condicionImpuesto = c.ci;
        r.montoTotalImpuestoAcreditar = c.acreditar;
        r.montoTotalDeGastoAplicable = c.gasto;
        EXPECT_FALSE(cec::mensaje::validar(r).hasErrors()) << "condición " << c.ci;
    }
}

TEST(ReglasMrValidas, UnaFacturaSinImpuestoSeAceptaSinCondicion) {
    auto r = aceptacion();
    r.montoTotalImpuesto = "0";
    r.condicionImpuesto.clear();
    r.montoTotalImpuestoAcreditar.clear();
    r.codigoActividad.clear();
    EXPECT_FALSE(cec::mensaje::validar(r).hasErrors());
    r.montoTotalImpuesto.clear();
    EXPECT_FALSE(cec::mensaje::validar(r).hasErrors());
}

TEST(ReglasMrValidas, LaAceptacionParcialConDetalleEsValida) {
    auto r = aceptacion();
    r.mensaje = "2";
    r.numeroConsecutivoReceptor = "00100001060000000001";
    r.detalleMensaje = "Se acepta solo lo entregado";
    r.condicionImpuesto = "02";
    r.montoTotalImpuestoAcreditar = "6500";
    r.montoTotalDeGastoAplicable = "6500";
    EXPECT_FALSE(cec::mensaje::validar(r).hasErrors());
    EXPECT_TRUE(cec::mensaje::procesar(r).isSuccess);
}

TEST(ReglasMrValidas, ElMensajeSinFechaDelComprobanteNoTienePlazo) {
    auto r = aceptacion();
    r.fechaEmisionComprobante.clear();
    const auto res = cec::mensaje::procesar(r);
    EXPECT_TRUE(res.isSuccess);
    EXPECT_TRUE(res.plazoConfirmacion.empty());
    EXPECT_EQ(buscar(res.diagnostics, "RULE_MR_FUERA_DE_PLAZO"), nullptr);
}

TEST(ReglasMrValidas, LaFechaDelMensajeIgualALaDelComprobanteEsValida) {
    auto r = aceptacion();
    r.fechaEmisionDoc = r.fechaEmisionComprobante;
    EXPECT_EQ(buscar(cec::mensaje::validar(r), "RULE_MR_FECHA_ANTERIOR"), nullptr);
}

TEST(ReglasMrValidas, PlazoDelArticulo10EnLosBordesDeMes) {
    // El plazo cuenta 8 días hábiles desde el primer día del mes siguiente.
    const struct { const char* fecha; const char* plazo; } casos[] = {
        {"2026-01-31T10:00:00-06:00", "2026-02-11"},   // febrero 2026: lunes 2 → martes 11
        {"2026-02-28T23:59:59-06:00", "2026-03-11"},
        {"2026-12-31T10:00:00-06:00", "2027-01-12"},   // cambio de año
        {"2028-02-29T10:00:00-06:00", "2028-03-10"},   // año bisiesto
        {"2026-05-15T10:00:00-06:00", "2026-06-10"},
    };
    for (const auto& c : casos) {
        const auto p = cec::mensaje::plazoConfirmacion(c.fecha);
        ASSERT_TRUE(p.has_value()) << c.fecha;
        EXPECT_EQ(cec::mensaje::detalle::iso(*p), c.plazo) << c.fecha;
    }
    EXPECT_FALSE(cec::mensaje::plazoConfirmacion("").has_value());
    EXPECT_FALSE(cec::mensaje::plazoConfirmacion("2026-13-01T00:00:00Z").has_value());
}

// ── Lectura del comprobante recibido ─────────────────────────────────────────────────────────────

namespace {

std::string factura(const std::string& clave = kClave, const std::string& receptor = "<Receptor><Nombre>CLIENTE EJEMPLO</Nombre><Identificacion><Tipo>02</Tipo><Numero>3101987654</Numero></Identificacion></Receptor>",
                    const std::string& total = "<TotalComprobante>113000.00000</TotalComprobante>", const std::string& version = "v4.4",
                    const std::string& raiz = "FacturaElectronica", const std::string& firma = "<ds:Signature xmlns:ds=\"http://www.w3.org/2000/09/xmldsig#\"/>") {
    return "<?xml version=\"1.0\" encoding=\"utf-8\"?><" + raiz + " xmlns=\"https://cdn.comprobanteselectronicos.go.cr/xml-schemas/" + version + "/facturaElectronica\">"
           "<Clave>" + clave + "</Clave><NumeroConsecutivo>00100001010000000001</NumeroConsecutivo><FechaEmision>2026-10-01T10:00:00-06:00</FechaEmision>"
           "<Emisor><Nombre>SOFTWARE EJEMPLO</Nombre><Identificacion><Tipo>02</Tipo><Numero>3101123456</Numero></Identificacion></Emisor>" + receptor +
           "<ResumenFactura><CodigoTipoMoneda><CodigoMoneda>CRC</CodigoMoneda><TipoCambio>1</TipoCambio></CodigoTipoMoneda><TotalImpuesto>13000.00000</TotalImpuesto>" + total + "</ResumenFactura>" +
           firma + "</" + raiz + ">";
}

} // namespace

TEST(LecturaComprobanteRecibido, UnaFacturaCompletaNoTieneDiagnosticos) {
    const auto [c, d] = cec::mensaje::leerComprobante(factura());
    EXPECT_TRUE(d.empty());
    EXPECT_EQ(c.version, "4.4");
}

TEST(LecturaComprobanteRecibido, ClaveQueNoTiene50Digitos) {
    const auto [c, d] = cec::mensaje::leerComprobante(factura("1234"));
    const auto* x = buscar(d, "MR_CLAVE_INVALIDA");
    ASSERT_NE(x, nullptr);
    EXPECT_EQ(x->path, "clave");
    EXPECT_NE(buscar(cec::mensaje::leerComprobante(factura(std::string(50, 'A'))).second, "MR_CLAVE_INVALIDA"), nullptr);
}

TEST(LecturaComprobanteRecibido, ComprobanteSinReceptor) {
    const auto [c, d] = cec::mensaje::leerComprobante(factura(kClave, ""));
    const auto* x = buscar(d, "MR_SIN_RECEPTOR");
    ASSERT_NE(x, nullptr);
    EXPECT_EQ(x->path, "receptor");
}

TEST(LecturaComprobanteRecibido, ComprobanteSinTotal) {
    const auto [c, d] = cec::mensaje::leerComprobante(factura(kClave, "<Receptor><Nombre>X</Nombre><Identificacion><Tipo>02</Tipo><Numero>3101987654</Numero></Identificacion></Receptor>", ""));
    EXPECT_NE(buscar(d, "MR_SIN_TOTAL"), nullptr);
}

TEST(LecturaComprobanteRecibido, ComprobanteSinFirma) {
    const auto [c, d] = cec::mensaje::leerComprobante(factura(kClave, "<Receptor><Nombre>X</Nombre><Identificacion><Tipo>02</Tipo><Numero>3101987654</Numero></Identificacion></Receptor>",
                                                               "<TotalComprobante>1</TotalComprobante>", "v4.4", "FacturaElectronica", ""));
    EXPECT_NE(buscar(d, "MR_SIN_FIRMA"), nullptr);
    EXPECT_FALSE(c.firmado);
}

TEST(LecturaComprobanteRecibido, UnaVersionAnteriorEsAdvertencia) {
    const auto [c, d] = cec::mensaje::leerComprobante(factura(kClave, "<Receptor><Nombre>X</Nombre><Identificacion><Tipo>02</Tipo><Numero>3101987654</Numero></Identificacion></Receptor>",
                                                               "<TotalComprobante>1</TotalComprobante>", "v4.3"));
    const auto* x = buscar(d, "MR_VERSION");
    ASSERT_NE(x, nullptr);
    EXPECT_EQ(x->severity, DiagnosticSeverity::Warning);
    EXPECT_EQ(c.version, "4.3");
    EXPECT_FALSE(d.hasErrors());
}

TEST(LecturaComprobanteRecibido, SoloSeConfirmanFacturasYNotas) {
    for (const std::string raiz : {"TiqueteElectronico", "FacturaElectronicaCompra", "FacturaElectronicaExportacion", "ReciboElectronicoPago"}) {
        const auto [c, d] = cec::mensaje::leerComprobante(factura(kClave, "<Receptor><Nombre>X</Nombre><Identificacion><Tipo>02</Tipo><Numero>3101987654</Numero></Identificacion></Receptor>",
                                                                   "<TotalComprobante>1</TotalComprobante>", "v4.4", raiz));
        EXPECT_NE(buscar(d, "MR_TIPO_NO_CONFIRMABLE"), nullptr) << raiz;
    }
    for (const std::string raiz : {"FacturaElectronica", "NotaDebitoElectronica", "NotaCreditoElectronica"}) {
        const auto [c, d] = cec::mensaje::leerComprobante(factura(kClave, "<Receptor><Nombre>X</Nombre><Identificacion><Tipo>02</Tipo><Numero>3101987654</Numero></Identificacion></Receptor>",
                                                                   "<TotalComprobante>1</TotalComprobante>", "v4.4", raiz));
        EXPECT_EQ(buscar(d, "MR_TIPO_NO_CONFIRMABLE"), nullptr) << raiz;
    }
}

TEST(LecturaComprobanteRecibido, ElPrefijoDeNamespaceNoImporta) {
    // Un proveedor puede escribir el XML con prefijo (fe:Clave) en lugar de namespace por omisión.
    const std::string xml =
        "<fe:FacturaElectronica xmlns:fe=\"https://cdn.comprobanteselectronicos.go.cr/xml-schemas/v4.4/facturaElectronica\" xmlns:ds=\"http://www.w3.org/2000/09/xmldsig#\">"
        "<fe:Clave>" + std::string(kClave) + "</fe:Clave><fe:NumeroConsecutivo>00100001010000000001</fe:NumeroConsecutivo>"
        "<fe:FechaEmision>2026-10-01T10:00:00-06:00</fe:FechaEmision>"
        "<fe:Emisor><fe:Nombre>SOFTWARE EJEMPLO</fe:Nombre><fe:Identificacion><fe:Tipo>02</fe:Tipo><fe:Numero>3101123456</fe:Numero></fe:Identificacion></fe:Emisor>"
        "<fe:Receptor><fe:Nombre>CLIENTE EJEMPLO</fe:Nombre><fe:Identificacion><fe:Tipo>02</fe:Tipo><fe:Numero>3101987654</fe:Numero></fe:Identificacion></fe:Receptor>"
        "<fe:ResumenFactura><fe:TotalImpuesto>13000.00000</fe:TotalImpuesto><fe:TotalComprobante>113000.00000</fe:TotalComprobante></fe:ResumenFactura>"
        "<ds:Signature/></fe:FacturaElectronica>";
    const auto [c, d] = cec::mensaje::leerComprobante(xml);
    EXPECT_EQ(c.nombreDocumento, "FacturaElectronica");
    EXPECT_EQ(c.tipoDocumento, "01");
    EXPECT_EQ(c.clave, kClave);
    EXPECT_EQ(c.emisorNumeroIdentificacion, "3101123456");
    EXPECT_EQ(c.receptorNumeroIdentificacion, "3101987654");
    EXPECT_EQ(c.totalComprobante, "113000.00000");
    EXPECT_TRUE(c.firmado);
    EXPECT_EQ(c.plazoConfirmacion, "2026-11-11");
    EXPECT_EQ(buscar(d, "MR_CLAVE_INVALIDA"), nullptr);
}

TEST(LecturaComprobanteRecibido, LosEspaciosAlrededorDeLosValoresSeIgnoran) {
    std::string xml = factura();
    const std::string a = "<Clave>";
    xml.insert(xml.find(a) + a.size(), "\n   ");
    xml.insert(xml.find("</Clave>"), "  \n");
    const auto [c, d] = cec::mensaje::leerComprobante(xml);
    EXPECT_EQ(c.clave, kClave);
    EXPECT_EQ(buscar(d, "MR_CLAVE_INVALIDA"), nullptr);
}

TEST(LecturaComprobanteRecibido, ElXmlMalFormadoNoSePuedeLeer) {
    for (const char* xml : {"", "texto", "<a>", "<a></b>", "<?xml version=\"1.0\"?>"}) {
        const auto [c, d] = cec::mensaje::leerComprobante(xml);
        EXPECT_NE(buscar(d, "MR_XML_INVALIDO"), nullptr) << xml;
    }
}
