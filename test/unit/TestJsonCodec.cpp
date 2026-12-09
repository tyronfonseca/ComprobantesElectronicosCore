#include <gtest/gtest.h>
#include <json.hpp>
#include "../support/Fixtures.h"

using cec::codec::JsonCodec;

/*
 * Lector del request JSON: tipos, conversión de códigos y errores con ruta.
 */

namespace {

std::string mensajeDeError(std::string_view json) {
    try {
        JsonCodec::decodeRequest(json);
    } catch (const std::invalid_argument& e) {
        return e.what();
    }
    return "";
}

} // namespace

TEST(LectorJson, LeeTodosLosCamposDelRequest) {
    const auto req = fixtures::request("fe_completa");
    EXPECT_EQ(req.tipoDocumento, "01");
    EXPECT_EQ(req.emisor.identificacion.tipo, "03");
    ASSERT_EQ(req.detalleServicio.size(), 3u);
    EXPECT_EQ(req.detalleServicio[0].descuentos[0].codigoDescuentoOTRO, "Promocion especial");
    EXPECT_EQ(req.detalleServicio[0].exoneracion->tarifaExonerada, "13");
    EXPECT_EQ(req.detalleServicio[1].codigosComerciales[0].tipo, "04");
    EXPECT_EQ(req.otrosCargos[1].identificacionTercero->numero, "3101000202");
    EXPECT_EQ(req.codigoMoneda, "CRC");
    EXPECT_EQ(req.mediosPago[0].tipoMedioPago, "04");
}

TEST(LectorJson, CodigosEnterosSeConviertenADosDigitos) {
    const auto req = JsonCodec::decodeRequest(R"({"tipoDocumento": 1, "condicionVenta": 2, "emisor": {"identificacion": {"tipo": 2, "numero": "3101123456"}}})");
    EXPECT_EQ(req.tipoDocumento, "01");
    EXPECT_EQ(req.condicionVenta, "02");
    EXPECT_EQ(req.emisor.identificacion.tipo, "02");
}

TEST(LectorJson, DecimalesNumericosSeConviertenATexto) {
    const auto req = JsonCodec::decodeRequest(R"({"detalleServicio": [{"cantidad": 2, "precioUnitario": 1500.25}]})");
    EXPECT_EQ(req.detalleServicio[0].cantidad, "2");
    EXPECT_EQ(req.detalleServicio[0].precioUnitario, "1500.25");
}

TEST(LectorJson, AusenteONullQuedaVacio) {
    const auto req = JsonCodec::decodeRequest(R"({"tipoDocumento": "01", "clave": null})");
    EXPECT_TRUE(req.clave.empty());
    EXPECT_FALSE(req.receptor.has_value());
    EXPECT_FALSE(req.plazoCredito.has_value());
}

TEST(LectorJson, TipoIncorrectoIndicaLaRuta) {
    EXPECT_EQ(mensajeDeError(R"({"detalleServicio": [{}, {"impuestos": [{"codigo": {"x": 1}}]}]})"),
              "detalleServicio[1].impuestos[0].codigo: se esperaba un código de catálogo (texto o entero).");
    EXPECT_EQ(mensajeDeError(R"({"emisor": []})"), "emisor: se esperaba un objeto.");
    EXPECT_EQ(mensajeDeError(R"({"detalleServicio": {}})"), "detalleServicio: se esperaba una lista.");
    EXPECT_EQ(mensajeDeError(R"({"plazoCredito": "treinta"})"), "plazoCredito: se esperaba un entero.");
    EXPECT_EQ(mensajeDeError(R"({"emisor": {"correoElectronico": [1]}})"), "emisor.correoElectronico[0]: se esperaba texto.");
}

TEST(LectorJson, JsonInvalido) {
    EXPECT_NE(mensajeDeError("{no es json"), "");
    EXPECT_EQ(mensajeDeError("[]"), "El request debe ser un objeto JSON.");
}

TEST(ResultadoJson, IncluyeElComprobanteConLaEstructuraDelXml) {
    const auto res = fixtures::procesar(fixtures::request("fe_servicios"));
    ASSERT_TRUE(res.isSuccess);
    const auto j = nlohmann::json::parse(JsonCodec::encodeResult(res));
    EXPECT_EQ(j["status"], "ok");
    EXPECT_EQ(j["comprobante"]["Clave"], res.comprobante->clave);
    EXPECT_EQ(j["comprobante"]["ResumenFactura"]["TotalComprobante"], "100875.10000");
}

// Un número JSON no entero no pasa por double: el lector conserva sus dígitos como texto.
TEST(LectorJson, LosNumerosDecimalesConservanTodosSusDigitos) {
    const auto req = JsonCodec::decodeRequest(R"({"detalleServicio": [{
        "cantidad": 1.5,
        "precioUnitario": 1234567890123.45679,
        "montoTotal": 0.123456789012345678,
        "subTotal": -2.5,
        "baseImponible": 12345678901234567890,
        "impuestoAsumidoEmisorFabrica": 9007199254740993
    }]})");
    const auto& l = req.detalleServicio[0];
    EXPECT_EQ(l.cantidad, "1.5");
    EXPECT_EQ(l.precioUnitario, "1234567890123.45679"); // un double daría 1234567890123.4568
    EXPECT_EQ(l.montoTotal, "0.123456789012345678");
    EXPECT_EQ(l.subTotal, "-2.5");
    EXPECT_EQ(l.baseImponible, "12345678901234567890");  // no cabe en int64
    EXPECT_EQ(l.impuestoAsumidoEmisorFabrica, "9007199254740993"); // 2^53 + 1: un double lo redondea
}

TEST(LectorJson, LaNotacionCientificaSeExpandeSinPerdida) {
    const auto req = JsonCodec::decodeRequest(R"({"detalleServicio": [
        {"cantidad": 1e3, "precioUnitario": 1.5E-2, "subTotal": -2.5e+1, "montoTotal": 12.345e2, "baseImponible": 5e-5}]})");
    const auto& l = req.detalleServicio[0];
    EXPECT_EQ(l.cantidad, "1000");
    EXPECT_EQ(l.precioUnitario, "0.015");
    EXPECT_EQ(l.subTotal, "-25");
    EXPECT_EQ(l.montoTotal, "1234.5");
    EXPECT_EQ(l.baseImponible, "0.00005");
}

TEST(LectorJson, LosEnterosYLosTextosNoCambian) {
    const auto req = JsonCodec::decodeRequest(R"({"plazoCredito": 30, "detalleServicio": [{"cantidad": 3, "precioUnitario": "89270.50", "articulo": 1}]})");
    EXPECT_EQ(req.plazoCredito, 30);
    EXPECT_EQ(req.detalleServicio[0].cantidad, "3");
    EXPECT_EQ(req.detalleServicio[0].precioUnitario, "89270.50");
}

TEST(LectorJson, UnNumeroConDecimalesNoServeComoEnteroYEnUnCodigoLoRechazanLasReglas) {
    // Como número de línea sigue siendo un error de tipo.
    EXPECT_NE(mensajeDeError(R"({"detalleServicio": [{"numeroLinea": 1.5}]})").find("detalleServicio[0].numeroLinea"), std::string::npos);
    // En un código de catálogo llega como el texto "1.5": no es un código válido y lo reporta el motor de reglas con su ruta.
    EXPECT_EQ(JsonCodec::decodeRequest(R"({"tipoDocumento": 1.5})").tipoDocumento, "1.5");
}

TEST(LectorJson, UnJsonConBasuraDespuesDelValorEsInvalido) {
    EXPECT_NE(mensajeDeError(R"({"clave":"x"} basura)").find("JSON inválido"), std::string::npos);
    EXPECT_NE(mensajeDeError(R"({"clave":)").find("JSON inválido"), std::string::npos);
    EXPECT_NE(mensajeDeError("").find("JSON inválido"), std::string::npos);
}

TEST(LectorJson, UnMontoNumericoConSeisDecimalesLlegaCompletoALasReglas) {
    // Antes se redondeaba a 5 decimales en silencio; ahora el decimal llega tal cual y el motor decide.
    const auto req = JsonCodec::decodeRequest(R"({"detalleServicio": [{"precioUnitario": 0.123456}]})");
    EXPECT_EQ(req.detalleServicio[0].precioUnitario, "0.123456");
}
