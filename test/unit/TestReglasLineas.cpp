#include "../support/TablaReglas.h"

/*
 * Reglas del Anexo 1 sobre las líneas de detalle: cantidades, precios, impuestos (específicos, exportación, base
 * imponible, IVA cobrado en fábrica), descuentos, surtidos, bienes especiales (VIN y medicamentos), partida
 * arancelaria y exoneraciones. Cada caso cambia un solo dato de un comprobante válido (ver support/TablaReglas.h).
 */

using namespace cec::parsing;
using fixtures::CasoRegla;

namespace {

LineaDetalleInput& L(ComprobanteRequestDTO& r, size_t i = 0) { return r.detalleServicio.at(i); }

ImpuestoInput impuesto(const std::string& codigo, const std::string& tarifa = "", const std::string& codigoTarifaIVA = "") {
    return ImpuestoInput{codigo, "", codigoTarifaIVA, tarifa, "", std::nullopt, ""};
}

DatosImpuestoEspecificoInput datos(const std::string& cantidad, const std::string& impuestoUnidad,
                                   const std::string& porcentaje = "", const std::string& volumen = "") {
    return DatosImpuestoEspecificoInput{cantidad, porcentaje, "", volumen, impuestoUnidad};
}

DescuentoInput descuento(const std::string& monto, const std::string& codigo = "07") {
    return DescuentoInput{monto, codigo, "", ""};
}

// ── Impuestos de la línea ────────────────────────────────────────────────────────────────────────

std::vector<CasoRegla> casosImpuestos() {
    return {
        {"impuesto 99 sin descripción", "fe_servicios", [](auto& r) { L(r).impuestos.push_back(impuesto("99", "5")); }, "RULE_IMPUESTO_OTRO_LENGTH", "detalleServicio[0].impuestos[1].codigoImpuestoOTRO"},
        {"impuesto 99 con descripción de 4 caracteres", "fe_servicios", [](auto& r) { auto i = impuesto("99", "5"); i.codigoImpuestoOTRO = "abcd"; L(r).impuestos.push_back(i); }, "RULE_IMPUESTO_OTRO_LENGTH"},
        {"factor de IVA en un impuesto que no es el 08", "fe_servicios", [](auto& r) { L(r).impuestos[0].factorCalculoIVA = "0.5"; }, "RULE_IMPUESTO_FACTOR_IVA_NO_APLICA", "detalleServicio[0].impuestos[0].factorCalculoIVA"},
        {"datos específicos en el IVA", "fe_servicios", [](auto& r) { L(r).impuestos[0].datosImpuestoEspecifico = datos("1", "5"); }, "RULE_IMPUESTO_DATOS_ESPECIFICOS_NO_APLICA", "detalleServicio[0].impuestos[0].datosImpuestoEspecifico"},
        {"datos específicos en una FEE", "fee", [](auto& r) { auto i = impuesto("04"); i.datosImpuestoEspecifico = datos("750", "10", "12"); L(r).impuestos.push_back(i); }, "RULE_IMPUESTO_DATOS_ESPECIFICOS_NO_APLICA"},
        {"cantidad de unidad de medida en cero", "fe_servicios", [](auto& r) { L(r).codigoCABYS = "2449001000000"; L(r).unidadMedida = "Unid"; auto i = impuesto("05"); i.datosImpuestoEspecifico = datos("0", "5", "", "250"); L(r).impuestos.push_back(i); }, "RULE_IMPUESTO_CANTIDAD_UNIDAD_REQUIRED", "detalleServicio[0].impuestos[1].datosImpuestoEspecifico.cantidadUnidadMedida"},
        {"impuesto por unidad en cero", "fe_servicios", [](auto& r) { L(r).codigoCABYS = "2449001000000"; L(r).unidadMedida = "Unid"; auto i = impuesto("05"); i.datosImpuestoEspecifico = datos("250", "0", "", "250"); L(r).impuestos.push_back(i); }, "RULE_IMPUESTO_UNIDAD_REQUIRED"},
        {"bebida alcohólica sin porcentaje", "fe_servicios", [](auto& r) { L(r).codigoCABYS = "2421000000000"; L(r).unidadMedida = "Unid"; auto i = impuesto("04"); i.datosImpuestoEspecifico = datos("750", "10", ""); L(r).impuestos.push_back(i); }, "RULE_IMPUESTO_PORCENTAJE_REQUIRED"},
        {"bebida envasada sin volumen", "fe_servicios", [](auto& r) { L(r).codigoCABYS = "2449001000000"; L(r).unidadMedida = "Unid"; auto i = impuesto("05"); i.datosImpuestoEspecifico = datos("250", "5", "", ""); L(r).impuestos.push_back(i); }, "RULE_IMPUESTO_VOLUMEN_REQUIRED"},
        {"monto de exportación negativo", "fee", [](auto& r) { L(r).impuestos[0].montoExportacion = "-5"; }, "RULE_IMPUESTO_MONTO_EXPORTACION_NEGATIVO", "detalleServicio[0].impuestos[0].montoExportacion"},
        {"monto de exportación en una FE", "fe_servicios", [](auto& r) { L(r).impuestos[0].montoExportacion = "5"; }, "RULE_IMPUESTO_MONTO_EXPORTACION_NO_APLICA"},
        {"impuesto 04 sobre un CABYS que no es alcohólico", "fe_servicios", [](auto& r) { auto i = impuesto("04"); i.datosImpuestoEspecifico = datos("750", "10", "12"); L(r).impuestos.push_back(i); }, "RULE_IMPUESTO_04_CABYS_NO_ALCOHOLICO", "detalleServicio[0].impuestos", true},
        {"impuesto 05 sobre un CABYS que no es de bebida ni jabón", "fe_servicios", [](auto& r) { auto i = impuesto("05"); i.datosImpuestoEspecifico = datos("250", "5", "", "250"); L(r).impuestos.push_back(i); }, "RULE_IMPUESTO_05_CABYS_INVALIDO", "detalleServicio[0].impuestos", true},
        {"código comercial vacío", "fe_servicios", [](auto& r) { L(r).codigosComerciales = {{"01", ""}}; }, "RULE_CODIGO_COMERCIAL_LENGTH", "detalleServicio[0].codigosComerciales[0].codigo"},
        {"código comercial de 21 caracteres", "fe_servicios", [](auto& r) { L(r).codigosComerciales = {{"01", std::string(21, 'A')}}; }, "RULE_CODIGO_COMERCIAL_LENGTH"},
    };
}

CEC_TABLA_REGLAS(ReglasImpuestosLineaTabla, casosImpuestos);

// ── Línea: descripción, cantidad, precio, IVA de fábrica, base imponible, tipo de transacción ────

std::vector<CasoRegla> casosLinea() {
    return {
        {"más de mil líneas", "fe_servicios", [](auto& r) { auto l = L(r); l.numeroLinea.reset(); r.detalleServicio.assign(1001, l); }, "RULE_MAX_LINEAS_EXCEEDED", "detalleServicio"},
        {"descripción de 2 caracteres", "fe_servicios", [](auto& r) { L(r).detalle = "ab"; }, "RULE_LINEA_DESC_EMPTY", "detalleServicio[0].detalle"},
        {"descripción de 201 caracteres", "fe_servicios", [](auto& r) { L(r).detalle = std::string(201, 'a'); }, "RULE_LINEA_DESC_EMPTY"},
        {"cantidad en cero", "fe_servicios", [](auto& r) { L(r).cantidad = "0"; }, "RULE_CANTIDAD_NON_POSITIVE", "detalleServicio[0].cantidad"},
        {"cantidad negativa", "fe_servicios", [](auto& r) { L(r).cantidad = "-1"; }, "RULE_CANTIDAD_NON_POSITIVE"},
        {"precio unitario en cero", "fe_servicios", [](auto& r) { L(r).precioUnitario = "0"; }, "RULE_PRECIO_NON_POSITIVE", "detalleServicio[0].precioUnitario"},
        {"precio unitario negativo", "fe_servicios", [](auto& r) { L(r).precioUnitario = "-10"; }, "RULE_PRECIO_NON_POSITIVE"},
        {"línea sin impuestos", "fe_servicios", [](auto& r) { L(r).impuestos.clear(); }, "RULE_IMPUESTO_REQUIRED", "detalleServicio[0].impuestos"},
        {"IVA de fábrica fuera de la nota 21", "fe_servicios", [](auto& r) { L(r).ivaCobradoFabrica = "03"; }, "RULE_IVA_FABRICA_INVALID", "detalleServicio[0].ivaCobradoFabrica"},
        {"IVA de fábrica en una FEE", "fee", [](auto& r) { L(r).ivaCobradoFabrica = "02"; }, "RULE_IVA_FABRICA_NO_APLICA"},
        {"IVA de fábrica en una FEC", "fec", [](auto& r) { L(r).ivaCobradoFabrica = "01"; }, "RULE_IVA_FABRICA_NO_APLICA"},
        {"IVA de fábrica 02 con tarifa que no es exenta", "fe_servicios", [](auto& r) { L(r).ivaCobradoFabrica = "02"; }, "RULE_IVA_FABRICA_02_TARIFA_EXENTA"},
        {"IVA de fábrica 01 sin base imponible", "fe_servicios", [](auto& r) { L(r).ivaCobradoFabrica = "01"; }, "RULE_BASE_IMPONIBLE_REQUIRED", "detalleServicio[0].baseImponible"},
        {"IVA de fábrica 01 con base en cero", "fe_servicios", [](auto& r) { L(r).ivaCobradoFabrica = "01"; L(r).baseImponible = "0"; }, "RULE_BASE_IMPONIBLE_REQUIRED"},
        {"IVA de cálculo especial sin base imponible", "fe_servicios", [](auto& r) { L(r).impuestos[0].codigo = "07"; }, "RULE_BASE_IMPONIBLE_REQUIRED"},
        {"base imponible sin motivo para editarla", "fe_servicios", [](auto& r) { L(r).baseImponible = "1000"; }, "RULE_BASE_IMPONIBLE_NO_EDITABLE"},
        {"tipo de transacción en un tiquete", "te", [](auto& r) { L(r).tipoTransaccion = "01"; }, "RULE_TIPO_TRANSACCION_NO_APLICA", "detalleServicio[0].tipoTransaccion"},
        {"tipo de transacción fuera de la nota 22", "fe_servicios", [](auto& r) { L(r).tipoTransaccion = "55"; }, "RULE_TIPO_TRANSACCION_INVALID"},
        {"monto de descuento negativo", "fe_completa", [](auto& r) { L(r, 1).descuentos[0].montoDescuento = "-1"; }, "RULE_DESCUENTO_MONTO_NEGATIVO", "detalleServicio[1].descuentos[0].montoDescuento"},
        {"impuesto asumido por el emisor en una FEE", "fee", [](auto& r) { L(r).impuestoAsumidoEmisorFabrica = "5"; }, "RULE_IMPUESTO_ASUMIDO_FABRICA_PROHIBIDO"},
        {"impuesto asumido por el emisor en una FEC", "fec", [](auto& r) { L(r).impuestoAsumidoEmisorFabrica = "5"; }, "RULE_IMPUESTO_ASUMIDO_FABRICA_PROHIBIDO"},
        {"partida arancelaria en un servicio de exportación", "fee", [](auto& r) { L(r).partidaArancelaria = "123456789012"; }, "RULE_PARTIDA_ARANCELARIA_SERVICIO_PROHIBIDA", "detalleServicio[0].partidaArancelaria"},
        {"más de mil números VIN", "fe_vehiculo_vin", [](auto& r) { L(r).numerosVINoSerie.assign(1001, "1HGCR2F83HA000001"); }, "RULE_VIN_MAX_EXCEEDED", "detalleServicio[0].numerosVINoSerie"},
        {"medio de transporte sin VIN es advertencia", "fe_vehiculo_vin", [](auto& r) { L(r).numerosVINoSerie.clear(); }, "RULE_VIN_REQUERIDO", "detalleServicio[0].numerosVINoSerie", true},
    };
}

CEC_TABLA_REGLAS(ReglasLineaTabla, casosLinea);

// ── Medicamentos ─────────────────────────────────────────────────────────────────────────────────

std::vector<CasoRegla> casosMedicamentos() {
    const auto medicamento = [](auto& r) { L(r).codigoCABYS = "3562101000000"; L(r).unidadMedida = "Unid"; };
    return {
        {"medicamento sin registro ni forma es advertencia", "fe_servicios", medicamento, "RULE_MEDICAMENTO_DATOS_REQUERIDOS", "detalleServicio[0].registroMedicamento", true},
        {"registro sin forma farmacéutica", "fe_servicios", [=](auto& r) { medicamento(r); L(r).registroMedicamento = "REG-123"; }, "RULE_FORMA_FARMACEUTICA_REQUIRED", "detalleServicio[0].formaFarmaceutica"},
        {"forma farmacéutica sin registro", "fe_servicios", [=](auto& r) { medicamento(r); L(r).formaFarmaceutica = "001"; }, "RULE_REGISTRO_MEDICAMENTO_REQUIRED", "detalleServicio[0].registroMedicamento"},
        {"forma farmacéutica inexistente", "fe_servicios", [=](auto& r) { medicamento(r); L(r).registroMedicamento = "REG-123"; L(r).formaFarmaceutica = "999"; }, "RULE_FORMA_FARMACEUTICA_INVALID"},
    };
}

CEC_TABLA_REGLAS(ReglasMedicamentosTabla, casosMedicamentos);

// ── Surtidos ─────────────────────────────────────────────────────────────────────────────────────

LineaDetalleSurtidoInput& S(ComprobanteRequestDTO& r, size_t i = 0) { return L(r).detalleSurtido.at(i); }

std::vector<CasoRegla> casosSurtidos() {
    return {
        {"seis descuentos en un componente", "fe_surtido", [](auto& r) { S(r).descuentos.assign(6, descuento("1")); }, "RULE_SURTIDO_DESCUENTO_MAX_EXCEEDED", "detalleServicio[0].detalleSurtido[0].descuentos"},
        {"código de descuento del componente fuera de la nota 20", "fe_surtido", [](auto& r) { S(r).descuentos = {descuento("1", "55")}; }, "RULE_SURTIDO_DESCUENTO_CODIGO_INVALID", "detalleServicio[0].detalleSurtido[0].descuentos[0].codigoDescuento"},
        {"descuento del componente negativo", "fe_surtido", [](auto& r) { S(r).descuentos = {descuento("-1")}; }, "RULE_SURTIDO_DESCUENTO_MONTO_NEGATIVO"},
        {"descuento 99 del componente sin naturaleza", "fe_surtido", [](auto& r) { S(r).descuentos = {descuento("1", "99")}; }, "RULE_SURTIDO_DESCUENTO_OTROS_LENGTH"},
        {"descuentos que superan el monto del componente", "fe_surtido", [](auto& r) { S(r).descuentos = {descuento("999999")}; }, "RULE_SURTIDO_DESCUENTO_EXCEDE_TOTAL"},
        {"CABYS del componente de 3 dígitos", "fe_surtido", [](auto& r) { S(r).codigoCABYS = "211"; }, "RULE_SURTIDO_CABYS_FORMAT", "detalleServicio[0].detalleSurtido[0].codigoCABYS"},
        {"descripción del componente de 2 caracteres", "fe_surtido", [](auto& r) { S(r).detalle = "ab"; }, "RULE_SURTIDO_DESC_LENGTH"},
        {"cantidad del componente en cero", "fe_surtido", [](auto& r) { S(r).cantidad = "0"; }, "RULE_SURTIDO_CANTIDAD_NON_POSITIVE"},
        {"precio del componente en cero", "fe_surtido", [](auto& r) { S(r).precioUnitario = "0"; }, "RULE_SURTIDO_PRECIO_NON_POSITIVE"},
        {"unidad de medida del componente inválida", "fe_surtido", [](auto& r) { S(r).unidadMedida = "xx"; }, "RULE_SURTIDO_UNIDAD_MEDIDA_INVALID"},
        {"componente sin impuestos", "fe_surtido", [](auto& r) { S(r).impuestos.clear(); }, "RULE_SURTIDO_IMPUESTO_REQUIRED"},
        {"códigos comerciales del componente de más", "fe_surtido", [](auto& r) { S(r).codigosComerciales.assign(6, CodigoComercialInput{"01", "X"}); }, "RULE_CODIGO_COMERCIAL_MAX_EXCEEDED"},
        {"surtido sobre un CABYS que no es de surtido es advertencia", "fe_surtido", [](auto& r) { L(r).codigoCABYS = "2111101000000"; }, "RULE_SURTIDO_CABYS_NO_HABILITADO", "detalleServicio[0].detalleSurtido", true},
        {"CABYS de surtido sin desglose es advertencia", "fe_surtido", [](auto& r) { L(r).detalleSurtido.clear(); }, "RULE_SURTIDO_DETALLE_RECOMENDADO", "detalleServicio[0].detalleSurtido", true},
        {"CABYS de surtido sin código del fabricante", "fe_surtido", [](auto& r) { L(r).codigosComerciales.clear(); }, "RULE_SURTIDO_CODIGO_FABRICANTE_REQUIRED"},
        {"surtido en una FEC", "fec", [](auto& r) { L(r).detalleSurtido.push_back(LineaDetalleSurtidoInput{"2111101000000", {}, "1", "Unid", "", "Componente", "100", {}, {impuesto("01", "", "08")}}); }, "RULE_FEC_SURTIDO_PROHIBIDO"},
    };
}

CEC_TABLA_REGLAS(ReglasSurtidosTabla, casosSurtidos);

// ── Exoneración ──────────────────────────────────────────────────────────────────────────────────

ExoneracionInput& X(ComprobanteRequestDTO& r) { return *L(r).exoneracion; }

std::vector<CasoRegla> casosExoneracion() {
    return {
        {"tipo de documento de exoneración fuera de la nota 10.1", "fe_completa", [](auto& r) { X(r).tipoDocumentoEX1 = "77"; }, "RULE_EXONERACION_TIPO_DOC_INVALID", "detalleServicio[0].exoneracion.tipoDocumentoEX1"},
        {"número de documento de 2 caracteres", "fe_completa", [](auto& r) { X(r).numeroDocumento = "ab"; }, "RULE_EXONERACION_NUM_DOC_LENGTH", "detalleServicio[0].exoneracion.numeroDocumento"},
        {"número de documento de 41 caracteres", "fe_completa", [](auto& r) { X(r).numeroDocumento = std::string(41, '1'); }, "RULE_EXONERACION_NUM_DOC_LENGTH"},
        {"institución vacía", "fe_completa", [](auto& r) { X(r).nombreInstitucion.clear(); }, "RULE_EXONERACION_INSTITUCION_EMPTY", "detalleServicio[0].exoneracion.nombreInstitucion"},
        {"institución fuera de la nota 23", "fe_completa", [](auto& r) { X(r).nombreInstitucion = "77"; }, "RULE_EXONERACION_INSTITUCION_INVALID"},
        {"fecha de la exoneración inválida", "fe_completa", [](auto& r) { X(r).fechaEmisionEX = "15/01/2026"; }, "RULE_EXONERACION_FECHA_FORMAT", "detalleServicio[0].exoneracion.fechaEmisionEX"},
        {"fecha de la exoneración vacía", "fe_completa", [](auto& r) { X(r).fechaEmisionEX.clear(); }, "RULE_EXONERACION_FECHA_FORMAT"},
        {"tipo 99 sin descripción", "fe_completa", [](auto& r) { X(r).tipoDocumentoEX1 = "99"; }, "RULE_EXONERACION_TIPO_DOC_OTRO_LENGTH", "detalleServicio[0].exoneracion.tipoDocumentoOTRO"},
        {"institución 99 sin nombre", "fe_completa", [](auto& r) { X(r).nombreInstitucion = "99"; }, "RULE_EXONERACION_INSTITUCION_OTROS_LENGTH", "detalleServicio[0].exoneracion.nombreInstitucionOtros"},
        {"tipo 02 sin artículo", "fe_completa", [](auto& r) { X(r).tipoDocumentoEX1 = "02"; }, "RULE_EXONERACION_ARTICULO_REQUIRED"},
        {"artículo en cero", "fe_completa", [](auto& r) { X(r).articulo = 0; }, "RULE_EXONERACION_ARTICULO_INCISO_FORMAT", "detalleServicio[0].exoneracion.articulo"},
        {"artículo de 7 dígitos", "fe_completa", [](auto& r) { X(r).articulo = 1000000; }, "RULE_EXONERACION_ARTICULO_INCISO_FORMAT"},
        {"inciso negativo", "fe_completa", [](auto& r) { X(r).articulo = 5; X(r).inciso = -1; }, "RULE_EXONERACION_ARTICULO_INCISO_FORMAT", "detalleServicio[0].exoneracion.inciso"},
        {"exoneración sin IVA en la línea", "fe_completa", [](auto& r) { L(r).impuestos = {impuesto("02", "5")}; }, "RULE_EXONERACION_SIN_IVA", "detalleServicio[0].exoneracion"},
        {"exoneración en una FEE", "fee", [](auto& r) { L(r).exoneracion = ExoneracionInput{"04", "", "AL-00012345-24", std::nullopt, std::nullopt, "01", "", "2026-01-15T00:00:00-06:00", "13"}; }, "RULE_FEE_EXONERACION_PROHIBIDA"},
        {"exoneración en un REP", "rep", [](auto& r) { L(r).exoneracion = ExoneracionInput{"04", "", "AL-00012345-24", std::nullopt, std::nullopt, "01", "", "2026-01-15T00:00:00-06:00", "13"}; }, "RULE_REP_EXONERACION_PROHIBIDA", "detalleServicio[0].exoneracion"},
    };
}

CEC_TABLA_REGLAS(ReglasExoneracionTabla, casosExoneracion);

// ── Recibo Electrónico de Pago ───────────────────────────────────────────────────────────────────

std::vector<CasoRegla> casosRecibo() {
    return {
        {"subtotal del REP en cero", "rep", [](auto& r) { L(r).subTotal = "0"; }, "RULE_REP_SUBTOTAL_NON_POSITIVE", "detalleServicio[0].subTotal"},
        {"REP sin impuesto", "rep", [](auto& r) { L(r).impuestos.clear(); }, "RULE_REP_IMPUESTO_REQUIRED", "detalleServicio[0].impuestos"},
        {"bienes especiales en un REP", "rep", [](auto& r) { L(r).numerosVINoSerie = {"1HGCR2F83HA000001"}; }, "RULE_REP_BIENES_ESPECIALES_PROHIBIDOS"},
        {"registro de medicamento en un REP", "rep", [](auto& r) { L(r).registroMedicamento = "REG-1"; }, "RULE_REP_BIENES_ESPECIALES_PROHIBIDOS"},
        {"base imponible en un REP", "rep", [](auto& r) { L(r).baseImponible = "1000"; }, "RULE_REP_CAMPOS_NO_APLICAN", "detalleServicio[0]"},
        {"IVA de fábrica en un REP", "rep", [](auto& r) { L(r).ivaCobradoFabrica = "01"; }, "RULE_REP_CAMPOS_NO_APLICAN"},
        {"tipo de transacción en un REP", "rep", [](auto& r) { L(r).tipoTransaccion = "01"; }, "RULE_REP_CAMPOS_NO_APLICAN"},
        {"impuesto asumido en un REP", "rep", [](auto& r) { L(r).impuestoAsumidoEmisorFabrica = "5"; }, "RULE_REP_CAMPOS_NO_APLICAN"},
        {"descuento en un REP", "rep", [](auto& r) { L(r).descuentos = {descuento("1")}; }, "RULE_REP_DESCUENTO_PROHIBIDO"},
    };
}

CEC_TABLA_REGLAS(ReglasReciboTabla, casosRecibo);

} // namespace

TEST(ReglasLineasValidas, ElSurtidoConRegaliaPermitePrecioCeroEnLaLineaPrincipal) {
    // Anexo 1, PrecioUnitario: excepto cuando el desglose de surtidos incluye regalías o bonificaciones.
    auto req = fixtures::request("fe_surtido");
    req.detalleServicio[0].precioUnitario = "0";
    EXPECT_TRUE(fixtures::tiene(fixtures::procesar(req), "RULE_PRECIO_NON_POSITIVE"));
    req.detalleServicio[0].detalleSurtido[0].descuentos = {DescuentoInput{"100", "01", "", ""}};
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_PRECIO_NON_POSITIVE"));
}

TEST(ReglasLineasValidas, LaNotaDeCreditoFinancieraNoExigeCabys) {
    // Anexo 1, CodigoCABYS: no es obligatorio en NC/ND con código de referencia 09 o 10 (financieras).
    auto req = fixtures::request("nc");
    req.detalleServicio[0].codigoCABYS.clear();
    EXPECT_TRUE(fixtures::tiene(fixtures::procesar(req), "RULE_CABYS_FORMAT"));
    req.informacionReferencia[0].codigo = "09";
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_CABYS_FORMAT"));
}

TEST(ReglasLineasValidas, LaNotaQueReferenciaUnComprobanteAnteriorADiciembreDe2020NoExigeCabys) {
    auto req = fixtures::request("nc");
    req.detalleServicio[0].codigoCABYS.clear();
    req.informacionReferencia[0].fechaEmisionIR = "2020-11-30T10:00:00-06:00";
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_CABYS_FORMAT"));
    req.informacionReferencia[0].fechaEmisionIR = "2020-12-01T10:00:00-06:00";
    EXPECT_TRUE(fixtures::tiene(fixtures::procesar(req), "RULE_CABYS_FORMAT"));
}

TEST(ReglasLineasValidas, LaNotaQueModificaUnaFeePermitePartidaArancelaria) {
    auto req = fixtures::request("nc");
    req.detalleServicio[0].partidaArancelaria = "123456789012";
    EXPECT_TRUE(fixtures::tiene(fixtures::procesar(req), "RULE_PARTIDA_ARANCELARIA_NOT_ALLOWED"));
    req.informacionReferencia[0].tipoDocIR = "19"; // Factura Electrónica de Exportación
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_PARTIDA_ARANCELARIA_NOT_ALLOWED"));
}

TEST(ReglasLineasValidas, SinLineasSoloSeAdmitenLosOtrosCargosDe04_08_09_10) {
    auto req = fixtures::request("fe_servicios");
    req.detalleServicio.clear();
    OtrosCargosInput c;
    c.detalle = "Depósito de garantía";
    c.montoCargo = "1000";
    for (const char* tipo : {"08", "09", "10"}) {
        c.tipoDocumentoOC = tipo;
        req.otrosCargos = {c};
        const auto res = fixtures::procesar(req);
        EXPECT_FALSE(fixtures::tiene(res, "RULE_NO_LINES_OTROS_CARGOS_INVALIDO")) << tipo;
        EXPECT_FALSE(fixtures::tiene(res, "RULE_NO_LINES_OTROS_CARGOS_REQUIRED")) << tipo;
    }
    c.tipoDocumentoOC = "06"; // impuesto de servicio: exige líneas
    req.otrosCargos = {c};
    const auto res = fixtures::procesar(req);
    EXPECT_TRUE(fixtures::tiene(res, "RULE_NO_LINES_OTROS_CARGOS_INVALIDO"));
    EXPECT_EQ(fixtures::ruta(res, "RULE_NO_LINES_OTROS_CARGOS_INVALIDO"), "otrosCargos[0].tipoDocumentoOC");
}
